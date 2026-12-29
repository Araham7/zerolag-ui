/* w_panel.c: widgets of machine and door panels: PIN entry, swipe to unlock, tank level,
 * alarm list, log view.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_int.h"

#include <stdarg.h>
#include <stdio.h>

#define V(o) ((zl_ui_valobj *)(o))

static zl_color track_color(void) { return G.theme.dark ? G.theme.surface2 : G.theme.border; }

/* ================================================================== PIN entry */

#define PIN_MAX 12
typedef struct { zl_ui_obj o; char pin[PIN_MAX + 1]; uint8_t digits, n, bad, ok; int8_t key, hit; int16_t shake; } pin_t;

static const char pad_keys[] = "123456789\0" "0<";     /* '<' = backspace; place 9 is empty, or the OK button */
#define PIN_OK 9
static char pin_char(const zl_ui_obj *o, int i) { return i == PIN_OK && ((const pin_t *)o)->ok ? '=' : pad_keys[i]; }

static int dots_h(void) { return G.theme.touch; }

/* The box of key i (0..11). */
static zl_ui_area pin_key(const zl_ui_obj *o, int i)
{
	zl_ui_area in;
	zl_ui_inner(o, &in);
	int g = G.theme.gap / 2, w = zl_ui_aw(&in) + g, h = zl_ui_ah(&in) - dots_h() + g, c = i % 3, r = i / 3;
	return (zl_ui_area){ (zl_coord)(in.x0 + w * c / 3), (zl_coord)(in.y0 + dots_h() + h * r / 4),
	                     (zl_coord)(in.x0 + w * (c + 1) / 3 - g), (zl_coord)(in.y0 + dots_h() + h * (r + 1) / 4 - g) };
}
static void pin_redraw_dots(zl_ui_obj *o)
{
	zl_ui_area a = o->a;
	a.y1 = (zl_coord)(a.y0 + zl_ui_pad_v(o) + dots_h());
	zl_ui_invalidate_part(o, &a);
	if (((pin_t *)o)->ok) { a = pin_key(o, PIN_OK); zl_ui_invalidate_part(o, &a); }   /* it lights up with the first digit */
}
static void pin_redraw_key(zl_ui_obj *o)
{
	pin_t *p = (pin_t *)o;
	if (p->key < 0) return;
	zl_ui_area a = pin_key(o, p->key);
	zl_ui_invalidate_part(o, &a);
}

static void pin_type(zl_ui_obj *o, char c)
{
	pin_t *p = (pin_t *)o;
	if (c == '=') { if (p->n) zl_ui_send(o, ZL_UI_EV_READY, 0); return; }
	if (c == '<') { if (p->n) p->pin[--p->n] = 0; }
	else if (c >= '0' && c <= '9' && p->n < p->digits) p->pin[p->n++] = c;
	else return;
	p->bad = 0;
	pin_redraw_dots(o);
	zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, p->n);
	if (p->n == p->digits && c != '<' && !p->ok) zl_ui_send(o, ZL_UI_EV_READY, 0);
}

static void pin_event(zl_ui_obj *o, zl_ui_event *e)
{
	pin_t *p = (pin_t *)o;
	if (e->target != o) return;
	if (e->code == ZL_UI_EV_PRESSED) {
		p->key = -1;
		for (int i = 0; i < 12; i++) {
			zl_ui_area a = pin_key(o, i);
			if (pin_char(o, i) && zl_ui_area_in(&a, e->x, e->y)) p->key = (int8_t)i;
		}
		pin_redraw_key(o);
	} else if (e->code == ZL_UI_EV_RELEASED || e->code == ZL_UI_EV_PRESS_LOST) {
		pin_redraw_key(o);
		p->hit = p->key; p->key = -1;
	} else if (e->code == ZL_UI_EV_CLICKED && p->hit >= 0) {  /* let go on the same key */
		zl_ui_area a = pin_key(o, p->hit);
		char c = pin_char(o, p->hit);
		p->hit = -1;                                     /* Enter clicks too: not the last key again */
		if (zl_ui_area_in(&a, e->x, e->y)) pin_type(o, c);
	} else if (e->code == ZL_UI_EV_KEY) { p->hit = -1; pin_type(o, e->key == ZL_UI_KEY_BACKSPACE ? '<' : e->key == ZL_UI_KEY_ENTER ? (p->ok ? '=' : 0) : e->key >= '0' && e->key <= '9' ? (char)e->key : 0); }
}

static void pin_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	(void)o;
	int t = G.theme.touch;
	*w = (zl_coord)(t * 5); *h = (zl_coord)(dots_h() + t * 9 / 2);
}

