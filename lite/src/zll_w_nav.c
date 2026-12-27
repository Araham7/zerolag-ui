/* zll_w_nav.c: zerolag-ui-lite choices, navigation and popups: spin box, roller, tabs, page
 * dots, stepper, scroll bar, message box, toast, alert banner, status bar. */
#include "zll_int.h"

/* ------------------------------------------------------------ spin box */

static uint8_t spinbox_fn(zll_obj *o, uint8_t op, uint8_t k)
{
	int16_t step = (int16_t)(intptr_t)o->data;
	if (op == ZLL_OP_KEY) {
		uint8_t e = zll__edit_key(o, k);
		if (e != 2) return e != 0;
		int16_t v = o->val + ((k == ZLL_KEY_RIGHT || k == ZLL_KEY_UP) ? step : -step);
		if (v < o->min) v = o->min;
		if (v > o->max) v = o->max;
		if (v != o->val) { o->val = v; zll__changed(o); }
		return 1;
	}
	if (op != ZLL_OP_DRAW) return 0;
	char nb[10];
	int16_t x = o->x, y = o->y, w = o->w;
	txt(x + 1, y + 1, o->text, o->flags & ZLL_PGM, 0, SET, 1);
	zll__fmt(nb, o->val, 0);
	int16_t vw = text_w(nb, false, 0), bx = x + w - vw - 16;   /* < value > */
	bool ed = zll__edit == o;
	if (ed) rect(bx - 1, y, vw + 17, 9, SET);
	uint8_t m = ed ? CLR : SET;
	txt(bx + 1, y + 1, "\x81", false, 0, m, 1);
	txt(bx + 8, y + 1, nb, false, 0, m, 1);
	txt(x + w - 6, y + 1, "\x82", false, 0, m, 1);
	if ((o->flags & ZLL_FOCUSED) && !ed) rect(x, y, w, 9, XOR);
	return 0;
}
void zll_spinbox(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *t, uint8_t fl, int16_t mn, int16_t mx, int16_t v, int16_t step, zll_cb cb)
{
	zll__init(o, ZLL_SPINBOX, x, y, w ? w : (uint8_t)(128 - x), 9, t, fl | ZLL_FOCUSABLE, spinbox_fn);
	o->min = mn; o->max = mx; o->val = v; o->data = (const void *)(intptr_t)(step ? step : 1); o->cb = cb;
}

/* ------------------------------------------------------------ roller */

static uint8_t roller_fn(zll_obj *o, uint8_t op, uint8_t k)
{
	bool pgm = o->flags & ZLL_PGM;
	int16_t n = o->max;
	if (op == ZLL_OP_KEY) {
		uint8_t e = zll__edit_key(o, k);
		if (e != 2) return e != 0;
		o->val = (int16_t)((o->val + ((k == ZLL_KEY_DOWN || k == ZLL_KEY_RIGHT) ? 1 : n - 1)) % n);
		zll__changed(o);
		return 1;
	}
	if (op != ZLL_OP_DRAW) return 0;
	int16_t x = o->x, y = o->y, w = o->w;
	bool ed = zll__edit == o, f = o->flags & ZLL_FOCUSED;
	for (int16_t r = -1; r <= 1; r++) {
		const char *s = zll__item(o->text, pgm, (uint8_t)((o->val + r + n) % n));
		int16_t tw = 0;
		for (const char *p = s; p && tc(p, pgm) && tc(p, pgm) != '\n'; p++) tw += 6;
		int16_t ry = y + 9 + r * 9, tx = x + (w - tw + 1) / 2;
		if (r == 0 && ed) { rect(x, ry, w, 9, SET); txt(tx, ry + 1, s, pgm, '\n', CLR, 1); }
		else {
			txt(tx, ry + 1, s, pgm, '\n', SET, 1);
			if (r == 0 && f) box(x, ry, w, 9, SET);
		}
	}
	if (!f) { for (int16_t i = x; i < x + w; i += 2) { px(i, y + 9, SET); px(i, y + 17, SET); } }
	return 0;
}
void zll_roller(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *items, uint8_t fl, int16_t sel, zll_cb cb)
{
	zll__init(o, ZLL_ROLLER, x, y, w, 27, items, fl | ZLL_FOCUSABLE, roller_fn);
	o->max = zll__count(items, fl & ZLL_PGM, '\n'); o->val = sel; o->cb = cb;
}

