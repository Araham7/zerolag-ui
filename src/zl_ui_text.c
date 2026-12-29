/* zl_ui_text.c: UTF-8, glyph lookup, line breaking and text drawing. */
#include "zl_ui_int.h"
#include <math.h>

uint32_t zl_ui_utf8_next(const char **ps)
{
	const unsigned char *s = (const unsigned char *)*ps;
	uint32_t c = *s;
	int n = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
	if (n) c &= 0x3F >> n;
	s++;
	for (int i = 0; i < n && (*s & 0xC0) == 0x80; i++) c = c << 6 | (*s++ & 0x3F);
	*ps = (const char *)s;
	return c;
}

int zl_ui_utf8_len(uint32_t cp) { return cp < 0x80 ? 1 : cp < 0x800 ? 2 : cp < 0x10000 ? 3 : 4; }

const zl_ui_font *zl_ui_xfont[ZL_UI_MAX_FONTS];
uint8_t zl_ui_nxfont;
int (*zl_ui_layout_fn)(const char *s, int n, const zl_ui_font *f, zl_ui_pg *out, int max, int32_t *width64, bool *rtl);

/* Same list as zl_ui_font_add(), but without the shaper, which plain fonts do not need. */
int zl_ui_icons_add(const zl_ui_font *f)
{
	for (int i = 0; i < zl_ui_nxfont; i++) if (zl_ui_xfont[i] == f) return 0;
	if (zl_ui_nxfont >= ZL_UI_MAX_FONTS) return -1;
	zl_ui_xfont[zl_ui_nxfont++] = f;
	if (zl_ui_screen()) zl_ui_invalidate_area(&zl_ui_screen()->a);
	return 0;
}

static int find_cp(const zl_ui_font *f, uint32_t cp)
{
	int lo = 0, hi = f->count - 1;
	while (lo <= hi) {
		int m = (lo + hi) / 2;
		if (f->cp[m] == cp) return m;
		if (f->cp[m] < cp) lo = m + 1; else hi = m - 1;
	}
	return -1;
}

static int fpx(const zl_ui_font *f) { return f->px ? f->px : f->base; }

/* The widget's font and its fallbacks first, then the added font with the closest size. */
const zl_ui_font *zl_ui_font_for(const zl_ui_font *f, uint32_t cp, int *idx)
{
	const zl_ui_font *f0 = f;
	for (; f; f = f->fallback) { int m = find_cp(f, cp); if (m >= 0) { *idx = m; return f; } }
	const zl_ui_font *best = NULL;
	int bd = 1 << 20, bi = -1;
	for (int i = 0; i < zl_ui_nxfont; i++) {
		const zl_ui_font *x = zl_ui_xfont[i];
		int m = find_cp(x, cp);
		if (m < 0) continue;
		int dd = f0 ? fpx(x) - fpx(f0) : 0;
		if (dd < 0) dd = -dd;
		if (dd < bd) { bd = dd; best = x; bi = m; }
	}
	if (!best && f0 && (f0->otl || (f0->bpp & ZL_UI_FONT_RLE)) && zl_ui_screen()) {        /* a script font as widget font: Latin from the theme */
		const zl_ui_theme *t = zl_ui_theme_get();
		const zl_ui_font *tf[5] = { 0 };
		if (t) { tf[0] = t->small; tf[1] = t->normal; tf[2] = t->large; tf[3] = t->title; tf[4] = t->huge; }
		for (int i = 0; i < 5; i++) {
			if (!tf[i]) continue;
			int m = find_cp(tf[i], cp);
			if (m < 0) continue;
			int dd = fpx(tf[i]) - fpx(f0);
			if (dd < 0) dd = -dd;
			if (dd < bd) { bd = dd; best = tf[i]; bi = m; }
		}
	}
	*idx = bi;
	return best;
}

const zl_ui_glyph *zl_ui_glyph_get(const zl_ui_font *f, uint32_t cp, const zl_ui_font **owner)
{
	int i;
	const zl_ui_font *o = zl_ui_font_for(f, cp, &i);
	if (!o) return NULL;
	if (owner) *owner = o;
	return &o->gl[i];
}