static void pin_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const pin_t *p = (const pin_t *)o;
	const zl_ui_theme *t = &G.theme;
	zl_ui_area in;
	zl_ui_inner(o, &in);
	int r = ZMAX(4, t->touch / 7), step = ZMIN(r * 4, zl_ui_aw(&in) / p->digits), cy = in.y0 + dots_h() / 2;
	int x = (in.x0 + in.x1 - step * (p->digits - 1)) / 2 + p->shake;
	zl_color c = p->bad ? t->danger : o->st.accent;
	for (int i = 0; i < p->digits; i++, x += step) {
		zl_ui_draw_circle(d, x, cy, r, i < p->n || p->bad ? c : t->muted, 255);
		if (i >= p->n && !p->bad) zl_ui_draw_circle(d, x, cy, r - 2, o->parent->st.bg_opa ? o->parent->st.bg : t->bg, 255);
	}
	for (int i = 0; i < 12; i++) {
		if (!pin_char(o, i)) continue;
		zl_ui_area a = pin_key(o, i), cl;
		if (!zl_ui_area_clip(&cl, &a, &d->clip)) continue;
		bool pr = i == p->key || (i == PIN_OK && p->n);
		char s[2] = { pad_keys[i], 0 };
		zl_ui_draw_rect(d, &a, pr ? o->st.accent : i == 11 || i == PIN_OK ? t->surface2 : t->surface, 255, t->radius);
		if (t->dark && !pr) zl_ui_draw_border(d, &a, t->border, 255, t->radius, 1);
		zl_ui_draw_text(d, &a, i == 11 ? ZL_UI_SYM_BACKSPACE : i == PIN_OK ? ZL_UI_SYM_OK : s, t->title, pr ? zl_ui_on_color(o->st.accent) : zl_ui_own_text(o), 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
	}
}

/* v 0..256: three swings that get smaller; then the red dots go away */
static void pin_shake(zl_ui_obj *o, int32_t v)
{
	pin_t *p = (pin_t *)o;
	int k = (int)(v * 12 / 256) % 4, amp = (int)((256 - v) * G.theme.touch / 256 / 4);
	p->shake = (int16_t)(k == 1 ? amp : k == 3 ? -amp : 0);
	if (v >= 256) p->bad = 0;
	pin_redraw_dots(o);
}

static void pin_init(zl_ui_obj *o) { ((pin_t *)o)->ok = 1; ((pin_t *)o)->key = ((pin_t *)o)->hit = -1; o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE; }
static void pin_wipe(zl_ui_obj *o) { volatile char *p = ((pin_t *)o)->pin; for (int i = 0; i <= PIN_MAX; i++) p[i] = 0; ((pin_t *)o)->n = 0; }
static const zl_ui_class pin_class = { .name = "pin", .keep_size = 1, .own_press = 1, .size = sizeof(pin_t), .init = pin_init, .draw = pin_draw, .event = pin_event,
	.content = pin_content, .destroy = pin_wipe };

zl_ui_obj *zl_ui_pin_create(zl_ui_obj *parent, int digits)
{
	zl_ui_obj *o = zl_ui_obj_make(&pin_class, zl_ui_or_screen(parent));
	if (o) ((pin_t *)o)->digits = (uint8_t)ZCLAMP(digits, 1, PIN_MAX);
	return o;
}
void zl_ui_pin_set_ok(zl_ui_obj *o, bool on) { ((pin_t *)o)->ok = on; zl_ui_invalidate(o); }
const char *zl_ui_pin_get(const zl_ui_obj *o) { return ((const pin_t *)o)->pin; }
void zl_ui_pin_clear(zl_ui_obj *o) { pin_wipe(o); pin_redraw_dots(o); }
void zl_ui_pin_result(zl_ui_obj *o, bool ok)
{
	zl_ui_pin_clear(o);
	((pin_t *)o)->bad = !ok;
	if (!ok) zl_ui_anim(o, pin_shake, 0, 256, 500, ZL_UI_EASE_LINEAR, false);
}

/* ================================================================== swipe to unlock */

typedef struct { zl_ui_obj o; char *text; int16_t pos, grab; uint8_t held, done; } swipe_t;

static int sw_room(const zl_ui_obj *o) { return ZMAX(1, zl_ui_aw(&o->a) - zl_ui_ah(&o->a)); }
static void sw_pos(zl_ui_obj *o, int32_t v) { if (((swipe_t *)o)->pos != v) { ((swipe_t *)o)->pos = (int16_t)v; zl_ui_invalidate(o); } }

