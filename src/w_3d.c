/* w_3d.c: a solid thing in 3D that the finger turns: from triangles in flash, from an .obj or .stl file, or one of
 * six ready shapes. All in software: 4 points for each pixel, in strips, so it needs little memory.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_int.h"
#include <math.h>
#include <stdlib.h>

#define STRIP 8
typedef struct { int16_t x, y; uint16_t z; int8_t nx, ny, nz; } pt;       /* on the screen, 1/8 of a pixel */
typedef struct {
	zl_ui_obj o;
	const zl_ui_mesh *m; zl_ui_mesh own; bool mine;
	pt *p; uint32_t *px; int pw, ph;
	int32_t yaw, pitch, roll, spin; float part; uint32_t t;
	uint16_t zoom; zl_color color; bool colored, touch, smooth, dirty, held;
	zl_coord lx, ly;
} d3_t;

static void drop(d3_t *d)
{
	if (d->mine) { zl_ui_big_put((void *)(uintptr_t)d->own.v); zl_ui_big_put((void *)(uintptr_t)d->own.f); zl_ui_big_put((void *)(uintptr_t)d->own.c); }
	memset(&d->own, 0, sizeof d->own); d->mine = false; d->m = NULL; zl_ui_big_put(d->p); d->p = NULL;
}
static void change(d3_t *d) { d->dirty = true; zl_ui_invalidate(&d->o); }

