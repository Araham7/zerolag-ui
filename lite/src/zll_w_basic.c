/* zll_w_basic.c: zerolag-ui-lite basic widgets: label, marquee, button, check box, toggle,
 * radio, icon, symbol, frame, separator, bar, slider, number, big number, progress text,
 * battery, signal, spinner, list, sparkline. Each maker links only its own fn. */
#include "zll_int.h"

/* ------------------------------------------------------------ label, marquee */

static uint8_t label_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	bool pgm = o->flags & ZLL_PGM;
	int16_t x = o->x, y = o->y, w = o->w, h = o->h, tw = text_w(o->text, pgm, 0);
	int16_t tx = (o->flags & ZLL_CENTER) ? x + (w - tw) / 2 : (o->flags & ZLL_RIGHT) ? x + w - tw : x;
	if (o->flags & ZLL_INVERT) { rect(x, y, w, h, SET); txt(tx, y + (h - 7) / 2, o->text, pgm, 0, CLR, 1); }
	else txt(tx, y + (h - 7) / 2, o->text, pgm, 0, SET, 1);
	return 0;
}
void zll_label(zll_obj *o, uint8_t x, uint8_t y, const char *t, uint8_t fl)
{
	zll__init(o, ZLL_LABEL, x, y, text_w(t, fl & ZLL_PGM, 0), 8, t, fl, label_fn);
	if (fl & (ZLL_INVERT | ZLL_CENTER | ZLL_RIGHT)) { o->w = (uint8_t)(128 - x); o->h = 9; }
}

static uint8_t marquee_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	bool pgm = o->flags & ZLL_PGM;
	int16_t tw = text_w(o->text, pgm, 0);
	if (op == ZLL_OP_TICK) {
		if (tw <= o->w) return 0;
		o->val += 2;
		if (o->val >= tw + 24) o->val = 0;
		zll_invalidate(o);
		return 1;
	}
	if (op != ZLL_OP_DRAW) return 0;
	uint8_t s0, s1;
	zll__clip(o->x, o->x + o->w, &s0, &s1);
	uint8_t mode = (o->flags & ZLL_INVERT) ? CLR : SET;
	if (o->flags & ZLL_INVERT) rect(o->x, o->y, o->w, o->h, SET);
	if (tw <= o->w) txt(o->x, o->y + 1, o->text, pgm, 0, mode, 1);
	else { txt(o->x - o->val, o->y + 1, o->text, pgm, 0, mode, 1); txt(o->x - o->val + tw + 24, o->y + 1, o->text, pgm, 0, mode, 1); }
	return 0;
}
void zll_marquee(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *t, uint8_t fl) { zll__init(o, ZLL_MARQUEE, x, y, w, 9, t, fl, marquee_fn); }

/* ------------------------------------------------------------ button, check, toggle, radio */

static uint8_t button_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	bool pgm = o->flags & ZLL_PGM, f = o->flags & ZLL_FOCUSED;
	int16_t x = o->x, y = o->y, w = o->w, h = o->h, tw = text_w(o->text, pgm, 0);
	if (f) { rect(x + 1, y, w - 2, h, SET); rect(x, y + 1, 1, h - 2, SET); rect(x + w - 1, y + 1, 1, h - 2, SET); }
	else box(x, y, w, h, SET);
	txt(x + (w - tw) / 2, y + (h - 7) / 2, o->text, pgm, 0, f ? CLR : SET, 1);
	return 0;
}
void zll_button(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *t, uint8_t fl, zll_cb cb)
{ zll__init(o, ZLL_BUTTON, x, y, w ? w : (uint8_t)(text_w(t, fl & ZLL_PGM, 0) + 8), 11, t, fl | ZLL_FOCUSABLE, button_fn); o->cb = cb; }

