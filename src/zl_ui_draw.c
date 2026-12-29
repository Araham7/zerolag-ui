/* zl_ui_draw.c: drawing into the draw buffer. All shapes are antialiased with a
 * signed distance (how far a pixel centre is from the shape's edge). Only pixels
 * inside d->clip are touched. */
#include "zl_ui_int.h"

#include <math.h>

/* ---------------------------------------------------------------- colors */

zl_color zl_ui_mix(zl_color a, zl_color b, uint8_t t)
{
	unsigned u = 255 - t;
	unsigned r = (((a >> 16) & 255) * u + ((b >> 16) & 255) * t + 127) / 255;
	unsigned g = (((a >> 8) & 255) * u + ((b >> 8) & 255) * t + 127) / 255;
	unsigned bl = ((a & 255) * u + (b & 255) * t + 127) / 255;
	return r << 16 | g << 8 | bl;
}
zl_color zl_ui_lighten(zl_color c, uint8_t t) { return zl_ui_mix(c, 0xffffff, t); }
zl_color zl_ui_darken(zl_color c, uint8_t t) { return zl_ui_mix(c, 0x000000, t); }

zl_color zl_ui_hsv(uint16_t h, uint8_t s, uint8_t v)
{
	h %= 360;
	float S = s / 100.f, V = v / 100.f, C = V * S;
	float X = C * (1 - fabsf(fmodf(h / 60.f, 2) - 1)), m = V - C, r = 0, g = 0, b = 0;
	switch (h / 60) {
	case 0: r = C; g = X; break;
	case 1: r = X; g = C; break;
	case 2: g = C; b = X; break;
	case 3: g = X; b = C; break;
	case 4: r = X; b = C; break;
	default: r = C; b = X; break;
	}
	return ZL_UI_RGB((int)((r + m) * 255 + .5f), (int)((g + m) * 255 + .5f), (int)((b + m) * 255 + .5f));
}

static inline uint16_t to565(zl_color c)
{
	return (uint16_t)(((c >> 8) & 0xf800) | ((c >> 5) & 0x07e0) | ((c >> 3) & 0x001f));
}
static inline zl_color from565(uint16_t p)
{
	unsigned r = (p >> 11) & 31, g = (p >> 5) & 63, b = p & 31;
	return (r << 3 | r >> 2) << 16 | (g << 2 | g >> 4) << 8 | (b << 3 | b >> 2);
}
static inline uint16_t sw16(uint16_t v) { return (uint16_t)(v << 8 | v >> 8); }

/* ---------------------------------------------------------------- areas */

bool zl_ui_area_clip(zl_ui_area *o, const zl_ui_area *a, const zl_ui_area *b)
{
	zl_ui_area r = { ZMAX(a->x0, b->x0), ZMAX(a->y0, b->y0), ZMIN(a->x1, b->x1), ZMIN(a->y1, b->y1) };
	*o = r;
	return r.x1 > r.x0 && r.y1 > r.y0;
}

bool zl_ui_area_in(const zl_ui_area *a, int x, int y)
{
	return x >= a->x0 && x < a->x1 && y >= a->y0 && y < a->y1;
}

/* ---------------------------------------------------------------- pixels and spans */

/* Opaque fills, 8 bytes per store (the hot loop of every redraw). */
static void fill32(uint32_t *p, uint32_t c, int n)
{
	if (((uintptr_t)p & 4) && n) { *p++ = c; n--; }
	uint64_t v = (uint64_t)c << 32 | c, *q = (uint64_t *)(void *)p;
	int k = n >> 1;
	for (; k >= 4; k -= 4, q += 4) { q[0] = v; q[1] = v; q[2] = v; q[3] = v; }
	while (k--) *q++ = v;
	if (n & 1) *(uint32_t *)(void *)q = c;
}
static void fill16(uint16_t *p, uint16_t c, int n)
{
	while (((uintptr_t)p & 7) && n) { *p++ = c; n--; }
	uint64_t v = (uint64_t)c * 0x0001000100010001ull, *q = (uint64_t *)(void *)p;
	int k = n >> 2;
	for (; k >= 4; k -= 4, q += 4) { q[0] = v; q[1] = v; q[2] = v; q[3] = v; }
	while (k--) *q++ = v;
	p = (uint16_t *)(void *)q;
	for (n &= 3; n; n--) *p++ = c;
}

