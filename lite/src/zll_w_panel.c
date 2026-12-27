/* zll_w_panel.c: zerolag-ui-lite panel widgets: icon bar, on / off tile.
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
