/* zll_w_dial.c: zerolag-ui-lite round and big widgets: gauge, knob, compass, thermometer,
 * level meter, analog and digital clock, 7-segment digits, LED. */
#include "zll_int.h"

static void at(int16_t cx, int16_t cy, int16_t a, int16_t r, int16_t *x, int16_t *y)
{
	int16_t dx, dy; zll__polar(a, r, &dx, &dy); *x = cx + dx; *y = cy + dy;
}
static void ray(int16_t cx, int16_t cy, int16_t a, int16_t r0, int16_t r1)
{
	int16_t x0, y0, x1, y1; at(cx, cy, a, r0, &x0, &y0); at(cx, cy, a, r1, &x1, &y1); line(x0, y0, x1, y1);
}
static void arc(int16_t cx, int16_t cy, int16_t r, int16_t a0, int16_t a1, int16_t step)
{
	int16_t px0, py0, x, y;
	at(cx, cy, a0, r, &px0, &py0);
	for (int16_t a = a0 + step; ; a += step) {
		if (a > a1) a = a1;
		at(cx, cy, a, r, &x, &y); line(px0, py0, x, y); px0 = x; py0 = y;
		if (a == a1) break;
	}
}

/* ------------------------------------------------------------ gauge (half circle) */

static uint8_t gauge_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	char nb[10];
	int16_t r = o->w / 2, cx = o->x + r, cy = o->y + r;
	arc(cx, cy, r, -96, 96, 16);
	for (int16_t i = 0; i <= 12; i++) ray(cx, cy, -96 + i * 16, r, r - (i % 3 ? 2 : 4));
	int32_t t = (int32_t)(o->val - o->min) * 192 / zll__span(o);
	if (t < 0) t = 0;
	if (t > 192) t = 192;
	ray(cx, cy, (int16_t)(-96 + t), 0, r - 5);
	rect(cx - 1, cy - 1, 3, 3, SET);
	zll__fmt(nb, o->val, 0);
	txt(cx - text_w(nb, false, 0) / 2, cy + 3, nb, false, 0, SET, 1);
	return 0;
}
void zll_gauge(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, int16_t mn, int16_t mx, int16_t v)
{ zll__init(o, ZLL_GAUGE, x, y, w, (uint8_t)(w / 2 + 12), NULL, 0, gauge_fn); o->min = mn; o->max = mx; o->val = v; }

/* ------------------------------------------------------------ knob (270 degrees) */

static uint8_t knob_fn(zll_obj *o, uint8_t op, uint8_t k)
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
	char nb[10];
	int16_t r = o->w / 2 - 1, cx = o->x + o->w / 2, cy = o->y + o->w / 2;
	int16_t t = (int16_t)((int32_t)(o->val - o->min) * 288 / zll__span(o));
	for (int16_t a = -144; a <= 144; a += 16) { int16_t x, y; at(cx, cy, a, r, &x, &y); px(x, y, SET); }   /* track */
	if (t > 0) { arc(cx, cy, r, -144, -144 + t, 8); arc(cx, cy, r - 1, -144, -144 + t, 8); arc(cx, cy, r - 2, -144, -144 + t, 8); }
	int16_t kx, ky; at(cx, cy, -144 + t, r - 1, &kx, &ky);
	zll__circle(kx, ky, 2, SET, true);
	zll__fmt(nb, o->val, 0);
	txt(cx - text_w(nb, false, 0) / 2, cy - 3, nb, false, 0, SET, 1);
	if (o->flags & ZLL_FOCUSED) { txt(cx - 9, cy + r - 6, "\x81", false, 0, SET, 1); txt(cx + 5, cy + r - 6, "\x82", false, 0, SET, 1); }
	return 0;
}
void zll_knob(zll_obj *o, uint8_t x, uint8_t y, uint8_t s, int16_t mn, int16_t mx, int16_t v, zll_cb cb)
{ zll__init(o, ZLL_KNOB, x, y, s, s, NULL, ZLL_FOCUSABLE, knob_fn); o->min = mn; o->max = mx; o->val = v; o->cb = cb; }

/* ------------------------------------------------------------ compass */

