/* w_text.c: button matrix, text area and on-screen keyboard. */
#include "zl_ui_int.h"

#include <stdio.h>

/* ================================================================== button matrix */

/* Map: items split by '\n', rows split by "\n\n". An item may start with a byte 1..9
 * that is its width (default 1). */
typedef struct { zl_ui_obj o; char *map; int16_t n, pressed, sel, checked, mark; uint8_t one_checked; } btns_t;      /* mark: number + 1 of a key in the accent colour */

static int item_w(const char *t) { return (*t >= 1 && *t <= 9) ? *t : 1; }
static const char *item_txt(const char *t) { return (*t >= 1 && *t <= 9) ? t + 1 : t; }

/* Walk the map: calls fn for every cell with its area. Returns the cell count. */
typedef void (*cell_fn)(btns_t *b, int idx, const char *txt, int tlen, const zl_ui_area *a, void *ctx);
static int cells(btns_t *b, cell_fn fn, void *ctx)
{
	zl_ui_obj *o = &b->o;
	zl_ui_area in; zl_ui_inner(o, &in);
	const char *m = b->map ? b->map : "";
	int rows = 1;
	for (const char *p = m; *p; p++) if (p[0] == '\n' && p[1] == '\n') { rows++; p++; }
	int gap = o->st.gap, rh = (zl_ui_ah(&in) - gap * (rows - 1)) / rows, idx = 0;
	const char *p = m;
	for (int r = 0; r < rows; r++) {
		const char *re = strstr(p, "\n\n");
		if (!re) re = p + strlen(p);
		int tot = 0, cnt = 0;
		for (const char *q = p; q < re;) {
			const char *e = memchr(q, '\n', (size_t)(re - q)); if (!e) e = re;
			tot += item_w(q); cnt++; q = e < re ? e + 1 : re;
		}
		int y = in.y0 + r * (rh + gap), x = in.x0, avail = zl_ui_aw(&in) - gap * (cnt - 1), acc = 0;
		for (const char *q = p; q < re;) {
			const char *e = memchr(q, '\n', (size_t)(re - q)); if (!e) e = re;
			int w0 = avail * acc / ZMAX(1, tot);
			acc += item_w(q);
			int w1 = avail * acc / ZMAX(1, tot);
			zl_ui_area a = { (zl_coord)(x + w0), (zl_coord)y, (zl_coord)(x + w1), (zl_coord)(y + rh) };
			x += gap;
			const char *t = item_txt(q);
			if (fn) fn(b, idx, t, (int)(e - t), &a, ctx);
			idx++;
			q = e < re ? e + 1 : re;
		}
		p = *re ? re + 2 : re;
	}
	return idx;
}

static void cell_draw(btns_t *b, int i, const char *t, int n, const zl_ui_area *a, void *ctx)
{
	zl_ui_draw *d = ctx;
	const zl_ui_theme *th = &G.theme;
	bool on = i == b->pressed, ck = i == b->checked;
	zl_color bg = ck ? b->o.st.accent : on ? zl_ui_mix(th->surface2, th->primary, 90) : th->surface;
	/* dark themes: a key a little lighter than surface2 (the keyboard's own background), so
	 * every key, the space bar too, shows as a key and the labels don't run together */
	if (th->dark && !ck && !on) bg = zl_ui_mix(th->surface2, th->text, 30);
	zl_ui_draw_rect(d, a, bg, 255, b->o.st.radius);
	if (!ck) zl_ui_draw_border(d, a, th->dark ? zl_ui_mix(th->surface2, th->text, 55) : th->border, 255, b->o.st.radius, 1);
	if (n == 1 && t[0] == ' ') {                       /* space: draw the open box sign under the middle */
		int aw = a->x1 - a->x0, ah = a->y1 - a->y0;
		int w = ZMAX(10, ZMIN(aw / 3, 48)), h = ZMAX(4, ah / 5), th2 = ah >= 30 ? 2 : 1;
		int x0 = (a->x0 + a->x1 - w) / 2, y1 = a->y0 + ah * 2 / 3;
		zl_color c = ck ? th->on_primary : th->muted;
		zl_ui_area bar = { (zl_coord)x0, (zl_coord)(y1 - th2), (zl_coord)(x0 + w), (zl_coord)y1 };
		zl_ui_area l = { (zl_coord)x0, (zl_coord)(y1 - h), (zl_coord)(x0 + th2), (zl_coord)y1 };
		zl_ui_area r = { (zl_coord)(x0 + w - th2), (zl_coord)(y1 - h), (zl_coord)(x0 + w), (zl_coord)y1 };
		zl_ui_draw_rect(d, &bar, c, 255, 0); zl_ui_draw_rect(d, &l, c, 255, 0); zl_ui_draw_rect(d, &r, c, 255, 0);
		return;
	}
	char buf[40]; snprintf(buf, sizeof buf, "%.*s", n, t);
	zl_ui_draw_text(d, a, buf, b->o.st.font, ck ? th->on_primary : i + 1 == b->mark ? b->o.st.accent : zl_ui_own_text(&b->o), 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
}

static void btns_draw(zl_ui_obj *o, zl_ui_draw *d) { cells((btns_t *)o, cell_draw, d); }

struct find { int x, y, hit; };
static void cell_find(btns_t *b, int i, const char *t, int n, const zl_ui_area *a, void *ctx)
{
	(void)b; (void)t; (void)n;
	struct find *f = ctx;
	if (zl_ui_area_in(a, f->x, f->y)) f->hit = i;
}

struct get { int want; const char *t; int n; zl_ui_area a; };
static void cell_get(btns_t *b, int i, const char *t, int n, const zl_ui_area *a, void *ctx)
{
	(void)b;
	struct get *g = ctx;
	if (i == g->want) { g->t = t; g->n = n; g->a = *a; }
}

static void cell_invalidate(btns_t *b, int i)
{
	if (i < 0) return;
	struct get g = { i, NULL, 0, { 0, 0, 0, 0 } };
	cells(b, cell_get, &g);
	if (g.t) zl_ui_invalidate_area(&g.a);
}

static void btns_event(zl_ui_obj *o, zl_ui_event *e)
{
	btns_t *b = (btns_t *)o;
	if (e->target != o) return;
	if (e->code == ZL_UI_EV_PRESSED || e->code == ZL_UI_EV_PRESSING) {
		struct find f = { e->x, e->y, -1 };
		cells(b, cell_find, &f);
		if (f.hit != b->pressed) { cell_invalidate(b, b->pressed); b->pressed = (int16_t)f.hit; cell_invalidate(b, b->pressed); }
	} else if (e->code == ZL_UI_EV_RELEASED || e->code == ZL_UI_EV_PRESS_LOST) {
		int p = b->pressed;
		cell_invalidate(b, p);
		b->pressed = -1;
		if (e->code == ZL_UI_EV_RELEASED && p >= 0) {
			b->sel = (int16_t)p;
			if (b->one_checked) { cell_invalidate(b, b->checked); b->checked = (int16_t)p; cell_invalidate(b, p); }
			zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, p);
		}
	} else if (e->code == ZL_UI_EV_KEY) {
		int n = b->n;
		if (e->key == ZL_UI_KEY_RIGHT || e->key == ZL_UI_KEY_LEFT) {
			cell_invalidate(b, b->sel);
			b->sel = (int16_t)((b->sel + (e->key == ZL_UI_KEY_RIGHT ? 1 : n - 1)) % ZMAX(1, n));
			b->pressed = b->sel; cell_invalidate(b, b->sel);
		} else if (e->key == ZL_UI_KEY_ENTER && b->sel >= 0) zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, b->sel);
	}
}

