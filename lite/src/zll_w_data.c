/* zll_w_data.c: zerolag-ui-lite data and entry widgets: line chart, bar chart, table,
 * calendar, text input, key pad. */
#include "zll_int.h"

/* ------------------------------------------------------------ charts */

static uint8_t chart_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	const uint8_t *v = (const uint8_t *)o->data;
	int16_t x = o->x, y = o->y, w = o->w, h = o->h, n = o->max, iw = w - 4, ih = h - 4;
	box(x, y, w, h, SET);
	for (int16_t g = 1; g < 4; g++) for (int16_t i = x + 2; i < x + w - 2; i += 4) px(i, y + 2 + ih * g / 4, SET);
	int16_t px0 = 0, py0 = 0;
	for (int16_t i = 0; i < n; i++) {
		int16_t vv = v[i] > 100 ? 100 : v[i];
		int16_t cx = x + 2 + (n > 1 ? (int16_t)((int32_t)(iw - 1) * i / (n - 1)) : iw / 2), cy = y + 2 + (ih - 1) - (int16_t)((int32_t)vv * (ih - 1) / 100);
		if (i) line(px0, py0, cx, cy);
		px0 = cx; py0 = cy;
	}
	if (n && h >= 20) {                                            /* last value, top right */
		char nb[8];
		zll__fmt(nb, v[n - 1], 0);
		int16_t tw = text_w(nb, false, 0);
		rect(x + w - tw - 5, y + 1, tw + 4, 9, CLR);
		txt(x + w - tw - 3, y + 2, nb, false, 0, SET, 1);
	}
	return 0;
}
void zll_chart(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t *v, uint8_t n) { zll__init(o, ZLL_CHART, x, y, w, h, NULL, 0, chart_fn); o->data = v; o->max = n; }

static uint8_t barchart_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	const uint8_t *v = (const uint8_t *)o->data;
	int16_t n = o->max ? o->max : 1, bw = (o->w + 1) / n - 1;
	if (bw < 1) bw = 1;
	for (int16_t i = 0; i < n; i++) {
		int16_t vv = v[i] > 100 ? 100 : v[i], bh = (int16_t)((int32_t)vv * (o->h - 2) / 100);
		rect(o->x + i * (bw + 1), o->y + o->h - 1 - bh, bw, bh, SET);
	}
	rect(o->x, o->y + o->h - 1, o->w, 1, SET);
	return 0;
}
void zll_barchart(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t *v, uint8_t n) { zll__init(o, ZLL_BARCHART, x, y, w, h, NULL, 0, barchart_fn); o->data = v; o->max = n; }

void zll_chart_push(zll_obj *o, uint8_t nv)
{
	uint8_t *d = (uint8_t *)(uintptr_t)o->data;
	if (!d || o->max < 1) return;
	memmove(d, d + 1, (size_t)(o->max - 1));
	d[o->max - 1] = nv;
	zll_invalidate(o);
}

/* ------------------------------------------------------------ table */

