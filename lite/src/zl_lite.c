/* zl_lite.c: zerolag-ui-lite (see zl_lite.h). Everything is drawn straight into one
 * 8-pixel-tall page buffer, a column byte at a time, which is how SSD1306 and SH1106
 * store pixels. No floats, no printf, no malloc. */
#include "zl_lite.h"

#include <string.h>

extern const uint8_t zll_font5x7[104][5] ZLL_PROGMEM;

static zll_display *D;
static zll_screen *S;
static zll_obj *focus;
static uint8_t pb[128];                 /* the one page buffer */
static uint8_t dirty, dx0 = 255, dx1;   /* pages to redraw (bits) and their column range */
static uint8_t pg, cx0, cx1;            /* page being drawn and its clip */
static uint16_t sent;
static uint32_t last_spin;
static uint8_t spin;

enum { SET, CLR, XOR };

/* ------------------------------------------------------------ drawing into the page */

static void colbits(int16_t x, int16_t y, uint8_t b, uint8_t mode)
{
	if (x < cx0 || x >= cx1) return;
	int16_t o = y - (int16_t)(pg * 8);
	if (o >= 8 || o <= -8) return;
	uint8_t m = o >= 0 ? (uint8_t)(b << o) : (uint8_t)(b >> -o);
	if (mode == SET) pb[x] |= m; else if (mode == CLR) pb[x] &= (uint8_t)~m; else pb[x] ^= m;
}

static void px(int16_t x, int16_t y, uint8_t mode) { colbits(x, y, 1, mode); }

static void rect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t mode)
{
	int16_t top = (int16_t)(pg * 8), r0 = y > top ? y : top, r1 = y + h < top + 8 ? y + h : top + 8;
	if (r0 >= r1) return;
	uint8_t m = (uint8_t)(((1u << (r1 - r0)) - 1) << (r0 - top));
	int16_t a = x > cx0 ? x : cx0, b = x + w < cx1 ? x + w : cx1;
	for (int16_t i = a; i < b; i++) { if (mode == SET) pb[i] |= m; else if (mode == CLR) pb[i] &= (uint8_t)~m; else pb[i] ^= m; }
}

static void box(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t mode)   /* outline, round corners */
{
	rect(x + 1, y, w - 2, 1, mode); rect(x + 1, y + h - 1, w - 2, 1, mode);
	rect(x, y + 1, 1, h - 2, mode); rect(x + w - 1, y + 1, 1, h - 2, mode);
}

static void line(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
	int16_t dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0, sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
	for (;;) {
		px(x0, y0, SET);
		if (x0 == x1 && y0 == y1) return;
		int16_t e2 = 2 * e;
		if (e2 >= dy) { e += dy; x0 += sx; }
		if (e2 <= dx) { e += dx; y0 += sy; }
	}
}

static char tc(const char *s, bool pgm) { return pgm ? (char)zll_rd(s) : *s; }

static uint8_t text_w(const char *s, bool pgm, char stop)
{
	uint8_t n = 0;
	if (!s) return 0;
	for (char c; (c = tc(s, pgm)) && c != stop; s++) n++;
	return n ? (uint8_t)(n * 6 - 1) : 0;
}

/* Text (5x7 + 1 space); stops at '\0' or at `stop`. scale 1..4. Returns the width. */
static int16_t text(int16_t x, int16_t y, const char *s, bool pgm, char stop, uint8_t mode, uint8_t scale)
{
	int16_t x0 = x;
	if (!s) return 0;
	for (char c; (c = tc(s, pgm)) && c != stop; s++) {
		uint8_t g = (uint8_t)c;
		g = (g < 32 || g > 135) ? '?' - 32 : g - 32;
		if (x >= cx1) break;
		for (uint8_t k = 0; k < 5; k++, x += scale) {
			uint8_t col = zll_rd(&zll_font5x7[g][k]);
			if (scale == 1) colbits(x, y, col, mode);
			else for (uint8_t r = 0; r < 7; r++) if (col & (1 << r)) rect(x, y + r * scale, scale, scale, mode);
		}
		x += scale;
	}
	return x - x0 - scale;
}