static void btns_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	btns_t *b = (btns_t *)o;
	int rows = 1;
	for (const char *p = b->map ? b->map : ""; *p; p++) if (p[0] == '\n' && p[1] == '\n') { rows++; p++; }
	*w = (zl_coord)(*w > 0 ? *w : G.theme.touch * 6);
	*h = (zl_coord)(rows * G.theme.touch + (rows - 1) * o->st.gap);
}
static void btns_destroy(zl_ui_obj *o) { zl_ui_free(((btns_t *)o)->map); }
static void btns_style(zl_ui_obj *o) { o->st.radius = (uint8_t)(G.theme.radius / 2 + 2); o->st.gap = (uint8_t)(G.theme.gap / 2 + 1); }
static void btns_init(zl_ui_obj *o)
{
	btns_t *b = (btns_t *)o;
	b->pressed = b->sel = b->checked = -1;
	o->w = ZL_UI_FILL;
	o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE | ZL_UI_PRESS_LOCK;
}
static const zl_ui_class btns_class = { .name = "buttons", .size = sizeof(btns_t), .init = btns_init, .style = btns_style,
	.draw = btns_draw, .event = btns_event, .content = btns_content, .destroy = btns_destroy };

void zl_ui_buttons_set_map(zl_ui_obj *o, const char *map)
{
	btns_t *b = (btns_t *)o;
	char *m = zl_ui_strdup(map);
	if (!m) return;
	zl_ui_free(b->map);
	b->map = m;
	b->n = (int16_t)cells(b, NULL, NULL);
	b->pressed = -1;
	if (b->checked >= b->n) b->checked = -1;
	G.layout_dirty = true;
	zl_ui_invalidate(o);
}

static zl_ui_obj *btns_make(const zl_ui_class *c, zl_ui_obj *parent, const char *map)
{
	zl_ui_obj *o = zl_ui_obj_make(c, zl_ui_or_screen(parent));
	if (o) zl_ui_buttons_set_map(o, map);
	return o;
}
zl_ui_obj *zl_ui_buttons_create(zl_ui_obj *parent, const char *map) { return btns_make(&btns_class, parent, map); }
int zl_ui_buttons_selected(const zl_ui_obj *o) { return ((const btns_t *)o)->sel; }
const char *zl_ui_buttons_text(const zl_ui_obj *o, int idx)
{
	static char buf[40];
	struct get g = { idx, NULL, 0, { 0, 0, 0, 0 } };
	cells((btns_t *)o, cell_get, &g);
	if (!g.t) return "";
	snprintf(buf, sizeof buf, "%.*s", g.n, g.t);
	return buf;
}
void zl_ui_buttons_check(zl_ui_obj *o, int idx)
{
	btns_t *b = (btns_t *)o;
	if (b->checked == idx) return;
	cell_invalidate(b, b->checked); b->checked = (int16_t)idx; b->sel = (int16_t)idx; cell_invalidate(b, idx);
}
void zl_ui_buttons_set_checkable(zl_ui_obj *o, bool one) { btns_t *b = (btns_t *)o; b->one_checked = one; if (one && b->checked < 0) b->checked = 0; zl_ui_invalidate(o); }