static uint8_t compass_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	char nb[10];
	int16_t r = o->w / 2 - 1, cx = o->x + o->w / 2, cy = o->y + o->w / 2;
	zll__circle(cx, cy, r, SET, false);
	for (int16_t a = 0; a < 384; a += 48) ray(cx, cy, a, r, r - (a % 96 ? 1 : 3));
	int16_t n = (int16_t)(-(int32_t)o->val * 384 / 360);       /* where north is now */
	int16_t nx, ny; at(cx, cy, n, r - 8, &nx, &ny);
	txt(nx - 2, ny - 3, "N", false, 0, SET, 1);
	ray(cx, cy, n, 0, r - 12 > 3 ? r - 12 : 3);
	ray(cx, cy, n + 192, 0, r / 2);
	zll__circle(cx, cy, 1, SET, true);
	char *e = zll__fmt(nb, o->val, 0); e += strlen(e); e[0] = (char)0x86; e[1] = 0;   /* degree sign */
	txt(cx - text_w(nb, false, 0) / 2, o->y + o->w + 1, nb, false, 0, SET, 1);
	return 0;
}
void zll_compass(zll_obj *o, uint8_t x, uint8_t y, uint8_t s, int16_t hd) { zll__init(o, ZLL_COMPASS, x, y, s, (uint8_t)(s + 9), NULL, 0, compass_fn); o->val = hd; }

/* ------------------------------------------------------------ thermometer */

static uint8_t thermo_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	char nb[10];
	int16_t x = o->x, y = o->y, h = o->h, th = h - 8;           /* tube height */
	box(x + 1, y, 7, th + 2, SET);
	zll__circle(x + 4, y + h - 5, 4, SET, true);
	int16_t f = (int16_t)((int32_t)(th - 2) * (o->val - o->min) / zll__span(o));
	rect(x + 3, y + th - f, 3, f + 2, SET);
	for (int16_t i = 0; i <= 4; i++) rect(x + 9, y + 1 + (th - 2) * i / 4, 2, 1, SET);   /* scale marks */
	char *e = zll__fmt(nb, o->val, 0); e += strlen(e); e[0] = (char)0x86; e[1] = 0;
	txt(x + 13, y + th / 2 - 3, nb, false, 0, SET, 1);
	return 0;
}
void zll_thermo(zll_obj *o, uint8_t x, uint8_t y, uint8_t h, int16_t mn, int16_t mx, int16_t v)
{ zll__init(o, ZLL_THERMO, x, y, 40, h < 20 ? 20 : h, NULL, 0, thermo_fn); o->min = mn; o->max = mx; o->val = v; }

/* ------------------------------------------------------------ level meter (VU) */

static uint8_t level_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	int16_t n = o->w / 4, on = (int16_t)((int32_t)(o->val < 0 ? 0 : o->val > 100 ? 100 : o->val) * n / 100);
	if (on > o->min) o->min = on;                                /* peak */
	if (op == ZLL_OP_TICK) {
		if (o->min > on && arg % 2 == 0) { o->min--; zll_invalidate(o); return 1; }
		return 0;
	}
	if (op != ZLL_OP_DRAW) return 0;
	for (int16_t i = 0; i < n; i++) {
		int16_t sx = o->x + i * 4;
		if (i < on) rect(sx, o->y, 3, o->h, SET);
		else if (i == o->min - 1 && o->min > 0) box(sx, o->y, 3, o->h, SET);
		else rect(sx, o->y + o->h - 1, 3, 1, SET);
		if (i * 5 >= n * 4) px(sx + 1, o->y - 2, SET);          /* marks over the loud part */
	}
	return 0;
}
void zll_level(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, int16_t pct) { zll__init(o, ZLL_LEVEL, x, y, w, h ? h : 8, NULL, 0, level_fn); o->val = pct; }

/* ------------------------------------------------------------ clocks */

void zll_clock_set(zll_obj *o, uint8_t h, uint8_t m, uint8_t s)
{
	int16_t v = (int16_t)(h % 24 * 60 + m % 60);
	if (o->type == ZLL_STATUSBAR) { if (o->max != v) { o->max = v; zll_invalidate(o); } return; }
	if (o->val == v && o->min == s) return;
	o->val = v; o->min = s;
	zll_invalidate(o);
}

static uint8_t clock_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	char b[9]; uint8_t h = (uint8_t)(o->val / 60), m = (uint8_t)(o->val % 60), s = (uint8_t)o->min;
	b[0] = (char)('0' + h / 10); b[1] = (char)('0' + h % 10); b[2] = ':'; b[3] = (char)('0' + m / 10); b[4] = (char)('0' + m % 10);
	b[5] = ':'; b[6] = (char)('0' + s / 10); b[7] = (char)('0' + s % 10); b[8] = 0;
	if (!o->max) b[5] = 0;
	txt(o->x, o->y, b, false, 0, SET, (uint8_t)(o->h / 7));
	return 0;
}
void zll_clock(zll_obj *o, uint8_t x, uint8_t y, uint8_t sc, bool sec)
{
	if (!sc) sc = 1;
	zll__init(o, ZLL_CLOCK, x, y, (uint8_t)((sec ? 8 : 5) * 6 * sc - sc), (uint8_t)(7 * sc), NULL, 0, clock_fn);
	o->max = sec;
}