static void sw_finish(zl_ui_obj *o)
{
	swipe_t *s = (swipe_t *)o;
	s->done = 1; s->held = 0;
	sw_pos(o, sw_room(o));
	zl_ui_invalidate(o);
	zl_ui_send(o, ZL_UI_EV_READY, 0);
}
static void sw_event(zl_ui_obj *o, zl_ui_event *e)
{
	swipe_t *s = (swipe_t *)o;
	if (e->target != o || s->done) return;
	if (e->code == ZL_UI_EV_PRESSED) {
		int k = o->a.x0 + s->pos;
		s->held = e->x >= k - 8 && e->x < k + zl_ui_ah(&o->a) + 8;   /* only the knob: a tap further on does nothing */
		s->grab = (int16_t)(e->x - k);
		if (s->held) zl_ui_anim_stop(o, sw_pos);
	} else if (e->code == ZL_UI_EV_PRESSING && s->held) {
		sw_pos(o, ZCLAMP(e->x - s->grab - o->a.x0, 0, sw_room(o)));
	} else if (e->code == ZL_UI_EV_RELEASED && s->held) {
		s->held = 0;
		if (s->pos >= sw_room(o) * 9 / 10) sw_finish(o);
		else zl_ui_anim(o, sw_pos, s->pos, 0, 200, ZL_UI_EASE_OUT, false);
	} else if (e->code == ZL_UI_EV_KEY && e->key == ZL_UI_KEY_RIGHT) {   /* keys: a few steps to the right */
		int to = s->pos + sw_room(o) / 4 + 1;
		if (to >= sw_room(o)) sw_finish(o); else sw_pos(o, to);
	} else if (e->code == ZL_UI_EV_KEY && e->key == ZL_UI_KEY_LEFT) sw_pos(o, 0);
}
static void sw_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	*w = (zl_coord)(zl_ui_text_width(((swipe_t *)o)->text, G.theme.normal, -1) + G.theme.touch * 3); *h = (zl_coord)(G.theme.touch * 5 / 4);
}
static void sw_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const swipe_t *s = (const swipe_t *)o;
	const zl_ui_theme *t = &G.theme;
	int h = zl_ui_ah(&o->a), room = sw_room(o), r = h / 2 - 3, cx = o->a.x0 + s->pos + h / 2, cy = (o->a.y0 + o->a.y1) / 2;
	zl_color c = s->done ? t->success : o->st.accent;
	zl_ui_draw_rect(d, &o->a, track_color(), 255, 1000);
	zl_ui_area f = { o->a.x0, o->a.y0, (zl_coord)(o->a.x0 + s->pos + h), o->a.y1 }, a = o->a;
	if (s->pos) zl_ui_draw_rect(d, &f, c, 110, 1000);
	a.x0 = (zl_coord)(a.x0 + h); a.x1 = (zl_coord)(a.x1 - h / 3);
	uint8_t opa = (uint8_t)(255 - ZMIN(255, s->pos * 400 / room));      /* fades as the knob comes */
	if (opa > 8) zl_ui_draw_text(d, &a, s->text, t->normal, zl_ui_own_text(o), opa, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER | ZL_UI_TEXT_DOTS);
	zl_ui_draw_circle(d, cx, cy, r, c, 255);
	zl_color w = zl_ui_on_color(c);
	int k = r / 3;
	if (s->done) {
		zl_ui_draw_line(d, cx - k, cy, cx - k / 4, cy + k * 3 / 4, 3, w, 255);
		zl_ui_draw_line(d, cx - k / 4, cy + k * 3 / 4, cx + k + 1, cy - k * 3 / 4, 3, w, 255);
	} else for (int i = 0; i < 2; i++) {
		int x = cx + i * k - k / 4;
		zl_ui_draw_line(d, x - k / 2, cy - k, x + k / 2, cy, 2, w, i ? 255 : 150);
		zl_ui_draw_line(d, x + k / 2, cy, x - k / 2, cy + k, 2, w, i ? 255 : 150);
	}
}
static void sw_init(zl_ui_obj *o) { o->w = ZL_UI_FILL; o->flags |= ZL_UI_CLICKABLE | ZL_UI_PRESS_LOCK | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE; }
static void sw_style(zl_ui_obj *o) { o->st.radius = ZL_UI_RADIUS_FULL; }
static void sw_destroy(zl_ui_obj *o) { zl_ui_free(((swipe_t *)o)->text); }
static const zl_ui_class swipe_class = { .name = "swipe", .size = sizeof(swipe_t), .init = sw_init, .style = sw_style, .draw = sw_draw,
	.event = sw_event, .content = sw_content, .destroy = sw_destroy };