/* ================================================================== text area */

typedef struct { zl_ui_obj o; char *text, *ph; uint16_t len, cap, max, cur, sel; uint8_t one_line, password; int16_t hs; } ta_t;
/* selected: from sel to cur, sel = 0xffff none */
#define NOSEL 0xffff
static bool ta_sel(const ta_t *t, int *a, int *b) { if (t->sel == NOSEL || t->sel == t->cur) return false; *a = ZMIN(t->sel, t->cur); *b = ZMAX(t->sel, t->cur); return true; }

static bool ta_reserve(ta_t *t, size_t need)
{
	if (need + 1 <= t->cap) return true;
	size_t nc = ZMAX(need + 1, (size_t)t->cap * 2 + 16);
	char *n = zl_ui_alloc(nc);
	if (!n) return false;
	if (t->text) memcpy(n, t->text, t->len + 1u);
	zl_ui_free(t->text);
	t->text = n; t->cap = (uint16_t)nc;
	return true;
}

/* Text shown (dots for passwords) and where the cursor goes in it. */
static const char *ta_shown(ta_t *t, char *buf, size_t n, int *cur)
{
	if (!t->password) { *cur = t->cur; return t->text; }
	size_t o = 0; int c = 0;
	for (const char *s = t->text; *s && o + 4 < n;) {
		if (s - t->text == t->cur) *cur = (int)o;
		zl_ui_utf8_next(&s);
		memcpy(buf + o, ZL_UI_SYM_BULLET, 3); o += 3; c++;
	}
	if (t->cur == t->len) *cur = (int)o;
	buf[o] = 0;
	return buf;
}

/* the text runs from the right: its first letter is Hebrew or Arabic */
static bool ta_rtl(const char *s)
{
	while (*s) {
		uint32_t c = zl_ui_utf8_next(&s);
		if ((c >= 0x590 && c < 0x900) || (c >= 0xFB1D && c <= 0xFEFC)) return true;
		if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c >= 0xAA) return false;
	}
	return false;
}
static void ta_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	ta_t *t = (ta_t *)o;
	const zl_ui_theme *th = &G.theme;
	zl_ui_area in; zl_ui_inner(o, &in);
	const zl_ui_font *f = o->st.font;
	bool foc = o->flags & ZL_UI_FOCUSED;
	if (foc) zl_ui_draw_border(d, &o->a, o->st.accent, 255, o->st.radius, ZMAX(2, th->border_w));
	zl_ui_area save = d->clip;
	zl_ui_area_clip(&d->clip, &d->clip, &in);
	if (!t->len) {
		if (t->ph) zl_ui_draw_text(d, &in, t->ph, f, th->muted, 255, ZL_UI_ALIGN_LEFT, t->one_line ? ZL_UI_TEXT_VCENTER : ZL_UI_TEXT_WRAP);
		if (foc) { zl_ui_area c = { in.x0, (zl_coord)(in.y0 + (t->one_line ? (zl_ui_ah(&in) - f->line_h) / 2 : 0)), (zl_coord)(in.x0 + 2), 0 }; c.y1 = (zl_coord)(c.y0 + f->line_h); zl_ui_draw_rect(d, &c, o->st.accent, 255, 0); }
		d->clip = save;
		return;
	}
	char pw[256]; int cur = 0;
	const char *s = ta_shown(t, pw, sizeof pw, &cur);
	int sa = 0, sb = 0;
	bool sel = !t->password && ta_sel(t, &sa, &sb), rtl = !t->password && ta_rtl(s);