/* ---- drawing */
static void render(d3_t *d)
{
	const zl_ui_mesh *m = d->m; int w = zl_ui_aw(&d->o.a), h = zl_ui_ah(&d->o.a);
	d->dirty = false;
	if (w < 2 || h < 2 || w > 2000 || h > 2000) return;
	if (d->pw != w || d->ph != h) { zl_ui_big_put(d->px); d->px = zl_ui_big_get((size_t)w * (size_t)h * 4); d->pw = w; d->ph = h; }
	if (!d->px) return;
	memset(d->px, 0, (size_t)w * (size_t)h * 4);
	if (!m || !m->nv || !m->nf || (!d->p && !(d->p = zl_ui_big_get((size_t)m->nv * sizeof(pt))))) return;
	const float R = 0.001745329252f; float a = (float)d->yaw * R, b = (float)d->pitch * R, c = (float)d->roll * R, ca = cosf(a), sa = sinf(a), cb = cosf(b), sb = sinf(b), cc = cosf(c), sc = sinf(c);
	float M[9] = { cc * ca - sc * sb * sa, -sc * cb, cc * sa + sc * sb * ca, sc * ca + cc * sb * sa, cc * cb, sc * sa - cc * sb * ca, -cb * sa, sb, cb * ca };      /* turn: yaw, then pitch, then roll */
	float size = (float)ZMIN(w, h) * .5f * (float)d->zoom / 100 * 3.0f / 32767, far = 3.2f;
	/* smooth: each point has the middle of the directions of its triangles */
	float *nn = d->smooth ? zl_ui_big_get((size_t)m->nv * 12) : NULL;
	if (nn) {
		memset(nn, 0, (size_t)m->nv * 12);
		for (int i = 0; i < m->nf; i++) {
			const uint16_t *f = m->f + 3 * i; const int16_t *A = m->v + 3 * f[0], *B = m->v + 3 * f[1], *C = m->v + 3 * f[2];
			float ux = (float)(B[0] - A[0]), uy = (float)(B[1] - A[1]), uz = (float)(B[2] - A[2]), vx = (float)(C[0] - A[0]), vy = (float)(C[1] - A[1]), vz = (float)(C[2] - A[2]), n[3] = { uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx }, l = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
			if (l > 0) for (int k = 0; k < 3; k++) for (int q = 0; q < 3; q++) nn[3 * f[k] + q] += n[q] / sqrtf(l);
		}
	}
	for (int i = 0; i < m->nv; i++) {
		const int16_t *v = m->v + 3 * i; pt *p = &d->p[i];
		float x = M[0] * v[0] + M[1] * v[1] + M[2] * v[2], y = M[3] * v[0] + M[4] * v[1] + M[5] * v[2], z = M[6] * v[0] + M[7] * v[1] + M[8] * v[2], k = 1 / (far - z / 32767);
		p->x = (int16_t)ZCLAMP(((float)w * .5f + x * size * k) * 8, -32000, 32000); p->y = (int16_t)ZCLAMP(((float)h * .5f - y * size * k) * 8, -32000, 32000);
		p->z = (uint16_t)ZCLAMP(k * 40000 - 9000, 1, 65535);          /* 1 / distance: straight across a triangle */
		if (nn) { const float *n = nn + 3 * i; float l = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]); if (l <= 0) l = 1; p->nx = (int8_t)((M[0] * n[0] + M[1] * n[1] + M[2] * n[2]) / l * 126); p->ny = (int8_t)((M[3] * n[0] + M[4] * n[1] + M[5] * n[2]) / l * 126); p->nz = (int8_t)((M[6] * n[0] + M[7] * n[1] + M[8] * n[2]) / l * 126); }
	}
	int W = w * 2; size_t cells = (size_t)W * STRIP * 2;
	uint32_t *cb_ = zl_ui_big_get(cells * 4); uint16_t *zb = zl_ui_big_get(cells * 2);
	zl_color base = d->colored ? d->color : zl_ui_theme_get()->primary;
	if (cb_ && zb) for (int y0 = 0; y0 < h; y0 += STRIP) {
		int rows = ZMIN(STRIP, h - y0) * 2; bool any = false;
		memset(cb_, 0, cells * 4); memset(zb, 0, cells * 2);
		for (int i = 0; i < m->nf; i++) {
			const uint16_t *f = m->f + 3 * i; const pt *A = &d->p[f[0]], *B = &d->p[f[1]], *C = &d->p[f[2]];
			int top = ZMIN(A->y, ZMIN(B->y, C->y)), bot = ZMAX(A->y, ZMAX(B->y, C->y));
			if (bot < y0 * 8 || top >= (y0 + STRIP) * 8) continue;
			long area = (long)(B->x - A->x) * (C->y - A->y) - (long)(C->x - A->x) * (B->y - A->y);
			if (!area) continue;
			if (area > 0 && m->solid) continue;                    /* its back: a closed thing hides it */
			if (area > 0) { const pt *t = B; B = C; C = t; area = -area; }
			/* light from the upper left, in front */
			float n[3][3], lt[3];
			if (nn) for (int k = 0; k < 3; k++) { const pt *q = k == 0 ? A : k == 1 ? B : C; n[k][0] = q->nx / 126.f; n[k][1] = q->ny / 126.f; n[k][2] = q->nz / 126.f; }
			else {
				const int16_t *P = m->v + 3 * f[0], *Q = m->v + 3 * f[1], *S = m->v + 3 * f[2]; float ux = (float)(Q[0] - P[0]), uy = (float)(Q[1] - P[1]), uz = (float)(Q[2] - P[2]), vx = (float)(S[0] - P[0]), vy = (float)(S[1] - P[1]), vz = (float)(S[2] - P[2]);
				float e[3] = { uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx }, l = sqrtf(e[0] * e[0] + e[1] * e[1] + e[2] * e[2]);
				if (l <= 0) l = 1;
				n[0][0] = (M[0] * e[0] + M[1] * e[1] + M[2] * e[2]) / l; n[0][1] = (M[3] * e[0] + M[4] * e[1] + M[5] * e[2]) / l; n[0][2] = (M[6] * e[0] + M[7] * e[1] + M[8] * e[2]) / l;
				memcpy(n[1], n[0], sizeof n[0]); memcpy(n[2], n[0], sizeof n[0]);
			}
			for (int k = 0; k < 3; k++) { float g = -.38f * n[k][0] + .52f * n[k][1] + .76f * n[k][2]; if (!m->solid && !nn && n[k][2] < 0) g = -g; lt[k] = .28f + .72f * ZMAX(g, 0) + (g > .93f ? (g - .93f) * 3.f : 0); }
			zl_color col = base;
			if (m->c) { uint16_t q = m->c[i]; col = (zl_color)((q >> 11) * 255 / 31) << 16 | (zl_color)((q >> 5 & 63) * 255 / 63) << 8 | (zl_color)((q & 31) * 255 / 31); }
			int xa = ZMAX(0, ZMIN(A->x, ZMIN(B->x, C->x)) / 4), xb = ZMIN(W - 1, ZMAX(A->x, ZMAX(B->x, C->x)) / 4 + 1), ya = ZMAX(0, top / 4 - y0 * 2), yb = ZMIN(rows - 1, bot / 4 + 1 - y0 * 2);
			float inv = 1.f / (float)-area;
			for (int y = ya; y <= yb; y++) {
				int sy = (y + y0 * 2) * 4 + 2;
				for (int x = xa; x <= xb; x++) {
					int sx = x * 4 + 2;
					long e0 = -((long)(C->x - B->x) * (sy - B->y) - (long)(C->y - B->y) * (sx - B->x)), e1 = -((long)(A->x - C->x) * (sy - C->y) - (long)(A->y - C->y) * (sx - C->x)), e2 = -area - e0 - e1;
					if (e0 < 0 || e1 < 0 || e2 < 0) continue;
					float u = (float)e0 * inv, v = (float)e1 * inv, q = 1 - u - v; uint16_t z = (uint16_t)(u * A->z + v * B->z + q * C->z); size_t s = (size_t)y * (size_t)W + (size_t)x;
					if (z <= zb[s]) continue;
					zb[s] = z; any = true;
					float l = u * lt[0] + v * lt[1] + q * lt[2]; uint32_t o = 0xff000000u;
					for (int k = 0; k < 24; k += 8) { float t = (float)(col >> k & 255) * ZMIN(l, 1.f) + (l > 1 ? (l - 1) * 255 : 0); o |= (uint32_t)ZMIN(t, 255.f) << k; }
					cb_[s] = o;
				}
			}
		}
		if (any) for (int y = 0; y < rows / 2; y++) for (int x = 0; x < w; x++) {
			unsigned s[4] = { 0, 0, 0, 0 };
			for (int k = 0; k < 4; k++) { uint32_t v = cb_[(size_t)(2 * y + (k >> 1)) * (size_t)W + (size_t)(2 * x + (k & 1))]; if (v) { s[3]++; s[0] += v & 255; s[1] += v >> 8 & 255; s[2] += v >> 16 & 255; } }
			if (s[3]) d->px[(size_t)(y0 + y) * (size_t)w + (size_t)x] = (s[3] == 4 ? 255u : s[3] * 64) << 24 | (s[2] / s[3]) << 16 | (s[1] / s[3]) << 8 | (s[0] / s[3]);
		}
	}
	zl_ui_big_put(cb_); zl_ui_big_put(zb); zl_ui_big_put(nn);
}