zl_ui_obj *zl_ui_swipe_create(zl_ui_obj *parent, const char *text)
{
	zl_ui_obj *o = zl_ui_obj_make(&swipe_class, zl_ui_or_screen(parent));
	if (o) ((swipe_t *)o)->text = zl_ui_strdup(text ? text : "");
	return o;
}
void zl_ui_swipe_reset(zl_ui_obj *o)
{
	swipe_t *s = (swipe_t *)o;
	s->done = 0;
	zl_ui_invalidate(o);
	zl_ui_anim(o, sw_pos, s->pos, 0, 200, ZL_UI_EASE_OUT, false);
}

/* ================================================================== tank */

typedef struct { zl_ui_valobj v; char *unit; int32_t low, high; int16_t y; uint8_t state; char txt[24]; } tank_t;

static void tk_vessel(const zl_ui_obj *o, zl_ui_area *a)     /* the glass; marks to its right */
{
	int m = zl_ui_text_width("0000", G.theme.small, -1) + 10;
	*a = o->a;
	a->x1 = (zl_coord)ZMAX(a->x1 - m, a->x0 + 20);
}
static int tk_y(const zl_ui_obj *o, int32_t v)               /* row of the surface for a value */
{
	zl_ui_area a;
	tk_vessel(o, &a);
	int64_t span = ZMAX((int64_t)V(o)->max - V(o)->min, 1);
	return a.y1 - 4 - (int)(((int64_t)v - V(o)->min) * (zl_ui_ah(&a) - 8) / span);
}
static uint8_t tk_state(const zl_ui_obj *o) { const tank_t *t = (const tank_t *)o; return t->v.val < t->low ? 1 : t->v.val > t->high ? 2 : 0; }
static zl_ui_area tk_text(const zl_ui_obj *o)
{
	zl_ui_area a;
	tk_vessel(o, &a);
	int h = G.theme.large->line_h, cy = (a.y0 + a.y1) / 2;
	a.y0 = (zl_coord)(cy - h / 2 - 2); a.y1 = (zl_coord)(a.y0 + h + 4);
	return a;
}
static void tk_changed(zl_ui_obj *o)
{
	tank_t *t = (tank_t *)o;
	int y = tk_y(o, t->v.val);
	uint8_t st = tk_state(o);
	char b[24];
	snprintf(b, sizeof b, "%ld%s%s", (long)t->v.val, t->unit ? " " : "", t->unit ? t->unit : "");
	if (st != t->state) zl_ui_invalidate(o);                 /* another color */
	else {
		zl_ui_area g, tx = tk_text(o);
		tk_vessel(o, &g);
		g.y0 = (zl_coord)(ZMIN(y, t->y) - 2); g.y1 = (zl_coord)(ZMAX(y, t->y) + 3);
		if (y != t->y) zl_ui_invalidate_part(o, &g);
		if (strcmp(b, t->txt)) zl_ui_invalidate_part(o, &tx);
	}
	memcpy(t->txt, b, sizeof b); t->y = (int16_t)y; t->state = st;
}
static void tk_layout(zl_ui_obj *o) { ((tank_t *)o)->y = (int16_t)tk_y(o, V(o)->val); }
static void tk_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { (void)o; *w = (zl_coord)(G.theme.touch * 7 / 2); *h = (zl_coord)(G.theme.touch * 4); }
static void tk_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const tank_t *t = (const tank_t *)o;
	const zl_ui_theme *th = &G.theme;
	zl_ui_area g, in, save = d->clip;
	tk_vessel(o, &g);
	int r = ZMIN(zl_ui_aw(&g) / 4, 18);
	zl_color c = t->state == 1 ? th->danger : t->state == 2 ? th->warning : o->st.accent;
	zl_ui_draw_rect(d, &g, th->surface, 255, r);
	in = (zl_ui_area){ (zl_coord)(g.x0 + 4), (zl_coord)(g.y0 + 4), (zl_coord)(g.x1 - 4), (zl_coord)(g.y1 - 4) };
	zl_ui_area lv = { in.x0, t->y, in.x1, in.y1 };
	if (zl_ui_area_clip(&d->clip, &save, &lv)) {             /* the same rounded inside, cut at the surface */
		zl_ui_draw_rect(d, &in, c, 255, r - 3);
		zl_ui_area top = { in.x0, t->y, in.x1, (zl_coord)(t->y + 2) };
		zl_ui_draw_rect(d, &top, zl_ui_lighten(c, 90), 255, 0);
	}
	d->clip = save;
	zl_ui_draw_border(d, &g, th->muted, 255, r, 2);
	/* the value twice, each part in the color that reads well on what is behind it */
	zl_ui_area tx = tk_text(o), up = { g.x0, g.y0, g.x1, t->y }, dn = { g.x0, t->y, g.x1, g.y1 };
	if (zl_ui_area_clip(&d->clip, &save, &up)) zl_ui_draw_text(d, &tx, t->txt, th->large, zl_ui_own_text(o), 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
	if (zl_ui_area_clip(&d->clip, &save, &dn)) zl_ui_draw_text(d, &tx, t->txt, th->large, zl_ui_on_color(c), 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
	d->clip = save;
	for (int i = 0; i <= 4; i++) {
		int32_t v = (int32_t)(t->v.min + ((int64_t)t->v.max - t->v.min) * i / 4);
		int y = tk_y(o, v), h = th->small->line_h, ty = ZCLAMP(y - h / 2, o->a.y0, o->a.y1 - h);
		zl_ui_draw_line(d, g.x1 + 1, y, g.x1 + 5, y, 1, th->muted, 255);
		char b[12];
		snprintf(b, sizeof b, "%ld", (long)v);
		zl_ui_area a = { (zl_coord)(g.x1 + 8), (zl_coord)ty, o->a.x1, (zl_coord)(ty + h) };
		zl_ui_draw_text(d, &a, b, th->small, th->muted, 255, ZL_UI_ALIGN_LEFT, 0);
	}
	for (int i = 0; i < 2; i++) {                            /* limits: small arrows on the glass */
		int32_t v = i ? t->high : t->low;
		if (v <= t->v.min || v >= t->v.max) continue;
		int y = tk_y(o, v);
		for (int k = 0; k < 5; k++) zl_ui_draw_line(d, g.x1 - 1 - k, y - k, g.x1 - 1 - k, y + k, 1, i ? th->warning : th->danger, 255);
	}
}
static void tk_destroy(zl_ui_obj *o) { zl_ui_free(((tank_t *)o)->unit); }
static const zl_ui_class tank_class = { .name = "tank", .value = 1, .keep_size = 1, .size = sizeof(tank_t), .draw = tk_draw, .content = tk_content,
	.layout = tk_layout, .changed = tk_changed, .destroy = tk_destroy };
zl_ui_obj *zl_ui_tank_create(zl_ui_obj *parent, int32_t min, int32_t max, int32_t val, const char *unit)
{
	zl_ui_obj *o = zl_ui_obj_make(&tank_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	tank_t *t = (tank_t *)o;
	t->v.min = min; t->v.max = max; t->v.val = ZCLAMP(val, min, max);
	t->low = INT32_MIN; t->high = INT32_MAX;
	if (unit) t->unit = zl_ui_strdup(unit);
	tk_changed(o);
	return o;
}
void zl_ui_tank_set_limits(zl_ui_obj *o, int32_t low, int32_t high)
{
	((tank_t *)o)->low = low; ((tank_t *)o)->high = high;
	tk_changed(o);
	zl_ui_invalidate(o);
}

/* ================================================================== alarm list */

typedef struct { zl_ui_obj o; char *text, *time; int32_t id; uint8_t level, gone, seen; } alarm_t;
typedef struct { zl_ui_obj o; uint8_t phase; } alarms_t;

static zl_color lv_color(uint8_t l) { return l == ZL_UI_ALARM_ERROR ? G.theme.danger : l == ZL_UI_ALARM_WARNING ? G.theme.warning : G.theme.primary; }
static int al_mark(void) { return G.theme.normal->line_h; }

static void ar_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	const alarm_t *a = (const alarm_t *)o;
	zl_coord tw, th;
	int tm = a->time ? zl_ui_text_width(a->time, G.theme.small, -1) + G.theme.gap : 0;
	zl_ui_text_size(a->text, G.theme.normal, (zl_coord)ZMAX(*w - al_mark() - G.theme.gap - tm, 1), true, &tw, &th);
	*h = (zl_coord)ZMAX(th, G.theme.touch - 2 * zl_ui_pad_v(o));
}
static zl_ui_area ar_mark(const zl_ui_obj *o)
{
	int s = al_mark(), cy = (o->a.y0 + o->a.y1) / 2, x = o->a.x0 + o->st.pad;
	return (zl_ui_area){ (zl_coord)x, (zl_coord)(cy - s / 2), (zl_coord)(x + s), (zl_coord)(cy - s / 2 + s) };
}
/* Mark: full = still there, ring = gone. Not seen: blinks. The sign inside tells the level without color. */
static void ar_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const alarm_t *a = (const alarm_t *)o;
	const zl_ui_theme *t = &G.theme;
	zl_color c = lv_color(a->level);
	zl_ui_area m = ar_mark(o), in;
	zl_ui_inner(o, &in);
	int s = al_mark(), cx = m.x0 + s / 2, cy = m.y0 + s / 2;
	bool off = !a->seen && ((const alarms_t *)o->parent)->phase;
	if (!a->seen) { zl_ui_area bar = { (zl_coord)(o->a.x0 + 2), (zl_coord)(o->a.y0 + 6), (zl_coord)(o->a.x0 + 5), (zl_coord)(o->a.y1 - 6) }; zl_ui_draw_rect(d, &bar, c, 255, 1); }
	zl_color sign = c;
	if (a->gone) zl_ui_draw_arc(d, cx, cy, s / 2, 2, 0, 360, c, off ? 90 : 255, false);
	else { zl_ui_draw_circle(d, cx, cy, s / 2, c, off ? 90 : 255); if (!off) sign = zl_ui_on_color(c); else sign = zl_ui_own_text(o); }
	zl_ui_draw_text(d, &m, a->level == ZL_UI_ALARM_INFO ? "i" : a->level == ZL_UI_ALARM_ERROR ? ZL_UI_SYM_CLOSE : "!", t->small, sign, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
	int tm = a->time ? zl_ui_text_width(a->time, t->small, -1) : 0;
	zl_ui_area b = { (zl_coord)(m.x1 + t->gap), in.y0, (zl_coord)(in.x1 - (tm ? tm + t->gap : 0)), in.y1 };
	zl_ui_draw_text(d, &b, a->text, t->normal, a->gone ? t->muted : zl_ui_own_text(o), 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_WRAP | ZL_UI_TEXT_VCENTER);
	b.x0 = (zl_coord)(in.x1 - tm); b.x1 = in.x1;
	if (tm) zl_ui_draw_text(d, &b, a->time, t->small, t->muted, 255, ZL_UI_ALIGN_RIGHT, ZL_UI_TEXT_VCENTER);
	if (o->next) { zl_ui_area l = { (zl_coord)(m.x1 + t->gap), (zl_coord)(o->a.y1 - 1), o->a.x1, o->a.y1 }; zl_ui_draw_rect(d, &l, t->border, 255, 0); }
}
static void ar_settle(alarm_t *a) { if (a->gone && a->seen) zl_ui_obj_del(&a->o); else zl_ui_invalidate(&a->o); }
static void ar_event(zl_ui_obj *o, zl_ui_event *e)
{
	alarm_t *a = (alarm_t *)o;
	if (e->target != o || e->code != ZL_UI_EV_CLICKED || a->seen) return;
	a->seen = 1;
	ar_settle(a);
	zl_ui_send(o->parent, ZL_UI_EV_VALUE_CHANGED, a->id);
}
static void ar_style(zl_ui_obj *o) { o->st.pad = G.theme.pad; o->st.pad_v = (uint8_t)(G.theme.pad * 2 / 3); }
static void ar_init(zl_ui_obj *o) { o->w = ZL_UI_FILL; o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE; }
static void ar_destroy(zl_ui_obj *o) { zl_ui_free(((alarm_t *)o)->text); zl_ui_free(((alarm_t *)o)->time); }
static const zl_ui_class alarm_class = { .name = "alarm", .size = sizeof(alarm_t), .init = ar_init, .style = ar_style, .draw = ar_draw, .event = ar_event,
	.content = ar_content, .destroy = ar_destroy };

static void as_blink(zl_ui_obj *o, int32_t v)                /* only the marks, only on a change */
{
	alarms_t *l = (alarms_t *)o;
	if (l->phase == (v > 0)) return;
	l->phase = v > 0;
	if (!zl_ui_on_show(o)) return;
	for (zl_ui_obj *c = o->child; c; c = c->next)
		if (!c->dying && !((alarm_t *)c)->seen) { zl_ui_area m = ar_mark(c); zl_ui_invalidate_part(c, &m); }
}
static void as_style(zl_ui_obj *o)
{
	o->st.bg = G.theme.surface; o->st.bg_opa = 255; o->st.radius = G.theme.radius; o->st.gap = 0;
	if (G.theme.dark) { o->st.border = G.theme.border; o->st.border_w = 1; }
}
static void as_init(zl_ui_obj *o)
{
	o->layout = ZL_UI_LAYOUT_COLUMN; o->cross = ZL_UI_PLACE_STRETCH; o->flags |= ZL_UI_SCROLLABLE; o->w = ZL_UI_FILL;
	zl_ui_anim(o, as_blink, 0, 2, 1000, ZL_UI_EASE_LINEAR, true);
}
static const zl_ui_class alarms_class = { .name = "alarms", .size = sizeof(alarms_t), .init = as_init, .style = as_style };
zl_ui_obj *zl_ui_alarms_create(zl_ui_obj *parent) { return zl_ui_obj_make(&alarms_class, zl_ui_or_screen(parent)); }

static alarm_t *find_alarm(const zl_ui_obj *o, int id)
{
	for (zl_ui_obj *c = o->child; c; c = c->next) if (!c->dying && ((alarm_t *)c)->id == id) return (alarm_t *)c;
	return NULL;
}
void zl_ui_alarms_raise(zl_ui_obj *o, int id, uint8_t level, const char *text, const char *time)
{
	alarm_t *a = find_alarm(o, id);
	if (a && !a->gone && a->level == level && !strcmp(a->text, text)) return;   /* still the same alarm */
	char *tx = zl_ui_strdup(text ? text : ""), *tm = time ? zl_ui_strdup(time) : NULL;
	if (!a) a = (alarm_t *)zl_ui_obj_make(&alarm_class, o);
	if (!a || !tx) { zl_ui_free(tx); zl_ui_free(tm); if (a && !a->text) zl_ui_obj_del(&a->o); return; }
	zl_ui_free(a->text); zl_ui_free(a->time);
	a->text = tx; a->time = tm; a->id = id; a->level = level; a->gone = a->seen = 0;
	if (o->child != &a->o) {                                 /* the newest one first */
		zl_ui_obj *p = o->child;
		while (p->next != &a->o) p = p->next;
		p->next = a->o.next; a->o.next = o->child; o->child = &a->o;
	}
	zl_ui_invalidate(&a->o);
	G.layout_dirty = true;
}
void zl_ui_alarms_gone(zl_ui_obj *o, int id) { alarm_t *a = find_alarm(o, id); if (a && !a->gone) { a->gone = 1; ar_settle(a); } }
void zl_ui_alarms_ack(zl_ui_obj *o, int id)
{
	for (zl_ui_obj *c = o->child, *n; c; c = n) {
		n = c->next;
		alarm_t *a = (alarm_t *)c;
		if (!c->dying && !a->seen && (id == -1 || a->id == id)) { a->seen = 1; ar_settle(a); }
	}
}
int zl_ui_alarms_count(const zl_ui_obj *o, bool not_seen)
{
	int n = 0;
	for (zl_ui_obj *c = o->child; c; c = c->next) n += !c->dying && (!not_seen || !((alarm_t *)c)->seen);
	return n;
}

/* ================================================================== log view */

typedef struct {
	zl_ui_obj o;
	char *buf;                                 /* lines x (cols + 2): kind, text, 0 */
	int16_t lines, cols, head, count;          /* head = where the next line goes */
	int32_t back, back0;                       /* pixels scrolled back from the newest line */
	zl_coord py;
} log_t;

static char *lg_line(const log_t *l, int i) { return l->buf + (size_t)i * (size_t)(l->cols + 2); }   /* i = place in the ring */
static int lg_max(const zl_ui_obj *o)
{
	const log_t *l = (const log_t *)o;
	zl_ui_area in;
	zl_ui_inner(o, &in);
	return ZMAX(0, l->count * o->st.font->line_h - zl_ui_ah(&in));
}
static void lg_back(zl_ui_obj *o, int32_t v)
{
	log_t *l = (log_t *)o;
	v = ZCLAMP(v, 0, lg_max(o));
	if (v != l->back) { l->back = v; zl_ui_invalidate(o); }
}
static void lg_event(zl_ui_obj *o, zl_ui_event *e)
{
	log_t *l = (log_t *)o;
	if (e->target != o) return;
	int page = o->st.font->line_h * 4;
	if (e->code == ZL_UI_EV_PRESSED) { l->py = e->y; l->back0 = l->back; }
	else if (e->code == ZL_UI_EV_PRESSING) lg_back(o, l->back0 + e->y - l->py);
	else if (e->code == ZL_UI_EV_KEY) {
		if (e->key == ZL_UI_KEY_UP) lg_back(o, l->back + page);
		if (e->key == ZL_UI_KEY_DOWN) lg_back(o, l->back - page);
		if (e->key == ZL_UI_KEY_HOME) lg_back(o, INT32_MAX / 2);
		if (e->key == ZL_UI_KEY_END) lg_back(o, 0);
	}
}
static void lg_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const log_t *l = (const log_t *)o;
	const zl_ui_theme *t = &G.theme;
	zl_ui_area in, save = d->clip;
	zl_ui_inner(o, &in);
	int h = o->st.font->line_h, max = lg_max(o), y = max ? in.y1 + l->back : in.y0 + l->count * h;   /* below the newest line */
	if (!zl_ui_area_clip(&d->clip, &save, &in)) { d->clip = save; return; }
	for (int i = 1; i <= l->count; i++) {
		y -= h;
		if (y + h <= d->clip.y0) break;
		if (y >= d->clip.y1) continue;
		const char *s = lg_line(l, (l->head - i + l->lines) % l->lines);
		zl_color c = s[0] == ZL_UI_LOG_DIM ? t->muted : s[0] == ZL_UI_LOG_OK ? t->success : s[0] == ZL_UI_LOG_WARN ? t->warning
		           : s[0] == ZL_UI_LOG_ERROR ? t->danger : o->st.text;
		if (s[0] >= ZL_UI_LOG_OK) c = zl_ui_mix(c, o->st.text, 60);   /* thin letters need more contrast */
		zl_ui_area a = { in.x0, (zl_coord)y, in.x1, (zl_coord)(y + h) };
		zl_ui_draw_text(d, &a, s + 1, o->st.font, c, 255, ZL_UI_ALIGN_LEFT, 0);
	}
	d->clip = save;
	if (l->back && max) {                                    /* looking back: where we are */
		int ah = zl_ui_ah(&in), th = ZMAX(12, ah * ah / (max + ah)), ty = in.y1 - th - (int)((int64_t)(ah - th) * l->back / max);
		zl_ui_area b = { (zl_coord)(o->a.x1 - 6), (zl_coord)ty, (zl_coord)(o->a.x1 - 3), (zl_coord)(ty + th) };
		zl_ui_draw_rect(d, &b, t->muted, 200, 2);
	}
}
static void lg_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { *w = (zl_coord)ZMAX(*w, G.theme.touch * 4); *h = (zl_coord)(o->st.font->line_h * 6); }
static void lg_style(zl_ui_obj *o)
{
	const zl_ui_theme *t = &G.theme;
	o->st.bg = t->surface; o->st.bg_opa = 255; o->st.border = t->border; o->st.border_w = 1;
	o->st.radius = t->radius; o->st.pad = (uint8_t)(t->pad * 2 / 3 + 1);
	o->st.font = t->touch < 40 ? &zl_ui_font_mono_12 : &zl_ui_font_mono_14;
}
static void lg_init(zl_ui_obj *o) { o->w = ZL_UI_FILL; o->flags |= ZL_UI_CLICKABLE | ZL_UI_PRESS_LOCK | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE; }
static void lg_destroy(zl_ui_obj *o) { zl_ui_free(((log_t *)o)->buf); }
static const zl_ui_class log_class = { .name = "log", .own_press = 1, .size = sizeof(log_t), .init = lg_init, .style = lg_style, .draw = lg_draw, .event = lg_event,
	.content = lg_content, .destroy = lg_destroy };