/* number to text: val with `dec` digits after the point */
static char *fmt(char *b, int16_t v, uint8_t dec)
{
	char t[8]; uint8_t n = 0; bool neg = v < 0;
	uint16_t u = neg ? (uint16_t)-v : (uint16_t)v;
	do { t[n++] = (char)('0' + u % 10); u /= 10; if (n == dec) t[n++] = '.'; } while (u || n <= dec);
	char *p = b;
	if (neg) *p++ = '-';
	while (n) *p++ = t[--n];
	*p = 0;
	return b;
}

/* half circle points every 15 degrees: cos, sin * 64 (from left to right over the top) */
static const int8_t arc_tab[13][2] ZLL_PROGMEM = {
	{ -64, 0 }, { -62, -17 }, { -55, -32 }, { -45, -45 }, { -32, -55 }, { -17, -62 }, { 0, -64 },
	{ 17, -62 }, { 32, -55 }, { 45, -45 }, { 55, -32 }, { 62, -17 }, { 64, 0 } };

static int16_t span(const zll_obj *o) { int16_t s = o->max - o->min; return s ? s : 1; }

/* ------------------------------------------------------------ widgets */

static void draw(zll_obj *o)
{
	bool pgm = o->flags & ZLL_PGM, f = o->flags & ZLL_FOCUSED, on = o->flags & ZLL_CHECKED;
	int16_t x = o->x, y = o->y, w = o->w, h = o->h;
	char nb[10];
	switch (o->type) {
	case ZLL_LABEL: {
		int16_t tw = text_w(o->text, pgm, 0);
		int16_t tx = (o->flags & ZLL_CENTER) ? x + (w - tw) / 2 : (o->flags & ZLL_RIGHT) ? x + w - tw : x;
		if (o->flags & ZLL_INVERT) { rect(x, y, w, h, SET); text(tx, y + (h - 7) / 2, o->text, pgm, 0, CLR, 1); }
		else text(tx, y + (h - 7) / 2, o->text, pgm, 0, SET, 1);
		break;
	}
	case ZLL_BUTTON: {
		int16_t tw = text_w(o->text, pgm, 0);
		if (f) { rect(x + 1, y, w - 2, h, SET); rect(x, y + 1, 1, h - 2, SET); rect(x + w - 1, y + 1, 1, h - 2, SET); }
		else box(x, y, w, h, SET);
		text(x + (w - tw) / 2, y + (h - 7) / 2, o->text, pgm, 0, f ? CLR : SET, 1);
		break;
	}
	case ZLL_CHECK: case ZLL_RADIO: case ZLL_TOGGLE: {
		int16_t ty = y + (h - 7) / 2;
		if (o->type == ZLL_TOGGLE) {
			text(x + 1, ty, o->text, pgm, 0, SET, 1);
			int16_t sx = x + w - 15;
			box(sx, ty, 15, 7, SET);
			rect(on ? sx + 8 : sx + 2, ty + 2, 5, 3, SET);
			if (on) rect(sx + 2, ty + 3, 5, 1, SET);
		} else {
			if (o->type == ZLL_CHECK) { box(x + 1, ty, 7, 7, SET); if (on) rect(x + 3, ty + 2, 3, 3, SET); }
			else { rect(x + 3, ty, 3, 1, SET); rect(x + 3, ty + 6, 3, 1, SET); rect(x + 1, ty + 2, 1, 3, SET); rect(x + 7, ty + 2, 1, 3, SET);
				px(x + 2, ty + 1, SET); px(x + 6, ty + 1, SET); px(x + 2, ty + 5, SET); px(x + 6, ty + 5, SET); if (on) rect(x + 3, ty + 2, 3, 3, SET); }
			text(x + 11, ty, o->text, pgm, 0, SET, 1);
		}
		if (f) rect(x, y, w, h, XOR);
		break;
	}
	case ZLL_BAR: {
		box(x, y, w, h, SET);
		rect(x + 2, y + 2, (int16_t)((int32_t)(w - 4) * (o->val - o->min) / span(o)), h - 4, SET);
		break;
	}
	case ZLL_SLIDER: {
		int16_t k = x + 2 + (int16_t)((int32_t)(w - 7) * (o->val - o->min) / span(o));
		rect(x + 1, y + 3, k - x - 1, 2, SET);        /* filled part */
		for (int16_t i = k + 4; i < x + w - 1; i += 2) px(i, y + 3, SET);
		if (f) rect(k, y, 4, 8, SET); else { box(k, y, 4, 8, SET); }
		break;
	}
	case ZLL_NUMBER: {
		text(x, y, o->text, pgm, 0, SET, 1);
		fmt(nb, o->val, (uint8_t)o->min);
		uint8_t uw = o->data ? text_w((const char *)o->data, false, 0) + 2 : 0;
		int16_t vw = text_w(nb, false, 0);
		text(x + w - vw - uw, y, nb, false, 0, SET, 1);
		if (o->data) text(x + w - uw + 2, y, (const char *)o->data, false, 0, SET, 1);
		if (f) rect(x, y - 1, w, 9, XOR);
		break;
	}
	case ZLL_BIGNUM:
		text(x, y, fmt(nb, o->val, (uint8_t)o->min), false, 0, SET, (uint8_t)o->max);
		break;
	case ZLL_LIST: {
		uint8_t rows = (uint8_t)(h / 10), n = (uint8_t)o->max;
		const char *s = o->text;
		bool bar = n > rows;
		for (uint8_t i = 0; i < n && s; i++) {
			if (i >= o->min && i < o->min + rows) {
				int16_t ry = y + (i - o->min) * 10;
				bool sel = i == o->val;
				if (sel && f) rect(x, ry, w - (bar ? 3 : 0), 10, SET);
				else if (sel) box(x, ry, w - (bar ? 3 : 0), 10, SET);
				text(x + 3, ry + 2, s, pgm, '\n', sel && f ? CLR : SET, 1);
			}
			while (tc(s, pgm) && tc(s, pgm) != '\n') s++;
			if (tc(s, pgm) == '\n') s++; else s = NULL;
		}
		if (bar) {                                     /* scroll bar */
			int16_t bh = h * rows / n, by = y + (h - bh) * o->min / (n - rows);
			for (int16_t i = y; i < y + h; i += 2) px(x + w - 1, i, SET);
			rect(x + w - 2, by, 2, bh, SET);
		}
		break;
	}
	case ZLL_ICON: {
		const uint8_t *b = (const uint8_t *)o->data;
		for (uint8_t p = 0; p < (h + 7) / 8; p++)
			for (uint8_t i = 0; i < w; i++) colbits(x + i, y + p * 8, zll_rd(b + p * w + i), XOR);
		break;
	}
	case ZLL_GAUGE: {
		int16_t r = w / 2, cx = x + r, cy = y + r;
		for (uint8_t i = 0; i < 12; i++) {
			int16_t ax = (int8_t)zll_rd(&arc_tab[i][0]), ay = (int8_t)zll_rd(&arc_tab[i][1]);
			int16_t bx = (int8_t)zll_rd(&arc_tab[i + 1][0]), by = (int8_t)zll_rd(&arc_tab[i + 1][1]);
			line(cx + ax * r / 64, cy + ay * r / 64, cx + bx * r / 64, cy + by * r / 64);
			int16_t r2 = r - (i % 3 ? 2 : 4);              /* ticks */
			line(cx + ax * r / 64, cy + ay * r / 64, cx + ax * r2 / 64, cy + ay * r2 / 64);
		}
		/* needle: angle by value, step 15 degrees, then blend between two table points */
		int32_t t = (int32_t)(o->val - o->min) * 12 * 16 / span(o);
		if (t < 0) t = 0;
		if (t > 12 * 16) t = 12 * 16;
		uint8_t i = (uint8_t)(t / 16), fr = (uint8_t)(t % 16);
		if (i >= 12) { i = 11; fr = 16; }
		int16_t nx = ((int8_t)zll_rd(&arc_tab[i][0]) * (16 - fr) + (int8_t)zll_rd(&arc_tab[i + 1][0]) * fr) / 16;
		int16_t ny = ((int8_t)zll_rd(&arc_tab[i][1]) * (16 - fr) + (int8_t)zll_rd(&arc_tab[i + 1][1]) * fr) / 16;
		line(cx, cy, cx + nx * (r - 5) / 64, cy + ny * (r - 5) / 64);
		rect(cx - 1, cy - 1, 3, 3, SET);
		fmt(nb, o->val, 0);
		text(cx - text_w(nb, false, 0) / 2, cy + 3, nb, false, 0, SET, 1);
		break;
	}
	case ZLL_SPARK: {
		const uint8_t *v = (const uint8_t *)o->data;
		for (int16_t i = 1; i < w; i++) line(x + i - 1, y + h - 1 - v[i - 1], x + i, y + h - 1 - v[i]);
		break;
	}
	case ZLL_FRAME:
		box(x, y + 3, w, h - 3, SET);
		if (o->text) { int16_t tw = text_w(o->text, pgm, 0); rect(x + 4, y, tw + 4, 8, CLR); text(x + 6, y, o->text, pgm, 0, SET, 1); }
		break;
	case ZLL_SEPARATOR:
		for (int16_t i = x; i < x + w; i += 2) px(i, y, SET);
		break;
	case ZLL_BATTERY: {
		box(x, y, 14, 7, XOR);
		rect(x + 14, y + 2, 2, 3, XOR);
		rect(x + 2, y + 2, (int16_t)(10 * (o->val < 0 ? 0 : o->val > 100 ? 100 : o->val) / 100), 3, XOR);
		break;
	}
	case ZLL_SIGNAL:
		for (int16_t i = 0; i < 4; i++) {
			if (i < o->val) rect(x + i * 3, y + 6 - i * 2, 2, 2 + i * 2, XOR);
			else px(x + i * 3, y + 7, XOR);
		}
		break;
	case ZLL_SPINNER: {
		static const int8_t dots[8][2] ZLL_PROGMEM = { { 3, 0 }, { 5, 1 }, { 6, 3 }, { 5, 5 }, { 3, 6 }, { 1, 5 }, { 0, 3 }, { 1, 1 } };
		for (uint8_t i = 0; i < 8; i++) {
			int16_t dxp = x + (int8_t)zll_rd(&dots[i][0]), dyp = y + (int8_t)zll_rd(&dots[i][1]);
			uint8_t age = (uint8_t)((spin - i) & 7);
			if (age < 3) rect(dxp, dyp, age == 0 ? 2 : 1, age == 0 ? 2 : 1, SET);
			else if (age < 5) px(dxp, dyp, SET);
		}
		break;
	}
	case ZLL_PROGRESS_TEXT: {
		int16_t pct = o->val < 0 ? 0 : o->val > 100 ? 100 : o->val, bw = w - 26;
		box(x, y, bw, 8, SET);
		rect(x + 2, y + 2, (int16_t)((int32_t)(bw - 4) * pct / 100), 4, SET);
		char *e = fmt(nb, pct, 0); e += strlen(e); e[0] = '%'; e[1] = 0;
		text(x + w - text_w(nb, false, 0), y, nb, false, 0, SET, 1);
		break;
	}
	}
}