/* ---- the ready shapes */
static bool begin(d3_t *d, int nv, int nf)
{
	int16_t *v = zl_ui_big_get((size_t)nv * 6); uint16_t *f = zl_ui_big_get((size_t)nf * 6);
	if (!v || !f) { zl_ui_big_put(v); zl_ui_big_put(f); return false; }
	d->own = (zl_ui_mesh){ (uint16_t)nv, (uint16_t)nf, v, f, NULL, true }; d->mine = true; d->m = &d->own;
	return true;
}
static void vert(d3_t *d, int i, float x, float y, float z) { int16_t *v = (int16_t *)(uintptr_t)d->own.v + 3 * i; v[0] = (int16_t)(x * 32767); v[1] = (int16_t)(y * 32767); v[2] = (int16_t)(z * 32767); }
static void face(d3_t *d, int *i, int a, int b, int c) { uint16_t *f = (uint16_t *)(uintptr_t)d->own.f + 3 * (*i)++; f[0] = (uint16_t)a; f[1] = (uint16_t)b; f[2] = (uint16_t)c; }
void zl_ui_3d_shape(zl_ui_obj *o, uint8_t kind)
{
	d3_t *d = (d3_t *)o; int k = 0; const float T = 6.283185307f;
	drop(d); d->smooth = kind == ZL_UI_3D_SPHERE || kind == ZL_UI_3D_RING;
	if (kind == ZL_UI_3D_BOX && begin(d, 8, 12)) {
		for (int i = 0; i < 8; i++) vert(d, i, i & 1 ? .57f : -.57f, i & 2 ? .57f : -.57f, i & 4 ? .57f : -.57f);
		static const uint8_t F[6][4] = { { 4, 5, 7, 6 }, { 1, 0, 2, 3 }, { 5, 1, 3, 7 }, { 0, 4, 6, 2 }, { 6, 7, 3, 2 }, { 0, 1, 5, 4 } };
		for (int i = 0; i < 6; i++) { face(d, &k, F[i][0], F[i][1], F[i][2]); face(d, &k, F[i][0], F[i][2], F[i][3]); }
	} else if (kind == ZL_UI_3D_SPHERE && begin(d, 24 * 15 + 2, 24 * 15 * 2)) {
		for (int r = 0; r < 15; r++) for (int i = 0; i < 24; i++) { float a = T * (float)i / 24, b = T / 2 * (float)(r + 1) / 16; vert(d, r * 24 + i, sinf(b) * sinf(a), cosf(b), sinf(b) * cosf(a)); }
		vert(d, 360, 0, 1, 0); vert(d, 361, 0, -1, 0);
		for (int r = 0; r < 14; r++) for (int i = 0; i < 24; i++) { int a = r * 24 + i, b = r * 24 + (i + 1) % 24; face(d, &k, a, a + 24, b); face(d, &k, b, a + 24, b + 24); }
		for (int i = 0; i < 24; i++) { face(d, &k, 360, i, (i + 1) % 24); face(d, &k, 361, 14 * 24 + (i + 1) % 24, 14 * 24 + i); }
	} else if ((kind == ZL_UI_3D_CYLINDER || kind == ZL_UI_3D_CONE || kind == ZL_UI_3D_PYRAMID)) {
		int n = kind == ZL_UI_3D_PYRAMID ? 4 : 32; bool tip = kind != ZL_UI_3D_CYLINDER; float r = tip ? .75f : .6f, y = tip ? .62f : .78f;
		if (!begin(d, 2 * n + 2, 4 * n)) goto out;
		for (int i = 0; i < n; i++) { float a = T * ((float)i + .5f) / (float)n; vert(d, i, r * sinf(a), -y, r * cosf(a)); vert(d, n + i, tip ? 0 : r * sinf(a), y, tip ? 0 : r * cosf(a)); }
		vert(d, 2 * n, 0, -y, 0); vert(d, 2 * n + 1, 0, y, 0);
		for (int i = 0; i < n; i++) { int j = (i + 1) % n; face(d, &k, i, j, n + j); if (!tip) face(d, &k, i, n + j, n + i); face(d, &k, 2 * n, j, i); if (!tip) face(d, &k, 2 * n + 1, n + i, n + j); }
		d->own.nf = (uint16_t)k;
	} else if (kind == ZL_UI_3D_RING && begin(d, 32 * 14, 32 * 14 * 2)) {
		for (int i = 0; i < 32; i++) for (int j = 0; j < 14; j++) { float a = T * (float)i / 32, b = T * (float)j / 14, q = .68f + .3f * cosf(b); vert(d, i * 14 + j, q * cosf(a), q * sinf(a), .3f * sinf(b)); }
		for (int i = 0; i < 32; i++) for (int j = 0; j < 14; j++) { int a = i * 14 + j, b = i * 14 + (j + 1) % 14, c = (i + 1) % 32 * 14 + j, e = (i + 1) % 32 * 14 + (j + 1) % 14; face(d, &k, a, c, b); face(d, &k, b, c, e); }
	}
out:
	change(d);
}