static void span(zl_ui_draw *d, int y, int x0, int x1, zl_color c, unsigned a)
{
	if (y < d->clip.y0 || y >= d->clip.y1) return;
	if (x0 < d->clip.x0) x0 = d->clip.x0;
	if (x1 > d->clip.x1) x1 = d->clip.x1;
	if (d->vis) {                                     /* shaped screen: only the visible part */
		if (x0 < d->vis[2 * y]) x0 = d->vis[2 * y];
		if (x1 > d->vis[2 * y + 1]) x1 = d->vis[2 * y + 1];
	}
	if (x1 <= x0) return;
	a = a * d->opa / 255;
	if (a < 2) return;
	if (d->gpu && d->gpu->full) {                     /* full renderer: nothing goes into d->buf */
		zl_ui_area r = { (zl_coord)x0, (zl_coord)y, (zl_coord)x1, (zl_coord)(y + 1) };
		if (d->gpu->fill) d->gpu->fill(d->gpu, d, &r, c, (uint8_t)a);
		return;
	}
	int bw = d->buf_a.x1 - d->buf_a.x0;
	size_t i = (size_t)(y - d->buf_a.y0) * bw + (x0 - d->buf_a.x0);
	int n = x1 - x0;
	if (d->fmt == ZL_UI_FMT_XRGB8888) {
		uint32_t *p = (uint32_t *)d->buf + i;
		if (a >= 254) { fill32(p, c, n); return; }
		unsigned u = 255 - a, sr = (c >> 16 & 255) * a, sg = (c >> 8 & 255) * a, sb = (c & 255) * a;
		while (n--) {
			uint32_t q = *p;
			*p++ = ((sr + (q >> 16 & 255) * u) / 255) << 16 | ((sg + (q >> 8 & 255) * u) / 255) << 8 |
			       ((sb + (q & 255) * u) / 255);
		}
	} else {
		uint16_t *p = (uint16_t *)d->buf + i;
		bool swp = d->fmt == ZL_UI_FMT_RGB565_SWAP;
		if (a >= 254) {
			uint16_t v = to565(c);
			if (swp) v = sw16(v);
			fill16(p, v, n);
			return;
		}
		while (n--) {
			uint16_t q = swp ? sw16(*p) : *p;
			uint16_t v = to565(zl_ui_mix(from565(q), c, (uint8_t)a));
			*p++ = swp ? sw16(v) : v;
		}
	}
}

void zl_ui_draw_px(zl_ui_draw *d, int x, int y, zl_color c, uint8_t opa) { span(d, y, x, x + 1, c, opa); }

/* For callers that already clipped to d->clip: one pixel, no checks. */
void zl_ui_blend_px(zl_ui_draw *d, int x, int y, zl_color c, unsigned a)
{
	a = a * d->opa >> 8;
	if (a < 2) return;
	if (d->vis && (x < d->vis[2 * y] || x >= d->vis[2 * y + 1])) return;
	size_t i = (size_t)(y - d->buf_a.y0) * (d->buf_a.x1 - d->buf_a.x0) + (x - d->buf_a.x0);
	if (d->fmt == ZL_UI_FMT_XRGB8888) {
		uint32_t *p = (uint32_t *)d->buf + i, q = *p;
		if (a >= 254) { *p = c; return; }
		unsigned u = 256 - a;
		*p = ((((c >> 16 & 255) * a + (q >> 16 & 255) * u) >> 8) << 16) | ((((c >> 8 & 255) * a + (q >> 8 & 255) * u) >> 8) << 8) |
		     (((c & 255) * a + (q & 255) * u) >> 8);
	} else {
		uint16_t *p = (uint16_t *)d->buf + i;
		bool swp = d->fmt == ZL_UI_FMT_RGB565_SWAP;
		uint16_t q = swp ? sw16(*p) : *p;
		uint16_t v = a >= 254 ? to565(c) : to565(zl_ui_mix(from565(q), c, (uint8_t)a));
		*p = swp ? sw16(v) : v;
	}
}

static inline unsigned cov(float dist)  /* dist < 0 inside; returns 0..255 */
{
	float v = 0.5f - dist;
	return v <= 0 ? 0 : v >= 1 ? 255 : (unsigned)(v * 255.f);
}

/* Signed distance from point (px, py) to a rounded rect (centre cx cy, half size hx hy, radius r). */
static inline float sd_rrect(float px, float py, float cx, float cy, float hx, float hy, float r)
{
	float qx = fabsf(px - cx) - (hx - r), qy = fabsf(py - cy) - (hy - r);
	float ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0;
	float in = qx > qy ? qx : qy;
	return sqrtf(ox * ox + oy * oy) + (in < 0 ? in : 0) - r;
}