/* ------------------------------------------------------------ dirty pages and render */

void zll_invalidate(zll_obj *o)
{
	if (!D) return;
	int16_t m = (o->flags & ZLL_FOCUSABLE) ? 1 : 0;           /* focus marks may reach 1 px out */
	int16_t y0 = o->y - m, y1 = o->y + o->h - 1 + m;
	if (y0 < 0) y0 = 0;
	if (y1 >= D->h) y1 = D->h - 1;
	for (int16_t p = y0 / 8; p <= y1 / 8; p++) dirty |= (uint8_t)(1 << p);
	int16_t a = o->x > 0 ? o->x - 1 : 0, b = o->x + o->w + 1;
	if (b > D->w) b = D->w;
	if (a < dx0) dx0 = (uint8_t)a;
	if (b > dx1) dx1 = (uint8_t)b;
}

static void all_dirty(void) { dirty = 0xFF; dx0 = 0; dx1 = D->w; }

void zll_render(void)
{
	if (!D || !dirty || dx1 <= dx0) { dirty = 0; return; }
	cx0 = dx0; cx1 = dx1;
	for (pg = 0; pg < D->h / 8; pg++) {
		if (!(dirty & (1 << pg))) continue;
		memset(pb + cx0, 0, (size_t)(cx1 - cx0));
		for (zll_obj *o = S ? S->first : NULL; o; o = o->next)
			if (!(o->flags & ZLL_HIDDEN) && o->y < (pg + 1) * 8 && o->y + o->h > pg * 8 && o->x < cx1 && o->x + o->w + 1 > cx0) draw(o);
		D->send(D, pg, cx0, cx1, pb + cx0);
		sent++;
	}
	dirty = 0; dx0 = 255; dx1 = 0;
}