/* Does this text need the complex layout (a script that is shaped or goes right to left)? */
static bool complex_text(const char *s, int n)
{
	if (!zl_ui_layout_fn) return false;
	const char *e = n < 0 ? NULL : s + n;
	while (*s && (!e || s < e) && *s != '\n') {
		if ((unsigned char)*s < 0xC0) { s++; continue; }
		uint32_t c = zl_ui_utf8_next(&s);
		if (c >= 0x0590 && !(c >= 0x2000 && c < 0x3000)) return true;
	}
	return false;
}

/* Line height and baseline for text that may use added fonts (taller scripts). */
void zl_ui_text_metrics(const char *s, const zl_ui_font *f, int *asc, int *lh)
{
	int a = f->base, dsc = f->line_h - f->base;
	if (zl_ui_nxfont && s)
		while (*s) {
			if ((unsigned char)*s < 0x80) { s++; continue; }
			uint32_t c = zl_ui_utf8_next(&s);
			int i;
			const zl_ui_font *o = zl_ui_font_for(f, c, &i);
			if (!o || o == f) continue;
			if (o->base > a) a = o->base;
			if (o->line_h - o->base > dsc) dsc = o->line_h - o->base;
		}
	*asc = a; *lh = a + dsc;                               /* the label adds its line spacing where lines are placed */
}

static zl_ui_pg pg[ZL_UI_SHAPE_MAX + 32];
static int lay(const char *s, int n, const zl_ui_font *f, int32_t *w64, bool *rtl)
{
	return zl_ui_layout_fn(s, n, f, pg, ZL_UI_SHAPE_MAX + 32, w64, rtl);
}
static int lay_width(const char *s, int n, const zl_ui_font *f)
{
	int32_t w; bool r;
	lay(s, n, f, &w, &r);
	return (int)((w + 32) >> 6);
}

const zl_ui_text_fx *zl_ui_fx;
static int adv(const zl_ui_font *f, uint32_t cp)
{
	const zl_ui_glyph *g = zl_ui_glyph_get(f, cp, NULL);
	if (!g) g = zl_ui_glyph_get(f, '?', NULL);
	return (g ? g->adv : 0) + (zl_ui_fx ? zl_ui_fx->letter : 0);
}

int zl_ui_text_width(const char *s, const zl_ui_font *f, int n)
{
	if (complex_text(s, n)) return lay_width(s, n < 0 ? (int)strlen(s) : n, f);
	const char *e = n < 0 ? NULL : s + n;
	int w = 0;
	while (*s && (!e || s < e)) { uint32_t c = zl_ui_utf8_next(&s); if (c != '\n') w += adv(f, c); }
	return w;
}

/* Bytes of the line starting at s that fit max_w (breaks at spaces when wrapping).
 * Returns the length to draw; *width gets its width. The caller skips one '\n' or ' '. */
/* Chinese and Japanese may break between any two characters, except before closing
 * punctuation and small kana, and after opening brackets. Korean breaks at spaces. */
static bool cjk_break(uint32_t c) { return (c >= 0x2E80 && c <= 0x9FFF) || (c >= 0xF900 && c <= 0xFAFF) || (c >= 0xFF01 && c <= 0xFF60); }
/* Thai: without the word list, lines break only between letter clusters (never before a
 * vowel sign or tone mark, never after a vowel written before its consonant). */
void (*zl_ui_thai_seg_fn)(const uint32_t *cp, int n, uint8_t *brk);
static bool is_thai(uint32_t c) { return c >= 0x0E01 && c <= 0x0E7F; }
static bool thai_edge(uint32_t prev, uint32_t c)
{
	if (c == 0x0E2F || (c >= 0x0E30 && c <= 0x0E3A) || (c >= 0x0E45 && c <= 0x0E4E)) return false;
	return !(prev >= 0x0E40 && prev <= 0x0E44);
}
/* Lao, Burmese and Khmer are written without spaces too: a line breaks between letter clusters
 * (Burmese: between syllables). n: the character after c. Tibetan breaks after its dot. */