static int fix_radius(const zl_ui_area *a, int r)
{
	int w = a->x1 - a->x0, h = a->y1 - a->y0, m = ZMIN(w, h) / 2;
	return r > m ? m : r < 0 ? 0 : r;
}

/* ---------------------------------------------------------------- GPU helpers */

#define GPU(d, op) ((d)->gpu && (d)->gpu->op)
static inline uint8_t eff(const zl_ui_draw *d, uint8_t opa) { return (uint8_t)(opa * d->opa / 255); }

/* A plain block (already inside d->clip) to a 2D engine. false = CPU draws it. */
static bool gpu_block(zl_ui_draw *d, const zl_ui_area *a, zl_color c, uint8_t opa)
{
	if (!GPU(d, fill) || a->x1 <= a->x0 || a->y1 <= a->y0) return false;
	if ((uint32_t)(a->x1 - a->x0) * (uint32_t)(a->y1 - a->y0) < d->gpu->min_px) return false;
	uint8_t o = eff(d, opa);
	if (o < 2) return true;
	return d->gpu->fill(d->gpu, d, a, c, o);
}

/* ---------------------------------------------------------------- rects */

static void fill(zl_ui_draw *d, const zl_ui_area *a, zl_color c1, zl_color c2, bool grad, uint8_t opa, int r)
{
	zl_ui_area cl;
	if (!zl_ui_area_clip(&cl, a, &d->clip)) return;
	r = fix_radius(a, r);
	if (GPU(d, rect) && d->gpu->rect(d->gpu, d, a, c1, c2, grad, eff(d, opa), r)) return;
	int h = a->y1 - a->y0;
	float cx = (a->x0 + a->x1) * .5f, cy = (a->y0 + a->y1) * .5f, hx = (a->x1 - a->x0) * .5f, hy = h * .5f;
	int by0 = cl.y0, by1 = cl.y1;                 /* straight rows (no corner) inside the clip */
	if (r) { by0 = ZMAX(by0, a->y0 + r); by1 = ZMIN(by1, a->y1 - r); }
	bool body_done = false;
	if (!grad && by1 > by0) {
		zl_ui_area b = { cl.x0, (zl_coord)by0, cl.x1, (zl_coord)by1 };
		body_done = gpu_block(d, &b, c1, opa);
	}
	for (int y = cl.y0; y < cl.y1; y++) {
		zl_color c = grad ? zl_ui_mix(c1, c2, (uint8_t)(h > 1 ? (y - a->y0) * 255 / (h - 1) : 0)) : c1;
		if (r == 0 || (y >= a->y0 + r && y < a->y1 - r)) { if (!body_done) span(d, y, cl.x0, cl.x1, c, opa); continue; }
		span(d, y, a->x0 + r, a->x1 - r, c, opa);
		for (int k = 0; k < 2; k++) {
			int xs = k ? a->x1 - r : a->x0, xe = k ? a->x1 : a->x0 + r;
			for (int x = ZMAX(xs, cl.x0); x < ZMIN(xe, cl.x1); x++) {
				unsigned v = cov(sd_rrect(x + .5f, y + .5f, cx, cy, hx, hy, (float)r));
				if (v) span(d, y, x, x + 1, c, v * opa / 255);
			}
		}
	}
}

void zl_ui_draw_rect(zl_ui_draw *d, const zl_ui_area *a, zl_color c, uint8_t opa, int radius)
{
	fill(d, a, c, c, false, opa, radius);
}

void zl_ui_draw_rect_grad(zl_ui_draw *d, const zl_ui_area *a, zl_color top, zl_color bot, uint8_t opa, int radius)
{
	fill(d, a, top, bot, true, opa, radius);
}