uint16_t zll_pages_sent(void) { return sent; }

void zll_init(zll_display *d) { D = d; S = NULL; focus = NULL; sent = 0; dirty = 0; dx0 = 255; dx1 = 0; }

void zll_add(zll_screen *s, zll_obj *o)
{
	o->next = NULL;
	zll_obj **pp = &s->first;
	while (*pp) pp = &(*pp)->next;
	*pp = o;
	if (s == S) zll_invalidate(o);
}

void zll_show(zll_screen *s)
{
	if (focus) focus->flags &= (uint8_t)~ZLL_FOCUSED;
	focus = NULL;
	S = s;
	for (zll_obj *o = s->first; o; o = o->next)
		if ((o->flags & (ZLL_FOCUSABLE | ZLL_HIDDEN)) == ZLL_FOCUSABLE) { zll_focus(o); break; }
	all_dirty();
	zll_render();
}

/* ------------------------------------------------------------ setters */

void zll_set_value(zll_obj *o, int16_t v)
{
	if (o->type != ZLL_NUMBER && o->type != ZLL_BIGNUM && o->type != ZLL_BATTERY && o->type != ZLL_SIGNAL && o->type != ZLL_PROGRESS_TEXT) {
		if (v < o->min) v = o->min;
		if (v > o->max) v = o->max;
	}
	if (o->val == v) return;
	o->val = v;
	zll_invalidate(o);
}
void zll_set_text(zll_obj *o, const char *t, uint8_t pgm) { o->text = t; o->flags = (uint8_t)((o->flags & ~ZLL_PGM) | (pgm ? ZLL_PGM : 0)); zll_invalidate(o); }
void zll_set_checked(zll_obj *o, bool on) { o->flags = (uint8_t)(on ? o->flags | ZLL_CHECKED : o->flags & ~ZLL_CHECKED); zll_invalidate(o); }
void zll_set_hidden(zll_obj *o, bool h) { zll_invalidate(o); o->flags = (uint8_t)(h ? o->flags | ZLL_HIDDEN : o->flags & ~ZLL_HIDDEN); }
void zll_spark_push(zll_obj *o, uint8_t v)
{
	uint8_t *d = (uint8_t *)(uintptr_t)o->data;
	memmove(d, d + 1, o->w - 1u);
	d[o->w - 1] = v >= o->h ? (uint8_t)(o->h - 1) : v;
	zll_invalidate(o);
}
void zll_focus(zll_obj *o)
{
	if (focus) { focus->flags &= (uint8_t)~ZLL_FOCUSED; zll_invalidate(focus); }
	focus = o;
	if (o) { o->flags |= ZLL_FOCUSED; zll_invalidate(o); }
}

