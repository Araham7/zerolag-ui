/* zll_w_panel.c: zerolag-ui-lite panel widgets: icon bar, on / off tile, PIN entry, tank, log.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zll_int.h"

static void draw_icon(int16_t x, int16_t y, const uint8_t *b, uint8_t s)   /* s x s pixels, in flash */
{
	for (uint8_t p = 0; p < s / 8; p++)
		for (uint8_t i = 0; i < s; i++) zll__colbits(x + i, y + p * 8, zll_rd(b + p * s + i), XOR);
}

/* ------------------------------------------------------------ icon bar */

static uint8_t iconbar_fn(zll_obj *o, uint8_t op, uint8_t k)
{
	int16_t n = o->max;
	if (op == ZLL_OP_KEY) {
		if (k != ZLL_KEY_LEFT && k != ZLL_KEY_RIGHT) return 0;
		o->val = (int16_t)((o->val + (k == ZLL_KEY_RIGHT ? 1 : n - 1)) % n);
		zll__changed(o);
		return 1;
	}
	if (op != ZLL_OP_DRAW) return 0;
	const uint8_t *const *ic = (const uint8_t *const *)o->data;
	int16_t w = o->w / n;
	rect(o->x, o->y, o->w, 1, SET);
	for (int16_t i = 0; i < n; i++) {
		int16_t x = o->x + i * w, cx = x + w / 2;
		if (i == o->val) {
			rect(x + 1, o->y + 2, w - 2, 10, SET);
			if (o->flags & ZLL_FOCUSED) { txt(x + 2, o->y + 4, "\x81", false, 0, CLR, 1); txt(x + w - 7, o->y + 4, "\x82", false, 0, CLR, 1); }
		}
		draw_icon(cx - 4, o->y + 3, ic[i], 8);
	}
	return 0;
}
void zll_iconbar(zll_obj *o, uint8_t y, const uint8_t *const *icons, uint8_t n, zll_cb cb)
{
	zll__init(o, ZLL_ICONBAR, 0, y, 128, 12, NULL, ZLL_FOCUSABLE, iconbar_fn);
	o->data = icons; o->max = n ? n : 1; o->cb = cb;
}

/* ------------------------------------------------------------ on / off tile */

static uint8_t tile_fn(zll_obj *o, uint8_t op, uint8_t k)
{
	if (op == ZLL_OP_KEY) {
		if (k != ZLL_KEY_OK) return 0;
		o->flags ^= ZLL_CHECKED;
		zll__changed(o);
		return 1;
	}
	if (op != ZLL_OP_DRAW) return 0;
	bool on = o->flags & ZLL_CHECKED, pgm = o->flags & ZLL_PGM;
	int16_t cx = o->x + o->w / 2;
	if (on) rect(o->x + 1, o->y + 1, o->w - 2, o->h - 2, SET); else box(o->x + 1, o->y + 1, o->w - 2, o->h - 2, SET);
	draw_icon(cx - 8, o->y + 3, (const uint8_t *)o->data, 16);
	txt(cx - text_w(o->text, pgm, 0) / 2, o->y + 21, o->text, pgm, 0, on ? CLR : SET, 1);
	if (o->flags & ZLL_FOCUSED) rect(o->x + 3, o->y + o->h, o->w - 6, 2, SET);   /* a bar below: focus shows on both looks */
	return 0;
}
void zll_tile(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const uint8_t *icon16, const char *t, uint8_t fl, bool on, zll_cb cb)
{
	zll__init(o, ZLL_TILE, x, y, w, 31, t, (uint8_t)(fl | ZLL_FOCUSABLE | (on ? ZLL_CHECKED : 0)), tile_fn);
	o->data = icon16; o->cb = cb;
}

/* ------------------------------------------------------------ PIN entry */