static int sea(uint32_t c) { return c >= 0x0E80 && c <= 0x0EFF ? 1 : c >= 0x1000 && c <= 0x109F ? 2 : c >= 0x1780 && c <= 0x17FF ? 3 : c >= 0x0F00 && c <= 0x0FFF ? 4 : 0; }
static bool sea_edge(int k, uint32_t prev, uint32_t c, uint32_t n)
{
	if (k == 1) return thai_edge(prev - 0x80, c - 0x80) && c != 0x0EBD && c != 0x0EBC;
	if (k == 2) return (c <= 0x102A || c == 0x103F || c == 0x104C || c == 0x104D || c == 0x104F || (c >= 0x1040 && c <= 0x1049 && !(prev >= 0x1040 && prev <= 0x1049))) &&
	                   prev != 0x1039 && n != 0x103A && n != 0x1039;
	if (k == 3) return (c <= 0x17B3 || (c >= 0x17E0 && c <= 0x17E9 && !(prev >= 0x17E0 && prev <= 0x17E9))) && prev != 0x17D2;
	return prev == 0x0F0B && c != 0x0F0D && c != 0x0F0B;
}
static bool no_break_before(uint32_t c)
{
	static const uint16_t cl[] = { 0x3001, 0x3002, 0x3005, 0x3009, 0x300B, 0x300D, 0x300F, 0x3011, 0x3015, 0x3017, 0x3019, 0x301B,
		0x301E, 0x3041, 0x3043, 0x3045, 0x3047, 0x3049, 0x3063, 0x3083, 0x3085, 0x3087, 0x308E, 0x309D, 0x309E, 0x30A1, 0x30A3,
		0x30A5, 0x30A7, 0x30A9, 0x30C3, 0x30E3, 0x30E5, 0x30E7, 0x30EE, 0x30F5, 0x30F6, 0x30FB, 0x30FC, 0x30FD, 0x30FE,
		0xFF01, 0xFF09, 0xFF0C, 0xFF0E, 0xFF1A, 0xFF1B, 0xFF1F, 0xFF3D, 0xFF5D, 0xFF60 };
	for (unsigned i = 0; i < sizeof cl / sizeof cl[0]; i++) if (cl[i] == c) return true;
	return c == ',' || c == '.' || c == '!' || c == '?' || c == ':' || c == ';' || c == ')';
}
static bool no_break_after(uint32_t c)
{
	return c == 0x3008 || c == 0x300A || c == 0x300C || c == 0x300E || c == 0x3010 || c == 0x3014 || c == 0x3016 ||
	       c == 0x3018 || c == 0x301A || c == 0x301D || c == 0xFF08 || c == 0xFF3B || c == 0xFF5B || c == 0xFF5F || c == '(';
}

/* Same as below for shaped text: widths come from the layout of the whole piece. */
static int line_end_complex(const char *s, const zl_ui_font *f, int max_w, bool wrap, int *width)
{
	const char *p = s;
	while (*p && *p != '\n') p++;
	int all = (int)(p - s);
	int w = lay_width(s, all, f);
	if (!wrap || w <= max_w) { *width = w; return all; }
	int best = -1, bw = 0;
	/* Thai words: find them once for the whole line */
	static uint32_t tcp[ZL_UI_SHAPE_MAX];
	static uint8_t tbrk[ZL_UI_SHAPE_MAX];
	int nt = 0;
	if (zl_ui_thai_seg_fn) {
		const char *t = s;
		while (t < p && nt < ZL_UI_SHAPE_MAX) tcp[nt++] = zl_ui_utf8_next(&t);
		if (nt > 0) memset(tbrk, 0, (size_t)nt);
		for (int a = 0; a < nt;) {
			if (!is_thai(tcp[a])) { a++; continue; }
			int b = a;
			while (b < nt && is_thai(tcp[b])) b++;
			zl_ui_thai_seg_fn(tcp + a, b - a, tbrk + a);
			a = b;
		}
	}
	const char *q = s;
	uint32_t prev = 0;
	int k = 0;
	while (q < p) {
		const char *r = q;
		uint32_t c = zl_ui_utf8_next(&r);
		int cut = -1;
		if (c == ' ') cut = (int)(q - s);
		else if (q > s && is_thai(c) && is_thai(prev)) {
			if (zl_ui_thai_seg_fn ? (k < nt && tbrk[k]) : thai_edge(prev, c)) cut = (int)(q - s);
		}
		else if (q > s && sea(c) && sea(c) == sea(prev)) {
			const char *t = r;
			if (sea_edge(sea(c), prev, c, t < p ? zl_ui_utf8_next(&t) : 0)) cut = (int)(q - s);
		}
		else if (q > s && (cjk_break(c) || cjk_break(prev)) && prev != ' ' && !no_break_before(c) && !no_break_after(prev)) cut = (int)(q - s);
		prev = c; k++;
		if (cut > 0) {
			int cw = lay_width(s, cut, f);
			if (cw > max_w) break;
			best = cut; bw = cw;
		}
		q = r;
	}
	if (best > 0) { *width = bw; return best; }
	/* one long word: cut it where it still fits */
	q = s;
	int last = 0, lw = 0;
	while (q < p) {
		zl_ui_utf8_next(&q);
		int cw = lay_width(s, (int)(q - s), f);
		if (cw > max_w && last) break;
		last = (int)(q - s); lw = cw;
	}
	*width = lw;
	return last;
}