/* ------------------------------------------------------------ tabs */

static uint8_t tabs_fn(zll_obj *o, uint8_t op, uint8_t k)
{
	bool pgm = o->flags & ZLL_PGM;
	int16_t n = o->max;
	if (op == ZLL_OP_KEY) {
		if (k != ZLL_KEY_LEFT && k != ZLL_KEY_RIGHT) return 0;
		o->val = (int16_t)((o->val + (k == ZLL_KEY_RIGHT ? 1 : n - 1)) % n);
		zll__changed(o);
		return 1;
	}
	if (op != ZLL_OP_DRAW) return 0;
	int16_t tw = o->w / n;
	const char *s = o->text;
	for (int16_t i = 0; i < n && s; i++) {
		int16_t tx = o->x + i * tw, lw = 0;
		for (const char *p = s; tc(p, pgm) && tc(p, pgm) != '\n'; p++) lw += 6;
		bool sel = i == o->val;
		if (sel) rect(tx, o->y, tw, 9, SET);
		txt(tx + (tw - lw + 1) / 2, o->y + 1, s, pgm, '\n', sel ? CLR : SET, 1);
		if (sel && (o->flags & ZLL_FOCUSED)) { txt(tx + 1, o->y + 1, "\x81", false, 0, CLR, 1); txt(tx + tw - 6, o->y + 1, "\x82", false, 0, CLR, 1); }
		s = zll__item(s, pgm, 1);
	}
	rect(o->x, o->y + 9, o->w, 1, SET);
	return 0;
}
void zll_tabs(zll_obj *o, uint8_t y, const char *names, uint8_t fl, zll_cb cb)
{
	zll__init(o, ZLL_TABS, 0, y, 128, 10, names, fl | ZLL_FOCUSABLE, tabs_fn);
	o->max = zll__count(names, fl & ZLL_PGM, '\n'); o->cb = cb;
}

/* ------------------------------------------------------------ dots, stepper, scroll bar */

static uint8_t dots_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	int16_t sx = o->x + (o->w - (o->max * 6 - 3)) / 2;
	for (int16_t i = 0; i < o->max; i++) {
		if (i == o->val) rect(sx + i * 6, o->y, 3, 3, SET);
		else px(sx + i * 6 + 1, o->y + 1, SET);
	}
	return 0;
}
void zll_dots(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t n, uint8_t cur) { zll__init(o, ZLL_DOTS, x, y, w, 3, NULL, 0, dots_fn); o->max = n; o->val = cur; }

static uint8_t stepper_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	int16_t n = o->max, gap = n > 1 ? (o->w - 11) / (n - 1) : 0;
	char d[2] = { 0, 0 };
	for (int16_t i = 0; i < n; i++) {
		int16_t cx = o->x + 5 + i * gap, cy = o->y + 5;
		if (i + 1 < n) for (int16_t xx = cx + 7; xx < cx + gap - 6; xx += (i < o->val ? 1 : 2)) px(xx, cy, SET);
		d[0] = i < o->val ? (char)0x83 : (char)('1' + i % 9);       /* check mark for done steps */
		if (i <= o->val) { zll__circle(cx, cy, 5, SET, true); txt(cx - 2, cy - 3, d, false, 0, CLR, 1); }
		else { zll__circle(cx, cy, 5, SET, false); txt(cx - 2, cy - 3, d, false, 0, SET, 1); }
	}
	return 0;
}
void zll_stepper(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t steps, uint8_t cur) { zll__init(o, ZLL_STEPPER, x, y, w, 11, NULL, 0, stepper_fn); o->max = steps; o->val = cur; }