/* val = digits taken so far; the one being turned is at buf[val]. */
static uint8_t pin_fn(zll_obj *o, uint8_t op, uint8_t k)
{
	char *b = (char *)o->data;
	bool ed = zll__edit == o;
	if (op == ZLL_OP_KEY) {
		if (!ed) {
			if (k != ZLL_KEY_OK) return 0;
			zll__edit = o; o->val = 0; b[0] = '0';
		} else if (k == ZLL_KEY_UP || k == ZLL_KEY_DOWN) {
			char *c = &b[o->val];
			*c = k == ZLL_KEY_UP ? (*c == '9' ? '0' : *c + 1) : (*c == '0' ? '9' : *c - 1);
		} else if (k == ZLL_KEY_OK) {
			if (++o->val < o->max) b[o->val] = '0';
			else { b[o->val] = 0; zll__edit = NULL; if (o->cb) o->cb(o, ZLL_EV_CLICK); }
		} else if (k != ZLL_KEY_RIGHT) {
			if (o->val) b[--o->val] = '0'; else zll__edit = NULL;
		}
		zll_invalidate(o);
		return 1;
	}
	if (op != ZLL_OP_DRAW) return 0;
	for (uint8_t i = 0; i < o->max; i++) {
		int16_t x = o->x + 2 + i * 14;
		box(x, o->y + 2, 12, 14, SET);
		if (i < o->val) rect(x + 4, o->y + 7, 4, 4, SET);
		else if (ed && i == o->val) {
			char s[2] = { b[i], 0 };
			rect(x + 1, o->y + 3, 10, 12, SET);
			txt(x + 4, o->y + 5, s, false, 0, CLR, 1);
		}
	}
	if (o->flags & ZLL_FOCUSED) rect(o->x + 2, o->y + 18, o->w - 4, 1, SET);
	return 0;
}
void zll_pin(zll_obj *o, uint8_t x, uint8_t y, char *buf, uint8_t digits, zll_cb cb)
{
	zll__init(o, ZLL_PIN, x, y, (uint8_t)(digits * 14 + 2), 19, NULL, ZLL_FOCUSABLE, pin_fn);
	o->data = buf; o->max = digits; o->cb = cb;
}

/* ------------------------------------------------------------ tank */

static uint8_t tank_fn(zll_obj *o, uint8_t op, uint8_t k)
{
	(void)k;
	int32_t v = (int32_t)o->val - o->min;
	int16_t in = o->h - 4, lv = (int16_t)(v * in / zll__span(o)), y = o->y + o->h - 2 - lv;
	if (op == ZLL_OP_TICK) {
		if (!(zll__ticks & 3) && lv > 0 && lv < in) zll_invalidate(o);
		return 0;
	}
	if (op != ZLL_OP_DRAW) return 0;
	box(o->x, o->y, o->w, o->h, SET);
	rect(o->x + 2, y, o->w - 4, lv, SET);
	if (lv > 0 && lv < in)
		for (uint8_t i = 0; i < o->w - 4; i++) if ((i + (zll__ticks >> 2)) & 4) px(o->x + 2 + i, y - 1, SET);
	char s[8];
	zll__fmt(s, (int16_t)(v * 100 / zll__span(o)), 0);
	uint8_t n = (uint8_t)strlen(s);
	s[n] = '%'; s[n + 1] = 0;
	txt(o->x + (o->w - text_w(s, false, 0)) / 2 + 1, o->y + o->h / 2 - 3, s, false, 0, XOR, 1);
	return 0;
}
void zll_tank(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, int16_t min, int16_t max, int16_t val)
{
	zll__init(o, ZLL_TANK, x, y, w, h, NULL, 0, tank_fn);
	o->min = min; o->max = max; o->val = val;
}

/* ------------------------------------------------------------ log */

static uint8_t log_fn(zll_obj *o, uint8_t op, uint8_t k)   /* min = columns, max = rows, oldest row first */
{
	(void)k;
	if (op != ZLL_OP_DRAW) return 0;
	const char *b = (const char *)o->data;
	for (int16_t i = 0; i < o->max * o->min; i++) {
		char s[2] = { b[i], 0 };
		if (s[0] > ' ') txt(o->x + i % o->min * 6, o->y + i / o->min * 8, s, false, 0, SET, 1);
	}
	return 0;
}
void zll_log(zll_obj *o, uint8_t x, uint8_t y, char *buf, uint8_t rows, uint8_t cols)
{
	zll__init(o, ZLL_LOG, x, y, (uint8_t)(cols * 6), (uint8_t)(rows * 8), NULL, 0, log_fn);
	o->data = buf; o->min = cols; o->max = rows;
	memset(buf, 0, (size_t)rows * cols);
}
void zll_log_add(zll_obj *o, const char *t, uint8_t pgm)
{
	char *b = (char *)o->data;
	uint8_t c = (uint8_t)o->min;
	uint16_t rest = (uint16_t)((o->max - 1) * c);
	memmove(b, b + c, rest);
	b += rest;
	memset(b, 0, c);
	for (char x; c-- && (x = tc(t++, pgm)); ) *b++ = x;
	zll_invalidate(o);
}