#define TA_X(px, from) (rtl ? (zl_coord)((from) - (px)) : (zl_coord)((from) + (px)))        /* px pixels after the start of the line */
	if (t->one_line) {
		int cx = zl_ui_text_width(s, f, cur), w = zl_ui_aw(&in);
		if (cx - t->hs > w - 4) t->hs = (int16_t)(cx - w + 4);       /* keep the cursor visible */
		if (cx - t->hs < 0) t->hs = (int16_t)cx;
		int st0 = rtl ? in.x1 + t->hs : in.x0 - t->hs;
		zl_ui_area ta = rtl ? (zl_ui_area){ (zl_coord)(st0 - ZMAX(w, zl_ui_text_width(s, f, -1) + 2)), in.y0, (zl_coord)st0, in.y1 } : (zl_ui_area){ (zl_coord)(in.x0 - t->hs), in.y0, (zl_coord)(in.x1 + 32000 > 32767 ? 32767 : in.x1 + 32000), in.y1 };
		if (sel) { int y = in.y0 + (zl_ui_ah(&in) - f->line_h) / 2; zl_coord x0 = TA_X(zl_ui_text_width(s, f, rtl ? sb : sa), st0), x1 = TA_X(zl_ui_text_width(s, f, rtl ? sa : sb), st0); zl_ui_draw_rect(d, &(zl_ui_area){ x0, (zl_coord)y, x1, (zl_coord)(y + f->line_h) }, o->st.accent, 90, 0); }
		zl_ui_draw_text(d, &ta, s, f, o->st.text, 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_VCENTER);
		if (foc) { zl_ui_area c = { (zl_coord)(TA_X(cx, st0) - (rtl ? 2 : 0)), (zl_coord)(in.y0 + (zl_ui_ah(&in) - f->line_h) / 2), 0, 0 }; c.x1 = (zl_coord)(c.x0 + 2); c.y1 = (zl_coord)(c.y0 + f->line_h); zl_ui_draw_rect(d, &c, o->st.accent, 255, 0); }
	} else {
		if (sel) {
			const char *p = s; int lw;
			for (int y = in.y0; *p && y < in.y1; y += f->line_h) {
				int n = zl_ui_text_line_end(p, f, zl_ui_aw(&in), true, &lw), st = (int)(p - s), a = ZMAX(sa, st), b = ZMIN(sb, st + n);
				if (b > a) zl_ui_draw_rect(d, &(zl_ui_area){ TA_X(zl_ui_text_width(p, f, (rtl ? b : a) - st), rtl ? in.x1 : in.x0), (zl_coord)y, TA_X(zl_ui_text_width(p, f, (rtl ? a : b) - st), rtl ? in.x1 : in.x0), (zl_coord)(y + f->line_h) }, o->st.accent, 90, 0);
				p += n; if (*p == '\n' || *p == ' ') p++;
			}
		}
		zl_ui_draw_text(d, &in, s, f, o->st.text, 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_WRAP);
		if (foc) {                                         /* find the cursor's line */
			const char *p = s; int y = in.y0, lw;
			while (1) {
				int n = zl_ui_text_line_end(p, f, zl_ui_aw(&in), true, &lw);
				int st = (int)(p - s);
				if (cur <= st + n || !p[n]) {
					int cx = zl_ui_text_width(p, f, cur - st);
					zl_coord x = (zl_coord)(TA_X(cx, rtl ? in.x1 : in.x0) - (rtl ? 2 : 0));
					zl_ui_area c = { x, (zl_coord)y, (zl_coord)(x + 2), (zl_coord)(y + f->line_h) };
					zl_ui_draw_rect(d, &c, o->st.accent, 255, 0);
					break;
				}
				p += n; if (*p == '\n' || *p == ' ') p++;
				y += f->line_h;
			}
		}
	}
	d->clip = save;
}

static void ta_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	ta_t *t = (ta_t *)o;
	*w = (zl_coord)(*w > 0 ? *w : G.theme.touch * 5);
	*h = (zl_coord)(o->st.font->line_h * (t->one_line ? 1 : 3));
}

/* takes the selected text away; true if there was some */
static bool ta_drop(ta_t *t)
{
	int a, b;
	bool any = ta_sel(t, &a, &b);
	t->sel = NOSEL;
	if (!any) return false;
	memmove(t->text + a, t->text + b, t->len - (size_t)b + 1u);
	t->len = (uint16_t)(t->len - (b - a)); t->cur = (uint16_t)a;
	return true;
}
/* the byte of the text at a point of the screen */
static int ta_index(zl_ui_obj *o, int x, int y)
{
	ta_t *t = (ta_t *)o;
	const zl_ui_font *f = o->st.font;
	zl_ui_area in; zl_ui_inner(o, &in);
	if (!t->len) return 0;
	if (t->password) return t->len;
	const char *s = t->text, *p = s;
	int n = t->len, lw;
	x = ta_rtl(s) ? in.x1 - x : x - in.x0;
	if (t->one_line) x += t->hs;
	else for (int ly = in.y0; ; ly += f->line_h) {
		n = zl_ui_text_line_end(p, f, zl_ui_aw(&in), true, &lw);
		if (y < ly + f->line_h || !p[n]) break;
		p += n + 1;
	}
	int at = 0, was = 0;
	while (at < n) {                                       /* the nearest gap between two letters */
		int nx = at + 1;
		while (nx < n && ((unsigned char)p[nx] & 0xC0) == 0x80) nx++;
		int w = zl_ui_text_width(p, f, nx);
		if (x < (was + w) / 2) break;
		was = w; at = nx;
	}
	return (int)(p - s) + at;
}
static void ta_word(ta_t *t, int at)
{
	int a = ZMIN(at, t->len), b = a;
#define SP(c) ((c) == ' ' || (c) == '\n')
	if (a && (a == t->len || SP(t->text[a]))) a--;
	while (a > 0 && !SP(t->text[a - 1])) a--;
	while (b < t->len && !SP(t->text[b])) b++;
#undef SP
	t->sel = (uint16_t)a; t->cur = (uint16_t)b;
}
void zl_ui_textarea_add(zl_ui_obj *o, const char *u)
{
	ta_t *t = (ta_t *)o;
	size_t n = strlen(u);
	if (t->one_line && strchr(u, '\n')) return;
	ta_drop(t);
	if (t->max && t->len + n > t->max) return;
	if (!ta_reserve(t, t->len + n)) return;
	memmove(t->text + t->cur + n, t->text + t->cur, t->len - t->cur + 1u);
	memcpy(t->text + t->cur, u, n);
	t->len = (uint16_t)(t->len + n); t->cur = (uint16_t)(t->cur + n);
	zl_ui_invalidate(o);
	zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, 0);
}

