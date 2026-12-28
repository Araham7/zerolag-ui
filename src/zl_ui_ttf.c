/* zl_ui_ttf.c: TrueType fonts (.ttf) on the board: the letters you ask for are drawn once
 * into memory, then they are a normal zerolag-ui font.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin
 *
 * Written from the OpenType specification: cmap 4 and 12, glyf (simple and put together),
 * loca, hmtx. Outlines are filled by exact area, so edges are smooth without oversampling.
 * Not read: CFF outlines (.otf), hinting, kerning, shaping rules (Hindi, Urdu: use the fonts
 * of tools/make-script-font.py). */
#include "zl_ui_int.h"
#include <math.h>

typedef struct { const uint8_t *d; size_t n; uint32_t glyf, loca, hmtx, cmap, nh, ng; bool longloc; float s; } ttf_t;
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
static void outline(const ttf_t *t, uint32_t g, mat_t m, sink_t *k, int deep)
{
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
	ttf_t t = { data, n, 0, 0, 0, 0, 0, 0, false, 0 };
	if (n < 100 || px < 4 || px > 200) return NULL;
	uint32_t v = u32at(&t, 0), head = table(&t, "head"), hhea = table(&t, "hhea"), maxp = table(&t, "maxp"), cm = table(&t, "cmap");
	t.glyf = table(&t, "glyf"); t.loca = table(&t, "loca"); t.hmtx = table(&t, "hmtx");
	if ((v != 0x00010000 && v != 0x74727565) || !head || !hhea || !maxp || !cm || !t.glyf || !t.loca || !t.hmtx) return NULL;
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