zl_ui_obj *zl_ui_log_create(zl_ui_obj *parent, int lines, int cols)
{
	zl_ui_obj *o = zl_ui_obj_make(&log_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	log_t *l = (log_t *)o;
	l->lines = (int16_t)ZCLAMP(lines, 1, 2000); l->cols = (int16_t)ZCLAMP(cols, 8, 250);
	l->buf = zl_ui_alloc((size_t)l->lines * (size_t)(l->cols + 2));
	if (!l->buf) { zl_ui_obj_del(o); return NULL; }
	return o;
}
void zl_ui_log_add(zl_ui_obj *o, uint8_t kind, const char *text)
{
	log_t *l = (log_t *)o;
	do {                                       /* '\n' starts a new line of the log */
		char *p = lg_line(l, l->head);
		size_t n = 0;
		*p++ = (char)kind;
		while (text[n] && text[n] != '\n') n++;
		size_t m = ZMIN(n, (size_t)l->cols);
		while (m < n && m && ((unsigned char)text[m] & 0xC0) == 0x80) m--;   /* never cut a letter in two */
		memcpy(p, text, m);
		p[m] = 0;
		for (size_t i = 0; i < m; i++) if ((unsigned char)p[i] < 32) p[i] = ' ';
		text += n;
		l->head = (int16_t)((l->head + 1) % l->lines);
		if (l->count < l->lines) l->count++;
		if (l->back) l->back = ZMIN(l->back + o->st.font->line_h, lg_max(o));   /* looking back: the text stands still */
	} while (*text++ == '\n' && *text);
	zl_ui_invalidate(o);
}
void zl_ui_log_addf(zl_ui_obj *o, uint8_t kind, const char *fmt, ...)
{
	char b[256];
	va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
	zl_ui_log_add(o, kind, b);
}
void zl_ui_log_clear(zl_ui_obj *o) { log_t *l = (log_t *)o; l->head = l->count = 0; l->back = 0; zl_ui_invalidate(o); }
