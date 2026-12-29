/* zl_ui_ttf.c: TrueType and OpenType fonts (.ttf, .otf) on the board: the letters you ask for are drawn once
 * into memory, then they are a normal zerolag-ui font.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin
 *
 * Written from the OpenType specification: cmap 4 and 12, glyf (simple and put together),
 * loca, hmtx; CFF with Type 2 charstrings (.otf), also with several private parts (CID). Outlines are filled by exact area, so edges are smooth without oversampling.
 * Not read: CFF2 (variable .otf), hinting, kerning, shaping rules (Hindi, Urdu: use the fonts
 * of tools/make-script-font.py). */
#include "zl_ui_int.h"
#include <math.h>

typedef struct { const uint8_t *d; size_t n; uint32_t glyf, loca, hmtx, cmap, nh, ng; bool longloc; float s;
	uint32_t cs, gsub, lsub, fda, fds; } ttf_t;                /* CFF: letters, routines, and for CID fonts the list of parts and which letter has which */
static uint32_t u8at(const ttf_t *t, uint32_t o) { return o < t->n ? t->d[o] : 0; }
static uint32_t u16at(const ttf_t *t, uint32_t o) { return u8at(t, o) << 8 | u8at(t, o + 1); }
static int s16at(const ttf_t *t, uint32_t o) { return (int16_t)u16at(t, o); }
static uint32_t u32at(const ttf_t *t, uint32_t o) { return u16at(t, o) << 16 | u16at(t, o + 2); }
static uint32_t table(const ttf_t *t, const char *tag)
{
	for (uint32_t i = 0, n = u16at(t, 4); i < n; i++) { uint32_t o = 12 + i * 16; if (o + 16 <= t->n && !memcmp(t->d + o, tag, 4)) return u32at(t, o + 8); }
	return 0;
}
static uint32_t glyph_of(const ttf_t *t, uint32_t c)
{
	uint32_t m = t->cmap;
	if (u16at(t, m) == 12) {
		for (uint32_t i = 0, n = u32at(t, m + 12); i < n && i < 20000; i++) { uint32_t o = m + 16 + i * 12, a = u32at(t, o); if (c < a) break; if (c <= u32at(t, o + 4)) return u32at(t, o + 8) + c - a; }
		return 0;
	}
	uint32_t n = u16at(t, m + 6) / 2;
	for (uint32_t i = 0; i < n; i++) if (c <= u16at(t, m + 14 + i * 2)) {
		uint32_t a = u16at(t, m + 16 + n * 2 + i * 2), ro = m + 16 + n * 6 + i * 2, r = u16at(t, ro), dl = u16at(t, m + 16 + n * 4 + i * 2);
		if (c < a) return 0;
		if (!r) return (c + dl) & 0xffff;
		uint32_t g = u16at(t, ro + r + (c - a) * 2);
		return g ? (g + dl) & 0xffff : 0;
	}
	return 0;
}

