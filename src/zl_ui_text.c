/* zl_ui_text.c: UTF-8, glyph lookup, line breaking and text drawing. */
#include "zl_ui_int.h"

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

const zl_ui_glyph *zl_ui_glyph_get(const zl_ui_font *f, uint32_t cp, const zl_ui_font **owner)
{
	for (; f; f = f->fallback) {
		int lo = 0, hi = f->count - 1;
		while (lo <= hi) {
			int m = (lo + hi) / 2;
			if (f->cp[m] == cp) { if (owner) *owner = f; return &f->gl[m]; }
			if (f->cp[m] < cp) lo = m + 1; else hi = m - 1;
		}
	}
	return NULL;
}

static int adv(const zl_ui_font *f, uint32_t cp)
{
	const zl_ui_glyph *g = zl_ui_glyph_get(f, cp, NULL);
	if (!g) g = zl_ui_glyph_get(f, '?', NULL);
	return g ? g->adv : 0;
}

int zl_ui_text_width(const char *s, const zl_ui_font *f, int n)
{
	const char *e = n < 0 ? NULL : s + n;
	int w = 0;
	while (*s && (!e || s < e)) { uint32_t c = zl_ui_utf8_next(&s); if (c != '\n') w += adv(f, c); }
	return w;
}

/* Bytes of the line starting at s that fit max_w (breaks at spaces when wrapping).
 * Returns the length to draw; *width gets its width. The caller skips one '\n' or ' '. */
int zl_ui_text_line_end(const char *s, const zl_ui_font *f, int max_w, bool wrap, int *width)
{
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
	int w = 0, h = 0, lw;
	if (!s || !*s) { *pw = 0; *ph = f->line_h; return; }
	while (1) {
		int n = zl_ui_text_line_end(s, f, max_w, wrap, &lw);
		if (lw > w) w = lw;
		h += f->line_h;
		s += n;
		if (!*s) break;
		bool nl = *s == '\n';
		if (nl || *s == ' ') s++;                                  /* the break itself */
		if (!*s) { if (nl) h += f->line_h; break; }
	}
	*pw = (zl_coord)w; *ph = (zl_coord)h;
}

void zl_ui_draw_glyph(zl_ui_draw *d, int x, int y, const zl_ui_font *f, uint32_t cp, zl_color c, uint8_t opa)
{
	const zl_ui_font *of = f;
	const zl_ui_glyph *g = zl_ui_glyph_get(f, cp, &of);
	if (!g) g = zl_ui_glyph_get(f, '?', &of);
	if (!g || !g->w) return;
	int gx = x + g->x, gy = y + g->y + (f->base - of->base);
	zl_ui_area ga = { (zl_coord)gx, (zl_coord)gy, (zl_coord)(gx + g->w), (zl_coord)(gy + g->h) }, cl;
	if (!zl_ui_area_clip(&cl, &ga, &d->clip)) return;
	if (d->gpu && d->gpu->glyph && d->gpu->glyph(d->gpu, d, gx, gy, of, g, c, (uint8_t)(opa * d->opa / 255))) return;
	int stride = (g->w + 1) / 2, bw = d->buf_a.x1 - d->buf_a.x0;
	const uint8_t *b = of->bmp + g->ofs;
	unsigned op = (unsigned)opa * d->opa / 255;
	if (d->fmt == ZL_UI_FMT_XRGB8888) {                   /* fast path: straight into the buffer */
		unsigned cr = c >> 16 & 255, cg = c >> 8 & 255, cb = c & 255;
		for (int j = cl.y0; j < cl.y1; j++) {
			const uint8_t *row = b + (j - gy) * stride;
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
		uint32_t cp = zl_ui_utf8_next(&s);
		zl_ui_draw_glyph(d, x, y, f, cp, c, opa);
		x += adv(f, cp);
	}
}

void zl_ui_draw_text(zl_ui_draw *d, const zl_ui_area *a, const char *s, const zl_ui_font *f,
                     zl_color c, uint8_t opa, uint8_t align, uint8_t flags)
{
	if (!s || !f) return;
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
		if ((flags & ZL_UI_TEXT_DOTS) && lw > maxw) {
			int dw = adv(f, 0x2026), w = 0;
			const char *p = s;
			while (p < s + n) { const char *q = p; int aw = adv(f, zl_ui_utf8_next(&q)); if (w + aw + dw > maxw) break; w += aw; p = q; }
			draw_run(d, a->x0, y, s, (int)(p - s), f, c, opa);
			zl_ui_draw_glyph(d, a->x0 + w, y, f, 0x2026, c, opa);
			break;
		}
		int x = a->x0 + (align == ZL_UI_ALIGN_CENTER ? (maxw - lw) / 2 : align == ZL_UI_ALIGN_RIGHT ? maxw - lw : 0);
		draw_run(d, x, y, s, n, f, c, opa);
		y += f->line_h;
		s += n;
		if (*s == '\n' || *s == ' ') s++;
	}
	d->clip = save;
}