/* ---- files: .obj (v and f lines) and .stl (both kinds) */
static float real(const char **s, const char *e)
{
	const char *p = *s; float v = 0, k = 1; bool n = false;
	while (p < e && (*p == ' ' || *p == '\t')) p++;
	if (p < e && (*p == '-' || *p == '+')) n = *p++ == '-';
	while (p < e && *p >= '0' && *p <= '9') v = v * 10 + (float)(*p++ - '0');
	if (p < e && *p == '.') for (p++; p < e && *p >= '0' && *p <= '9';) v += (float)(*p++ - '0') * (k *= .1f);
	if (p < e && (*p == 'e' || *p == 'E')) { int x = 0; bool m = false; p++; if (p < e && (*p == '-' || *p == '+')) m = *p++ == '-'; while (p < e && *p >= '0' && *p <= '9') { x = ZMIN(40, x * 10 + *p - '0'); p++; } while (x--) v = m ? v * .1f : v * 10; }
	*s = p;
	return n ? -v : v;
}
static const char *eol(const char *p, const char *e) { while (p < e && *p != '\n') p++; return p < e ? p + 1 : e; }
static bool parse(d3_t *d, const uint8_t *b, size_t n)
{
	const char *s = (const char *)b, *e = s + n; int nv = 0, nf = 0; float *v = NULL; uint16_t *f = NULL;
	bool bin = n > 84 && 84 + 50ull * (b[80] | b[81] << 8 | b[82] << 16 | (uint32_t)b[83] << 24) == n, stl = bin || (n > 6 && !memcmp(s, "solid", 5)), ok = false;
	for (int turn = 0; turn < 2; turn++) {                   /* count, then read */
		int cv = 0, cf = 0;
		if (bin) { cf = (int)((n - 84) / 50); cv = 3 * cf; if (turn) for (int i = 0; i < cf; i++) for (int k = 0; k < 9; k++) { memcpy(&v[9 * i + k], b + 84 + 50 * (size_t)i + 12 + 4 * k, 4); f[3 * i + k / 3] = (uint16_t)(3 * i + k / 3); } }
		else for (const char *p = s; p < e; p = eol(p, e)) {
			while (p < e && (*p == ' ' || *p == '\t')) p++;
			if (stl) { if (e - p > 7 && !memcmp(p, "vertex", 6)) { if (turn) { p += 6; for (int k = 0; k < 3; k++) v[3 * cv + k] = real(&p, e); f[cv] = (uint16_t)cv; } if (++cv % 3 == 0) cf++; } continue; }
			if (e - p < 3 || (p[1] != ' ' && p[1] != '\t')) continue;
			if (*p == 'v') { if (turn) { p++; for (int k = 0; k < 3; k++) v[3 * cv + k] = real(&p, e); } cv++; }
			else if (*p == 'f') {
				int first = 0, last = 0, c = 0;
				for (p++; p < e && *p != '\n' && *p != '\r';) {
					while (p < e && (*p == ' ' || *p == '\t')) p++;
					if (p >= e || !((*p >= '0' && *p <= '9') || *p == '-')) break;
					int i = (int)real(&p, e); while (p < e && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') p++;
					i = i < 0 ? cv + i : i - 1;
					if (i < 0 || (turn && i >= nv)) i = 0;
					if (++c == 1) first = i; else if (c > 2) { if (turn) { f[3 * cf] = (uint16_t)first; f[3 * cf + 1] = (uint16_t)last; f[3 * cf + 2] = (uint16_t)i; } cf++; }
					last = i;
				}
				if (p > s && p[-1] == '\n') p--;
			}
		}
		if (!turn) {
			nv = cv; nf = cf;
			if (nv < 3 || nf < 1 || nv > 65535 || nf > 65535) return false;
			v = zl_ui_big_get((size_t)nv * 12); f = zl_ui_big_get((size_t)nf * 6);
			if (!v || !f) goto out;
		}
	}
	{                                                           /* into a ball of size 1 */
		float lo[3] = { 1e30f, 1e30f, 1e30f }, hi[3] = { -1e30f, -1e30f, -1e30f }, r = 0; int16_t *o = zl_ui_big_get((size_t)nv * 6);
		if (!o) goto out;
		for (int i = 0; i < nv; i++) for (int k = 0; k < 3; k++) { float x = v[3 * i + k]; if (!(fabsf(x) < 1e20f)) x = v[3 * i + k] = 0; lo[k] = ZMIN(lo[k], x); hi[k] = ZMAX(hi[k], x); }
		for (int i = 0; i < nv; i++) { float q = 0; for (int k = 0; k < 3; k++) { v[3 * i + k] -= (lo[k] + hi[k]) / 2; q += v[3 * i + k] * v[3 * i + k]; } r = ZMAX(r, q); }
		r = r > 0 ? 32766 / sqrtf(r) : 0;
		for (int i = 0; i < nv; i++) { float x = v[3 * i] * r, y = v[3 * i + 1] * r, z = v[3 * i + 2] * r; o[3 * i] = (int16_t)x; o[3 * i + 1] = (int16_t)(stl ? z : y); o[3 * i + 2] = (int16_t)(stl ? -y : z); }      /* an .stl has its top at z */
		d->own = (zl_ui_mesh){ (uint16_t)nv, (uint16_t)nf, o, f, NULL, false }; d->mine = true; d->m = &d->own; f = NULL; ok = true;
	}
out:
	zl_ui_big_put(v); zl_ui_big_put(f);
	return ok;
}
bool zl_ui_3d_load_data(zl_ui_obj *o, const void *data, size_t n) { d3_t *d = (d3_t *)o; drop(d); bool ok = data && parse(d, data, n); change(d); return ok; }
bool zl_ui_3d_load(zl_ui_obj *o, const char *path)
{
	size_t n; uint8_t *b = zl_ui_file_all(path, &n);
	bool ok = zl_ui_3d_load_data(o, b, b ? n : 0);
	zl_ui_big_put(b);
	return ok;
}

/* ---- the widget */
static void d3_draw(zl_ui_obj *o, zl_ui_draw *dr)
{
	d3_t *d = (d3_t *)o;
	if (d->dirty || d->pw != zl_ui_aw(&o->a) || d->ph != zl_ui_ah(&o->a)) render(d);
	if (!d->px) return;
	zl_ui_image_dsc m = { (uint16_t)d->pw, (uint16_t)d->ph, ZL_UI_IMG_ARGB8888, d->px };
	zl_ui_draw_image(dr, o->a.x0, o->a.y0, &m, 0, 255);
}
static void d3_event(zl_ui_obj *o, zl_ui_event *e)
{
	d3_t *d = (d3_t *)o;
	if (!d->touch || e->target != o) return;
	if (e->code == ZL_UI_EV_PRESSED) { d->lx = e->x; d->ly = e->y; d->held = true; }
	else if (e->code == ZL_UI_EV_PRESSING && (e->x != d->lx || e->y != d->ly)) {
		int s = ZMAX(40, ZMIN(zl_ui_aw(&o->a), zl_ui_ah(&o->a)));
		d->yaw += (e->x - d->lx) * 1800 / s; d->pitch = ZCLAMP(d->pitch + (e->y - d->ly) * 1800 / s, -900, 900); d->lx = e->x; d->ly = e->y;
		change(d); zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, (d->yaw % 3600 + 3600) % 3600);
	} else if (e->code == ZL_UI_EV_RELEASED || e->code == ZL_UI_EV_PRESS_LOST) d->held = false;
}
static void d3_tick(zl_ui_obj *o, int32_t v)
{
	d3_t *d = (d3_t *)o; uint32_t dt = G.now - d->t;
	(void)v; d->t = G.now;
	if (!d->spin || d->held || !d->m || !zl_ui_on_show(o)) return;
	d->part += (float)d->spin * (float)ZMIN(dt, 200u) / 1000; int k = (int)d->part;
	if (k) { d->part -= (float)k; d->yaw = (d->yaw + k) % 3600; change(d); }
}
static void d3_gone(zl_ui_obj *o) { d3_t *d = (d3_t *)o; drop(d); zl_ui_big_put(d->px); }
static void d3_init(zl_ui_obj *o) { o->flags = (uint16_t)((o->flags | ZL_UI_CLICKABLE | ZL_UI_PRESS_LOCK | ZL_UI_NO_PRESS_STYLE) & ~ZL_UI_SCROLLABLE); }
static void d3_style(zl_ui_obj *o) { zl_ui_base_style(o); o->st.bg_opa = 0; o->st.border_w = 0; o->st.pad = 0; ((d3_t *)o)->dirty = true; }
static void d3_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { (void)o; *w = *h = 160; }
static const zl_ui_class d3_class = { .name = "3d", .size = sizeof(d3_t), .init = d3_init, .style = d3_style, .draw = d3_draw, .event = d3_event, .content = d3_content, .destroy = d3_gone, .own_press = 1, .touch_only = 1 };