void zl_ui_textarea_backspace(zl_ui_obj *o)
{
	ta_t *t = (ta_t *)o;
	if (ta_drop(t)) { zl_ui_invalidate(o); zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, 0); return; }
	if (!t->cur) return;
	int s = t->cur - 1;
	while (s > 0 && ((unsigned char)t->text[s] & 0xC0) == 0x80) s--;    /* whole UTF-8 char */
	memmove(t->text + s, t->text + t->cur, t->len - t->cur + 1u);
	t->len = (uint16_t)(t->len - (t->cur - s)); t->cur = (uint16_t)s;
	zl_ui_invalidate(o);
	zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, 0);
}

static void ta_event(zl_ui_obj *o, zl_ui_event *e)
{
	ta_t *t = (ta_t *)o;
	if (e->target != o) return;
	if (e->code == ZL_UI_EV_FOCUSED || e->code == ZL_UI_EV_DEFOCUSED) zl_ui_invalidate(o);
	if (e->code == ZL_UI_EV_CLICKED) { t->cur = (uint16_t)ta_index(o, e->x, e->y); t->sel = NOSEL; zl_ui_invalidate(o); }
	if ((e->code == ZL_UI_EV_DOUBLE_CLICKED || e->code == ZL_UI_EV_LONG_PRESSED) && t->len && !t->password) { ta_word(t, ta_index(o, e->x, e->y)); zl_ui_invalidate(o); }
	if (e->code == ZL_UI_EV_PRESSING && G.long_sent && t->sel != NOSEL) { t->cur = (uint16_t)ta_index(o, e->x, e->y); zl_ui_invalidate(o); }
	if (e->code != ZL_UI_EV_KEY) return;
	uint32_t k = e->key;
	if (k == ZL_UI_KEY_LEFT || k == ZL_UI_KEY_RIGHT || k == ZL_UI_KEY_HOME || k == ZL_UI_KEY_END) t->sel = NOSEL;
	if (k == ZL_UI_KEY_BACKSPACE) zl_ui_textarea_backspace(o);
	else if (k == ZL_UI_KEY_LEFT && t->cur) { do t->cur--; while (t->cur && ((unsigned char)t->text[t->cur] & 0xC0) == 0x80); zl_ui_invalidate(o); }
	else if (k == ZL_UI_KEY_RIGHT && t->cur < t->len) { do t->cur++; while (t->cur < t->len && ((unsigned char)t->text[t->cur] & 0xC0) == 0x80); zl_ui_invalidate(o); }
	else if (k == ZL_UI_KEY_HOME) { t->cur = 0; zl_ui_invalidate(o); }
	else if (k == ZL_UI_KEY_END) { t->cur = t->len; zl_ui_invalidate(o); }
	else if (k == ZL_UI_KEY_ENTER) { if (t->one_line) zl_ui_send(o, ZL_UI_EV_READY, 0); else zl_ui_textarea_add(o, "\n"); }
	else if (k >= 32 && k != ZL_UI_KEY_DEL) {
		char b[5] = { 0 };
		if (k < 0x80) b[0] = (char)k;
		else if (k < 0x800) { b[0] = (char)(0xC0 | k >> 6); b[1] = (char)(0x80 | (k & 63)); }
		else if (k < 0x10000) { b[0] = (char)(0xE0 | k >> 12); b[1] = (char)(0x80 | ((k >> 6) & 63)); b[2] = (char)(0x80 | (k & 63)); }
		else { b[0] = (char)(0xF0 | k >> 18); b[1] = (char)(0x80 | ((k >> 12) & 63)); b[2] = (char)(0x80 | ((k >> 6) & 63)); b[3] = (char)(0x80 | (k & 63)); }
		zl_ui_textarea_add(o, b);
	}
}

static void ta_style(zl_ui_obj *o)
{
	const zl_ui_theme *t = &G.theme;
	o->st.bg = t->surface; o->st.bg_opa = 255; o->st.border = t->border; o->st.border_w = t->border_w;
	o->st.radius = t->radius; o->st.pad = t->pad; o->st.pad_v = (uint8_t)(t->pad * 2 / 3 + 2);
}
static void ta_init(zl_ui_obj *o) { o->w = ZL_UI_FILL; o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE; }
static void ta_destroy(zl_ui_obj *o) { zl_ui_free(((ta_t *)o)->text); zl_ui_free(((ta_t *)o)->ph); }
static const zl_ui_class ta_class = { .name = "textarea", .size = sizeof(ta_t), .init = ta_init, .style = ta_style,
	.draw = ta_draw, .event = ta_event, .content = ta_content, .destroy = ta_destroy };