static uint8_t check_fn(zll_obj *o, uint8_t op, uint8_t k)
{
	if (op == ZLL_OP_KEY) {
		if (k != ZLL_KEY_OK) return 0;
		if (o->type == ZLL_RADIO) {
			for (zll_obj *r = zll__S->first; r; r = r->next)
				if (r->type == ZLL_RADIO && r != o && (r->flags & ZLL_CHECKED)) { r->flags &= (uint8_t)~ZLL_CHECKED; zll_invalidate(r); }
			o->flags |= ZLL_CHECKED;
		} else o->flags ^= ZLL_CHECKED;
		zll__changed(o);
		return 1;
	}
	if (op != ZLL_OP_DRAW) return 0;
	bool pgm = o->flags & ZLL_PGM, on = o->flags & ZLL_CHECKED;
	int16_t x = o->x, y = o->y, ty = y + (o->h - 7) / 2;
	if (o->type == ZLL_TOGGLE) {
		txt(x + 1, ty, o->text, pgm, 0, SET, 1);
		int16_t sx = x + o->w - 15;
		box(sx, ty, 15, 7, SET);
		rect(on ? sx + 8 : sx + 2, ty + 2, 5, 3, SET);
		if (on) rect(sx + 2, ty + 3, 5, 1, SET);
	} else {
		if (o->type == ZLL_CHECK) { box(x + 1, ty, 7, 7, SET); if (on) rect(x + 3, ty + 2, 3, 3, SET); }
		else { zll__circle(x + 4, ty + 3, 3, SET, false); if (on) zll__circle(x + 4, ty + 3, 1, SET, true); }
		txt(x + 11, ty, o->text, pgm, 0, SET, 1);
	}
	if (o->flags & ZLL_FOCUSED) rect(x, y, o->w, o->h, XOR);
	return 0;
}
static void toggle_like(zll_obj *o, uint8_t type, uint8_t x, uint8_t y, const char *t, uint8_t fl, bool on, zll_cb cb)
{
	uint8_t tw = text_w(t, fl & ZLL_PGM, 0);
	zll__init(o, type, x, y, type == ZLL_TOGGLE ? (uint8_t)(128 - x) : (uint8_t)(tw + 12), 9, t, fl | ZLL_FOCUSABLE | (on ? ZLL_CHECKED : 0), check_fn);
	o->cb = cb;
}
void zll_check(zll_obj *o, uint8_t x, uint8_t y, const char *t, uint8_t fl, bool on, zll_cb cb) { toggle_like(o, ZLL_CHECK, x, y, t, fl, on, cb); }
void zll_toggle(zll_obj *o, uint8_t x, uint8_t y, const char *t, uint8_t fl, bool on, zll_cb cb) { toggle_like(o, ZLL_TOGGLE, x, y, t, fl, on, cb); }
void zll_radio(zll_obj *o, uint8_t x, uint8_t y, const char *t, uint8_t fl, bool on, zll_cb cb) { toggle_like(o, ZLL_RADIO, x, y, t, fl, on, cb); }

/* ------------------------------------------------------------ icon, symbol, frame, separator */

static uint8_t icon_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	const uint8_t *b = (const uint8_t *)o->data;
	for (uint8_t p = 0; p < (o->h + 7) / 8; p++)
		for (uint8_t i = 0; i < o->w; i++) zll__colbits(o->x + i, o->y + p * 8, zll_rd(b + p * o->w + i), XOR);
	return 0;
}
void zll_icon(zll_obj *o, uint8_t x, uint8_t y, const uint8_t *bmp, uint8_t w, uint8_t h) { zll__init(o, ZLL_ICON, x, y, w, h, NULL, 0, icon_fn); o->data = bmp; }

static uint8_t bigicon_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	const uint8_t *b = (const uint8_t *)o->data;
	uint8_t sc = (uint8_t)o->val, bw = (uint8_t)(o->w / sc), bh = (uint8_t)(o->h / sc);
	int16_t top = zll__pg * 8 - o->y, r0 = top / sc, r1 = (top + 8 + sc - 1) / sc;   /* source rows on this page */
	if (r0 < 0) r0 = 0;
	if (r1 > bh) r1 = bh;
	for (int16_t r = r0; r < r1; r++)
		for (uint8_t i = 0; i < bw; i++)
			if (zll_rd(b + (r / 8) * bw + i) & (1 << (r % 8))) rect(o->x + i * sc, o->y + r * sc, sc, sc, XOR);
	return 0;
}
void zll_icon_big(zll_obj *o, uint8_t x, uint8_t y, const uint8_t *bmp, uint8_t w, uint8_t h, uint8_t sc)
{
	if (!sc) sc = 1;
	zll__init(o, ZLL_BIGICON, x, y, (uint8_t)(w * sc), (uint8_t)(h * sc), NULL, 0, bigicon_fn);
	o->data = bmp; o->val = sc;
}