zl_ui_obj *zl_ui_3d_create(zl_ui_obj *parent, const zl_ui_mesh *mesh)
{
	zl_ui_obj *o = zl_ui_obj_make(&d3_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	d3_t *d = (d3_t *)o;
	d->m = mesh; d->yaw = 300; d->pitch = 200; d->zoom = 100; d->touch = true; d->t = G.now; d->dirty = true;
	zl_ui_anim(o, d3_tick, 0, 32000, 32000, ZL_UI_EASE_LINEAR, true);
	return o;
}
void zl_ui_3d_set_mesh(zl_ui_obj *o, const zl_ui_mesh *m) { d3_t *d = (d3_t *)o; drop(d); d->m = m; change(d); }
void zl_ui_3d_turn(zl_ui_obj *o, int yaw, int pitch, int roll) { d3_t *d = (d3_t *)o; if (d->yaw == yaw && d->pitch == pitch && d->roll == roll) return; d->yaw = yaw; d->pitch = pitch; d->roll = roll; change(d); }
void zl_ui_3d_yaw(zl_ui_obj *o, int32_t yaw) { d3_t *d = (d3_t *)o; zl_ui_3d_turn(o, (int)yaw, (int)d->pitch, (int)d->roll); }
void zl_ui_3d_get(const zl_ui_obj *o, int *yaw, int *pitch) { const d3_t *d = (const d3_t *)o; if (yaw) *yaw = (int)((d->yaw % 3600 + 3600) % 3600); if (pitch) *pitch = (int)d->pitch; }
void zl_ui_3d_spin(zl_ui_obj *o, int speed) { ((d3_t *)o)->spin = speed; }
void zl_ui_3d_zoom(zl_ui_obj *o, int percent) { d3_t *d = (d3_t *)o; d->zoom = (uint16_t)ZCLAMP(percent, 10, 1000); change(d); }
void zl_ui_3d_color(zl_ui_obj *o, zl_color c) { d3_t *d = (d3_t *)o; d->color = c; d->colored = true; change(d); }
void zl_ui_3d_smooth(zl_ui_obj *o, bool on) { d3_t *d = (d3_t *)o; d->smooth = on; change(d); }
void zl_ui_3d_touch(zl_ui_obj *o, bool on) { ((d3_t *)o)->touch = on; }