/* ------------------------------------------------------------ makers */

static void init(zll_obj *o, uint8_t type, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *t, uint8_t flags)
{
	memset(o, 0, sizeof *o);
	o->type = type; o->x = x; o->y = y; o->w = w; o->h = h; o->text = t; o->flags = flags;
}
void zll_label(zll_obj *o, uint8_t x, uint8_t y, const char *t, uint8_t fl) { init(o, ZLL_LABEL, x, y, text_w(t, fl & ZLL_PGM, 0), 8, t, fl); if (fl & (ZLL_INVERT | ZLL_CENTER | ZLL_RIGHT)) { o->w = (uint8_t)(128 - x); o->h = 9; } }
void zll_button(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *t, uint8_t fl, zll_cb cb)
{ init(o, ZLL_BUTTON, x, y, w ? w : (uint8_t)(text_w(t, fl & ZLL_PGM, 0) + 8), 11, t, fl | ZLL_FOCUSABLE); o->cb = cb; }
static void toggle_like(zll_obj *o, uint8_t type, uint8_t x, uint8_t y, const char *t, uint8_t fl, bool on, zll_cb cb)
{
	uint8_t tw = text_w(t, fl & ZLL_PGM, 0);
	init(o, type, x, y, type == ZLL_TOGGLE ? (uint8_t)(128 - x) : (uint8_t)(tw + 12), 9, t, fl | ZLL_FOCUSABLE | (on ? ZLL_CHECKED : 0));
	o->cb = cb;
}
void zll_check(zll_obj *o, uint8_t x, uint8_t y, const char *t, uint8_t fl, bool on, zll_cb cb) { toggle_like(o, ZLL_CHECK, x, y, t, fl, on, cb); }
void zll_toggle(zll_obj *o, uint8_t x, uint8_t y, const char *t, uint8_t fl, bool on, zll_cb cb) { toggle_like(o, ZLL_TOGGLE, x, y, t, fl, on, cb); }
void zll_radio(zll_obj *o, uint8_t x, uint8_t y, const char *t, uint8_t fl, bool on, zll_cb cb) { toggle_like(o, ZLL_RADIO, x, y, t, fl, on, cb); }
void zll_bar(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, int16_t mn, int16_t mx, int16_t v) { init(o, ZLL_BAR, x, y, w, h ? h : 7, NULL, 0); o->min = mn; o->max = mx; o->val = v; }
void zll_slider(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, int16_t mn, int16_t mx, int16_t v, zll_cb cb)
{ init(o, ZLL_SLIDER, x, y, w, 8, NULL, ZLL_FOCUSABLE); o->min = mn; o->max = mx; o->val = v; o->cb = cb; }
void zll_number(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *t, uint8_t fl, int16_t v, uint8_t dec, const char *unit)
{ init(o, ZLL_NUMBER, x, y, w ? w : (uint8_t)(128 - x), 8, t, fl); o->val = v; o->min = dec; o->data = unit; }
void zll_bignum(zll_obj *o, uint8_t x, uint8_t y, uint8_t sc, int16_t v, uint8_t dec)
{ init(o, ZLL_BIGNUM, x, y, (uint8_t)(128 - x), (uint8_t)(7 * sc), NULL, 0); o->val = v; o->min = dec; o->max = sc ? sc : 2; }
void zll_list(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *items, uint8_t fl, zll_cb cb)
{
	init(o, ZLL_LIST, x, y, w, h, items, fl | ZLL_FOCUSABLE);
	int16_t n = 1;
	for (const char *s = items; tc(s, fl & ZLL_PGM); s++) if (tc(s, fl & ZLL_PGM) == '\n') n++;
	o->max = n; o->cb = cb;
}
void zll_icon(zll_obj *o, uint8_t x, uint8_t y, const uint8_t *bmp, uint8_t w, uint8_t h) { init(o, ZLL_ICON, x, y, w, h, NULL, 0); o->data = bmp; }
void zll_gauge(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, int16_t mn, int16_t mx, int16_t v) { init(o, ZLL_GAUGE, x, y, w, (uint8_t)(w / 2 + 12), NULL, 0); o->min = mn; o->max = mx; o->val = v; }
void zll_spark(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t *v) { init(o, ZLL_SPARK, x, y, w, h, NULL, 0); o->data = v; }
void zll_frame(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *t, uint8_t fl) { init(o, ZLL_FRAME, x, y, w, h, t, fl); }
void zll_separator(zll_obj *o, uint8_t y) { init(o, ZLL_SEPARATOR, 0, y, 128, 1, NULL, 0); }
void zll_battery(zll_obj *o, uint8_t x, uint8_t y, int16_t pct) { init(o, ZLL_BATTERY, x, y, 16, 7, NULL, 0); o->val = pct; }
void zll_signal(zll_obj *o, uint8_t x, uint8_t y, int16_t bars) { init(o, ZLL_SIGNAL, x, y, 11, 8, NULL, 0); o->val = bars; }
void zll_spinner(zll_obj *o, uint8_t x, uint8_t y) { init(o, ZLL_SPINNER, x, y, 7, 7, NULL, 0); }
void zll_progress_text(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, int16_t pct) { init(o, ZLL_PROGRESS_TEXT, x, y, w, 8, NULL, 0); o->val = pct; }

