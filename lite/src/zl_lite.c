/* zl_lite.c: zerolag-ui-lite core (see zl_lite.h): drawing into the one 8-pixel-tall page
 * buffer, dirty pages, screens, focus and keys, ticks, and the SSD1306 / SH1106 driver.
 * The widgets are in zll_w_*.c; each widget's code is only linked when you call its maker.
 * No floats, no printf, no malloc. */
#include "zll_int.h"

extern const uint8_t zll_font5x7[104][5] ZLL_PROGMEM;

zll_display *zll__D;
zll_screen *zll__S;
zll_obj *zll__focus, *zll__edit, *zll__modal;
uint8_t zll__pg, zll__cx0, zll__cx1, zll__ticks;
static uint8_t pb[128];                 /* the one page buffer */
static uint8_t dirty, dx0 = 255, dx1;   /* pages to redraw (bits) and their column range */
static uint8_t inverted;
static uint16_t sent;
static uint32_t last_tick;

/* ------------------------------------------------------------ drawing into the page */

void zll__colbits(int16_t x, int16_t y, uint8_t b, uint8_t mode)
{
	if (x < zll__cx0 || x >= zll__cx1) return;
	int16_t o = y - (int16_t)(zll__pg * 8);
	if (o >= 8 || o <= -8) return;
	uint8_t m = o >= 0 ? (uint8_t)(b << o) : (uint8_t)(b >> -o);
	if (mode == SET) pb[x] |= m; else if (mode == CLR) pb[x] &= (uint8_t)~m; else pb[x] ^= m;
}

void zll__px(int16_t x, int16_t y, uint8_t mode) { zll__colbits(x, y, 1, mode); }

void zll__rect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t mode)
{
	int16_t top = (int16_t)(zll__pg * 8), r0 = y > top ? y : top, r1 = y + h < top + 8 ? y + h : top + 8;
	if (r0 >= r1) return;
	uint8_t m = (uint8_t)(((1u << (r1 - r0)) - 1) << (r0 - top));
	int16_t a = x > zll__cx0 ? x : zll__cx0, b = x + w < zll__cx1 ? x + w : zll__cx1;
	for (int16_t i = a; i < b; i++) { if (mode == SET) pb[i] |= m; else if (mode == CLR) pb[i] &= (uint8_t)~m; else pb[i] ^= m; }
}

void zll__box(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t mode)
{
	rect(x + 1, y, w - 2, 1, mode); rect(x + 1, y + h - 1, w - 2, 1, mode);
	rect(x, y + 1, 1, h - 2, mode); rect(x + w - 1, y + 1, 1, h - 2, mode);
}

void zll__line(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
	int16_t dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0, sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
	if (y0 >= (zll__pg + 1) * 8 && y1 >= (zll__pg + 1) * 8) return;   /* whole line below this page */
	if (y0 < zll__pg * 8 && y1 < zll__pg * 8) return;
	for (;;) {
		px(x0, y0, SET);
		if (x0 == x1 && y0 == y1) return;
		int16_t e2 = 2 * e;
		if (e2 >= dy) { e += dy; x0 += sx; }
		if (e2 <= dx) { e += dx; y0 += sy; }
	}
}

void zll__circle(int16_t cx, int16_t cy, int16_t r, uint8_t mode, bool fill)
{
	int16_t x = r, y = 0, e = 1 - r;
	while (x >= y) {
		if (fill) {
			rect(cx - x, cy - y, 2 * x + 1, 1, mode); rect(cx - x, cy + y, 2 * x + 1, 1, mode);
			rect(cx - y, cy - x, 2 * y + 1, 1, mode); rect(cx - y, cy + x, 2 * y + 1, 1, mode);
		} else {
			px(cx + x, cy + y, mode); px(cx - x, cy + y, mode); px(cx + x, cy - y, mode); px(cx - x, cy - y, mode);
			px(cx + y, cy + x, mode); px(cx - y, cy + x, mode); px(cx + y, cy - x, mode); px(cx - y, cy - x, mode);
		}
		y++;
		if (e < 0) e += 2 * y + 1; else { x--; e += 2 * (y - x) + 1; }
	}
}