void zl_ui_draw_border(zl_ui_draw *d, const zl_ui_area *a, zl_color c, uint8_t opa, int r, int w)
{
	zl_ui_area cl;
	if (w <= 0 || !zl_ui_area_clip(&cl, a, &d->clip)) return;
	r = fix_radius(a, r);
	if (GPU(d, border) && d->gpu->border(d->gpu, d, a, c, eff(d, opa), r, w)) return;
	int R = ZMAX(r, w);
	float cx = (a->x0 + a->x1) * .5f, cy = (a->y0 + a->y1) * .5f, hx = (a->x1 - a->x0) * .5f, hy = (a->y1 - a->y0) * .5f;
	float ri = (float)ZMAX(r - w, 0);
	for (int y = cl.y0; y < cl.y1; y++) {
		bool edge = y < a->y0 + w || y >= a->y1 - w;
		if (y >= a->y0 + R && y < a->y1 - R) {               /* straight sides */
			span(d, y, a->x0, a->x0 + w, c, opa);
			span(d, y, a->x1 - w, a->x1, c, opa);
			continue;
		}
		if (edge) span(d, y, a->x0 + R, a->x1 - R, c, opa);
		for (int k = 0; k < 2; k++) {
			int xs = k ? a->x1 - R : a->x0, xe = k ? a->x1 : a->x0 + R;
			for (int x = ZMAX(xs, cl.x0); x < ZMIN(xe, cl.x1); x++) {
				float px = x + .5f, py = y + .5f;
				int vo = (int)cov(sd_rrect(px, py, cx, cy, hx, hy, (float)r));
				int vi = (int)cov(sd_rrect(px, py, cx, cy, hx - w, hy - w, ri));
				int v = vo - vi;
				if (v > 0) span(d, y, x, x + 1, c, (unsigned)v * opa / 255);
			}
		}
	}
}

void zl_ui_draw_shadow(zl_ui_draw *d, const zl_ui_area *a, zl_color c, uint8_t opa, int r, int size) { zl_ui_draw_shadow_at(d, a, c, opa, r, size, 0, size / 3); }

void zl_ui_draw_gradient(zl_ui_draw *d, const zl_ui_area *a, const zl_ui_gradient *g, uint8_t opa, int r)
{
	zl_ui_area cl;
	zl_color lut[256];
	int n = ZMIN(g->stops, ZL_UI_STOPS);
	if (n < 1 || !zl_ui_area_clip(&cl, a, &d->clip)) return;
	for (int i = 0, k = 0; i < 256; i++) {
		while (k < n - 1 && i >= g->at[k + 1]) k++;
		int p = g->at[k], q = k < n - 1 ? g->at[k + 1] : p;
		lut[i] = i <= p || q <= p ? g->color[k] : zl_ui_mix(g->color[k], g->color[k + 1], (uint8_t)((i - p) * 255 / (q - p)));
	}
	r = fix_radius(a, r);
	float cx = (a->x0 + a->x1) * .5f, cy = (a->y0 + a->y1) * .5f, hx = (a->x1 - a->x0) * .5f, hy = (a->y1 - a->y0) * .5f;
	float an = g->angle * 0.01745329252f, dx = cosf(an), dy = sinf(an);
	float len = fabsf(dx) * hx + fabsf(dy) * hy, k1 = 127.5f / ZMAX(len, .5f), kr = 255.f / sqrtf(hx * hx + hy * hy);
	for (int y = cl.y0; y < cl.y1; y++) {
		float py = y + .5f - cy;
		bool edge = r && (y < a->y0 + r || y >= a->y1 - r);
		for (int x = cl.x0, e; x < cl.x1; x = e) {
			float px = x + .5f - cx, t;
			e = x + 1;
			if (g->kind == ZL_UI_GRAD_LINEAR) {
				t = 127.5f + (px * dx + py * dy) * k1;
				if (!edge && fabsf(dx) < .0005f) e = cl.x1;                    /* straight down: whole rows */
			} else if (g->kind == ZL_UI_GRAD_RADIAL) t = sqrtf(px * px + py * py) * kr;
			else { t = (atan2f(py, px) - an) * (1.f / 6.2831853f); t = (t - floorf(t)) * 255.f; }
			int i = t < 0 ? 0 : t > 255 ? 255 : (int)t;
			unsigned v = opa;
			if (edge && (x < a->x0 + r || x >= a->x1 - r)) { v = cov(sd_rrect(x + .5f, y + .5f, cx, cy, hx, hy, (float)r)) * opa / 255; if (!v) continue; }
			span(d, y, x, e, lut[i], v);
		}
	}
}