int zl_ui_text_line_end(const char *s, const zl_ui_font *f, int max_w, bool wrap, int *width)
{
	if (complex_text(s, -1)) return line_end_complex(s, f, max_w, wrap, width);
	const char *p = s, *brk = NULL;
	int w = 0, wbrk = 0;
	while (*p && *p != '\n') {
		const char *q = p;
		uint32_t c = zl_ui_utf8_next(&q);
		int a = adv(f, c);
		if (wrap && w + a > max_w && p > s) {
			if (brk) { *width = wbrk; return (int)(brk - s); }
			*width = w; return (int)(p - s);                     /* long word: cut it */
		}
		if (c == ' ') { brk = p; wbrk = w; }
		w += a;
		p = q;
	}
	*width = w;
	return (int)(p - s);
}

void zl_ui_text_size(const char *s, const zl_ui_font *f, zl_coord max_w, bool wrap, zl_coord *pw, zl_coord *ph)
{
	int w = 0, h = 0, lw, asc, LH;
	if (!s || !*s) { *pw = 0; *ph = f->line_h; return; }
	zl_ui_text_metrics(s, f, &asc, &LH);
	int gap = zl_ui_fx ? zl_ui_fx->line : 0;
	LH += gap; h = -gap;
	while (1) {
		int n = zl_ui_text_line_end(s, f, max_w, wrap, &lw);
		if (lw > w) w = lw;
		h += LH;
		s += n;
		if (!*s) break;
		bool nl = *s == '\n';
		if (nl || *s == ' ') s++;                                  /* the break itself */
		if (!*s) { if (nl) h += LH; break; }
	}
	*pw = (zl_coord)w; *ph = (zl_coord)h;
}

static void draw_gl(zl_ui_draw *d, int x, int y, const zl_ui_font *f, const zl_ui_font *of, const zl_ui_glyph *g, zl_color c, uint8_t opa);

void zl_ui_draw_glyph(zl_ui_draw *d, int x, int y, const zl_ui_font *f, uint32_t cp, zl_color c, uint8_t opa)
{
	const zl_ui_font *of = f;
	const zl_ui_glyph *g = zl_ui_glyph_get(f, cp, &of);
	if (!g) g = zl_ui_glyph_get(f, '?', &of);
	if (!g || !g->w) return;
	draw_gl(d, x, y, f, of, g, c, opa);
}

void zl_ui_draw_glyph_idx(zl_ui_draw *d, int x, int y, const zl_ui_font *f, const zl_ui_font *of, int idx, zl_color c, uint8_t opa)
{
	const zl_ui_glyph *g = &of->gl[idx];
	if (g->w) draw_gl(d, x, y, f, of, g, c, opa);
}

/* Reads a packed (RLE) glyph one row at a time into normal 4-bit rows. */
typedef struct { const uint8_t *p; int run, lit; uint8_t val, hi; } rle_rd;
static unsigned rle_px(rle_rd *r)
{
	for (;;) {
		if (r->run) { r->run--; return r->val; }
		if (r->lit) {
			r->lit--;
			unsigned v = r->hi ? *r->p >> 4 : *r->p++ & 15;
			r->hi = !r->hi;
			return v;
		}
		if (!r->hi) { r->p++; r->hi = 1; }                 /* a literal block ended inside a byte */
		uint8_t b = *r->p++;
		if (b < 0x80) { r->run = (b & 63) + 1; r->val = b & 0x40 ? 15 : 0; }
		else r->lit = (b & 127) + 1;
	}
}
static void rle_row(rle_rd *r, uint8_t *row, int w)
{
	for (int x = 0; x < w; x += 2) {
		unsigned a = rle_px(r), b = x + 1 < w ? rle_px(r) : 0;
		row[x >> 1] = (uint8_t)(a << 4 | b);
	}
}