/* ------------------------------------------------------------ input */

static zll_obj *next_focus(zll_obj *from, bool back)
{
	zll_obj *list[24]; uint8_t n = 0, cur = 0;
	for (zll_obj *o = S ? S->first : NULL; o && n < 24; o = o->next)
		if ((o->flags & (ZLL_FOCUSABLE | ZLL_HIDDEN)) == ZLL_FOCUSABLE) { if (o == from) cur = n; list[n++] = o; }
	if (!n) return NULL;
	if (!from) return list[0];
	return list[back ? (cur + n - 1) % n : (cur + 1) % n];
}

void zll_key(uint8_t k)
{
	zll_obj *f = focus;
	if (!f) { zll_focus(next_focus(NULL, false)); zll_render(); return; }
	if (f->type == ZLL_LIST && (k == ZLL_KEY_UP || k == ZLL_KEY_DOWN)) {
		int16_t v = f->val + (k == ZLL_KEY_DOWN ? 1 : -1);
		if (v >= 0 && v < f->max) {
			f->val = v;
			uint8_t rows = (uint8_t)(f->h / 10);
			if (v < f->min) f->min = v;
			if (v >= f->min + rows) f->min = (int16_t)(v - rows + 1);
			zll_invalidate(f);
			if (f->cb) f->cb(f, ZLL_EV_CHANGE);
			zll_render();
			return;
		}
	}
	if (f->type == ZLL_SLIDER && (k == ZLL_KEY_LEFT || k == ZLL_KEY_RIGHT)) {
		int16_t st = span(f) / 20 ? span(f) / 20 : 1, v = f->val + (k == ZLL_KEY_RIGHT ? st : -st);
		if (v < f->min) v = f->min;
		if (v > f->max) v = f->max;
		if (v != f->val) { f->val = v; zll_invalidate(f); if (f->cb) f->cb(f, ZLL_EV_CHANGE); }
	} else if (k == ZLL_KEY_UP || k == ZLL_KEY_DOWN || k == ZLL_KEY_LEFT || k == ZLL_KEY_RIGHT) {
		zll_focus(next_focus(f, k == ZLL_KEY_UP || k == ZLL_KEY_LEFT));
	} else if (k == ZLL_KEY_OK) {
		if (f->type == ZLL_CHECK || f->type == ZLL_TOGGLE) {
			f->flags ^= ZLL_CHECKED; zll_invalidate(f);
			if (f->cb) f->cb(f, ZLL_EV_CHANGE);
		} else if (f->type == ZLL_RADIO) {
			for (zll_obj *o = S->first; o; o = o->next)
				if (o->type == ZLL_RADIO && (o->flags & ZLL_CHECKED)) { o->flags &= (uint8_t)~ZLL_CHECKED; zll_invalidate(o); }
			f->flags |= ZLL_CHECKED; zll_invalidate(f);
			if (f->cb) f->cb(f, ZLL_EV_CHANGE);
		} else if (f->cb) f->cb(f, ZLL_EV_CLICK);
	} else if (k == ZLL_KEY_BACK && f->cb) {
		f->cb(f, 0);                                   /* ev 0 = back */
	}
	zll_render();
}