void zl_ui_draw_shadow_at(zl_ui_draw *d, const zl_ui_area *a0, zl_color c, uint8_t opa, int r, int size, int dx, int dy)
{
	if (size <= 0) return;
	zl_ui_area a = { (zl_coord)(a0->x0 + dx), (zl_coord)(a0->y0 + dy), (zl_coord)(a0->x1 + dx), (zl_coord)(a0->y1 + dy) };
	zl_ui_area ext = { (zl_coord)(a.x0 - size), (zl_coord)(a.y0 - size), (zl_coord)(a.x1 + size), (zl_coord)(a.y1 + size) }, cl;
	if (!zl_ui_area_clip(&cl, &ext, &d->clip)) return;
	r = fix_radius(&a, r);
	if (GPU(d, shadow) && !dx && dy == size / 3 && d->gpu->shadow(d->gpu, d, a0, c, eff(d, opa), r, size)) return;
	float cx = (a.x0 + a.x1) * .5f, cy = (a.y0 + a.y1) * .5f, hx = (a.x1 - a.x0) * .5f, hy = (a.y1 - a.y0) * .5f;
	for (int y = cl.y0; y < cl.y1; y++)
		for (int x = cl.x0; x < cl.x1; x++) {
			if (zl_ui_area_in(a0, x, y) && (dy == size / 3 || sd_rrect(x + .5f, y + .5f, (a0->x0 + a0->x1) * .5f, (a0->y0 + a0->y1) * .5f, hx, hy, (float)r) < -1.f)) {  /* under the box */
				if (dy == size / 3) x = ZMIN(a0->x1, cl.x1) - 1;
				continue;
			}
			float dist = sd_rrect(x + .5f, y + .5f, cx, cy, hx, hy, (float)r);
			if (dist >= size) continue;
			float t = dist <= 0 ? 1.f : 1.f - dist / size;
			unsigned v = (unsigned)(t * t * opa);
			if (v) span(d, y, x, x + 1, c, v);
		}
}

void zl_ui_draw_circle(zl_ui_draw *d, int cx, int cy, int r, zl_color c, uint8_t opa)
{
	zl_ui_area a = { (zl_coord)(cx - r), (zl_coord)(cy - r), (zl_coord)(cx + r), (zl_coord)(cy + r) };
	fill(d, &a, c, c, false, opa, r);
}

/* ---------------------------------------------------------------- arcs and lines */

void zl_ui_draw_arc(zl_ui_draw *d, int cx, int cy, int r, int width, int start, int end,
                    zl_color c, uint8_t opa, bool round)
{
	zl_ui_area box = { (zl_coord)(cx - r), (zl_coord)(cy - r), (zl_coord)(cx + r), (zl_coord)(cy + r) }, cl;
	if (width <= 0 || !zl_ui_area_clip(&cl, &box, &d->clip)) return;
	int sweep = end - start;
	if (sweep >= 360) sweep = 360;
	else { sweep %= 360; if (sweep < 0) sweep += 360; }
	if (sweep == 0) return;
	start = ((start % 360) + 360) % 360;
	if (GPU(d, arc) && d->gpu->arc(d->gpu, d, cx, cy, r, width, start, sweep, c, eff(d, opa), round)) return;
	float ro = (float)r, ri = (float)(r - width), mid = (ro + ri) * .5f, hw = width * .5f;
	const float D2R = 3.14159265f / 180.f;
	float s0 = start * D2R, s1 = (start + sweep) * D2R;
	float sx = cosf(s0), sy = sinf(s0), ex = cosf(s1), ey = sinf(s1);
	float c0x = mid * sx, c0y = mid * sy, c1x = mid * ex, c1y = mid * ey;
	/* radius^2 limits: fully covered between in2 and out2 */
	float in2 = (ri + .5f) * (ri + .5f), out2 = (ro - .5f) * (ro - .5f), cap2 = (hw + 1) * (hw + 1);
	bool full = sweep >= 360, wide = sweep > 180;
	float fcx = (float)cx, fcy = (float)cy;
	for (int y = cl.y0; y < cl.y1; y++) {
		/* only the ring band of this row: [-xo, -xi] and [xi, xo] around cx */
		float dy = y + .5f - fcy, o2 = (ro + 1) * (ro + 1) - dy * dy, i2 = (ri - 1) * (ri - 1) - dy * dy;
		if (o2 <= 0) continue;
		int xo = (int)sqrtf(o2) + 1, xi = i2 > 0 ? (int)sqrtf(i2) - 1 : -1;
		for (int part = 0; part < 2; part++) {
			int xs, xe;
			if (xi < 0) { if (part) break; xs = cx - xo; xe = cx + xo + 1; }
			else if (part) { xs = cx + xi; xe = cx + xo + 1; }
			else { xs = cx - xo; xe = cx - xi; }
			xs = ZMAX(xs, cl.x0); xe = ZMIN(xe, cl.x1);
			for (int x = xs; x < xe; x++) {
				float px = x + .5f - fcx, py = dy, d2 = px * px + py * py;
				unsigned v;
				if (d2 >= in2 && d2 <= out2) v = 255;
				else {
					float dist = sqrtf(d2);
					v = cov(fabsf(dist - mid) - hw);
					if (!v) continue;
				}
				if (!full) {
					float cs = sx * py - sy * px, ce = px * ey - py * ex;   /* signed distance to the end lines */
					float ins = wide ? ZMAX(cs, ce) : ZMIN(cs, ce);
					if (!wide && (px * (sx + ex) + py * (sy + ey)) < 0 && sweep < 90) ins = -1e9f;   /* opposite side */
					unsigned va = round ? (ins >= 0 ? 255 : 0) : cov(-ins);
					if (round && va == 0) {
						float a0 = (px - c0x) * (px - c0x) + (py - c0y) * (py - c0y);
						float a1 = (px - c1x) * (px - c1x) + (py - c1y) * (py - c1y);
						float m = ZMIN(a0, a1);
						v = m < cap2 ? cov(sqrtf(m) - hw) : 0;
					} else if (va < 255) v = v * va / 255;
				}
				if (v) span(d, y, x, x + 1, c, v * opa / 255);
			}
		}
	}
}