void zl_ui_glyph_alpha(const zl_ui_font *f, const zl_ui_glyph *g, uint8_t *out)
{
	int stride = (g->w + 1) / 2;
	uint8_t row[128];
	rle_rd r = { f->bmp + g->ofs, 0, 0, 0, 1 };
	for (int y = 0; y < g->h; y++) {
		const uint8_t *src = row;
		if (f->bpp & ZL_UI_FONT_RLE) rle_row(&r, row, g->w);
		else src = f->bmp + g->ofs + (size_t)y * stride;
		for (int x = 0; x < g->w; x++) out[y * g->w + x] = (uint8_t)(((src[x >> 1] >> ((x & 1) ? 0 : 4)) & 15) * 17);
	}
}

static void draw_gl(zl_ui_draw *d, int x, int y, const zl_ui_font *f, const zl_ui_font *of, const zl_ui_glyph *g, zl_color c, uint8_t opa)
{
	int gx = x + g->x, gy = y + g->y + (f->base - of->base);
	zl_ui_area ga = { (zl_coord)gx, (zl_coord)gy, (zl_coord)(gx + g->w), (zl_coord)(gy + g->h) }, cl;
	if (!zl_ui_area_clip(&cl, &ga, &d->clip)) return;
	if (d->gpu && d->gpu->glyph && d->gpu->glyph(d->gpu, d, gx, gy, of, g, c, (uint8_t)(opa * d->opa / 255))) return;
	int stride = (g->w + 1) / 2, bw = d->buf_a.x1 - d->buf_a.x0;
	const uint8_t *b = of->bmp + g->ofs;
	unsigned op = (unsigned)opa * d->opa / 255;
	/* packed glyph: unpack the rows we draw, one at a time */
	bool rle = of->bpp & ZL_UI_FONT_RLE;
	uint8_t rowbuf[128];
	rle_rd rr = { b, 0, 0, 0, 1 };
	if (rle) for (int j = gy; j < cl.y0; j++) rle_row(&rr, rowbuf, g->w);
	if (d->fmt == ZL_UI_FMT_XRGB8888) {                   /* fast path: straight into the buffer */
		unsigned cr = c >> 16 & 255, cg = c >> 8 & 255, cb = c & 255;
		for (int j = cl.y0; j < cl.y1; j++) {
			const uint8_t *row = b + (j - gy) * stride;
			if (rle) { rle_row(&rr, rowbuf, g->w); row = rowbuf; }
			uint32_t *p = (uint32_t *)d->buf + (size_t)(j - d->buf_a.y0) * bw + (cl.x0 - d->buf_a.x0);
			for (int i = cl.x0; i < cl.x1; i++, p++) {
				int k = i - gx;
				unsigned v = (row[k >> 1] >> ((k & 1) ? 0 : 4)) & 15;
				if (!v) continue;
				unsigned a = v * 17 * op / 255;
				if (a >= 254) { *p = c; continue; }
				uint32_t q = *p; unsigned u = 255 - a;
				*p = ((cr * a + (q >> 16 & 255) * u) / 255) << 16 | ((cg * a + (q >> 8 & 255) * u) / 255) << 8 | ((cb * a + (q & 255) * u) / 255);
			}
		}
		return;
	}
	for (int j = cl.y0; j < cl.y1; j++) {
		const uint8_t *row = b + (j - gy) * stride;
		if (rle) { rle_row(&rr, rowbuf, g->w); row = rowbuf; }
		for (int i = cl.x0; i < cl.x1; i++) {
			int k = i - gx;
			unsigned v = (row[k >> 1] >> ((k & 1) ? 0 : 4)) & 15;
			if (v) zl_ui_blend_px(d, i, j, c, v * 17u * opa / 255u + (v == 15 && opa == 255));
		}
	}
}

static void draw_run(zl_ui_draw *d, int x, int y, const char *s, int n, const zl_ui_font *f, zl_color c, uint8_t opa)
{
	const char *e = s + n;
	while (s < e && *s) {
		zl_color k = c;
		if (zl_ui_fx && zl_ui_fx->n) { long at = s - zl_ui_fx->base; for (int i = 0; i < zl_ui_fx->n; i++) if (at >= zl_ui_fx->run[i].from && at < zl_ui_fx->run[i].to) k = zl_ui_fx->run[i].c; }
		uint32_t cp = zl_ui_utf8_next(&s);
		zl_ui_draw_glyph(d, x, y, f, cp, k, opa);
		x += adv(f, cp);
	}
}