static uint8_t aclock_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	int16_t r = o->w / 2 - 1, cx = o->x + o->w / 2, cy = o->y + o->w / 2;
	zll__circle(cx, cy, r, SET, false);
	for (int16_t i = 0; i < 12; i++) ray(cx, cy, i * 32, r - 1, r - (i % 3 ? 2 : 4));
	int16_t h = o->val / 60, m = o->val % 60, s = o->min;
	ray(cx, cy, (int16_t)((int32_t)((h % 12) * 60 + m) * 384 / 720), 0, r / 2);
	ray(cx, cy, (int16_t)((int32_t)m * 384 / 60), 0, r * 4 / 5);
	int16_t sx, sy; at(cx, cy, (int16_t)((int32_t)s * 384 / 60), r - 3, &sx, &sy);
	px(sx, sy, SET);
	zll__circle(cx, cy, 1, SET, true);
	return 0;
}
void zll_aclock(zll_obj *o, uint8_t x, uint8_t y, uint8_t s) { zll__init(o, ZLL_ACLOCK, x, y, s, s, NULL, 0, aclock_fn); }

/* ------------------------------------------------------------ 7-segment digits */

static const uint8_t seg_map[11] ZLL_PROGMEM = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F, 0x40 };

static uint8_t seg7_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	char nb[10];
	zll__fmt(nb, o->val, (uint8_t)o->min);
	int16_t dh = o->h, t = dh / 10 > 2 ? dh / 10 : 2, dw = dh / 2 + 1, half = (dh - 3 * t) / 2, step = dw + t + 2;
	uint8_t nd = 0;
	for (char *p = nb; *p; p++) if (*p != '.') nd++;
	int16_t x = o->x + (int16_t)(o->max > nd ? o->max - nd : 0) * step, y = o->y;
	for (char *p = nb; *p; p++) {
		if (*p == '.') { rect(x - t - 1, y + dh - t, t, t, SET); continue; }
		uint8_t s = zll_rd(&seg_map[*p == '-' ? 10 : *p - '0']);
		if (s & 1) rect(x + t, y, dw - 2 * t, t, SET);                           /* a */
		if (s & 2) rect(x + dw - t, y + t, t, half, SET);                        /* b */
		if (s & 4) rect(x + dw - t, y + 2 * t + half, t, half, SET);             /* c */
		if (s & 8) rect(x + t, y + dh - t, dw - 2 * t, t, SET);                  /* d */
		if (s & 16) rect(x, y + 2 * t + half, t, half, SET);                     /* e */
		if (s & 32) rect(x, y + t, t, half, SET);                                /* f */
		if (s & 64) rect(x + t, y + t + half, dw - 2 * t, t, SET);               /* g */
		x += step;
	}
	return 0;
}
void zll_seg7(zll_obj *o, uint8_t x, uint8_t y, uint8_t dh, uint8_t digits, int16_t v, uint8_t dec)
{
	if (dh < 10) dh = 10;
	int16_t t = dh / 10 > 2 ? dh / 10 : 2;
	zll__init(o, ZLL_SEG7, x, y, (uint8_t)(digits * (dh / 2 + 1 + t + 2)), dh, NULL, 0, seg7_fn);
	o->val = v; o->min = dec; o->max = digits;
}

/* ------------------------------------------------------------ LED */

static uint8_t led_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	if (op == ZLL_OP_TICK) { if (o->val == 2 && arg % 5 == 0) { zll_invalidate(o); return 1; } return 0; }
	if (op != ZLL_OP_DRAW) return 0;
	bool lit = o->val == 1 || (o->val == 2 && (zll__ticks / 5) % 2);
	zll__circle(o->x + 3, o->y + 3, 3, SET, lit);
	if (!lit) px(o->x + 3, o->y + 3, SET);
	if (o->text) txt(o->x + 10, o->y, o->text, o->flags & ZLL_PGM, 0, SET, 1);
	return 0;
}
void zll_led(zll_obj *o, uint8_t x, uint8_t y, const char *t, uint8_t fl, int16_t st)
{ zll__init(o, ZLL_LED, x, y, (uint8_t)(t ? 10 + text_w(t, fl & ZLL_PGM, 0) : 7), 7, t, fl, led_fn); o->val = st; }