void zl_ui_draw_line(zl_ui_draw *d, int x0, int y0, int x1, int y1, int width, zl_color c, uint8_t opa)
{
	float hw = width * .5f;
	int pad = (int)hw + 2;
	zl_ui_area box = { (zl_coord)(ZMIN(x0, x1) - pad), (zl_coord)(ZMIN(y0, y1) - pad),
	                   (zl_coord)(ZMAX(x0, x1) + pad + 1), (zl_coord)(ZMAX(y0, y1) + pad + 1) }, cl;
	if (!zl_ui_area_clip(&cl, &box, &d->clip)) return;
	if (GPU(d, line) && d->gpu->line(d->gpu, d, x0, y0, x1, y1, width, c, eff(d, opa))) return;
	float ax = x0 + .5f, ay = y0 + .5f, bx = x1 + .5f - ax, by = y1 + .5f - ay, ll = bx * bx + by * by;
	for (int y = cl.y0; y < cl.y1; y++)
		for (int x = cl.x0; x < cl.x1; x++) {
			float px = x + .5f - ax, py = y + .5f - ay;
			float t = ll > 0 ? (px * bx + py * by) / ll : 0;
			t = ZCLAMP(t, 0.f, 1.f);
			float ex = px - bx * t, ey = py - by * t;
			unsigned v = cov(sqrtf(ex * ex + ey * ey) - hw);
			if (v) span(d, y, x, x + 1, c, v * opa / 255);
		}
}

/* ---------------------------------------------------------------- images */

/* a pixel of a packed picture. Pictures are read from left to right, so it stays in its row and goes on */
static uint32_t rle_pixel(const zl_ui_image_dsc *m, int x, int y)
{
	static struct { const void *data; int y, x, n, bytes; const uint8_t *p; bool run; } k;      /* n pixels from x on: at p */
	const uint8_t *b = m->data;
	int bytes = m->fmt == ZL_UI_IMG_RLE565 ? 2 : m->fmt == ZL_UI_IMG_RLE_I8 ? 1 : 4;
	if (k.data != b || k.y != y || x < k.x || k.bytes != bytes) {
		const uint8_t *r = b + (bytes == 1 ? 1024 : 0) + (size_t)y * 4;
		k.p = b + ((uint32_t)r[0] | (uint32_t)r[1] << 8 | (uint32_t)r[2] << 16 | (uint32_t)r[3] << 24);
		k.data = b; k.y = y; k.x = 0; k.bytes = bytes; k.n = 0; k.run = false;
	}
	while (x >= k.x + k.n) {                          /* the next piece */
		k.p += k.run ? bytes : k.n * bytes;
		k.x += k.n;
		k.run = *k.p > 127; k.n = k.run ? *k.p - 126 : *k.p + 1;
		k.p++;
	}
	const uint8_t *q = k.p + (k.run ? 0 : (x - k.x) * bytes);
	if (bytes == 2) return 0xff000000u | from565((uint16_t)(q[0] | q[1] << 8));
	if (bytes == 1) q = b + q[0] * 4;
	return (uint32_t)q[3] << 24 | (uint32_t)q[2] << 16 | (uint32_t)q[1] << 8 | q[0];
}