static void draw_complex(zl_ui_draw *d, int x, int y, const char *s, int n, const zl_ui_font *f, zl_color c, uint8_t opa)
{
	int32_t w; bool rtl;
	int k = lay(s, n, f, &w, &rtl);
	for (int i = 0; i < k; i++)
		zl_ui_draw_glyph_idx(d, x + (int)((pg[i].x + 32) >> 6), y - (int)((pg[i].y + 32) >> 6), f, pg[i].f, pg[i].g, c, opa);
}

/* Right-to-left paragraph (first strong letter is Hebrew / Arabic script)? */
bool zl_ui_text_rtl(const char *s)
{
	if (!zl_ui_layout_fn) return false;
	while (*s && *s != '\n') {
		uint32_t c = zl_ui_utf8_next(&s);
		if ((c >= 0x0590 && c <= 0x08FF) || (c >= 0xFB1D && c <= 0xFDFF) || (c >= 0xFE70 && c <= 0xFEFF)) return true;
		if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= 0xC0 && c < 0x590) || (c >= 0x900 && c < 0x2000)) return false;
	}
	return false;
}

void zl_ui_draw_text(zl_ui_draw *d, const zl_ui_area *a, const char *s, const zl_ui_font *f,
                     zl_color c, uint8_t opa, uint8_t align, uint8_t flags)
{
	if (!s || !f) return;
	int asc, LH;
	zl_ui_text_metrics(s, f, &asc, &LH);
	if (zl_ui_fx) LH += zl_ui_fx->line;
	int maxw = a->x1 - a->x0, y = a->y0;
	bool wrap = flags & ZL_UI_TEXT_WRAP;
	if (flags & ZL_UI_TEXT_VCENTER) {
		zl_coord tw, th;
		zl_ui_text_size(s, f, (zl_coord)maxw, wrap, &tw, &th);
		y += ((a->y1 - a->y0) - th) / 2;
	}
	zl_ui_area save = d->clip;
	if (!zl_ui_area_clip(&d->clip, &d->clip, a)) { d->clip = save; return; }
	while (*s && y < a->y1) {
		int lw, n = zl_ui_text_line_end(s, f, maxw, wrap, &lw);
		if ((flags & ZL_UI_TEXT_DOTS) && lw > maxw && !complex_text(s, n)) {
			int dw = adv(f, 0x2026), w = 0;
			const char *p = s;
			while (p < s + n) { const char *q = p; int aw = adv(f, zl_ui_utf8_next(&q)); if (w + aw + dw > maxw) break; w += aw; p = q; }
			draw_run(d, a->x0, y, s, (int)(p - s), f, c, opa);
			zl_ui_draw_glyph(d, a->x0 + w, y, f, 0x2026, c, opa);
			break;
		}
		uint8_t al = align;
		if (al == ZL_UI_ALIGN_LEFT && zl_ui_text_rtl(s)) al = ZL_UI_ALIGN_RIGHT;     /* Urdu, Arabic, Hebrew */
		int x = a->x0 + (al == ZL_UI_ALIGN_CENTER ? (maxw - lw) / 2 : al == ZL_UI_ALIGN_RIGHT ? maxw - lw : 0);
		if (complex_text(s, n)) draw_complex(d, x, y + asc - f->base, s, n, f, c, opa);
		else draw_run(d, x, y + asc - f->base, s, n, f, c, opa);
		if (zl_ui_fx && zl_ui_fx->deco && lw > 0) {
			int t = ZMAX(1, f->line_h / 14);
			zl_ui_area u = { (zl_coord)x, (zl_coord)(y + asc + t), (zl_coord)(x + lw), (zl_coord)(y + asc + 2 * t) }, k = u;
			k.y0 = (zl_coord)(y + asc - f->base * 3 / 10); k.y1 = (zl_coord)(k.y0 + t);
			if (zl_ui_fx->deco & ZL_UI_UNDERLINE) zl_ui_draw_rect(d, &u, c, opa, 0);
			if (zl_ui_fx->deco & ZL_UI_STRIKE) zl_ui_draw_rect(d, &k, c, opa, 0);
		}
		y += LH;
		s += n;
		if (*s == '\n' || *s == ' ') s++;
	}
	d->clip = save;
}

