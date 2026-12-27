/* zl_ui_gles2.c: OpenGL ES 2.0 full renderer for zerolag-ui (see zl_ui_gles2.h).
 *
 * How it works:
 *  - each draw call of zerolag-ui becomes one quad (two triangles), already cut to the
 *    clip rectangle, so the GPU only shades pixels that can change;
 *  - one "uber" shader draws every kind of quad from a few numbers per vertex: the same
 *    signed distance math as the CPU renderer (zl_ui_draw.c), so both look the same;
 *  - quads are collected in a batch and sent in one glDrawArrays; the batch is only cut
 *    when an image texture changes or the batch is full;
 *  - glyphs are packed into one alpha texture (atlas) the first time they are drawn.
 * Written from scratch for zerolag-ui; no code from any other toolkit. */
#include "zl_ui_gles2.h"

#include <GLES2/gl2.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

enum { K_FILL, K_RRECT, K_BORDER, K_SHADOW, K_ARC, K_LINE, K_GLYPH, K_IMAGE, K_PIXELS };

typedef struct {
	float x, y;
	uint8_t c[4], c2[4];
	float p0[4], p1[4], p2[4];
	float u, v;
} vtx;

#define MAX_QUADS 8192
#define ATLAS 2048
#define GHASH 8192            /* glyph slots in the atlas table (power of two) */
#define ICACHE 64             /* image textures kept */

typedef struct { const void *key; uint16_t x, y; } gslot;
typedef struct { const void *data; GLuint tex; uint16_t w, h; uint8_t fmt; uint32_t used; } islot;

struct zl_ui_gles2 {
	zl_ui_gpu gpu;
	int w, h;
	GLuint prog, prog_present, fbo, frame_tex, atlas, vbo;
	GLint u_scale, u_atlas, u_img, u_ptex, u_px;
	/* single pixels (zl_ui_draw_px) are collected on the CPU and sent as one texture */
	GLuint px_tex;
	uint8_t *px;                       /* w * h RGBA, straight alpha */
	int px_x0, px_y0, px_x1, px_y1;    /* box of what is in px (empty if x1 <= x0) */
	vtx *v;
	int nq;
	GLuint cur_img;
	/* atlas packer */
	int ax, ay, shelf_h;
	gslot *gs;
	uint8_t *tmp;
	islot img[ICACHE];
	uint32_t tick;
	unsigned calls, quads;
};

/* ---------------------------------------------------------------- shaders */

static const char *VS =
	"attribute vec2 a_pos; attribute vec4 a_c, a_c2, a_p0, a_p1, a_p2; attribute vec2 a_uv;\n"
	"uniform vec2 u_scale;\n"
	"varying vec2 v_pos, v_uv; varying vec4 v_c, v_c2, v_p0, v_p1, v_p2;\n"
	"void main() {\n"
	"  v_pos = a_pos; v_uv = a_uv; v_c = a_c; v_c2 = a_c2; v_p0 = a_p0; v_p1 = a_p1; v_p2 = a_p2;\n"
	"  gl_Position = vec4(a_pos * u_scale - 1.0, 0.0, 1.0);\n"
	"}\n";