static uint8_t sbar_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	int16_t tot = o->max > 0 ? o->max : 1, vis = o->min < tot ? o->min : tot, th = (int16_t)((int32_t)o->h * vis / tot);
	if (th < 3) th = 3;
	int16_t range = tot - vis > 0 ? tot - vis : 1, ty = o->y + (int16_t)((int32_t)(o->h - th) * (o->val < 0 ? 0 : o->val > range ? range : o->val) / range);
	for (int16_t i = o->y; i < o->y + o->h; i += 2) px(o->x + 1, i, SET);
	rect(o->x, ty, 3, th, SET);
	return 0;
}
void zll_scrollbar(zll_obj *o, uint8_t x, uint8_t y, uint8_t h, int16_t total, int16_t visible, int16_t pos)
{ zll__init(o, ZLL_SCROLLBAR, x, y, 3, h, NULL, 0, sbar_fn); o->max = total; o->min = visible; o->val = pos; }

/* ------------------------------------------------------------ message box */

static zll_obj *mb_prev;                                         /* focus before the popup */

static void mb_close(zll_obj *o, uint8_t ev)
{
	if (zll__S) zll_remove(zll__S, o);
	zll__modal = NULL;
	if (mb_prev) zll_focus(mb_prev);
	mb_prev = NULL;
	if (o->cb) o->cb(o, ev);
}

static uint8_t msgbox_fn(zll_obj *o, uint8_t op, uint8_t k)
{
	bool pgm = o->flags & ZLL_PGM;
	const char *btn = (const char *)o->data;
	int16_t nb = zll__count(btn, pgm, '\n');
	if (op == ZLL_OP_KEY) {
		if (k == ZLL_KEY_LEFT || k == ZLL_KEY_UP) { if (o->val > 0) { o->val--; zll_invalidate(o); } }
		else if (k == ZLL_KEY_RIGHT || k == ZLL_KEY_DOWN) { if (o->val < nb - 1) { o->val++; zll_invalidate(o); } }
		else if (k == ZLL_KEY_OK) mb_close(o, ZLL_EV_CLICK);
		else if (k == ZLL_KEY_BACK) mb_close(o, ZLL_EV_BACK);
		return 1;
	}
	if (op != ZLL_OP_DRAW) return 0;
	int16_t x = o->x, y = o->y, w = o->w, h = o->h;
	rect(x, y, w, h, CLR);
	box(x, y, w, h, SET); box(x + 2, y + 2, w - 4, h - 4, SET);
	const char *s = o->text;
	int16_t ly = y + 5;
	while (s) {
		int16_t lw = 0;
		for (const char *p = s; tc(p, pgm) && tc(p, pgm) != '\n'; p++) lw += 6;
		txt(x + (w - lw + 1) / 2, ly, s, pgm, '\n', SET, 1);
		ly += 9;
		s = zll__item(s, pgm, 1);
	}
	int16_t bw = (w - 8) / (nb ? nb : 1), by = y + h - 15;
	s = btn;
	for (int16_t i = 0; i < nb && s; i++) {
		int16_t bx = x + 4 + i * bw, lw = 0;
		for (const char *p = s; tc(p, pgm) && tc(p, pgm) != '\n'; p++) lw += 6;
		if (i == o->val) rect(bx + 1, by, bw - 2, 11, SET); else box(bx + 1, by, bw - 2, 11, SET);
		txt(bx + (bw - lw + 1) / 2, by + 2, s, pgm, '\n', i == o->val ? CLR : SET, 1);
		s = zll__item(s, pgm, 1);
	}
	return 0;
}
void zll_msgbox(zll_obj *o, const char *t, const char *buttons, uint8_t fl, zll_cb cb)
{
	uint8_t lines = zll__count(t, fl & ZLL_PGM, '\n');
	uint8_t h = (uint8_t)(lines * 9 + 22);
	zll__init(o, ZLL_MSGBOX, 2, (uint8_t)(h < 64 ? (64 - h) / 2 : 0), 124, h, t, fl, msgbox_fn);
	o->data = buttons; o->cb = cb;
}
void zll_popup(zll_obj *o)
{
	if (!zll__S) return;
	if (zll__D && o->h < zll__D->h) o->y = (uint8_t)((zll__D->h - o->h) / 2);
	mb_prev = zll__focus;
	if (zll__focus) { zll__focus->flags &= (uint8_t)~ZLL_FOCUSED; zll_invalidate(zll__focus); }
	zll__focus = NULL; zll__edit = NULL;
	o->val = 0;
	zll_add(zll__S, o);
	zll__modal = o;
	zll_invalidate(o);
	zll_render();
}