uint32_t zl_ui_image_pixel(const zl_ui_image_dsc *img, int x, int y)
{
	if (img->fmt >= ZL_UI_IMG_RLE565) return rle_pixel(img, x, y);
	const uint8_t *b = (const uint8_t *)img->data;
	size_t k = (size_t)y * img->w + x;
	switch (img->fmt) {
	case ZL_UI_IMG_ARGB8888: return ((const uint32_t *)img->data)[k];
	case ZL_UI_IMG_RGB565: return 0xff000000u | from565(((const uint16_t *)img->data)[k]);
	case ZL_UI_IMG_RGB888: b += k * 3; return 0xff000000u | (uint32_t)b[0] << 16 | (uint32_t)b[1] << 8 | b[2];
	case ZL_UI_IMG_RGB332: {
		unsigned p = b[k], r = p >> 5, g = p >> 2 & 7, u = p & 3;
		return 0xff000000u | (r << 5 | r << 2 | r >> 1) << 16 | (g << 5 | g << 2 | g >> 1) << 8 | u * 85;
	}
	case ZL_UI_IMG_L8: return 0xff000000u | b[k] * 0x10101u;
	case ZL_UI_IMG_I1: case ZL_UI_IMG_I2: case ZL_UI_IMG_I4: case ZL_UI_IMG_I8: {
		int bits = 1 << (img->fmt - ZL_UI_IMG_I1), n = 1 << bits;
		const uint8_t *row = b + n * 4 + (size_t)y * (((size_t)img->w * bits + 7) >> 3);
		unsigned i = row[x * bits >> 3] >> (8 - bits - (x * bits & 7)) & (n - 1);
		b += i * 4;
		return (uint32_t)b[3] << 24 | (uint32_t)b[2] << 16 | (uint32_t)b[1] << 8 | b[0];
	}
	case ZL_UI_IMG_A1: return b[(size_t)y * ((img->w + 7u) >> 3) + (x >> 3)] >> (7 - (x & 7)) & 1 ? 0xff000000u : 0;
	default: return (uint32_t)b[k] << 24;
	}
}

void zl_ui_draw_image(zl_ui_draw *d, int x, int y, const zl_ui_image_dsc *img, zl_color tint, uint8_t opa)
{
	zl_ui_area a = { (zl_coord)x, (zl_coord)y, (zl_coord)(x + img->w), (zl_coord)(y + img->h) }, cl;
	if (!img->data || !zl_ui_area_clip(&cl, &a, &d->clip)) return;
	if (GPU(d, image) && d->gpu->image(d->gpu, d, x, y, img, tint, eff(d, opa))) return;
	if (img->fmt > ZL_UI_IMG_A8) {           /* the small formats, runs of one color in one go */
		bool mask = img->fmt == ZL_UI_IMG_A1;
		for (int j = cl.y0; j < cl.y1; j++)
			for (int i = cl.x0, e; i < cl.x1; i = e) {
				uint32_t p = zl_ui_image_pixel(img, i - x, j - y);
				for (e = i + 1; e < cl.x1 && zl_ui_image_pixel(img, e - x, j - y) == p; e++) {}
				unsigned al = (p >> 24) * opa / 255;
				zl_color c = mask ? tint : p & 0xffffff;
				if (tint && !mask) c = zl_ui_mix(c, tint, 128);
				if (al) span(d, j, i, e, c, al);
			}
		return;
	}
	for (int j = cl.y0; j < cl.y1; j++)
		for (int i = cl.x0; i < cl.x1; i++) {
			size_t k = (size_t)(j - y) * img->w + (i - x);
			zl_color c; unsigned al = opa;
			if (img->fmt == ZL_UI_IMG_ARGB8888) {
				uint32_t p = ((const uint32_t *)img->data)[k];
				c = p & 0xffffff; al = (p >> 24) * opa / 255;
				if (tint) c = zl_ui_mix(c, tint, 128);
			} else if (img->fmt == ZL_UI_IMG_RGB565) {
				c = from565(((const uint16_t *)img->data)[k]);
			} else {
				c = tint; al = ((const uint8_t *)img->data)[k] * opa / 255;
			}
			if (al) span(d, j, i, i + 1, c, al);
		}
}

/* ---------------------------------------------------------------- object box */