static const char *FS =
	"#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n"
	"varying vec2 v_pos, v_uv; varying vec4 v_c, v_c2, v_p0, v_p1, v_p2;\n"
	"uniform sampler2D u_atlas, u_img, u_px;\n"
	"float cov(float d) { return clamp(0.5 - d, 0.0, 1.0); }\n"
	"float sdr(vec2 p, vec4 b, float r) {\n"           /* b = centre, half size */
	"  vec2 q = abs(p - b.xy) - (b.zw - r); vec2 o = max(q, 0.0);\n"
	"  return length(o) + min(max(q.x, q.y), 0.0) - r;\n"
	"}\n"
	"void main() {\n"
	"  vec2 p = v_pos; float k = v_p1.x; vec3 col = v_c.rgb; float a = v_c.a;\n"
	"  if (k < 0.5) {\n"                                                        /* fill */
	"  } else if (k < 1.5) {\n"                                                 /* rounded box */
	"    a *= cov(sdr(p, v_p0, v_p1.y));\n"
	"    if (v_p1.z > 0.5) {\n"
	"      float h = v_p1.w, top = v_p0.y - v_p0.w;\n"
	"      float t = h > 1.0 ? floor((floor(p.y) - top) * 255.0 / (h - 1.0)) / 255.0 : 0.0;\n"
	"      col = mix(v_c.rgb, v_c2.rgb, t);\n"
	"    }\n"
	"  } else if (k < 2.5) {\n"                                                 /* border */
	"    float vo = cov(sdr(p, v_p0, v_p1.y));\n"
	"    float vi = cov(sdr(p, vec4(v_p0.xy, v_p0.zw - v_p1.z), v_p1.w));\n"
	"    a *= max(vo - vi, 0.0);\n"
	"  } else if (k < 3.5) {\n"                                                 /* shadow */
	"    vec2 f = floor(p);\n"
	"    if (f.x >= v_p2.x && f.x < v_p2.z && f.y >= v_p2.y && f.y < v_p2.w) discard;\n"
	"    float d = sdr(p, v_p0, v_p1.y), s = v_p1.z;\n"
	"    if (d >= s) discard;\n"
	"    float t = d <= 0.0 ? 1.0 : 1.0 - d / s;\n"
	"    a *= t * t;\n"
	"  } else if (k < 4.5) {\n"                                                 /* arc */
	"    vec2 q = p - v_p0.xy; float ro = v_p0.z, ri = v_p0.w, fl = v_p1.y, hw = v_p1.z, mid = v_p1.w;\n"
	"    float d2 = dot(q, q), v;\n"
	"    if (d2 >= (ri + 0.5) * (ri + 0.5) && d2 <= (ro - 0.5) * (ro - 0.5)) v = 1.0;\n"
	"    else { v = cov(abs(sqrt(d2) - mid) - hw); if (v <= 0.0) discard; }\n"
	"    float rnd = mod(fl, 2.0), full = mod(floor(fl / 2.0), 2.0), wide = mod(floor(fl / 4.0), 2.0), small = floor(fl / 8.0);\n"
	"    if (full < 0.5) {\n"
	"      vec4 se = v_p2;\n"
	"      float cs = se.x * q.y - se.y * q.x, ce = q.x * se.w - q.y * se.z;\n"
	"      float ins = wide > 0.5 ? max(cs, ce) : min(cs, ce);\n"
	"      if (wide < 0.5 && dot(q, se.xy + se.zw) < 0.0 && small > 0.5) ins = -1e9;\n"
	"      if (rnd > 0.5) {\n"
	"        if (ins < 0.0) {\n"
	"          float m = min(dot(q - mid * se.xy, q - mid * se.xy), dot(q - mid * se.zw, q - mid * se.zw));\n"
	"          v = m < (hw + 1.0) * (hw + 1.0) ? cov(sqrt(m) - hw) : 0.0;\n"
	"        }\n"
	"      } else v *= cov(-ins);\n"
	"    }\n"
	"    a *= v;\n"
	"  } else if (k < 5.5) {\n"                                                 /* line */
	"    vec2 q = p - v_p0.xy, b = v_p0.zw;\n"
	"    float t = v_p1.z > 0.0 ? clamp(dot(q, b) / v_p1.z, 0.0, 1.0) : 0.0;\n"
	"    a *= cov(length(q - b * t) - v_p1.y);\n"
	"  } else if (k < 6.5) {\n"                                                 /* glyph */
	"    a *= texture2D(u_atlas, v_uv).a;\n"
	"  } else if (k < 7.5) {\n"                                                 /* image */
	"    vec4 t = texture2D(u_img, v_uv);\n"
	"    if (v_p1.z > 0.5) a *= t.a;\n"                                         /* A8: tint color */
	"    else { col = v_p1.y > 0.5 ? mix(t.rgb, v_c2.rgb, 128.0 / 255.0) : t.rgb; a *= t.a; }\n"
	"  } else {\n"                                                              /* pixels */
	"    vec4 t = texture2D(u_px, v_uv); col = t.rgb; a = t.a;\n"
	"  }\n"
	"  if (a < 0.5 / 255.0) discard;\n"
	"  gl_FragColor = vec4(col, a);\n"
	"}\n";