extern const uint8_t zll_icons8[ZLL_SYM_COUNT][8] ZLL_PROGMEM;
static uint8_t symbol_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW || o->val < 0 || o->val >= ZLL_SYM_COUNT) return 0;
	for (uint8_t i = 0; i < 8; i++) zll__colbits(o->x + i, o->y, zll_rd(&zll_icons8[o->val][i]), XOR);
	return 0;
}
void zll_symbol(zll_obj *o, uint8_t x, uint8_t y, uint8_t sym) { zll__init(o, ZLL_SYMBOL, x, y, 8, 8, NULL, 0, symbol_fn); o->val = sym; }

static uint8_t frame_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	bool pgm = o->flags & ZLL_PGM;
	box(o->x, o->y + 3, o->w, o->h - 3, SET);
	if (o->text) { int16_t tw = text_w(o->text, pgm, 0); rect(o->x + 4, o->y, tw + 4, 8, CLR); txt(o->x + 6, o->y, o->text, pgm, 0, SET, 1); }
	return 0;
}
void zll_frame(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *t, uint8_t fl) { zll__init(o, ZLL_FRAME, x, y, w, h, t, fl, frame_fn); }

static uint8_t sep_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op == ZLL_OP_DRAW) for (int16_t i = o->x; i < o->x + o->w; i += 2) px(i, o->y, SET);
	return 0;
}
void zll_separator(zll_obj *o, uint8_t y) { zll__init(o, ZLL_SEPARATOR, 0, y, 128, 1, NULL, 0, sep_fn); }

/* ------------------------------------------------------------ bar, slider, numbers */

static uint8_t bar_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	int16_t x = o->x, y = o->y, w = o->w, h = o->h;
	box(x, y, w, h, SET);
	if (h > w) {                                   /* vertical: fills from the bottom */
		int16_t f = (int16_t)((int32_t)(h - 4) * (o->val - o->min) / zll__span(o));
		rect(x + 2, y + h - 2 - f, w - 4, f, SET);
	} else rect(x + 2, y + 2, (int16_t)((int32_t)(w - 4) * (o->val - o->min) / zll__span(o)), h - 4, SET);
	return 0;
}
void zll_bar(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, int16_t mn, int16_t mx, int16_t v)
{ zll__init(o, ZLL_BAR, x, y, w, h ? h : 7, NULL, 0, bar_fn); o->min = mn; o->max = mx; o->val = v; }

static uint8_t slider_fn(zll_obj *o, uint8_t op, uint8_t k)
{
	if (op == ZLL_OP_KEY) {
		if (k != ZLL_KEY_LEFT && k != ZLL_KEY_RIGHT) return 0;
		int16_t st = zll__span(o) / 20 ? zll__span(o) / 20 : 1, v = o->val + (k == ZLL_KEY_RIGHT ? st : -st);
		if (v < o->min) v = o->min;
		if (v > o->max) v = o->max;
		if (v != o->val) { o->val = v; zll__changed(o); }
		return 1;
	}
	if (op != ZLL_OP_DRAW) return 0;
	int16_t x = o->x, y = o->y, w = o->w;
	int16_t kx = x + 2 + (int16_t)((int32_t)(w - 7) * (o->val - o->min) / zll__span(o));
	rect(x + 1, y + 3, kx - x - 1, 2, SET);
	for (int16_t i = kx + 4; i < x + w - 1; i += 2) px(i, y + 3, SET);
	if (o->flags & ZLL_FOCUSED) rect(kx, y, 4, 8, SET); else box(kx, y, 4, 8, SET);
	return 0;
}
void zll_slider(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, int16_t mn, int16_t mx, int16_t v, zll_cb cb)
{ zll__init(o, ZLL_SLIDER, x, y, w, 8, NULL, ZLL_FOCUSABLE, slider_fn); o->min = mn; o->max = mx; o->val = v; o->cb = cb; }