char zll__tc(const char *s, bool pgm) { return pgm ? (char)zll_rd(s) : *s; }

uint8_t zll__text_w(const char *s, bool pgm, char stop)
{
	uint8_t n = 0;
	if (!s) return 0;
	for (char c; (c = tc(s, pgm)) && c != stop; s++) n++;
	return n ? (uint8_t)(n * 6 - 1) : 0;
}

/* Text (5x7 + 1 space); stops at '\0' or at `stop`. scale 1..4. Returns the width. */
int16_t zll__text(int16_t x, int16_t y, const char *s, bool pgm, char stop, uint8_t mode, uint8_t scale)
{
	int16_t x0 = x;
	if (!s) return 0;
	if (y >= (zll__pg + 1) * 8 || y + 7 * scale <= zll__pg * 8) {   /* not on this page: only measure */
		uint8_t n = 0;
		for (char c; (c = tc(s, pgm)) && c != stop; s++) n++;
		return n ? (int16_t)(n * 6 * scale - scale) : 0;
	}
	for (char c; (c = tc(s, pgm)) && c != stop; s++) {
		uint8_t g = (uint8_t)c;
		g = (g < 32 || g > 135) ? '?' - 32 : g - 32;
		if (x >= zll__cx1) { x += 6 * scale; continue; }
		if (x + 6 * scale <= zll__cx0) { x += 6 * scale; continue; }
		for (uint8_t k = 0; k < 5; k++, x += scale) {
			uint8_t col = zll_rd(&zll_font5x7[g][k]);
			if (scale == 1) zll__colbits(x, y, col, mode);
			else for (uint8_t r = 0; r < 7; r++) if (col & (1 << r)) rect(x, y + r * scale, scale, scale, mode);
		}
		x += scale;
	}
	return x - x0 - scale;
}

/* number to text: val with `dec` digits after the point */
char *zll__fmt(char *b, int16_t v, uint8_t dec)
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

/* sin of k * 15 degrees, * 64 */
static const int8_t q15[7] ZLL_PROGMEM = { 0, 17, 32, 45, 55, 62, 64 };
static int16_t s15(int16_t k)
{
	k %= 24; if (k < 0) k += 24;
	uint8_t i = (uint8_t)(k % 12);
	int16_t v = (int8_t)zll_rd(&q15[i <= 6 ? i : 12 - i]);
	return k < 12 ? v : -v;
}
void zll__polar(int16_t a, int16_t r, int16_t *dx, int16_t *dy)
{
	a %= 384; if (a < 0) a += 384;
	int16_t k = a / 16, f = a % 16;
	int16_t s = (s15(k) * (16 - f) + s15(k + 1) * f) / 16, c = (s15(k + 6) * (16 - f) + s15(k + 7) * f) / 16;
	*dx = (int16_t)((int32_t)s * r / 64);
	*dy = (int16_t)(-(int32_t)c * r / 64);
}

const char *zll__item(const char *s, bool pgm, uint8_t i)
{
	while (s && i) { char c = tc(s, pgm); if (!c) return NULL; if (c == '\n') i--; s++; }
	return s;
}
uint8_t zll__count(const char *s, bool pgm, char sep)
{
	uint8_t n = 1;
	if (!s) return 0;
	for (char c; (c = tc(s, pgm)); s++) if (c == sep) n++;
	return n;
}

void zll__clip(int16_t x0, int16_t x1, uint8_t *s0, uint8_t *s1)
{
	*s0 = zll__cx0; *s1 = zll__cx1;
	if (x0 > zll__cx0) zll__cx0 = (uint8_t)(x0 < 0 ? 0 : x0);
	if (x1 < zll__cx1) zll__cx1 = (uint8_t)(x1 < 0 ? 0 : x1);
	if (zll__cx1 < zll__cx0) zll__cx1 = zll__cx0;
}

int16_t zll__span(const zll_obj *o) { int16_t s = o->max - o->min; return s ? s : 1; }

/* ------------------------------------------------------------ dirty pages and render */