static const char *VS_PRESENT =
	"attribute vec2 a_pos; varying vec2 v_uv;\n"
	"void main() { v_uv = vec2(a_pos.x, 1.0 - a_pos.y); gl_Position = vec4(a_pos * 2.0 - 1.0, 0.0, 1.0); }\n";
static const char *FS_PRESENT =
	"precision mediump float; varying vec2 v_uv; uniform sampler2D u_tex;\n"
	"void main() { gl_FragColor = vec4(texture2D(u_tex, v_uv).rgb, 1.0); }\n";

static GLuint shader(GLenum type, const char *src)
{
	GLuint s = glCreateShader(type);
	glShaderSource(s, 1, &src, NULL);
	glCompileShader(s);
	GLint ok = 0;
	glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
	if (!ok) { glDeleteShader(s); return 0; }
	return s;
}

static GLuint program(const char *vs, const char *fs, const char *const *attrs, int n)
{
	GLuint v = shader(GL_VERTEX_SHADER, vs), f = shader(GL_FRAGMENT_SHADER, fs);
	if (!v || !f) return 0;
	GLuint p = glCreateProgram();
	glAttachShader(p, v);
	glAttachShader(p, f);
	for (int i = 0; i < n; i++) glBindAttribLocation(p, (GLuint)i, attrs[i]);
	glLinkProgram(p);
	glDeleteShader(v);
	glDeleteShader(f);
	GLint ok = 0;
	glGetProgramiv(p, GL_LINK_STATUS, &ok);
	if (!ok) { glDeleteProgram(p); return 0; }
	return p;
}

/* ---------------------------------------------------------------- batch */

static void flush_batch(zl_ui_gles2 *g)
{
	if (!g->nq) return;
	glBindBuffer(GL_ARRAY_BUFFER, g->vbo);
	glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(g->nq * 6 * sizeof(vtx)), g->v, GL_STREAM_DRAW);
	const char *b = NULL;
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(vtx), b + offsetof(vtx, x));
	glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(vtx), b + offsetof(vtx, c));
	glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(vtx), b + offsetof(vtx, c2));
	glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(vtx), b + offsetof(vtx, p0));
	glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(vtx), b + offsetof(vtx, p1));
	glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(vtx), b + offsetof(vtx, p2));
	glVertexAttribPointer(6, 2, GL_FLOAT, GL_FALSE, sizeof(vtx), b + offsetof(vtx, u));
	for (int i = 0; i < 7; i++) glEnableVertexAttribArray((GLuint)i);
	glDrawArrays(GL_TRIANGLES, 0, g->nq * 6);
	g->calls++;
	g->quads += (unsigned)g->nq;
	g->nq = 0;
}

static void col(uint8_t *o, zl_color c, uint8_t a) { o[0] = c >> 16 & 255; o[1] = c >> 8 & 255; o[2] = c & 255; o[3] = a; }

static vtx *quad(zl_ui_gles2 *g, const zl_ui_area *q, zl_color c, uint8_t opa, int kind,
                 float u0, float v0, float u1, float v1);

/* Send the collected single pixels as one textured quad, drawn now (keeps the order). */
static void px_flush(zl_ui_gles2 *g)
{
	if (g->px_x1 <= g->px_x0) return;
	int x0 = g->px_x0, y0 = g->px_y0, w = g->px_x1 - x0, h = g->px_y1 - y0;
	g->px_x1 = g->px_x0;                                /* empty, before quad() looks */
	uint8_t *rows = malloc((size_t)w * h * 4);
	if (rows) {
		for (int y = 0; y < h; y++) {
			uint8_t *src = g->px + ((size_t)(y0 + y) * g->w + x0) * 4;
			memcpy(rows + (size_t)y * w * 4, src, (size_t)w * 4);
			memset(src, 0, (size_t)w * 4);
		}
		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, g->px_tex);
		glTexSubImage2D(GL_TEXTURE_2D, 0, x0, y0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rows);
		free(rows);
		zl_ui_area q = { (zl_coord)x0, (zl_coord)y0, (zl_coord)(x0 + w), (zl_coord)(y0 + h) };
		float sx = 1.f / g->w, sy = 1.f / g->h;
		quad(g, &q, 0, 255, K_PIXELS, x0 * sx, y0 * sy, (x0 + w) * sx, (y0 + h) * sy);
	}
	flush_batch(g);                                     /* the texture changes again later */
}