void zll_tick(uint32_t now)
{
	if (now - last_spin >= 100) {
		last_spin = now;
		bool any = false;
		for (zll_obj *o = S ? S->first : NULL; o; o = o->next)
			if (o->type == ZLL_SPINNER && !(o->flags & ZLL_HIDDEN)) { zll_invalidate(o); any = true; }
		if (any) spin++;
	}
	zll_render();
}

/* ------------------------------------------------------------ SSD1306 / SH1106 */

static const uint8_t oled_init[] ZLL_PROGMEM = {
	0xAE,             /* display off */
	0xD5, 0x80,       /* clock */
	0xA8, 0x3F,       /* multiplex: rows - 1 (patched for 32) */
	0xD3, 0x00,       /* display offset */
	0x40,             /* start line 0 */
	0x8D, 0x14,       /* charge pump on (SSD1306) */
	0x20, 0x00,       /* horizontal addressing */
	0xA1, 0xC8,       /* flip so (0,0) is top left */
	0xDA, 0x12,       /* COM pins (patched for 32) */
	0x81, 0xCF,       /* contrast */
	0xD9, 0xF1,       /* pre-charge */
	0xDB, 0x40,       /* VCOMH */
	0xA4, 0xA6,       /* show RAM, not inverted */
	0xAF };           /* display on */