static uint8_t number_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	char nb[10];
	int16_t x = o->x, y = o->y, w = o->w;
	txt(x, y, o->text, o->flags & ZLL_PGM, 0, SET, 1);
	zll__fmt(nb, o->val, (uint8_t)o->min);
	uint8_t uw = o->data ? text_w((const char *)o->data, false, 0) + 2 : 0;
	int16_t vw = text_w(nb, false, 0);
	txt(x + w - vw - uw, y, nb, false, 0, SET, 1);
	if (o->data) txt(x + w - uw + 2, y, (const char *)o->data, false, 0, SET, 1);
	if (o->flags & ZLL_FOCUSED) rect(x, y - 1, w, 9, XOR);
	return 0;
}
void zll_number(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *t, uint8_t fl, int16_t v, uint8_t dec, const char *unit)
{ zll__init(o, ZLL_NUMBER, x, y, w ? w : (uint8_t)(128 - x), 8, t, fl, number_fn); o->val = v; o->min = dec; o->data = unit; }

static uint8_t bignum_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	char nb[10];
	if (op == ZLL_OP_DRAW) txt(o->x, o->y, zll__fmt(nb, o->val, (uint8_t)o->min), false, 0, SET, (uint8_t)o->max);
	return 0;
}
void zll_bignum(zll_obj *o, uint8_t x, uint8_t y, uint8_t sc, int16_t v, uint8_t dec)
{ zll__init(o, ZLL_BIGNUM, x, y, (uint8_t)(128 - x), (uint8_t)(7 * (sc ? sc : 2)), NULL, 0, bignum_fn); o->val = v; o->min = dec; o->max = sc ? sc : 2; }

static uint8_t ptext_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	char nb[10];
	int16_t pct = o->val < 0 ? 0 : o->val > 100 ? 100 : o->val, bw = o->w - 26;
	box(o->x, o->y, bw, 8, SET);
	rect(o->x + 2, o->y + 2, (int16_t)((int32_t)(bw - 4) * pct / 100), 4, SET);
	char *e = zll__fmt(nb, pct, 0); e += strlen(e); e[0] = '%'; e[1] = 0;
	txt(o->x + o->w - text_w(nb, false, 0), o->y, nb, false, 0, SET, 1);
	return 0;
}
void zll_progress_text(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, int16_t pct) { zll__init(o, ZLL_PROGRESS_TEXT, x, y, w, 8, NULL, 0, ptext_fn); o->val = pct; }

/* ------------------------------------------------------------ battery, signal, spinner */

static uint8_t battery_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	box(o->x, o->y, 14, 7, XOR);
	rect(o->x + 14, o->y + 2, 2, 3, XOR);
	rect(o->x + 2, o->y + 2, (int16_t)(10 * (o->val < 0 ? 0 : o->val > 100 ? 100 : o->val) / 100), 3, XOR);
	return 0;
}
void zll_battery(zll_obj *o, uint8_t x, uint8_t y, int16_t pct) { zll__init(o, ZLL_BATTERY, x, y, 16, 7, NULL, 0, battery_fn); o->val = pct; }

static uint8_t signal_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	for (int16_t i = 0; i < 4; i++) {
		if (i < o->val) rect(o->x + i * 3, o->y + 6 - i * 2, 2, 2 + i * 2, XOR);
		else px(o->x + i * 3, o->y + 7, XOR);
	}
	return 0;
}
void zll_signal(zll_obj *o, uint8_t x, uint8_t y, int16_t bars) { zll__init(o, ZLL_SIGNAL, x, y, 11, 8, NULL, 0, signal_fn); o->val = bars; }