static uint8_t table_fn(zll_obj *o, uint8_t op, uint8_t arg)
{
	(void)arg;
	if (op != ZLL_OP_DRAW) return 0;
	bool pgm = o->flags & ZLL_PGM;
	int16_t x = o->x, y = o->y, w = o->w, cols = o->min, cw = w / cols, rows = o->max;
	if (o->flags & ZLL_INVERT) rect(x, y, cw * cols + 1, 10, SET);
	for (int16_t r = 0; r <= rows; r++) rect(x, y + r * 9, cw * cols + 1, 1, SET);
	for (int16_t c = 0; c <= cols; c++) rect(x + c * cw, y, 1, rows * 9 + 1, SET);
	const char *s = o->text;
	int16_t r = 0, c = 0;
	uint8_t s0, s1;
	char ch[2] = { 0, 0 };
	int16_t cx = x + 2;
	zll__clip(x + 1, x + cw, &s0, &s1);
	while (s && (ch[0] = tc(s, pgm))) {
		s++;
		if (ch[0] == '|' || ch[0] == '\n') {
			zll__cx0 = s0; zll__cx1 = s1;
			if (ch[0] == '|') c++; else { c = 0; r++; }
			cx = x + c * cw + 2;
			zll__clip(x + c * cw + 1, x + (c + 1) * cw, &s0, &s1);
			continue;
		}
		cx += txt(cx, y + r * 9 + 2, ch, false, 0, (r == 0 && (o->flags & ZLL_INVERT)) ? CLR : SET, 1) + 1;
	}
	zll__cx0 = s0; zll__cx1 = s1;
	return 0;
}
void zll_table(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *cells, uint8_t fl)
{
	bool pgm = fl & ZLL_PGM;
	uint8_t cols = 1;
	for (const char *s = cells; tc(s, pgm) && tc(s, pgm) != '\n'; s++) if (tc(s, pgm) == '|') cols++;
	uint8_t rows = zll__count(cells, pgm, '\n');
	zll__init(o, ZLL_TABLE, x, y, w, (uint8_t)(rows * 9 + 1), cells, fl, table_fn);
	o->min = cols; o->max = rows;
}

/* ------------------------------------------------------------ calendar */

static const char months[] ZLL_PROGMEM = "JanFebMarAprMayJunJulAugSepOctNovDec";
static const char wdays[] ZLL_PROGMEM = "MoTuWeThFrSaSu";
static const uint8_t mdays[12] ZLL_PROGMEM = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
static const uint8_t sak[12] ZLL_PROGMEM = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };

static uint8_t dim(int16_t y, uint8_t m)
{
	if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
	return zll_rd(&mdays[m - 1]);
}
static uint8_t monday_first(int16_t y, uint8_t m, uint8_t d)       /* 0 = Monday */
{
	if (m < 3) y--;
	int16_t w = (int16_t)((y + y / 4 - y / 100 + y / 400 + zll_rd(&sak[m - 1]) + d) % 7);   /* 0 = Sunday */
	return (uint8_t)((w + 6) % 7);
}

static uint8_t cal_fn(zll_obj *o, uint8_t op, uint8_t k)
{
	int16_t yr = o->max; uint8_t mo = (uint8_t)o->min;
	if (op == ZLL_OP_KEY) {
		uint8_t e = zll__edit_key(o, k);
		if (e != 2) return e != 0;
		int16_t d = o->val + (k == ZLL_KEY_RIGHT ? 1 : k == ZLL_KEY_LEFT ? -1 : k == ZLL_KEY_DOWN ? 7 : -7);
		if (d < 1) { if (--mo < 1) { mo = 12; yr--; } d += dim(yr, mo); }
		else if (d > dim(yr, mo)) { d -= dim(yr, mo); if (++mo > 12) { mo = 1; yr++; } }
		o->val = d; o->min = mo; o->max = yr;
		zll__changed(o);
		return 1;
	}
	if (op != ZLL_OP_DRAW) return 0;
	int16_t x = o->x, y = o->y;
	bool ed = zll__edit == o, f = o->flags & ZLL_FOCUSED;
	char t[9], nb[8];
	for (uint8_t i = 0; i < 3; i++) t[i] = (char)zll_rd(&months[(mo - 1) * 3 + i]);
	t[3] = ' '; zll__fmt(t + 4, yr, 0);
	int16_t tw = text_w(t, false, 0), tx = x + (126 - tw) / 2;
	if (ed) { rect(x, y, 126, 8, SET); txt(tx, y, t, false, 0, CLR, 1); } else txt(tx, y, t, false, 0, SET, 1);
	for (uint8_t i = 0; i < 7; i++) { char wd[3] = { (char)zll_rd(&wdays[i * 2]), (char)zll_rd(&wdays[i * 2 + 1]), 0 }; txt(x + i * 18 + 4, y + 8, wd, false, 0, SET, 1); }
	rect(x, y + 15, 126, 1, SET);
	uint8_t first = monday_first(yr, mo, 1), n = dim(yr, mo);
	for (uint8_t d = 1; d <= n; d++) {
		uint8_t cell = (uint8_t)(first + d - 1), c = (uint8_t)(cell % 7), r = (uint8_t)(cell / 7);
		int16_t cx = x + c * 18, cy = y + 16 + r * 8;
		zll__fmt(nb, d, 0);
		int16_t nx = cx + 15 - text_w(nb, false, 0);
		if (d == o->val && (f || ed)) { rect(cx + 1, cy, 17, 8, SET); txt(nx, cy + 1, nb, false, 0, CLR, 1); }
		else { txt(nx, cy + 1, nb, false, 0, SET, 1); if (d == o->val) rect(nx - 1, cy + 8, text_w(nb, false, 0) + 2, 1, SET); }
	}
	return 0;
}
void zll_calendar(zll_obj *o, uint8_t x, uint8_t y, int16_t yr, uint8_t mo, uint8_t d, zll_cb cb)
{
	zll__init(o, ZLL_CALENDAR, x, y, 126, (uint8_t)(64 - y), NULL, ZLL_FOCUSABLE, cal_fn);
	o->max = yr; o->min = mo < 1 ? 1 : mo > 12 ? 12 : mo; o->val = d; o->cb = cb;
}
void zll_calendar_get(const zll_obj *o, int16_t *yr, uint8_t *mo, uint8_t *d) { *yr = o->max; *mo = (uint8_t)o->min; *d = (uint8_t)o->val; }