zl_ui_obj *zl_ui_textarea_create(zl_ui_obj *parent, const char *ph, bool one_line)
{
	zl_ui_obj *o = zl_ui_obj_make(&ta_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	ta_t *t = (ta_t *)o;
	t->sel = NOSEL;
	t->one_line = one_line;
	t->ph = ph ? zl_ui_strdup(ph) : NULL;
	ta_reserve(t, 15);
	if (t->text) t->text[0] = 0;
	return o;
}
void zl_ui_textarea_set_text(zl_ui_obj *o, const char *s)
{
	ta_t *t = (ta_t *)o;
	t->len = t->cur = 0; t->sel = NOSEL;
	if (t->text) t->text[0] = 0;
	zl_ui_textarea_add(o, s);
}
const char *zl_ui_textarea_get_text(const zl_ui_obj *o) { const ta_t *t = (const ta_t *)o; return t->text ? t->text : ""; }
void zl_ui_textarea_select(zl_ui_obj *o, int a, int b) { ta_t *t = (ta_t *)o; t->sel = (uint16_t)ZCLAMP(a, 0, t->len); t->cur = (uint16_t)ZCLAMP(b, 0, t->len); if (t->sel == t->cur) t->sel = NOSEL; zl_ui_invalidate(o); }
bool zl_ui_textarea_selection(const zl_ui_obj *o, int *a, int *b) { int x, y; return ta_sel((const ta_t *)o, a ? a : &x, b ? b : &y); }
void zl_ui_textarea_set_cursor(zl_ui_obj *o, int at) { zl_ui_textarea_select(o, at, at); }
void zl_ui_textarea_copy(zl_ui_obj *o, bool cut)
{
	ta_t *t = (ta_t *)o;
	int a, b;
	if (t->password || !ta_sel(t, &a, &b)) return;
	char *n = zl_ui_alloc((size_t)(b - a) + 1);
	if (!n) return;
	memcpy(n, t->text + a, (size_t)(b - a)); n[b - a] = 0;
	zl_ui_free(G.clip); G.clip = n;
	if (cut) zl_ui_textarea_backspace(o);
}
void zl_ui_textarea_paste(zl_ui_obj *o) { if (G.clip) zl_ui_textarea_add(o, G.clip); }
void zl_ui_textarea_set_password(zl_ui_obj *o, bool on) { ((ta_t *)o)->password = on; zl_ui_invalidate(o); }
void zl_ui_textarea_set_max(zl_ui_obj *o, uint16_t m) { ((ta_t *)o)->max = m; }

/* ================================================================== keyboard */

typedef struct {
	btns_t b; zl_ui_obj *ta; uint8_t mode;
	const zl_ui_kb_lang *const *langs; uint8_t n, cur, own_digits, n_strip; int8_t picked;
	uint32_t comp; char *strip, typed[32];
} kb_t;

static const char *const kb_maps[] = {
	"q\nw\ne\nr\nt\ny\nu\ni\no\np\n\na\ns\nd\nf\ng\nh\nj\nk\nl\n\n\x02" ZL_UI_SYM_SHIFT "\nz\nx\nc\nv\nb\nn\nm\n\x02" ZL_UI_SYM_BACKSPACE "\n\n\x02" "1#\n,\n\x05 \n.\n\x02" ZL_UI_SYM_ENTER,
	"Q\nW\nE\nR\nT\nY\nU\nI\nO\nP\n\nA\nS\nD\nF\nG\nH\nJ\nK\nL\n\n\x02" ZL_UI_SYM_SHIFT "\nZ\nX\nC\nV\nB\nN\nM\n\x02" ZL_UI_SYM_BACKSPACE "\n\n\x02" "1#\n,\n\x05 \n.\n\x02" ZL_UI_SYM_ENTER,
	"1\n2\n3\n4\n5\n6\n7\n8\n9\n0\n\n@\n#\n$\n%\n&\n*\n-\n+\n(\n)\n\n\x02" "abc\n!\n\"\n'\n:\n;\n/\n?\n\x02" ZL_UI_SYM_BACKSPACE "\n\n\x02" "abc\n,\n\x05 \n.\n\x02" ZL_UI_SYM_ENTER,
	"1\n2\n3\n" ZL_UI_SYM_BACKSPACE "\n\n4\n5\n6\n-\n\n7\n8\n9\n.\n\n" "\x02" "0\n" ZL_UI_SYM_LEFT "\n" ZL_UI_SYM_ENTER,
};

static void kb_enter(zl_ui_obj *o, zl_ui_obj *ta)
{
	if (((ta_t *)ta)->one_line) { zl_ui_send(ta, ZL_UI_EV_READY, 0); zl_ui_send(o, ZL_UI_EV_READY, 0); }
	else zl_ui_textarea_add(ta, "\n");
}

/* ---- languages: the map is made from the rows of keys of the language */
typedef struct { char b[1400]; int n; } kbuf;
static void put(kbuf *m, const char *s, int n) { if (n < 0) n = (int)strlen(s); if (m->n + n < (int)sizeof m->b) { memcpy(m->b + m->n, s, (size_t)n); m->n += n; } m->b[m->n] = 0; }
static void key(kbuf *m, int w, const char *s, int n) { char c = (char)w; if (m->n && m->b[m->n - 1] != '\n') put(m, "\n", 1); if (w > 1) put(m, &c, 1); put(m, s, n); }
static void row_end(kbuf *m) { put(m, "\n\n", 2); }
static int row_keys(const char *s) { int n = 1; for (; *s && *s != '\n'; s++) n += *s == ' '; return n; }
static void row_put(kbuf *m, const char **s) { while (**s && **s != '\n') { int n = (int)strcspn(*s, " \n"); key(m, 1, *s, n); *s += n; if (**s == ' ') (*s)++; } if (**s) (*s)++; }

static void kb_build(zl_ui_obj *o)
{
	kb_t *k = (kb_t *)o;
	const zl_ui_kb_lang *l = k->langs[k->cur];
	const char *s = k->mode == ZL_UI_KB_UPPER && l->up ? l->up : l->low;
	kbuf m = { { 0 }, 0 };
	if (k->strip) { put(&m, k->strip, -1); row_end(&m); }
	if (k->mode == ZL_UI_KB_SYMBOLS) {
		const char *d = l->digits && k->own_digits ? l->digits : "1 2 3 4 5 6 7 8 9 0", *q = "@ # $ % & * - + ( )", *e = "! \" ' : ; / ?";
		row_put(&m, &d); row_end(&m); row_put(&m, &q); row_end(&m);
		if (l->digits) {                            /* the other digits: 123 or the first three of the language */
			char t[16];
			int n = 0, gaps = 0;
			for (const char *x = k->own_digits ? "1 2 3 " : l->digits; *x && gaps < 3 && n < 15; x++) { if (*x == ' ') gaps++; else t[n++] = *x; }
			key(&m, 2, t, n);
		}
		else key(&m, 2, "=", 1);
		row_put(&m, &e); key(&m, 2, ZL_UI_SYM_BACKSPACE, -1);
	} else while (*s) {
		const char *nl = strchr(s, '\n');
		int n = row_keys(s), w = n < 9 ? 2 : 1;
		if (!nl && l->up) key(&m, w, ZL_UI_SYM_SHIFT, -1);
		row_put(&m, &s);
		if (!nl) key(&m, w, ZL_UI_SYM_BACKSPACE, -1); else row_end(&m);
	}
	row_end(&m);
	key(&m, 2, k->mode == ZL_UI_KB_SYMBOLS ? l->key : "1#", -1);
	if (k->n > 1) key(&m, 2, k->langs[(k->cur + 1) % k->n]->key, -1);
	const char *p = l->punct;
	int c = (int)strcspn(p, " ");
	key(&m, 1, p, c); key(&m, k->n > 1 ? 4 : 5, " ", 1); key(&m, 1, p[c] ? p + c + 1 : ".", -1); key(&m, 2, ZL_UI_SYM_ENTER, -1);
	zl_ui_buttons_set_map(o, m.b);
	k->b.mark = (int16_t)(k->n > 1 ? k->b.n - 4 : 0);        /* the key to the next language */
}

uint32_t zl_ui_ta_last(const zl_ui_obj *o)
{
	const ta_t *t = (const ta_t *)o;
	int s = t->cur, a, b;
	if (!s || ta_sel(t, &a, &b)) return 0;
	do s--; while (s > 0 && ((unsigned char)t->text[s] & 0xC0) == 0x80);
	const char *p = t->text + s;
	return zl_ui_utf8_next(&p);
}
void zl_ui_ta_swap(zl_ui_obj *o, int chars, const char *text)
{
	ta_t *t = (ta_t *)o;
	int s = t->cur;
	while (chars-- > 0 && s > 0) do s--; while (s > 0 && ((unsigned char)t->text[s] & 0xC0) == 0x80);
	memmove(t->text + s, t->text + t->cur, t->len - t->cur + 1u);
	t->len = (uint16_t)(t->len - (t->cur - s)); t->cur = (uint16_t)s; t->sel = t->cur;
	if (*text) zl_ui_textarea_add(o, text);
	else { zl_ui_invalidate(o); zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, 0); }
}
uint32_t *zl_ui_kb_comp(zl_ui_obj *o) { return &((kb_t *)o)->comp; }
char *zl_ui_kb_typed(zl_ui_obj *o) { return ((kb_t *)o)->typed; }
int zl_ui_kb_picked(const zl_ui_obj *o) { return ((const kb_t *)o)->picked; }
void zl_ui_kb_strip(zl_ui_obj *o, const char *row)
{
	kb_t *k = (kb_t *)o;
	zl_ui_free(k->strip); k->strip = *row ? zl_ui_strdup(row) : NULL;
	k->n_strip = 0; if (*row) for (k->n_strip = 1; *row; row++) k->n_strip += *row == '\n';
	kb_build(o);
}
/* the language starts: nothing half made, its row on top */
static void kb_fresh(zl_ui_obj *o)
{
	kb_t *k = (kb_t *)o;
	k->comp = 0; k->typed[0] = 0; k->picked = -1; k->n_strip = 0;
	zl_ui_free(k->strip); k->strip = NULL;
	if (k->langs && k->langs[k->cur]->compose) k->langs[k->cur]->compose(o, k->ta, NULL);
}