/* the outline, as short straight lines, goes into fn */
typedef struct { float a, b, c, d, e, f; } mat_t;
typedef struct { float x0, y0, x1, y1; float *acc; int w, h; float ox, oy; } sink_t;
static void area_line(sink_t *k, float x0, float y0, float x1, float y1)
{
	if (!k->acc) { k->x0 = ZMIN(k->x0, ZMIN(x0, x1)); k->x1 = ZMAX(k->x1, ZMAX(x0, x1)); k->y0 = ZMIN(k->y0, ZMIN(y0, y1)); k->y1 = ZMAX(k->y1, ZMAX(y0, y1)); return; }
	x0 -= k->ox; x1 -= k->ox; y0 -= k->oy; y1 -= k->oy;
	if (y0 == y1) return;
	float dir = 1;
	if (y0 > y1) { float q = x0; x0 = x1; x1 = q; q = y0; y0 = y1; y1 = q; dir = -1; }
	float dxdy = (x1 - x0) / (y1 - y0), x = x0;
	if (y0 < 0) { x -= y0 * dxdy; y0 = 0; }
	for (int y = (int)y0; y < k->h && y < y1; y++) {
		float dy = ZMIN((float)(y + 1), y1) - ZMAX((float)y, y0), xn = x + dxdy * dy, d = dy * dir, a = ZMIN(x, xn), b = ZMAX(x, xn);
		float *l = k->acc + y * k->w;
		a = ZCLAMP(a, 0, (float)k->w - 1.001f); b = ZCLAMP(b, 0, (float)k->w - 1.001f);
		int i0 = (int)a, i1 = (int)ceilf(b);
		if (i1 <= i0 + 1) { float m = (a + b) * .5f - i0; l[i0] += d * (1 - m); if (i0 + 1 < k->w) l[i0 + 1] += d * m; }
		else {
			float s = 1 / (b - a), a0 = 1 - (a - i0), f0 = .5f * s * a0 * a0, am = b - i1 + 1, f1 = .5f * s * am * am;
			l[i0] += d * f0;
			if (i1 == i0 + 2) l[i0 + 1] += d * (1 - f0 - f1);
			else { float a1 = s * (1.5f - (a - i0)); l[i0 + 1] += d * (a1 - f0); for (int i = i0 + 2; i < i1 - 1; i++) l[i] += d * s; l[i1 - 1] += d * (1 - (a1 + (i1 - i0 - 3) * s) - f1); }
			if (i1 < k->w) l[i1] += d * f1;
		}
		x = xn;
	}
}
static void curve(sink_t *k, float x0, float y0, float cx, float cy, float x1, float y1)
{
	float dd = fabsf(x0 - 2 * cx + x1) + fabsf(y0 - 2 * cy + y1);
	int n = ZCLAMP((int)(sqrtf(dd) * 1.6f) + 1, 1, 16);
	float px = x0, py = y0;
	for (int i = 1; i <= n; i++) { float t = (float)i / n, u = 1 - t, x = u * u * x0 + 2 * u * t * cx + t * t * x1, y = u * u * y0 + 2 * u * t * cy + t * t * y1; area_line(k, px, py, x, y); px = x; py = y; }
}
static void cubic(sink_t *k, float x0, float y0, float ax, float ay, float bx, float by, float x1, float y1)
{
	float dd = fabsf(x0 - 2 * ax + bx) + fabsf(y0 - 2 * ay + by) + fabsf(ax - 2 * bx + x1) + fabsf(ay - 2 * by + y1);
	int n = ZCLAMP((int)(sqrtf(dd) * 1.7f) + 1, 1, 20);
	float px = x0, py = y0;
	for (int i = 1; i <= n; i++) { float t = (float)i / n, u = 1 - t, a = u * u * u, b = 3 * u * u * t, c = 3 * u * t * t, e = t * t * t, x = a * x0 + b * ax + c * bx + e * x1, y = a * y0 + b * ay + c * by + e * y1; area_line(k, px, py, x, y); px = x; py = y; }
}