static void px_put(zl_ui_gles2 *g, int x, int y, zl_color c, uint8_t a)
{
	uint8_t *p = g->px + ((size_t)y * g->w + x) * 4;
	if (p[3] == 0) { p[0] = c >> 16 & 255; p[1] = c >> 8 & 255; p[2] = c & 255; p[3] = a; }
	else {                                              /* this pixel was set already: put c over it */
		float fa = a / 255.f, fb = p[3] / 255.f * (1 - fa), oa = fa + fb;
		uint8_t n[3] = { (uint8_t)(c >> 16 & 255), (uint8_t)(c >> 8 & 255), (uint8_t)(c & 255) };
		for (int i = 0; i < 3; i++) p[i] = (uint8_t)((n[i] * fa + p[i] * fb) / oa + .5f);
		p[3] = (uint8_t)(oa * 255.f + .5f);
	}
	if (g->px_x1 <= g->px_x0) { g->px_x0 = x; g->px_y0 = y; g->px_x1 = x + 1; g->px_y1 = y + 1; return; }
	if (x < g->px_x0) g->px_x0 = x;
	if (y < g->px_y0) g->px_y0 = y;
	if (x >= g->px_x1) g->px_x1 = x + 1;
	if (y >= g->px_y1) g->px_y1 = y + 1;
}

/* One quad over the screen rectangle q (already inside the clip). uv0/uv1 are the
 * texture coordinates of q's corners. */
static vtx *quad(zl_ui_gles2 *g, const zl_ui_area *q, zl_color c, uint8_t opa, int kind,
                 float u0, float v0, float u1, float v1)
{
	if (kind != K_PIXELS) px_flush(g);
	if (g->nq >= MAX_QUADS) flush_batch(g);
	vtx *v = g->v + g->nq * 6;
	g->nq++;
	vtx t;
	memset(&t, 0, sizeof t);
	col(t.c, c, opa);
	t.p1[0] = (float)kind;
	float xs[2] = { q->x0, q->x1 }, ys[2] = { q->y0, q->y1 }, us[2] = { u0, u1 }, vs[2] = { v0, v1 };
	static const int ord[6][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };
	for (int i = 0; i < 6; i++) {
		v[i] = t;
		v[i].x = xs[ord[i][0]]; v[i].y = ys[ord[i][1]];
		v[i].u = us[ord[i][0]]; v[i].v = vs[ord[i][1]];
	}
	return v;
}

/* Set the same p0/p1/p2/c2 on the 6 vertices of a quad. */
static void params(vtx *v, const float *p0, const float *p1, const float *p2, const uint8_t *c2)
{
	for (int i = 0; i < 6; i++) {
		if (p0) memcpy(v[i].p0, p0, sizeof v[i].p0);
		if (p1) { float k = v[i].p1[0]; memcpy(v[i].p1, p1, sizeof v[i].p1); v[i].p1[0] = k; }
		if (p2) memcpy(v[i].p2, p2, sizeof v[i].p2);
		if (c2) memcpy(v[i].c2, c2, 4);
	}
}

static bool clipq(zl_ui_area *o, const zl_ui_draw *d, int x0, int y0, int x1, int y1)
{
	zl_ui_area a = { (zl_coord)x0, (zl_coord)y0, (zl_coord)x1, (zl_coord)y1 };
	return zl_ui_area_clip(o, &a, &d->clip);
}

/* ---------------------------------------------------------------- ops */

#define G2 zl_ui_gles2 *g = (zl_ui_gles2 *)gp->user

static void op_begin(const zl_ui_gpu *gp, zl_ui_draw *d)
{
	G2; (void)d;
	glBindFramebuffer(GL_FRAMEBUFFER, g->fbo);
	glViewport(0, 0, g->w, g->h);
	glDisable(GL_SCISSOR_TEST);
	glDisable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO);
	glUseProgram(g->prog);
	glUniform2f(g->u_scale, 2.f / g->w, 2.f / g->h);
	glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, g->atlas);
	glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, g->cur_img);
	glUniform1i(g->u_atlas, 0);
	glUniform1i(g->u_img, 1);
	glUniform1i(g->u_px, 2);
	glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, g->px_tex);
}