void zl_ui_draw_obj_box(zl_ui_obj *o, zl_ui_draw *d)
{
	const zl_ui_style *s = &o->st;
	int r = s->radius == ZL_UI_RADIUS_FULL ? 10000 : s->radius;
	zl_color bg = s->bg, bg2 = s->bg2;
	bool pressed = (o->flags & ZL_UI_PRESSED) && !(o->flags & ZL_UI_NO_PRESS_STYLE);
	if (pressed) { bg = zl_ui_darken(bg, G.theme.dark ? 0 : 40); bg2 = zl_ui_darken(bg2, 40);
		if (G.theme.dark) { bg = zl_ui_lighten(s->bg, 40); bg2 = zl_ui_lighten(s->bg2, 40); } }
	if (s->shadow) zl_ui_draw_shadow(d, &o->a, G.theme.shadow, 70, r, s->shadow);
	if (s->bg_opa) {
		if (s->grad) zl_ui_draw_rect_grad(d, &o->a, bg, bg2, s->bg_opa, r);
		else zl_ui_draw_rect(d, &o->a, bg, s->bg_opa, r);
	} else if (pressed && (o->flags & ZL_UI_CLICKABLE)) {
		zl_ui_draw_rect(d, &o->a, G.theme.text, 30, r);
	}
	if (s->border_w) zl_ui_draw_border(d, &o->a, s->border, 255, r, s->border_w);
}

/* one pixel of the picture as ARGB, 0 outside */
static uint32_t img_at(const zl_ui_image_dsc *m, int x, int y, zl_color tint)
{
	if (x < 0 || y < 0 || x >= m->w || y >= m->h) return 0;
	uint32_t p = zl_ui_image_pixel(m, x, y);
	if (m->fmt == ZL_UI_IMG_A8 || m->fmt == ZL_UI_IMG_A1) return (p & 0xFF000000u) | tint;
	return tint ? (p & 0xFF000000u) | zl_ui_mix(p & 0xffffff, tint, 128) : p;
}
void zl_ui_draw_image_turned(zl_ui_draw *d, int cx, int cy, const zl_ui_image_dsc *m, int angle, int zoom, zl_color tint, uint8_t opa)
{
	if (!m->data || zoom < 1) return;
	float a = angle * 0.001745329252f, z = zoom / 256.f, co = cosf(a), si = sinf(a);
	float ew = (fabsf(co) * m->w + fabsf(si) * m->h) * z * .5f + 1, eh = (fabsf(si) * m->w + fabsf(co) * m->h) * z * .5f + 1;
	zl_ui_area box = { (zl_coord)(cx - ew - 1), (zl_coord)(cy - eh - 1), (zl_coord)(cx + ew + 1), (zl_coord)(cy + eh + 1) }, cl;
	if (!zl_ui_area_clip(&cl, &box, &d->clip)) return;
	/* fixed point, 1/256 pixel of the picture; an odd size has its middle on a pixel, like the straight picture */
	int ux = (int)(co / z * 65536), uy = (int)(-si / z * 65536);
	float ox = cx + (m->w & 1 ? .5f : 0), oy = cy + (m->h & 1 ? .5f : 0);
	for (int y = cl.y0; y < cl.y1; y++) {
		float px = cl.x0 + .5f - ox, py = y + .5f - oy;
		int32_t u = (int32_t)(((px * co + py * si) / z + m->w * .5f - .5f) * 65536), v = (int32_t)(((-px * si + py * co) / z + m->h * .5f - .5f) * 65536);
		for (int x = cl.x0; x < cl.x1; x++, u += ux, v += uy) {
			int iu = u >> 16, iv = v >> 16;
			if (iu < -1 || iv < -1 || iu >= m->w || iv >= m->h) continue;
			unsigned fu = u >> 8 & 255, fv = v >> 8 & 255, w[4] = { (256 - fu) * (256 - fv), fu * (256 - fv), (256 - fu) * fv, fu * fv }, al = 0, r = 0, g = 0, b = 0;
			for (int k = 0; k < 4; k++) {
				if (!w[k]) continue;
				uint32_t p = img_at(m, iu + (k & 1), iv + (k >> 1), tint);
				unsigned pa = (p >> 24) * (w[k] >> 4) >> 4;                /* 0..65280 */
				al += pa; r += (p >> 16 & 255) * (pa >> 4) >> 4; g += (p >> 8 & 255) * (pa >> 4) >> 4; b += (p & 255) * (pa >> 4) >> 4;
			}
			unsigned q = al >> 8;
			if (!q) continue;
			r = ZMIN(255, r / q); g = ZMIN(255, g / q); b = ZMIN(255, b / q);
			span(d, y, x, x + 1, r << 16 | g << 8 | b, ZMIN(255, q + (q >= 254)) * opa / 255);
		}
	}
}