/* ------------------------------------------------------------ text input */

static const char charset[] ZLL_PROGMEM = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.,-_@#!?/:+";

static uint8_t textin_fn(zll_obj *o, uint8_t op, uint8_t k)
{
	char *b = (char *)(uintptr_t)o->data;
	uint8_t len = (uint8_t)strlen(b), cur = (uint8_t)o->val;
	if (op == ZLL_OP_KEY) {
		if (zll__edit == o && k == ZLL_KEY_BACK) {                  /* delete */
			if (cur < len) memmove(b + cur, b + cur + 1, (size_t)(len - cur));
			else if (cur > 0) { b[cur - 1] = 0; o->val--; }
			zll_invalidate(o);
			return 1;
		}
		uint8_t e = zll__edit_key(o, k);
		if (e == 3 && o->cb) o->cb(o, ZLL_EV_CHANGE);
		if (e != 2) return e != 0;
		if (k == ZLL_KEY_LEFT) { if (cur > 0) o->val--; }
		else if (k == ZLL_KEY_RIGHT) { if (cur < len && cur + 1 <= o->max) o->val++; if (o->val >= o->max) o->val = (int16_t)(o->max - 1); }
		else {                                                     /* UP / DOWN change the letter */
			uint8_t n = (uint8_t)(sizeof charset - 1), i = 0;
			char c = cur < len ? b[cur] : ' ';
			while (i < n && (char)zll_rd(&charset[i]) != c) i++;
			if (i >= n) i = 0;
			i = (uint8_t)((i + (k == ZLL_KEY_UP ? 1 : n - 1)) % n);
			if (cur >= len) { if (len >= o->max) return 1; b[len + 1] = 0; }
			b[cur] = (char)zll_rd(&charset[i]);
		}
		zll_invalidate(o);
		return 1;
	}
	if (op != ZLL_OP_DRAW) return 0;
	int16_t x = o->x, y = o->y, w = o->w, vis = (w - 4) / 6, start = cur >= vis ? cur - vis + 1 : 0;
	bool ed = zll__edit == o;
	box(x, y, w, 11, SET);
	if ((o->flags & ZLL_FOCUSED) && !ed) box(x + 1, y + 1, w - 2, 9, SET);
	if (start < len) txt(x + 2, y + 2, b + start, false, 0, SET, 1);
	if (ed) rect(x + 1 + (cur - start) * 6, y + 1, 7, 9, XOR);
	else if (!len) txt(x + 3, y + 2, "_", false, 0, SET, 1);
	return 0;
}
void zll_textinput(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, char *buf, uint8_t max, zll_cb cb)
{
	zll__init(o, ZLL_TEXTINPUT, x, y, w, 11, NULL, ZLL_FOCUSABLE, textin_fn);
	o->data = buf; o->max = max; o->cb = cb;
	o->val = (int16_t)strlen(buf); if (o->val >= max) o->val = (int16_t)(max - 1);
}