static void op_end(const zl_ui_gpu *gp, zl_ui_draw *d) { G2; (void)d; px_flush(g); flush_batch(g); }

static bool op_fill(const zl_ui_gpu *gp, zl_ui_draw *d, const zl_ui_area *a, zl_color c, uint8_t opa)
{
	G2; zl_ui_area q;
	if (!zl_ui_area_clip(&q, a, &d->clip)) return true;
	if (q.x1 - q.x0 == 1 && q.y1 - q.y0 == 1 && g->px) px_put(g, q.x0, q.y0, c, opa);
	else quad(g, &q, c, opa, K_FILL, 0, 0, 0, 0);
	return true;
}

static bool op_rect(const zl_ui_gpu *gp, zl_ui_draw *d, const zl_ui_area *a, zl_color c1, zl_color c2,
                    bool grad, uint8_t opa, int r)
{
	G2; zl_ui_area q;
	if (!zl_ui_area_clip(&q, a, &d->clip)) return true;
	if (!r && !grad) { quad(g, &q, c1, opa, K_FILL, 0, 0, 0, 0); return true; }
	vtx *v = quad(g, &q, c1, opa, K_RRECT, 0, 0, 0, 0);
	float p0[4] = { (a->x0 + a->x1) * .5f, (a->y0 + a->y1) * .5f, (a->x1 - a->x0) * .5f, (a->y1 - a->y0) * .5f };
	float p1[4] = { 0, (float)r, grad ? 1.f : 0.f, (float)(a->y1 - a->y0) };
	uint8_t cc[4]; col(cc, c2, 255);
	params(v, p0, p1, NULL, cc);
	return true;
}

static bool op_border(const zl_ui_gpu *gp, zl_ui_draw *d, const zl_ui_area *a, zl_color c, uint8_t opa, int r, int w)
{
	G2; zl_ui_area q;
	if (!zl_ui_area_clip(&q, a, &d->clip)) return true;
	vtx *v = quad(g, &q, c, opa, K_BORDER, 0, 0, 0, 0);
	float p0[4] = { (a->x0 + a->x1) * .5f, (a->y0 + a->y1) * .5f, (a->x1 - a->x0) * .5f, (a->y1 - a->y0) * .5f };
	float p1[4] = { 0, (float)r, (float)w, (float)(r - w > 0 ? r - w : 0) };
	params(v, p0, p1, NULL, NULL);
	return true;
}

static bool op_shadow(const zl_ui_gpu *gp, zl_ui_draw *d, const zl_ui_area *a0, zl_color c, uint8_t opa, int r, int size)
{
	G2; zl_ui_area q;
	int dy = size / 3;
	float y0 = (float)(a0->y0 + dy), y1 = (float)(a0->y1 + dy);
	if (!clipq(&q, d, a0->x0 - size, (int)y0 - size, a0->x1 + size, (int)y1 + size)) return true;
	vtx *v = quad(g, &q, c, opa, K_SHADOW, 0, 0, 0, 0);
	float p0[4] = { (a0->x0 + a0->x1) * .5f, (y0 + y1) * .5f, (a0->x1 - a0->x0) * .5f, (y1 - y0) * .5f };
	float p1[4] = { 0, (float)r, (float)size, 0 };
	float p2[4] = { a0->x0, a0->y0, a0->x1, a0->y1 };
	params(v, p0, p1, p2, NULL);
	return true;
}

static bool op_arc(const zl_ui_gpu *gp, zl_ui_draw *d, int cx, int cy, int r, int width, int start, int sweep,
                   zl_color c, uint8_t opa, bool round)
{
	G2; zl_ui_area q;
	if (!clipq(&q, d, cx - r, cy - r, cx + r, cy + r)) return true;
	vtx *v = quad(g, &q, c, opa, K_ARC, 0, 0, 0, 0);
	const float D2R = 3.14159265f / 180.f;
	float ro = (float)r, ri = (float)(r - width);
	float s0 = start * D2R, s1 = (start + sweep) * D2R;
	int fl = (round ? 1 : 0) | (sweep >= 360 ? 2 : 0) | (sweep > 180 ? 4 : 0) | (sweep < 90 ? 8 : 0);
	float p0[4] = { (float)cx, (float)cy, ro, ri };
	float p1[4] = { 0, (float)fl, width * .5f, (ro + ri) * .5f };
	float p2[4] = { cosf(s0), sinf(s0), cosf(s1), sinf(s1) };
	params(v, p0, p1, p2, NULL);
	return true;
}