void zll_invalidate(zll_obj *o)
{
	if (!zll__D) return;
	int16_t m = (o->flags & ZLL_FOCUSABLE) ? 1 : 0;           /* focus marks may reach 1 px out */
	int16_t y0 = o->y - m, y1 = o->y + o->h - 1 + m;
	if (y0 < 0) y0 = 0;
	if (y1 >= zll__D->h) y1 = zll__D->h - 1;
	for (int16_t p = y0 / 8; p <= y1 / 8; p++) dirty |= (uint8_t)(1 << p);
	int16_t a = o->x > 0 ? o->x - 1 : 0, b = o->x + o->w + 1;
	if (b > zll__D->w) b = zll__D->w;
	if (a < dx0) dx0 = (uint8_t)a;
	if (b > dx1) dx1 = (uint8_t)b;
}

static void all_dirty(void) { dirty = 0xFF; dx0 = 0; dx1 = zll__D->w; }

void zll_render(void)
{
	if (!zll__D || !dirty || dx1 <= dx0) { dirty = 0; return; }
	uint8_t c0 = dx0, c1 = dx1;
	for (zll__pg = 0; zll__pg < zll__D->h / 8; zll__pg++) {
		if (!(dirty & (1 << zll__pg))) continue;
		zll__cx0 = c0; zll__cx1 = c1;
		memset(pb + c0, 0, (size_t)(c1 - c0));
		for (zll_obj *o = zll__S ? zll__S->first : NULL; o; o = o->next)
			if (!(o->flags & ZLL_HIDDEN) && o->y < (zll__pg + 1) * 8 && o->y + o->h > zll__pg * 8 && o->x < c1 && o->x + o->w + 1 > c0) {
				o->fn(o, ZLL_OP_DRAW, 0);
				zll__cx0 = c0; zll__cx1 = c1;         /* a widget may have narrowed the clip */
			}
		if (inverted) for (uint8_t i = c0; i < c1; i++) pb[i] = (uint8_t)~pb[i];
		zll__D->send(zll__D, zll__pg, c0, c1, pb + c0);
		sent++;
	}
	dirty = 0; dx0 = 255; dx1 = 0;
}

uint16_t zll_pages_sent(void) { return sent; }

void zll_init(zll_display *d)
{
	zll__D = d; zll__S = NULL; zll__focus = zll__edit = zll__modal = NULL;
	sent = 0; dirty = 0; dx0 = 255; dx1 = 0; inverted = 0; last_tick = 0;
}

void zll_set_inverted(bool on) { inverted = on; if (zll__D) { all_dirty(); zll_render(); } }

void zll_add(zll_screen *s, zll_obj *o)
{
	o->next = NULL;
	zll_obj **pp = &s->first;
	while (*pp) { if (*pp == o) return; pp = &(*pp)->next; }
	*pp = o;
	if (s == zll__S) zll_invalidate(o);
}

void zll_remove(zll_screen *s, zll_obj *o)
{
	for (zll_obj **pp = &s->first; *pp; pp = &(*pp)->next)
		if (*pp == o) {
			*pp = o->next; o->next = NULL;
			if (s == zll__S) {
				zll_invalidate(o);
				if (zll__focus == o) zll__focus = NULL;
				if (zll__edit == o) zll__edit = NULL;
				if (zll__modal == o) zll__modal = NULL;
			}
			return;
		}
}

void zll_show(zll_screen *s)
{
	if (zll__focus) zll__focus->flags &= (uint8_t)~ZLL_FOCUSED;
	zll__focus = zll__edit = zll__modal = NULL;
	zll__S = s;
	for (zll_obj *o = s->first; o; o = o->next)
		if ((o->flags & (ZLL_FOCUSABLE | ZLL_HIDDEN)) == ZLL_FOCUSABLE) { zll_focus(o); break; }
	all_dirty();
	zll_render();
}

zll_screen *zll_current(void) { return zll__S; }

/* ------------------------------------------------------------ setters */