static void kb_lang_key(zl_ui_obj *o, int i)
{
	kb_t *k = (kb_t *)o;
	const zl_ui_kb_lang *l = k->langs[k->cur];
	int sym = k->b.n - 5 - (k->n > 1);
	char t[40]; snprintf(t, sizeof t, "%s", zl_ui_buttons_text(o, i));
	k->picked = (int8_t)(i < k->n_strip ? i : -1);
	if (i == sym) { zl_ui_keyboard_set_mode(o, k->mode == ZL_UI_KB_SYMBOLS ? ZL_UI_KB_LOWER : ZL_UI_KB_SYMBOLS); return; }
	if (k->n > 1 && i == sym + 1) { zl_ui_keyboard_set_lang(o, (k->cur + 1) % k->n); return; }
	if (k->mode == ZL_UI_KB_SYMBOLS && l->digits && i == k->n_strip + 20) { k->own_digits = !k->own_digits; kb_build(o); return; }
	if (!strcmp(t, ZL_UI_SYM_SHIFT)) { zl_ui_keyboard_set_mode(o, k->mode == ZL_UI_KB_UPPER ? ZL_UI_KB_LOWER : ZL_UI_KB_UPPER); return; }
	if (!k->ta) return;
	if (l->compose && l->compose(o, k->ta, t)) { }
	else if (k->picked >= 0) return;
	else if (!strcmp(t, ZL_UI_SYM_BACKSPACE)) { k->comp = 0; zl_ui_textarea_backspace(k->ta); return; }
	else if (!strcmp(t, ZL_UI_SYM_ENTER)) { k->comp = 0; kb_enter(o, k->ta); return; }
	else { k->comp = 0; zl_ui_textarea_add(k->ta, t); }
	if (k->mode == ZL_UI_KB_UPPER && !l->lock) zl_ui_keyboard_set_mode(o, ZL_UI_KB_LOWER);
}