static bool op_line(const zl_ui_gpu *gp, zl_ui_draw *d, int x0, int y0, int x1, int y1, int width, zl_color c, uint8_t opa)
{
	G2; zl_ui_area q;
	int pad = (int)(width * .5f) + 2;
	if (!clipq(&q, d, (x0 < x1 ? x0 : x1) - pad, (y0 < y1 ? y0 : y1) - pad,
	           (x0 > x1 ? x0 : x1) + pad + 1, (y0 > y1 ? y0 : y1) + pad + 1)) return true;
	vtx *v = quad(g, &q, c, opa, K_LINE, 0, 0, 0, 0);
	float bx = (float)(x1 - x0), by = (float)(y1 - y0);
	float p0[4] = { x0 + .5f, y0 + .5f, bx, by };
	float p1[4] = { 0, width * .5f, bx * bx + by * by, 0 };
	params(v, p0, p1, NULL, NULL);
	return true;
}

/* Glyph atlas: find the glyph or pack it in. */
static void atlas_reset(zl_ui_gles2 *g)
{
	flush_batch(g);
	memset(g->gs, 0, sizeof(gslot) * GHASH);
	g->ax = g->ay = g->shelf_h = 0;
}

static bool atlas_get(zl_ui_gles2 *g, const zl_ui_font *f, const zl_ui_glyph *gl, int *ox, int *oy)
{
	uintptr_t k = (uintptr_t)gl;
	unsigned h = (unsigned)((k >> 3) * 2654435761u) & (GHASH - 1);
	for (int tries = 0; tries < 2; tries++) {
		int n = 0;
		for (unsigned i = h; n < GHASH; i = (i + 1) & (GHASH - 1), n++) {
			if (g->gs[i].key == gl) { *ox = g->gs[i].x; *oy = g->gs[i].y; return true; }
			if (!g->gs[i].key) {
				if (n > GHASH / 2) break;                      /* table too full */
				if (g->ax + gl->w + 1 > ATLAS) { g->ax = 0; g->ay += g->shelf_h + 1; g->shelf_h = 0; }
				if (g->ay + gl->h > ATLAS) break;                /* atlas full */
				int stride = (gl->w + 1) / 2;
				const uint8_t *b = f->bmp + gl->ofs;
				for (int y = 0; y < gl->h; y++)
					for (int x = 0; x < gl->w; x++)
						g->tmp[y * gl->w + x] = (uint8_t)(((b[y * stride + (x >> 1)] >> ((x & 1) ? 0 : 4)) & 15) * 17);
				glActiveTexture(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_2D, g->atlas);
				glTexSubImage2D(GL_TEXTURE_2D, 0, g->ax, g->ay, gl->w, gl->h, GL_ALPHA, GL_UNSIGNED_BYTE, g->tmp);
				g->gs[i].key = gl; g->gs[i].x = (uint16_t)g->ax; g->gs[i].y = (uint16_t)g->ay;
				*ox = g->ax; *oy = g->ay;
				g->ax += gl->w + 1;
				if (gl->h > g->shelf_h) g->shelf_h = gl->h;
				return true;
			}
		}
		atlas_reset(g);                                              /* start the atlas again */
	}
	return false;
}

static bool op_glyph(const zl_ui_gpu *gp, zl_ui_draw *d, int x, int y, const zl_ui_font *f, const zl_ui_glyph *gl,
                     zl_color c, uint8_t opa)
{
	G2; zl_ui_area q; int ax, ay;
	if (!gl->w || !gl->h) return true;
	if (!clipq(&q, d, x, y, x + gl->w, y + gl->h)) return true;
	if (!atlas_get(g, f, gl, &ax, &ay)) return true;
	const float s = 1.f / ATLAS;
	quad(g, &q, c, opa, K_GLYPH, (ax + q.x0 - x) * s, (ay + q.y0 - y) * s, (ax + q.x1 - x) * s, (ay + q.y1 - y) * s);
	return true;
}