/* ---- CFF: lists of things ("INDEX"), small dictionaries, and letters that are little programs */
static uint32_t ix_ofs(const ttf_t *t, uint32_t o, uint32_t i) { uint32_t z = u8at(t, o + 2), v = 0; for (uint32_t k = 0; k < z; k++) v = v << 8 | u8at(t, o + 3 + i * z + k); return v; }
static uint32_t ix_end(const ttf_t *t, uint32_t o) { uint32_t n = u16at(t, o); return n ? o + 2 + (n + 1) * u8at(t, o + 2) + ix_ofs(t, o, n) : o + 2; }
static bool ix_get(const ttf_t *t, uint32_t o, uint32_t i, uint32_t *a, uint32_t *b)
{
	uint32_t n = o ? u16at(t, o) : 0;
	if (i >= n) return false;
	uint32_t base = o + 2 + (n + 1) * u8at(t, o + 2);
	*a = base + ix_ofs(t, o, i); *b = base + ix_ofs(t, o, i + 1);
	return *b <= t->n && *a <= *b;
}
/* the whole numbers of operator op in the dictionary a..b; how many */
static int dict(const ttf_t *t, uint32_t a, uint32_t b, int op, int32_t *v, int max)
{
	int32_t st[48]; int n = 0;
	while (a < b) {
		uint32_t c = u8at(t, a++);
		if (c <= 21) { int q = (int)c; if (c == 12) q = 1200 + (int)u8at(t, a++); if (q == op) { n = ZMIN(n, max); memcpy(v, st, sizeof *st * (size_t)n); return n; } n = 0; continue; }
		int32_t x = 0;
		if (c == 28) { x = s16at(t, a); a += 2; } else if (c == 29) { x = (int32_t)u32at(t, a); a += 4; }
		else if (c == 30) { while (a < b && (u8at(t, a) & 15) != 15) a++; a++; }       /* a broken number: not needed here */
		else if (c >= 32 && c <= 246) x = (int32_t)c - 139; else if (c >= 247 && c <= 250) x = (int32_t)((c - 247) * 256 + u8at(t, a++) + 108); else if (c >= 251 && c <= 254) x = -(int32_t)((c - 251) * 256 + u8at(t, a++) + 108);
		if (n < 48) st[n++] = x;
	}
	return 0;
}
static uint32_t subrs_of(const ttf_t *t, uint32_t cff, uint32_t a, uint32_t b)
{
	int32_t v[2], s;
	if (dict(t, a, b, 18, v, 2) != 2) return 0;
	uint32_t p = cff + (uint32_t)v[1];
	return dict(t, p, p + (uint32_t)v[0], 19, &s, 1) == 1 ? p + (uint32_t)s : 0;
}
static bool cff_open(ttf_t *t, uint32_t cff)
{
	uint32_t top = ix_end(t, cff + u8at(t, cff + 2)), a, b;
	int32_t v = 0;
	if (!ix_get(t, top, 0, &a, &b) || dict(t, a, b, 17, &v, 1) != 1) return false;
	t->cs = cff + (uint32_t)v;
	t->gsub = ix_end(t, ix_end(t, top));
	if (dict(t, a, b, 1236, &v, 1) == 1) { t->fda = cff + (uint32_t)v; if (dict(t, a, b, 1237, &v, 1) == 1) t->fds = cff + (uint32_t)v; t->glyf = cff; }
	else t->lsub = subrs_of(t, cff, a, b);
	return u16at(t, t->cs) > 0;
}
typedef struct { const ttf_t *t; mat_t m; sink_t *k; float st[52], x, y, sx, sy; int n, hints, steps; uint32_t lsub; bool open, wide, end; } cff_t;
static void c_line(cff_t *c, float dx, float dy)
{
	float x = c->x + dx, y = c->y + dy, a = c->m.a, d = c->m.d;
	area_line(c->k, c->x * a, c->y * d, x * a, y * d); c->x = x; c->y = y;
}
static void c_curve(cff_t *c, float a, float b, float e, float f, float g, float h)
{
	float x0 = c->x, y0 = c->y, x1 = x0 + a, y1 = y0 + b, x2 = x1 + e, y2 = y1 + f, x3 = x2 + g, y3 = y2 + h, p = c->m.a, q = c->m.d;
	cubic(c->k, x0 * p, y0 * q, x1 * p, y1 * q, x2 * p, y2 * q, x3 * p, y3 * q); c->x = x3; c->y = y3;
}
static void c_close(cff_t *c) { if (c->open && (c->x != c->sx || c->y != c->sy)) area_line(c->k, c->x * c->m.a, c->y * c->m.d, c->sx * c->m.a, c->sy * c->m.d); c->open = false; }
static void c_move(cff_t *c, float dx, float dy) { c_close(c); c->x += dx; c->y += dy; c->sx = c->x; c->sy = c->y; c->open = true; }
/* the first operator may have the width before its numbers */
static int width(cff_t *c, bool more) { int skip = !c->wide && more; c->wide = true; return skip; }
static void c_run(cff_t *c, uint32_t p, uint32_t e, int deep)
{
	const ttf_t *t = c->t;
	float *s = c->st;
	while (p < e && !c->end && c->steps++ < 20000) {
		uint32_t b = u8at(t, p++);
		int n = c->n, i = 0;
		if (b >= 32 || b == 28) {
			float v;
			if (b == 28) { v = (float)s16at(t, p); p += 2; } else if (b <= 246) v = (float)((int)b - 139); else if (b <= 250) v = (float)((b - 247) * 256 + u8at(t, p++) + 108); else if (b <= 254) v = -(float)((b - 251) * 256 + u8at(t, p++) + 108);
			else { v = (float)(int32_t)u32at(t, p) / 65536.f; p += 4; }
			if (c->n < 48) s[c->n++] = v;
			continue;
		}
		if (b == 10 || b == 29) {
			uint32_t o = b == 10 ? c->lsub : t->gsub, cnt = o ? u16at(t, o) : 0, a1, b1;
			int bias = cnt < 1240 ? 107 : cnt < 33900 ? 1131 : 32768;
			if (!n || deep > 9) return;
			c->n--;
			if (ix_get(t, o, (uint32_t)((int)s[n - 1] + bias), &a1, &b1)) c_run(c, a1, b1, deep + 1);
			continue;
		}
		if (b == 11) return;
		switch (b) {
		case 1: case 3: case 18: case 23: width(c, n & 1); c->hints += n / 2; break;
		case 19: case 20: width(c, n & 1); c->hints += n / 2; p += (uint32_t)(c->hints + 7) / 8; break;
		case 21: i = width(c, n > 2); if (n - i >= 2) c_move(c, s[i], s[i + 1]); break;
		case 22: i = width(c, n > 1); if (n - i >= 1) c_move(c, s[i], 0); break;
		case 4: i = width(c, n > 1); if (n - i >= 1) c_move(c, 0, s[i]); break;
		case 5: for (; i + 1 < n; i += 2) c_line(c, s[i], s[i + 1]); break;
		case 6: case 7: for (bool h = b == 6; i < n; i++, h = !h) c_line(c, h ? s[i] : 0, h ? 0 : s[i]); break;
		case 8: for (; i + 5 < n; i += 6) c_curve(c, s[i], s[i + 1], s[i + 2], s[i + 3], s[i + 4], s[i + 5]); break;
		case 24: for (; i + 7 < n; i += 6) c_curve(c, s[i], s[i + 1], s[i + 2], s[i + 3], s[i + 4], s[i + 5]); if (i + 1 < n) c_line(c, s[i], s[i + 1]); break;
		case 25: for (; i + 7 < n; i += 2) c_line(c, s[i], s[i + 1]); if (i + 5 < n) c_curve(c, s[i], s[i + 1], s[i + 2], s[i + 3], s[i + 4], s[i + 5]); break;
		case 26: { float d = n & 1 ? s[i++] : 0; for (; i + 3 < n; i += 4, d = 0) c_curve(c, d, s[i], s[i + 1], s[i + 2], 0, s[i + 3]); break; }
		case 27: { float d = n & 1 ? s[i++] : 0; for (; i + 3 < n; i += 4, d = 0) c_curve(c, s[i], d, s[i + 1], s[i + 2], s[i + 3], 0); break; }
		case 30: case 31:
			for (bool h = b == 31; i + 3 < n; i += 4, h = !h) {
				float l = n - i == 5 ? s[i + 4] : 0;
				if (h) c_curve(c, s[i], 0, s[i + 1], s[i + 2], l, s[i + 3]); else c_curve(c, 0, s[i], s[i + 1], s[i + 2], s[i + 3], l);
			}
			break;
		case 12:
			b = u8at(t, p++);
			if (b == 34 && n >= 7) { c_curve(c, s[0], 0, s[1], s[2], s[3], 0); c_curve(c, s[4], 0, s[5], -s[2], s[6], 0); }
			else if (b == 35 && n >= 12) { c_curve(c, s[0], s[1], s[2], s[3], s[4], s[5]); c_curve(c, s[6], s[7], s[8], s[9], s[10], s[11]); }
			else if (b == 36 && n >= 9) { c_curve(c, s[0], s[1], s[2], s[3], s[4], 0); c_curve(c, s[5], 0, s[6], s[7], s[8], -(s[1] + s[3] + s[7])); }
			else if (b == 37 && n >= 11) { float dx = s[0] + s[2] + s[4] + s[6] + s[8], dy = s[1] + s[3] + s[5] + s[7] + s[9]; bool h = fabsf(dx) > fabsf(dy); c_curve(c, s[0], s[1], s[2], s[3], s[4], s[5]); c_curve(c, s[6], s[7], s[8], s[9], h ? s[10] : -dx, h ? -dy : s[10]); }
			break;
		case 14: c_close(c); c->end = true; return;
		default: break;
		}
		c->n = 0;
	}
}
static void cff_glyph(const ttf_t *t, uint32_t g, mat_t m, sink_t *k)
{
	uint32_t a, b, l = t->lsub, x, y;
	if (!ix_get(t, t->cs, g, &a, &b)) return;
	if (t->fda) {                                          /* which part of the font it belongs to */
		uint32_t f = t->fds, i = 0;
		if (f && u8at(t, f) == 0) i = u8at(t, f + 1 + g);
		else if (f && u8at(t, f) == 3) for (uint32_t r = 0, n = u16at(t, f + 1); r < n; r++) if (g >= u16at(t, f + 3 + r * 3) && g < u16at(t, f + 6 + r * 3)) { i = u8at(t, f + 5 + r * 3); break; }
		l = ix_get(t, t->fda, i, &x, &y) ? subrs_of(t, t->glyf, x, y) : 0;
	}
	cff_t c;
	memset(&c, 0, sizeof c);
	c.t = t; c.m = m; c.k = k; c.lsub = l;
	c_run(&c, a, b, 0);
	c_close(&c);
}