static void kb_event(zl_ui_obj *o, zl_ui_event *e)
{
	kb_t *k = (kb_t *)o;
	if (e->target != o) return;
	if (e->code != ZL_UI_EV_VALUE_CHANGED) { btns_event(o, e); return; }
	if (k->langs && k->mode != ZL_UI_KB_NUMBER) { kb_lang_key(o, e->param); return; }
	const char *t = zl_ui_buttons_text(o, e->param);
	zl_ui_obj *ta = k->ta;
	if (!strcmp(t, ZL_UI_SYM_SHIFT)) zl_ui_keyboard_set_mode(o, k->mode == ZL_UI_KB_LOWER ? ZL_UI_KB_UPPER : ZL_UI_KB_LOWER);
	else if (!strcmp(t, "1#")) zl_ui_keyboard_set_mode(o, ZL_UI_KB_SYMBOLS);
	else if (!strcmp(t, "abc")) zl_ui_keyboard_set_mode(o, ZL_UI_KB_LOWER);
	else if (!ta) return;
	else if (!strcmp(t, ZL_UI_SYM_BACKSPACE)) zl_ui_textarea_backspace(ta);
	else if (!strcmp(t, ZL_UI_SYM_LEFT)) { zl_ui_event ke = { ZL_UI_EV_KEY, ta, 0, 0, ZL_UI_KEY_LEFT, 0 }; ta->cls->event(ta, &ke); }
	else if (!strcmp(t, ZL_UI_SYM_ENTER)) kb_enter(o, ta);
	else {
		zl_ui_textarea_add(ta, t);
		if (k->mode == ZL_UI_KB_UPPER) zl_ui_keyboard_set_mode(o, ZL_UI_KB_LOWER);   /* shift is for one letter */
	}
}

static void kb_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	int r = 1;
	for (const char *p = ((btns_t *)o)->map; p && *p; p++) if (p[0] == '\n' && p[1] == '\n') { r++; p++; }
	*w = (zl_coord)(*w > 0 ? *w : G.theme.touch * 8);
	*h = (zl_coord)(r * (G.theme.touch * 9 / 10) + (r - 1) * o->st.gap);
}
static void kb_style(zl_ui_obj *o) { btns_style(o); o->st.bg = G.theme.surface2; o->st.bg_opa = 255; o->st.pad = (uint8_t)(G.theme.gap / 2 + 1); }
static void kb_destroy(zl_ui_obj *o) { zl_ui_free(((kb_t *)o)->strip); btns_destroy(o); }
static const zl_ui_class kb_class = { .name = "keyboard", .size = sizeof(kb_t), .init = btns_init, .style = kb_style,
	.draw = btns_draw, .event = kb_event, .content = kb_content, .destroy = kb_destroy };

zl_ui_obj *zl_ui_keyboard_create(zl_ui_obj *parent, zl_ui_obj *ta)
{
	zl_ui_obj *o = btns_make(&kb_class, parent, kb_maps[0]);
	if (o) { ((kb_t *)o)->ta = ta; o->flags &= ~ZL_UI_FOCUSABLE; }
	return o;
}
void zl_ui_keyboard_set_target(zl_ui_obj *o, zl_ui_obj *ta) {
	kb_t *k = (kb_t *)o;
	if (k->ta == ta) return;
	k->ta = ta;
	if (k->langs && (k->comp || k->typed[0])) kb_fresh(o);
}
void zl_ui_keyboard_set_mode(zl_ui_obj *o, uint8_t m)
{
	if (m > ZL_UI_KB_NUMBER) return;
	((kb_t *)o)->mode = m;
	if (((kb_t *)o)->langs && m != ZL_UI_KB_NUMBER) kb_build(o);
	else { ((btns_t *)o)->mark = 0; zl_ui_buttons_set_map(o, kb_maps[m]); }
}
void zl_ui_keyboard_set_langs(zl_ui_obj *o, const zl_ui_kb_lang *const *langs, int n)
{
	kb_t *k = (kb_t *)o;
	k->langs = n > 0 ? langs : NULL; k->n = (uint8_t)n; k->cur = 0; k->b.mark = 0;
	kb_fresh(o);
	zl_ui_keyboard_set_mode(o, k->mode);
}
void zl_ui_keyboard_set_lang(zl_ui_obj *o, int i)
{
	kb_t *k = (kb_t *)o;
	if (!k->langs || i < 0 || i >= k->n) return;
	k->cur = (uint8_t)i; k->own_digits = 0;
	kb_fresh(o);
	zl_ui_keyboard_set_mode(o, k->mode == ZL_UI_KB_NUMBER ? ZL_UI_KB_NUMBER : ZL_UI_KB_LOWER);
}
int zl_ui_keyboard_get_lang(const zl_ui_obj *o) { return ((const kb_t *)o)->cur; }