static islot *image_tex(zl_ui_gles2 *g, const zl_ui_image_dsc *img)
{
	islot *free_s = NULL, *old = &g->img[0];
	for (int i = 0; i < ICACHE; i++) {
		islot *s = &g->img[i];
		if (s->data == img->data && s->w == img->w && s->h == img->h && s->fmt == img->fmt && s->tex) { s->used = ++g->tick; return s; }
		if (!s->tex && !free_s) free_s = s;
		if (s->used < old->used) old = s;
	}
	islot *s = free_s ? free_s : old;
	flush_batch(g);
	if (!s->tex) glGenTextures(1, &s->tex);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, s->tex);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	size_t n = (size_t)img->w * img->h;
	if (img->fmt == ZL_UI_IMG_A8) {
		glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, img->w, img->h, 0, GL_ALPHA, GL_UNSIGNED_BYTE, img->data);
	} else {
		uint8_t *rgba = malloc(n * 4);
		if (!rgba) return NULL;
		for (size_t i = 0; i < n; i++) {
			uint32_t p;
			if (img->fmt == ZL_UI_IMG_ARGB8888) p = ((const uint32_t *)img->data)[i];
			else {
				uint16_t c = ((const uint16_t *)img->data)[i];
				unsigned r = (c >> 11) & 31, gg = (c >> 5) & 63, b = c & 31;
				p = 0xff000000u | (r << 3 | r >> 2) << 16 | (gg << 2 | gg >> 4) << 8 | (b << 3 | b >> 2);
			}
			rgba[i * 4] = p >> 16 & 255; rgba[i * 4 + 1] = p >> 8 & 255; rgba[i * 4 + 2] = p & 255; rgba[i * 4 + 3] = p >> 24;
		}
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, img->w, img->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
		free(rgba);
	}
	g->cur_img = s->tex;
	s->data = img->data; s->w = img->w; s->h = img->h; s->fmt = img->fmt; s->used = ++g->tick;
	return s;
}

static bool op_image(const zl_ui_gpu *gp, zl_ui_draw *d, int x, int y, const zl_ui_image_dsc *img, zl_color tint, uint8_t opa)
{
	G2; zl_ui_area q;
	if (!clipq(&q, d, x, y, x + img->w, y + img->h)) return true;
	islot *s = image_tex(g, img);
	if (!s) return false;
	if (g->cur_img != s->tex) {
		flush_batch(g);
		g->cur_img = s->tex;
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, s->tex);
	}
	float sx = 1.f / img->w, sy = 1.f / img->h;
	bool a8 = img->fmt == ZL_UI_IMG_A8;
	vtx *v = quad(g, &q, a8 ? tint : 0, opa, K_IMAGE, (q.x0 - x) * sx, (q.y0 - y) * sy, (q.x1 - x) * sx, (q.y1 - y) * sy);
	float p1[4] = { 0, (!a8 && img->fmt == ZL_UI_IMG_ARGB8888 && tint) ? 1.f : 0.f, a8 ? 1.f : 0.f, 0 };
	uint8_t cc[4]; col(cc, tint, 255);
	params(v, NULL, p1, NULL, cc);
	return true;
}

/* ---------------------------------------------------------------- setup */