static void outline(const ttf_t *t, uint32_t g, mat_t m, sink_t *k, int deep)
{
	if (t->cs) { cff_glyph(t, g, m, k); return; }
	if (g >= t->ng || deep > 5) return;
	uint32_t o = t->longloc ? u32at(t, t->loca + g * 4) : u16at(t, t->loca + g * 2) * 2u, e = t->longloc ? u32at(t, t->loca + g * 4 + 4) : u16at(t, t->loca + g * 2 + 2) * 2u;
	if (e <= o) return;
	o += t->glyf;
	int nc = s16at(t, o);
	uint32_t p = o + 10;
	if (nc < 0) {
		for (uint32_t f = 0x20, guard = 0; f & 0x20 && guard < 32; guard++) {
			f = u16at(t, p); uint32_t id = u16at(t, p + 2); p += 4;
			mat_t q = { 1, 0, 0, 1, 0, 0 };
			if (f & 1) { q.e = (float)s16at(t, p); q.f = (float)s16at(t, p + 2); p += 4; } else { q.e = (float)(int8_t)u8at(t, p); q.f = (float)(int8_t)u8at(t, p + 1); p += 2; }
			if (!(f & 2)) q.e = q.f = 0;
			if (f & 8) { q.a = q.d = s16at(t, p) / 16384.f; p += 2; }
			else if (f & 0x40) { q.a = s16at(t, p) / 16384.f; q.d = s16at(t, p + 2) / 16384.f; p += 4; }
			else if (f & 0x80) { q.a = s16at(t, p) / 16384.f; q.b = s16at(t, p + 2) / 16384.f; q.c = s16at(t, p + 4) / 16384.f; q.d = s16at(t, p + 6) / 16384.f; p += 8; }
			mat_t r = { m.a * q.a + m.c * q.b, m.b * q.a + m.d * q.b, m.a * q.c + m.c * q.d, m.b * q.c + m.d * q.d, m.a * q.e + m.c * q.f + m.e, m.b * q.e + m.d * q.f + m.f };
			outline(t, id, r, k, deep + 1);
		}
		return;
	}
	if (!nc) return;
	uint32_t ends = p, np = u16at(t, p + (uint32_t)(nc - 1) * 2) + 1, fl = p + (uint32_t)nc * 2; fl += 2 + u16at(t, fl);
	if (np > 4096) return;
	/* where the flags end, and how long the x list is */
	uint32_t xs = 0, q = fl;
	for (uint32_t i = 0; i < np && q < t->n; ) { uint32_t f = u8at(t, q++), rep = f & 8 ? u8at(t, q++) + 1 : 1; xs += rep * (f & 2 ? 1 : f & 16 ? 0 : 2); i += rep; }
	uint32_t xp = q, yp = q + xs, f = 0, rep = 0;
	int x = 0, y = 0;
	uint32_t i = 0;
	for (int c = 0; c < nc; c++) {
		uint32_t end = u16at(t, ends + (uint32_t)c * 2);
		float sx = 0, sy = 0, lx = 0, ly = 0, cx = 0, cy = 0, fx = 0, fy = 0; bool have = false, ctl = false, first_off = false;
		for (; i <= end && i < np; i++) {
			if (rep) rep--; else { f = u8at(t, fl++); if (f & 8) rep = u8at(t, fl++); }
			if (f & 2) { int v = (int)u8at(t, xp++); x += f & 16 ? v : -v; } else if (!(f & 16)) { x += s16at(t, xp); xp += 2; }
			if (f & 4) { int v = (int)u8at(t, yp++); y += f & 32 ? v : -v; } else if (!(f & 32)) { y += s16at(t, yp); yp += 2; }
			float X = m.a * x + m.c * y + m.e, Y = m.b * x + m.d * y + m.f; bool on = f & 1;
			if (!have) {
				if (on) { sx = lx = X; sy = ly = Y; have = true; }
				else if (first_off) { sx = lx = (fx + X) * .5f; sy = ly = (fy + Y) * .5f; have = true; cx = X; cy = Y; ctl = true; }
				else { first_off = true; fx = X; fy = Y; }
				continue;
			}
			if (on) { if (ctl) curve(k, lx, ly, cx, cy, X, Y); else area_line(k, lx, ly, X, Y); lx = X; ly = Y; ctl = false; }
			else { if (ctl) { float mx = (cx + X) * .5f, my = (cy + Y) * .5f; curve(k, lx, ly, cx, cy, mx, my); lx = mx; ly = my; } cx = X; cy = Y; ctl = true; }
		}
		if (!have) continue;
		if (first_off) { if (ctl) { float mx = (cx + fx) * .5f, my = (cy + fy) * .5f; curve(k, lx, ly, cx, cy, mx, my); lx = mx; ly = my; } curve(k, lx, ly, fx, fy, sx, sy); }
		else if (ctl) curve(k, lx, ly, cx, cy, sx, sy);
		else area_line(k, lx, ly, sx, sy);
	}
}