/* ------------------------------------------------------------ toast, alert */

static uint8_t toast_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op == ZLL_OP_TICK) { if (--o->val <= 0 && zll__S) zll_remove(zll__S, o); return 1; }
	if (op != ZLL_OP_DRAW) return 0;
	rect(o->x + 1, o->y, o->w - 2, o->h, SET); rect(o->x, o->y + 1, o->w, o->h - 2, SET);
	txt(o->x + 4, o->y + 2, o->text, o->flags & ZLL_PGM, 0, CLR, 1);
	return 0;
}
void zll_toast(zll_obj *o, const char *t, uint8_t fl, uint16_t ms)
{
	uint8_t w = (uint8_t)(text_w(t, fl & ZLL_PGM, 0) + 8), h0 = zll__D ? zll__D->h : 64;
	if (zll__S) zll_remove(zll__S, o);                       /* shown again before it went away */
	zll__init(o, ZLL_TOAST, (uint8_t)((128 - w) / 2), (uint8_t)(h0 - 12), w, 11, t, fl, toast_fn);
	o->val = (int16_t)(ms / 100 ? ms / 100 : 1);
	if (zll__S) zll_add(zll__S, o);
}

static uint8_t alert_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	if (op == ZLL_OP_TICK) { if (arg % 4 == 0) { zll_invalidate(o); return 1; } return 0; }
	if (op != ZLL_OP_DRAW) return 0;
	bool pgm = o->flags & ZLL_PGM, on = (zll__ticks / 4) % 2;
	int16_t tw = text_w(o->text, pgm, 0);
	if (on) rect(o->x, o->y, o->w, o->h, SET); else box(o->x, o->y, o->w, o->h, SET);
	txt(o->x + 3, o->y + 1, "!", false, 0, on ? CLR : SET, 1); txt(o->x + o->w - 8, o->y + 1, "!", false, 0, on ? CLR : SET, 1);
	txt(o->x + (o->w - tw) / 2, o->y + 1, o->text, pgm, 0, on ? CLR : SET, 1);
	return 0;
}
void zll_alert(zll_obj *o, uint8_t y, const char *t, uint8_t fl) { zll__init(o, ZLL_ALERT, 0, y, 128, 9, t, fl, alert_fn); }

/* ------------------------------------------------------------ status bar */

static uint8_t status_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	int16_t x = o->x, y = o->y;
	rect(x, y, o->w, 9, SET);
	txt(x + 2, y + 1, o->text, o->flags & ZLL_PGM, 0, CLR, 1);
	if (o->max >= 0) {
		char b[6]; uint8_t h = (uint8_t)(o->max / 60), m = (uint8_t)(o->max % 60);
		b[0] = (char)('0' + h / 10); b[1] = (char)('0' + h % 10); b[2] = ':'; b[3] = (char)('0' + m / 10); b[4] = (char)('0' + m % 10); b[5] = 0;
		txt(x + 66, y + 1, b, false, 0, CLR, 1);
	}
	for (int16_t i = 0; i < 4; i++) {                              /* signal bars */
		if (i < o->min) rect(x + 98 + i * 3, y + 7 - i * 2, 2, 1 + i * 2, CLR);
		else px(x + 98 + i * 3, y + 7, CLR);
	}
	int16_t bx = x + 111, pct = o->val < 0 ? 0 : o->val > 100 ? 100 : o->val;   /* battery */
	box(bx, y + 1, 14, 7, CLR);
	rect(bx + 14, y + 3, 2, 3, CLR);
	rect(bx + 2, y + 3, (int16_t)(10 * pct / 100), 3, CLR);
	return 0;
}
void zll_statusbar(zll_obj *o, const char *t, uint8_t fl, int16_t bat, int16_t bars)
{ zll__init(o, ZLL_STATUSBAR, 0, 0, 128, 9, t, fl, status_fn); o->val = bat; o->min = bars; o->max = -1; }