static const int8_t spin_dots[8][2] ZLL_PROGMEM = { { 3, 0 }, { 5, 1 }, { 6, 3 }, { 5, 5 }, { 3, 6 }, { 1, 5 }, { 0, 3 }, { 1, 1 } };
static uint8_t spinner_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op == ZLL_OP_TICK) { o->val++; zll_invalidate(o); return 1; }
	if (op != ZLL_OP_DRAW) return 0;
	for (uint8_t i = 0; i < 8; i++) {
		int16_t dxp = o->x + (int8_t)zll_rd(&spin_dots[i][0]), dyp = o->y + (int8_t)zll_rd(&spin_dots[i][1]);
		uint8_t age = (uint8_t)((o->val - i) & 7);
		if (age < 3) rect(dxp, dyp, age == 0 ? 2 : 1, age == 0 ? 2 : 1, SET);
		else if (age < 5) px(dxp, dyp, SET);
	}
	return 0;
}
void zll_spinner(zll_obj *o, uint8_t x, uint8_t y) { zll__init(o, ZLL_SPINNER, x, y, 7, 7, NULL, 0, spinner_fn); }

/* ------------------------------------------------------------ list */

static uint8_t list_fn(zll_obj *o, uint8_t op, uint8_t k)
{
	bool pgm = o->flags & ZLL_PGM;
	uint8_t rows = (uint8_t)(o->h / 10), n = (uint8_t)o->max;
	if (op == ZLL_OP_KEY) {
		if (k != ZLL_KEY_UP && k != ZLL_KEY_DOWN) return 0;
		int16_t v = o->val + (k == ZLL_KEY_DOWN ? 1 : -1);
		if (v < 0 || v >= n) return 0;                 /* at the end: the focus moves on */
		o->val = v;
		if (v < o->min) o->min = v;
		if (v >= o->min + rows) o->min = (int16_t)(v - rows + 1);
		zll__changed(o);
		return 1;
	}
	if (op != ZLL_OP_DRAW) return 0;
	int16_t x = o->x, y = o->y, w = o->w, h = o->h;
	bool f = o->flags & ZLL_FOCUSED, bar = n > rows;
	const char *s = zll__item(o->text, pgm, (uint8_t)o->min);
	for (uint8_t i = (uint8_t)o->min; i < n && i < o->min + rows && s; i++) {
		int16_t ry = y + (i - o->min) * 10;
		bool sel = i == o->val;
		if (sel && f) rect(x, ry, w - (bar ? 3 : 0), 10, SET);
		else if (sel) box(x, ry, w - (bar ? 3 : 0), 10, SET);
		txt(x + 3, ry + 2, s, pgm, '\n', sel && f ? CLR : SET, 1);
		s = zll__item(s, pgm, 1);
	}
	if (bar) {
		int16_t bh = h * rows / n, by = y + (h - bh) * o->min / (n - rows);
		for (int16_t i = y; i < y + h; i += 2) px(x + w - 1, i, SET);
		rect(x + w - 2, by, 2, bh, SET);
	}
	return 0;
}
void zll_list(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *items, uint8_t fl, zll_cb cb)
{
	zll__init(o, ZLL_LIST, x, y, w, h, items, fl | ZLL_FOCUSABLE, list_fn);
	o->max = zll__count(items, fl & ZLL_PGM, '\n'); o->cb = cb;
}

/* ------------------------------------------------------------ sparkline */

static uint8_t spark_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	const uint8_t *v = (const uint8_t *)o->data;
	for (int16_t i = 1; i < o->w; i++) line(o->x + i - 1, o->y + o->h - 1 - v[i - 1], o->x + i, o->y + o->h - 1 - v[i]);
	return 0;
}
void zll_spark(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t *v) { zll__init(o, ZLL_SPARK, x, y, w, h, NULL, 0, spark_fn); o->data = v; }
void zll_spark_push(zll_obj *o, uint8_t v)
{
	uint8_t *d = (uint8_t *)(uintptr_t)o->data;
	memmove(d, d + 1, o->w - 1u);
	d[o->w - 1] = v >= o->h ? (uint8_t)(o->h - 1) : v;
	zll_invalidate(o);
}