const zl_ui_font *zl_ui_ttf_make(const void *data, size_t n, int px, const char *chars)
{
	ttf_t t = { data, n, 0, 0, 0, 0, 0, 0, false, 0, 0, 0, 0, 0, 0 };
	if (n < 100 || px < 4 || px > 200) return NULL;
	uint32_t v = u32at(&t, 0), head = table(&t, "head"), hhea = table(&t, "hhea"), maxp = table(&t, "maxp"), cm = table(&t, "cmap");
	t.glyf = table(&t, "glyf"); t.loca = table(&t, "loca"); t.hmtx = table(&t, "hmtx");
	bool otf = v == 0x4F54544F;                              /* "OTTO" */
	if ((v != 0x00010000 && v != 0x74727565 && !otf) || !head || !hhea || !maxp || !cm || !t.hmtx) return NULL;
	if (otf ? !table(&t, "CFF ") || !cff_open(&t, table(&t, "CFF ")) : !t.glyf || !t.loca) return NULL;
	for (uint32_t i = 0, k = u16at(&t, cm + 2); i < k; i++) {
		uint32_t pl = u16at(&t, cm + 4 + i * 8), en = u16at(&t, cm + 6 + i * 8), o = cm + u32at(&t, cm + 8 + i * 8), f = u16at(&t, o);
		if ((f == 4 || f == 12) && (pl == 0 || (pl == 3 && (en == 1 || en == 10)))) { t.cmap = o; if (f == 12) break; }
	}
	uint32_t em = u16at(&t, head + 18);
	if (!t.cmap || !em) return NULL;
	t.s = (float)px / em; t.longloc = u16at(&t, head + 50) != 0; t.nh = u16at(&t, hhea + 34); t.ng = u16at(&t, maxp + 4);
	if (!t.nh) return NULL;
	/* the letters, sorted, each once */
	uint32_t count = 0;
	uint32_t *cp = NULL;
	if (chars) { for (const char *s = chars; *s; count++) zl_ui_utf8_next(&s); } else count = 95 + 96;
	if (!(cp = zl_ui_big_get(sizeof(uint32_t) * (count + 1)))) return NULL;
	if (chars) { const char *s = chars; for (uint32_t i = 0; i < count; i++) { uint32_t c = zl_ui_utf8_next(&s), j = i; while (j && cp[j - 1] > c) { cp[j] = cp[j - 1]; j--; } cp[j] = c; } }
	else for (uint32_t i = 0; i < count; i++) cp[i] = i < 95 ? 32 + i : 160 + i - 95;
	uint32_t m = 0;
	for (uint32_t i = 0; i < count; i++) if (cp[i] >= 32 && (!m || cp[m - 1] != cp[i]) && (cp[i] == 32 || glyph_of(&t, cp[i]))) cp[m++] = cp[i];
	/* how much memory: first only the sizes */
	size_t bytes = 0; int most = 0;
	zl_ui_glyph *gl = NULL; uint8_t *bmp = NULL; float *acc = NULL; zl_ui_font *f = NULL;
	int asc = (int)lroundf(s16at(&t, hhea + 4) * t.s), dsc = (int)lroundf(-s16at(&t, hhea + 6) * t.s), gap = (int)lroundf(ZMAX(0, s16at(&t, hhea + 8)) * t.s);
	if (!m || !(gl = zl_ui_big_get(sizeof(zl_ui_glyph) * m))) goto no;
	memset(gl, 0, sizeof(zl_ui_glyph) * m);
	for (int pass = 0; pass < 2; pass++) {
		if (pass) { if (!(bmp = zl_ui_big_get(bytes + 1)) || !(acc = zl_ui_big_get(sizeof(float) * (size_t)(most + 1)))) goto no; memset(bmp, 0, bytes + 1); }
		bytes = 0;
		for (uint32_t i = 0; i < m; i++) {
			uint32_t g = glyph_of(&t, cp[i]);
			mat_t q = { t.s, 0, 0, -t.s, 0, 0 };
			sink_t k = { 1e9f, 1e9f, -1e9f, -1e9f, NULL, 0, 0, 0, 0 };
			outline(&t, g, q, &k, 0);
			int adv = (int)lroundf(u16at(&t, t.hmtx + ZMIN(g, t.nh - 1) * 4) * t.s);
			gl[i].adv = (uint8_t)ZCLAMP(adv, 0, 255); gl[i].ofs = (uint32_t)bytes;
			if (k.x1 <= k.x0 || k.y1 <= k.y0) continue;
			int x0 = (int)floorf(k.x0), y0 = (int)floorf(k.y0), w = (int)ceilf(k.x1) - x0, h = (int)ceilf(k.y1) - y0;
			if (w > 126 || h > 255 || w < 1 || h < 1 || x0 < -128 || x0 > 127 || asc + y0 < -128 || asc + y0 > 127) continue;
			gl[i].w = (uint8_t)w; gl[i].h = (uint8_t)h; gl[i].x = (int8_t)x0; gl[i].y = (int8_t)(asc + y0);
			most = ZMAX(most, (w + 2) * h);
			int st = (w + 1) / 2;
			if (pass) {
				k.w = w + 2; k.h = h; k.ox = (float)x0; k.oy = (float)y0; k.acc = acc;
				memset(acc, 0, sizeof(float) * (size_t)(k.w * h));
				outline(&t, g, q, &k, 0);
				for (int y = 0; y < h; y++) { float a = 0; for (int x = 0; x < w; x++) { a += acc[y * k.w + x]; float c = fabsf(a); int z = c >= 1 ? 15 : (int)(c * 15 + .5f); bmp[bytes + (size_t)(y * st + x / 2)] |= (uint8_t)(x & 1 ? z : z << 4); } }
			}
			bytes += (size_t)(st * h);
		}
	}
	zl_ui_big_put(acc); acc = NULL;
	if ((f = zl_ui_big_get(sizeof *f))) {
		memset(f, 0, sizeof *f);
		f->line_h = (uint8_t)ZCLAMP(asc + dsc + gap, 1, 255); f->base = (uint8_t)ZCLAMP(asc, 0, 255); f->bpp = 4; f->count = (uint16_t)m;
		f->cp = cp; f->gl = gl; f->bmp = bmp; f->px = (uint8_t)px; f->fallback = G.theme.normal;
		return f;
	}
no:
	zl_ui_big_put(acc); zl_ui_big_put(bmp); zl_ui_big_put(gl); zl_ui_big_put(cp);
	return NULL;
}
const zl_ui_font *zl_ui_ttf_load(const char *path, int px, const char *chars)
{
	size_t n = 0;
	uint8_t *b = zl_ui_file_all(path, &n);
	const zl_ui_font *f = b ? zl_ui_ttf_make(b, n, px, chars) : NULL;
	zl_ui_big_put(b);
	return f;
}
void zl_ui_ttf_free(const zl_ui_font *f)
{
	if (!f) return;
	zl_ui_big_put((void *)(uintptr_t)f->cp); zl_ui_big_put((void *)(uintptr_t)f->gl); zl_ui_big_put((void *)(uintptr_t)f->bmp); zl_ui_big_put((void *)(uintptr_t)f);
}