zl_ui_gles2 *zl_ui_gles2_create(int w, int h)
{
	zl_ui_gles2 *g = calloc(1, sizeof *g);
	if (!g) return NULL;
	g->w = w; g->h = h;
	g->v = malloc(sizeof(vtx) * 6 * MAX_QUADS);
	g->gs = calloc(GHASH, sizeof(gslot));
	g->tmp = malloc(256 * 256);
	static const char *const attrs[] = { "a_pos", "a_c", "a_c2", "a_p0", "a_p1", "a_p2", "a_uv" };
	g->prog = program(VS, FS, attrs, 7);
	g->prog_present = program(VS_PRESENT, FS_PRESENT, attrs, 1);
	if (!g->v || !g->gs || !g->tmp || !g->prog || !g->prog_present) { zl_ui_gles2_destroy(g); return NULL; }
	g->u_scale = glGetUniformLocation(g->prog, "u_scale");
	g->u_atlas = glGetUniformLocation(g->prog, "u_atlas");
	g->u_img = glGetUniformLocation(g->prog, "u_img");
	g->u_ptex = glGetUniformLocation(g->prog_present, "u_tex");
	g->u_px = glGetUniformLocation(g->prog, "u_px");
	g->px = calloc((size_t)w * h, 4);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);

	GLuint t[3];
	glGenTextures(3, t);
	g->frame_tex = t[0]; g->atlas = t[1]; g->px_tex = t[2];
	for (int i = 0; i < 3; i++) {
		glBindTexture(GL_TEXTURE_2D, t[i]);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}
	glBindTexture(GL_TEXTURE_2D, g->frame_tex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
	glBindTexture(GL_TEXTURE_2D, g->atlas);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, ATLAS, ATLAS, 0, GL_ALPHA, GL_UNSIGNED_BYTE, NULL);
	glBindTexture(GL_TEXTURE_2D, g->px_tex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
	glGenFramebuffers(1, &g->fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, g->fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g->frame_tex, 0);
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) { zl_ui_gles2_destroy(g); return NULL; }
	glClearColor(0, 0, 0, 1);
	glClear(GL_COLOR_BUFFER_BIT);
	glGenBuffers(1, &g->vbo);

	zl_ui_gpu *p = &g->gpu;
	p->name = "OpenGL ES 2";
	p->full = true;
	p->begin = op_begin; p->end = op_end; p->fill = op_fill; p->rect = op_rect; p->border = op_border;
	p->shadow = op_shadow; p->arc = op_arc; p->line = op_line; p->glyph = op_glyph; p->image = op_image;
	p->user = g;
	return g;
}

const zl_ui_gpu *zl_ui_gles2_gpu(zl_ui_gles2 *g) { return &g->gpu; }

void zl_ui_gles2_destroy(zl_ui_gles2 *g)
{
	if (!g) return;
	for (int i = 0; i < ICACHE; i++) if (g->img[i].tex) glDeleteTextures(1, &g->img[i].tex);
	if (g->frame_tex) glDeleteTextures(1, &g->frame_tex);
	if (g->atlas) glDeleteTextures(1, &g->atlas);
	if (g->px_tex) glDeleteTextures(1, &g->px_tex);
	if (g->fbo) glDeleteFramebuffers(1, &g->fbo);
	if (g->vbo) glDeleteBuffers(1, &g->vbo);
	if (g->prog) glDeleteProgram(g->prog);
	if (g->prog_present) glDeleteProgram(g->prog_present);
	free(g->v); free(g->gs); free(g->tmp); free(g->px); free(g);
}

void zl_ui_gles2_present(zl_ui_gles2 *g, int fb_w, int fb_h)
{
	static const float q[12] = { 0, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0, 1 };
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, fb_w, fb_h);
	glDisable(GL_BLEND);
	glUseProgram(g->prog_present);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, g->frame_tex);
	glUniform1i(g->u_ptex, 0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	for (int i = 1; i < 7; i++) glDisableVertexAttribArray((GLuint)i);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, q);
	glEnableVertexAttribArray(0);
	glDrawArrays(GL_TRIANGLES, 0, 6);
}

void zl_ui_gles2_read(zl_ui_gles2 *g, uint8_t *rgba)
{
	glBindFramebuffer(GL_FRAMEBUFFER, g->fbo);
	glReadPixels(0, 0, g->w, g->h, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
}

void zl_ui_gles2_image_changed(zl_ui_gles2 *g, const void *data)
{
	for (int i = 0; i < ICACHE; i++) if (g->img[i].data == data) g->img[i].data = NULL;
}

void zl_ui_gles2_stats(const zl_ui_gles2 *g, unsigned *calls, unsigned *quads)
{
	if (calls) *calls = g->calls;
	if (quads) *quads = g->quads;
	((zl_ui_gles2 *)g)->calls = 0; ((zl_ui_gles2 *)g)->quads = 0;
}

void zl_ui_gles2_flush(zl_ui_display *d, const zl_ui_area *a, const void *px) { (void)d; (void)a; (void)px; }