void zll_set_value(zll_obj *o, int16_t v)
{
	uint8_t t = o->type;
	if (t == ZLL_BAR || t == ZLL_SLIDER || t == ZLL_GAUGE || t == ZLL_SPINBOX || t == ZLL_KNOB || t == ZLL_THERMO || t == ZLL_TANK) {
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
void zll_focus(zll_obj *o)
{
	if (zll__edit && zll__edit != o) { zll_invalidate(zll__edit); zll__edit = NULL; }
	if (zll__focus) { zll__focus->flags &= (uint8_t)~ZLL_FOCUSED; zll_invalidate(zll__focus); }
	zll__focus = o;
	if (o) { o->flags |= ZLL_FOCUSED; zll_invalidate(o); }
}
zll_obj *zll_focused(void) { return zll__focus; }
bool zll_editing(const zll_obj *o) { return o && zll__edit == o; }

void zll__init(zll_obj *o, uint8_t type, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *t, uint8_t flags,
               uint8_t (*fn)(zll_obj *, uint8_t, uint8_t))
{
	memset(o, 0, sizeof *o);
	o->type = type; o->x = x; o->y = y; o->w = w; o->h = h; o->text = t; o->flags = flags; o->fn = fn;
}

void zll__changed(zll_obj *o) { zll_invalidate(o); if (o->cb) o->cb(o, ZLL_EV_CHANGE); }

uint8_t zll__edit_key(zll_obj *o, uint8_t k)
{
	if (zll__edit != o) {
		if (k == ZLL_KEY_OK) { zll__edit = o; zll_invalidate(o); return 1; }
		return 0;
	}
	if (k == ZLL_KEY_OK || k == ZLL_KEY_BACK) { zll__edit = NULL; zll_invalidate(o); return k == ZLL_KEY_OK ? 3 : 4; }
	return 2;
}

/* ------------------------------------------------------------ input and time */

static zll_obj *next_focus(zll_obj *from, bool back)
{
	zll_obj *first = NULL, *prev = NULL, *last = NULL, *after = NULL;
	bool seen = false;
	for (zll_obj *o = zll__S ? zll__S->first : NULL; o; o = o->next) {
		if ((o->flags & (ZLL_FOCUSABLE | ZLL_HIDDEN)) != ZLL_FOCUSABLE) continue;
		if (!first) first = o;
		if (o == from) { seen = true; prev = last; }
		else if (seen && !after) after = o;
		last = o;
	}
	if (!from || !seen) return first;
	if (back) return prev ? prev : last;
	return after ? after : first;
}

void zll_key(uint8_t k)
{
	zll_obj *f = zll__modal ? zll__modal : zll__focus;
	if (!f) { zll_focus(next_focus(NULL, false)); zll_render(); return; }
	if (f->fn(f, ZLL_OP_KEY, k)) { zll_render(); return; }
	if (!zll__modal) {
		if (k == ZLL_KEY_UP || k == ZLL_KEY_DOWN || k == ZLL_KEY_LEFT || k == ZLL_KEY_RIGHT)
			zll_focus(next_focus(f, k == ZLL_KEY_UP || k == ZLL_KEY_LEFT));
		else if (k == ZLL_KEY_OK && f->cb) f->cb(f, ZLL_EV_CLICK);
		else if (k == ZLL_KEY_BACK && f->cb) f->cb(f, ZLL_EV_BACK);
	}
	zll_render();
}

void zll_tick(uint32_t now)
{
	if (now - last_tick >= 100) {
		last_tick = now;
		zll__ticks++;
		for (zll_obj *o = zll__S ? zll__S->first : NULL, *n; o; o = n) {
			n = o->next;                                   /* a toast may take itself away */
			if (!(o->flags & ZLL_HIDDEN)) o->fn(o, ZLL_OP_TICK, zll__ticks);
		}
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

static void oled_send(zll_display *d, uint8_t page, uint8_t x0, uint8_t x1, const uint8_t *p)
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
		o->write(o->user, 0x40, p + (i - x0), n);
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
void zll_oled_flip(zll_oled *o, bool up) { uint8_t c[2] = { (uint8_t)(up ? 0xA0 : 0xA1), (uint8_t)(up ? 0xC0 : 0xC8) }; oled_cmds(o, c, 2); }