/* A glyph turned around (px, py), a point of the baseline that is mx right of the glyph's start. */
static void draw_gl_turned(zl_ui_draw *d, float px, float py, float mx, float co, float si, const zl_ui_font *of, const zl_ui_glyph *g, zl_color c, uint8_t opa)
{
	uint8_t bits[2048];
	int stride = (g->w + 1) / 2, w = g->w, h = g->h;
	const uint8_t *b = of->bmp + g->ofs;
	if (!w || w > 127 || stride * h > (int)sizeof bits) return;
	if (of->bpp & ZL_UI_FONT_RLE) {
		rle_rd rr = { b, 0, 0, 0, 1 };
		for (int j = 0; j < h; j++) rle_row(&rr, bits + j * stride, w);
		b = bits;
	}
	float gx = g->x - mx, gy = (float)(g->y - of->base), x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
	for (int k = 0; k < 4; k++) {
		float u = gx + (k & 1 ? w : 0), v = gy + (k & 2 ? h : 0), X = px + u * co - v * si, Y = py + u * si + v * co;
		x0 = ZMIN(x0, X); x1 = ZMAX(x1, X); y0 = ZMIN(y0, Y); y1 = ZMAX(y1, Y);
	}
	zl_ui_area box = { (zl_coord)(x0 - 2), (zl_coord)(y0 - 2), (zl_coord)(x1 + 2), (zl_coord)(y1 + 2) }, cl;
	if (!zl_ui_area_clip(&cl, &box, &d->clip)) return;
#define AT(i, j) ((i) < 0 || (j) < 0 || (i) >= w || (j) >= h ? 0 : b[(j) * stride + ((i) >> 1)] >> ((i) & 1 ? 0 : 4) & 15)
	for (int y = cl.y0; y < cl.y1; y++)
		for (int x = cl.x0; x < cl.x1; x++) {
			float X = x + .5f - px, Y = y + .5f - py, u = X * co + Y * si - gx - .5f, v = -X * si + Y * co - gy - .5f;
			int i = (int)floorf(u), j = (int)floorf(v);
			if (i < -1 || j < -1 || i >= w || j >= h) continue;
			float fu = u - i, fv = v - j;
			float a = (AT(i, j) * (1 - fu) + AT(i + 1, j) * fu) * (1 - fv) + (AT(i, j + 1) * (1 - fu) + AT(i + 1, j + 1) * fu) * fv;
			if (a > .3f) zl_ui_draw_px(d, x, y, c, (uint8_t)(a * 17 * opa / 255));
		}
#undef AT
}

void zl_ui_draw_text_arc(zl_ui_draw *d, int cx, int cy, int r, int mid, bool inward, const char *s, const zl_ui_font *f, zl_color c, uint8_t opa)
{
	if (!s || !*s || r < 1) return;
	int n = 0, w = zl_ui_text_width(s, f, -1);
	bool cplx = complex_text(s, -1);
	if (cplx) { int32_t ww; bool rtl; n = lay(s, (int)strlen(s), f, &ww, &rtl); }
	float x = -w * .5f, m0 = mid * 0.01745329252f, dir = inward ? -1.f : 1.f;
	for (int i = 0; cplx ? i < n : *s != 0; i++) {
		const zl_ui_font *of = f;
		const zl_ui_glyph *g;
		float gx, dy = 0;
		if (cplx) { of = pg[i].f; g = &of->gl[pg[i].g]; gx = pg[i].x / 64.f - w * .5f; dy = pg[i].y / 64.f; }
		else {
			uint32_t cp = zl_ui_utf8_next(&s);
			g = zl_ui_glyph_get(f, cp, &of);
			if (!g) g = zl_ui_glyph_get(f, '?', &of);
			if (!g) continue;
			gx = x; x += adv(f, cp);
		}
		float half = (cplx ? g->x + g->w * .5f : g->adv * .5f), an = m0 + dir * (gx + half) / r, t = an + dir * 1.57079633f;
		float R = r + dir * dy;                              /* baseline point, letters stand on the circle */
		draw_gl_turned(d, cx + cosf(an) * R + .5f, cy + sinf(an) * R + .5f, half, cosf(t), sinf(t), of, g, c, opa);
	}
}