/* ------------------------------------------------------------ key pad */

static char key_at(const zll_obj *o, int16_t idx)
{
	bool pgm = o->flags & ZLL_PGM;
	const char *s = zll__item(o->text, pgm, (uint8_t)(idx / o->max));
	for (int16_t c = idx % o->max; s && c > 0; c--) { char ch = tc(s, pgm); if (!ch || ch == '\n') return 0; s++; }
	char ch = s ? tc(s, pgm) : 0;
	return ch == '\n' ? 0 : ch;
}
char zll_keypad_key(const zll_obj *o) { return key_at(o, o->val); }

static uint8_t keypad_fn(zll_obj *o, uint8_t op, uint8_t k)
{
	int16_t rows = o->min, cols = o->max;
	if (op == ZLL_OP_KEY) {
		if (zll__edit != o) { if (k == ZLL_KEY_OK) { zll__edit = o; zll_invalidate(o); return 1; } return 0; }
		if (k == ZLL_KEY_BACK) { zll__edit = NULL; zll_invalidate(o); return 1; }
		if (k == ZLL_KEY_OK) { if (o->cb && key_at(o, o->val)) o->cb(o, ZLL_EV_CLICK); return 1; }
		int16_t r = o->val / cols, c = o->val % cols;
		if (k == ZLL_KEY_LEFT && c > 0) c--;
		if (k == ZLL_KEY_RIGHT && c < cols - 1) c++;
		if (k == ZLL_KEY_UP && r > 0) r--;
		if (k == ZLL_KEY_DOWN && r < rows - 1) r++;
		if (key_at(o, r * cols + c)) { o->val = (int16_t)(r * cols + c); zll_invalidate(o); }
		return 1;
	}
	if (op != ZLL_OP_DRAW) return 0;
	int16_t cw = o->w / cols, rh = o->h / rows;
	bool ed = zll__edit == o, f = o->flags & ZLL_FOCUSED;
	char ch[2] = { 0, 0 };
	for (int16_t i = 0; i < rows * cols; i++) {
		if (!(ch[0] = key_at(o, i))) continue;
		int16_t kx = o->x + (i % cols) * cw, ky = o->y + (i / cols) * rh;
		bool sel = i == o->val && (ed || f);
		if (sel && ed) rect(kx + 1, ky + 1, cw - 1, rh - 1, SET);
		else box(kx + 1, ky + 1, cw - 1, rh - 1, SET);
		if (sel && !ed) box(kx + 2, ky + 2, cw - 3, rh - 3, SET);
		txt(kx + (cw - 4) / 2, ky + (rh - 6) / 2, ch, false, 0, sel && ed ? CLR : SET, 1);
	}
	return 0;
}
void zll_keypad(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *keys, uint8_t fl, zll_cb cb)
{
	bool pgm = fl & ZLL_PGM;
	uint8_t rows = zll__count(keys, pgm, '\n'), cols = 0, c = 0;
	for (const char *s = keys; ; s++) { char ch = tc(s, pgm); if (!ch || ch == '\n') { if (c > cols) cols = c; c = 0; if (!ch) break; } else c++; }
	zll__init(o, ZLL_KEYPAD, x, y, w, h, keys, fl | ZLL_FOCUSABLE, keypad_fn);
	o->min = rows; o->max = cols ? cols : 1; o->cb = cb;
}