static void oled_cmds(zll_oled *o, const uint8_t *c, uint8_t n) { o->write(o->user, 0x00, c, n); }

static void oled_send(zll_display *d, uint8_t page, uint8_t x0, uint8_t x1, const uint8_t *px)
{
	zll_oled *o = (zll_oled *)d->user;
	if (o->sh1106) {
		uint8_t c = (uint8_t)(x0 + 2), cmd[3] = { (uint8_t)(0xB0 | page), (uint8_t)(c & 15), (uint8_t)(0x10 | (c >> 4)) };
		oled_cmds(o, cmd, 3);
	} else {
		uint8_t cmd[6] = { 0x21, x0, (uint8_t)(x1 - 1), 0x22, page, page };
		oled_cmds(o, cmd, 6);
	}
	uint8_t ch = o->chunk ? o->chunk : 30;
	for (uint8_t i = x0; i < x1; i += ch) {
		uint8_t n = (uint8_t)(x1 - i < ch ? x1 - i : ch);
		o->write(o->user, 0x40, px + (i - x0), n);
	}
}

void zll_oled_init(zll_oled *o, uint8_t w, uint8_t h)
{
	uint8_t c[sizeof oled_init];
	for (uint8_t i = 0; i < sizeof c; i++) c[i] = zll_rd(&oled_init[i]);
	if (h == 32) { c[4] = 0x1F; c[16] = 0x02; }
	oled_cmds(o, c, sizeof c);
	o->disp.w = w; o->disp.h = h; o->disp.send = oled_send; o->disp.user = o;
	/* clear the whole RAM once */
	uint8_t z[16];
	memset(z, 0, sizeof z);
	for (uint8_t p = 0; p < h / 8; p++) {
		if (o->sh1106) { uint8_t cmd[3] = { (uint8_t)(0xB0 | p), 0x00, 0x10 }; oled_cmds(o, cmd, 3); for (uint8_t i = 0; i < 132 / 16 + 1; i++) o->write(o->user, 0x40, z, 16); }
		else { uint8_t cmd[6] = { 0x21, 0, (uint8_t)(w - 1), 0x22, p, p }; oled_cmds(o, cmd, 6); for (uint8_t i = 0; i < w / 16; i++) o->write(o->user, 0x40, z, 16); }
	}
}

void zll_oled_contrast(zll_oled *o, uint8_t v) { uint8_t c[2] = { 0x81, v }; oled_cmds(o, c, 2); }
