/* w_value.c: widgets that hold a number: slider, range, bar, arc, knob, progress ring,
 * spinbox, rating, segmented, stepper, color picker, joystick, spinner, level meter. */
#include "zl_ui_int.h"

#include <math.h>
#include <stdio.h>

#define V(o) ((zl_ui_valobj *)(o))
static const float PI = 3.14159265f;

static int32_t clampv(const zl_ui_obj *o, int32_t v) { return ZCLAMP(v, V(o)->min, V(o)->max); }
static int span_of(const zl_ui_obj *o) { int s = V(o)->max - V(o)->min; return s ? s : 1; }

/* Set a new value from user input; tells the app if it changed. */
static void user_set(zl_ui_obj *o, int32_t v)
{
	v = clampv(o, v);
	if (v == V(o)->val) return;
	V(o)->val = v;
	zl_ui_invalidate(o);
	zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, v);
}

static void key_step(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code != ZL_UI_EV_KEY) return;
	int st = ZMAX(1, span_of(o) / 20);
	if (e->key == ZL_UI_KEY_RIGHT || e->key == ZL_UI_KEY_UP) user_set(o, V(o)->val + st);
	if (e->key == ZL_UI_KEY_LEFT || e->key == ZL_UI_KEY_DOWN) user_set(o, V(o)->val - st);
}

static zl_ui_obj *val_make(const zl_ui_class *c, zl_ui_obj *parent, int32_t min, int32_t max, int32_t val)
{
	zl_ui_obj *o = zl_ui_obj_make(c, zl_ui_or_screen(parent));
	if (!o) return NULL;
	V(o)->min = min; V(o)->max = max; V(o)->val = ZCLAMP(val, min, max);
	return o;
}

/* ================================================================== slider and bar */

typedef struct { zl_ui_valobj v; int32_t hi; uint8_t drag_hi, is_range; } slider_t;

static bool vertical(const zl_ui_obj *o) { return zl_ui_ah(&o->a) > zl_ui_aw(&o->a); }

static void slider_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	(void)o;
	*w = (zl_coord)ZMIN(*w > 0 ? *w : 9999, G.theme.touch * 5); *h = (zl_coord)(G.theme.touch * 2 / 3);
}

static int knob_r(const zl_ui_obj *o) { int t = vertical(o) ? zl_ui_aw(&o->a) : zl_ui_ah(&o->a); return ZMAX(6, t * 4 / 10); }

static int pos_of(const zl_ui_obj *o, int32_t v)     /* px along the track for value v */
{
	int r = knob_r(o), len = (vertical(o) ? zl_ui_ah(&o->a) : zl_ui_aw(&o->a)) - 2 * r;
	int p = (int)((int64_t)(v - V(o)->min) * len / span_of(o));
	return vertical(o) ? o->a.y1 - r - p : o->a.x0 + r + p;
}

static int32_t val_at(const zl_ui_obj *o, int x, int y)
{
	int r = knob_r(o), len = (vertical(o) ? zl_ui_ah(&o->a) : zl_ui_aw(&o->a)) - 2 * r;
	int p = vertical(o) ? o->a.y1 - r - y : x - o->a.x0 - r;
	return V(o)->min + (int32_t)((int64_t)p * span_of(o) / ZMAX(1, len));
}

static void track(zl_ui_obj *o, zl_ui_draw *d, int from, int to, bool knobs)
{
	const zl_ui_theme *t = &G.theme;
	bool vt = vertical(o);
	int th = ZMAX(4, (vt ? zl_ui_aw(&o->a) : zl_ui_ah(&o->a)) / 5), cx = (o->a.x0 + o->a.x1) / 2, cy = (o->a.y0 + o->a.y1) / 2;
	int r = knobs ? knob_r(o) : 0;
	zl_ui_area full = vt ? (zl_ui_area){ (zl_coord)(cx - th / 2), (zl_coord)(o->a.y0 + r - th / 2), (zl_coord)(cx + th - th / 2), (zl_coord)(o->a.y1 - r + th / 2) }
	                     : (zl_ui_area){ (zl_coord)(o->a.x0 + r - th / 2), (zl_coord)(cy - th / 2), (zl_coord)(o->a.x1 - r + th / 2), (zl_coord)(cy + th - th / 2) };
	if (!knobs) full = o->a;
	zl_ui_draw_rect(d, &full, t->dark ? t->surface2 : t->border, 255, 1000);
	int a = ZMIN(from, to), b = ZMAX(from, to);
	zl_ui_area fill = full;
	if (vt) { fill.y0 = (zl_coord)(a - (knobs ? th / 2 : 0)); fill.y1 = (zl_coord)(b + (knobs ? th / 2 : 0)); }
	else { fill.x0 = (zl_coord)(a - (knobs ? th / 2 : 0)); fill.x1 = (zl_coord)(b + (knobs ? th / 2 : 0)); }
	zl_ui_draw_rect(d, &fill, o->st.accent, 255, 1000);
}

static void knob(zl_ui_obj *o, zl_ui_draw *d, int p, bool pressed)
{
	int r = knob_r(o) + (pressed ? 2 : 0);
	int cx = vertical(o) ? (o->a.x0 + o->a.x1) / 2 : p, cy = vertical(o) ? p : (o->a.y0 + o->a.y1) / 2;
	zl_ui_draw_circle(d, cx, cy + 1, r, 0x000000, 45);
	zl_ui_draw_circle(d, cx, cy, r, G.knob, 255);
	zl_ui_draw_circle(d, cx, cy, r * 4 / 10, o->st.accent, 255);
}

static void slider_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	slider_t *s = (slider_t *)o;
	bool pr = o->flags & ZL_UI_PRESSED;
	if (s->is_range) {
		int a = pos_of(o, s->v.val), b = pos_of(o, s->hi);
		track(o, d, a, b, true);
		knob(o, d, a, pr && !s->drag_hi); knob(o, d, b, pr && s->drag_hi);
	} else {
		int a = pos_of(o, s->v.min), b = pos_of(o, s->v.val);
		track(o, d, a, b, true);
		knob(o, d, b, pr);
	}
}

static void slider_event(zl_ui_obj *o, zl_ui_event *e)
{
	slider_t *s = (slider_t *)o;
	if (e->target != o) return;
	if (e->code == ZL_UI_EV_PRESSED || e->code == ZL_UI_EV_PRESSING) {
		int32_t v = val_at(o, e->x, e->y);
		if (!s->is_range) { user_set(o, v); return; }
		if (e->code == ZL_UI_EV_PRESSED) s->drag_hi = (v - s->v.val) * (v - s->v.val) > (v - s->hi) * (v - s->hi) || v > s->hi;
		if (s->drag_hi) { v = ZCLAMP(v, s->v.val, s->v.max); if (v != s->hi) { s->hi = v; zl_ui_invalidate(o); zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, v); } }
		else user_set(o, ZMIN(v, s->hi));
	} else key_step(o, e);
}

static void slider_init(zl_ui_obj *o) { o->flags |= ZL_UI_CLICKABLE | ZL_UI_PRESS_LOCK | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE; o->w = ZL_UI_FILL; }
static const zl_ui_class slider_class = { .name = "slider", .value = 1, .size = sizeof(slider_t), .init = slider_init,
	.draw = slider_draw, .event = slider_event, .content = slider_content };

zl_ui_obj *zl_ui_slider_create(zl_ui_obj *p, int32_t min, int32_t max, int32_t val) { return val_make(&slider_class, p, min, max, val); }
zl_ui_obj *zl_ui_range_create(zl_ui_obj *p, int32_t min, int32_t max, int32_t lo, int32_t hi)
{
	zl_ui_obj *o = val_make(&slider_class, p, min, max, lo);
	if (o) { ((slider_t *)o)->is_range = 1; ((slider_t *)o)->hi = ZCLAMP(hi, lo, max); }
	return o;
}
void zl_ui_range_get(const zl_ui_obj *o, int32_t *lo, int32_t *hi) { *lo = V(o)->val; *hi = ((const slider_t *)o)->hi; }

static void bar_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { (void)o; *w = (zl_coord)ZMIN(*w > 0 ? *w : 9999, G.theme.touch * 5); *h = (zl_coord)(G.theme.pad + 2); }
static void bar_draw(zl_ui_obj *o, zl_ui_draw *d) { track(o, d, pos_of(o, V(o)->min), pos_of(o, V(o)->val), false); }
static void bar_init(zl_ui_obj *o) { o->w = ZL_UI_FILL; }
static const zl_ui_class bar_class = { .name = "bar", .value = 1, .size = sizeof(zl_ui_valobj), .init = bar_init, .draw = bar_draw, .content = bar_content };
zl_ui_obj *zl_ui_bar_create(zl_ui_obj *p, int32_t min, int32_t max, int32_t val) { return val_make(&bar_class, p, min, max, val); }

/* ================================================================== arc, knob, progress ring */

#define ARC_START 135
#define ARC_SWEEP 270

typedef struct { zl_ui_valobj v; uint8_t kind; } arc_t;    /* 0 arc, 1 knob, 2 ring */

static void round_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { (void)o; *w = *h = (zl_coord)(G.theme.touch * 3); }

static void arc_geom(const zl_ui_obj *o, int *cx, int *cy, int *r, int *w)
{
	int s = ZMIN(zl_ui_aw(&o->a), zl_ui_ah(&o->a));
	*cx = (o->a.x0 + o->a.x1) / 2; *cy = (o->a.y0 + o->a.y1) / 2; *r = s / 2 - 2; *w = ZMAX(4, s / 12);
}

static void arc_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	arc_t *a = (arc_t *)o;
	const zl_ui_theme *t = &G.theme;
	int cx, cy, r, w;
	arc_geom(o, &cx, &cy, &r, &w);
	zl_color bgc = t->dark ? t->surface2 : t->border;
	int start = a->kind == 2 ? 270 : ARC_START, sweep = a->kind == 2 ? 360 : ARC_SWEEP;
	int end = start + (int)((int64_t)(a->v.val - a->v.min) * sweep / span_of(o));
	zl_ui_draw_arc(d, cx, cy, r, w, start, start + sweep, bgc, 255, true);
	if (end > start) zl_ui_draw_arc(d, cx, cy, r, w, start, end, o->st.accent, 255, true);
	float ang = end * PI / 180.f;
	char txt[24];
	if (a->kind == 0) {                                    /* knob dot at the end */
		int kx = cx + (int)((r - w / 2) * cosf(ang)), ky = cy + (int)((r - w / 2) * sinf(ang));
		zl_ui_draw_circle(d, kx, ky, w, G.knob, 255);
		zl_ui_draw_circle(d, kx, ky, w / 2, o->st.accent, 255);
	} else if (a->kind == 1) {                             /* knob body with a pointer */
		int kr = r - w * 2;
		zl_ui_draw_circle(d, cx, cy + 2, kr, 0x000000, 40);
		zl_ui_draw_rect_grad(d, &(zl_ui_area){ (zl_coord)(cx - kr), (zl_coord)(cy - kr), (zl_coord)(cx + kr), (zl_coord)(cy + kr) },
		                     G.knob != 0xffffff ? zl_ui_lighten(G.knob, 30) : t->dark ? 0x3a4458 : 0xffffff,
		                     G.knob != 0xffffff ? G.knob : t->dark ? 0x262d3d : 0xdfe4ec, 255, kr);
		zl_ui_draw_line(d, cx + (int)(kr * .45f * cosf(ang)), cy + (int)(kr * .45f * sinf(ang)),
		                cx + (int)(kr * .8f * cosf(ang)), cy + (int)(kr * .8f * sinf(ang)), ZMAX(3, w / 2), o->st.accent, 255);
		snprintf(txt, sizeof txt, "%ld", (long)a->v.val);
		zl_ui_area ta = { (zl_coord)(cx - kr), (zl_coord)(cy + kr * 3 / 10), (zl_coord)(cx + kr), (zl_coord)(cy + kr * 3 / 10 + t->normal->line_h) };
		zl_ui_draw_text(d, &ta, txt, t->small, t->muted, 255, ZL_UI_ALIGN_CENTER, 0);
	} else {
		snprintf(txt, sizeof txt, "%ld%%", (long)((a->v.val - a->v.min) * 100 / span_of(o)));
		zl_ui_area ta = { (zl_coord)(cx - r), (zl_coord)(cy - r), (zl_coord)(cx + r), (zl_coord)(cy + r) };
		zl_ui_draw_text(d, &ta, txt, r > 50 ? t->title : t->large, o->st.text, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
	}
}

static void arc_event(zl_ui_obj *o, zl_ui_event *e)
{
	arc_t *a = (arc_t *)o;
	if (e->target != o || a->kind == 2) return;
	if (e->code == ZL_UI_EV_PRESSED || e->code == ZL_UI_EV_PRESSING) {
		int cx, cy, r, w;
		arc_geom(o, &cx, &cy, &r, &w);
		float ang = atan2f((float)(e->y - cy), (float)(e->x - cx)) * 180.f / PI;
		float rel = ang - ARC_START;
		while (rel < 0) rel += 360;
		if (rel > ARC_SWEEP) rel = rel > ARC_SWEEP + (360 - ARC_SWEEP) / 2 ? 0 : ARC_SWEEP;   /* in the gap: nearest end */
		int32_t v = a->v.min + (int32_t)(rel * span_of(o) / ARC_SWEEP + .5f);
		/* no jumps over the gap while dragging */
		if (e->code == ZL_UI_EV_PRESSING && (v - a->v.val) * 2 > span_of(o) * 1) return;
		if (e->code == ZL_UI_EV_PRESSING && (a->v.val - v) * 2 > span_of(o) * 1) return;
		user_set(o, v);
	} else key_step(o, e);
}

static void arc_init(zl_ui_obj *o) { o->flags |= ZL_UI_CLICKABLE | ZL_UI_PRESS_LOCK | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE; }
static const zl_ui_class arc_class = { .name = "arc", .keep_size = 1, .value = 1, .size = sizeof(arc_t), .init = arc_init, .draw = arc_draw,
	.event = arc_event, .content = round_content };

zl_ui_obj *zl_ui_arc_create(zl_ui_obj *p, int32_t min, int32_t max, int32_t val) { return val_make(&arc_class, p, min, max, val); }
zl_ui_obj *zl_ui_knob_create(zl_ui_obj *p, int32_t min, int32_t max, int32_t val)
{
	zl_ui_obj *o = val_make(&arc_class, p, min, max, val);
	if (o) ((arc_t *)o)->kind = 1;
	return o;
}
zl_ui_obj *zl_ui_progress_ring_create(zl_ui_obj *p, int32_t pct)
{
	zl_ui_obj *o = val_make(&arc_class, p, 0, 100, pct);
	if (o) { ((arc_t *)o)->kind = 2; o->flags &= ~(ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE); }
	return o;
}

/* ================================================================== spinbox */

typedef struct { zl_ui_valobj v; int32_t step; zl_ui_obj *label; } spin_t;

static void spin_show(zl_ui_obj *o) { spin_t *s = (spin_t *)o; zl_ui_label_set_textf(s->label, "%ld", (long)s->v.val); }

static void spin_btn(zl_ui_obj *b, zl_ui_event *e)
{
	if (e->code != ZL_UI_EV_CLICKED && e->code != ZL_UI_EV_LONG_PRESSED) return;
	zl_ui_obj *o = b->parent;
	spin_t *s = (spin_t *)o;
	int dir = (int)(intptr_t)b->user, n = e->code == ZL_UI_EV_LONG_PRESSED ? 10 : 1;
	user_set(o, s->v.val + dir * s->step * n);
	spin_show(o);
}

static void spin_event(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->target == o && e->code == ZL_UI_EV_KEY) { key_step(o, e); spin_show(o); }
}

static void spin_style(zl_ui_obj *o)
{
	o->st.bg = G.theme.surface; o->st.bg_opa = 255; o->st.radius = G.theme.radius;
	o->st.border = G.theme.border; o->st.border_w = G.theme.border_w; o->st.pad = 3; o->st.font = G.theme.large;
}
static void spin_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_ROW; o->cross = ZL_UI_PLACE_CENTER; o->place = ZL_UI_PLACE_BETWEEN; o->flags |= ZL_UI_FOCUSABLE; }
static const zl_ui_class spin_class = { .name = "spinbox", .value = 1, .size = sizeof(spin_t), .init = spin_init, .style = spin_style, .event = spin_event };

zl_ui_obj *zl_ui_spinbox_create(zl_ui_obj *p, int32_t min, int32_t max, int32_t val, int32_t step)
{
	zl_ui_obj *o = val_make(&spin_class, p, min, max, val);
	if (!o) return NULL;
	spin_t *s = (spin_t *)o;
	s->step = step ? step : 1;
	zl_ui_obj *m = zl_ui_button_create(o, ZL_UI_SYM_MINUS);
	s->label = zl_ui_label_create(o, "");
	zl_ui_obj *pl = zl_ui_button_create(o, ZL_UI_SYM_PLUS);
	zl_ui_set_text_align(s->label, ZL_UI_ALIGN_CENTER);
	s->label->min_w = (zl_coord)(G.theme.touch * 2);
	zl_ui_set_cb(m, spin_btn, (void *)(intptr_t)-1);
	zl_ui_set_cb(pl, spin_btn, (void *)(intptr_t)1);
	zl_ui_button_set_kind(m, ZL_UI_BTN_TEXT); zl_ui_button_set_kind(pl, ZL_UI_BTN_TEXT);
	spin_show(o);
	return o;
}

/* ================================================================== rating */

static void rate_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	*w = (zl_coord)(V(o)->max * (o->st.font->line_h + 2)); *h = (zl_coord)o->st.font->line_h;
}
static void rate_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	int s = o->st.font->line_h + 2;
	for (int i = 0; i < V(o)->max; i++) {
		bool on = i < V(o)->val;
		zl_ui_draw_glyph(d, o->a.x0 + i * s, o->a.y0, o->st.font, on ? 0x2605 : 0x2606, on ? (G.knob != 0xffffff ? G.knob : 0xf5b301) : G.theme.muted, 255);
	}
}
static void rate_event(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->target != o) return;
	if (e->code == ZL_UI_EV_PRESSED || e->code == ZL_UI_EV_PRESSING)
		user_set(o, (e->x - o->a.x0) / (o->st.font->line_h + 2) + 1);
	else key_step(o, e);
}
static void rate_style(zl_ui_obj *o) { o->st.font = G.theme.title; }
static void rate_init(zl_ui_obj *o) { o->flags |= ZL_UI_CLICKABLE | ZL_UI_PRESS_LOCK | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE; }
static const zl_ui_class rate_class = { .name = "rating", .keep_size = 1, .value = 1, .size = sizeof(zl_ui_valobj), .init = rate_init, .style = rate_style,
	.draw = rate_draw, .event = rate_event, .content = rate_content };
zl_ui_obj *zl_ui_rating_create(zl_ui_obj *p, int stars, int val) { return val_make(&rate_class, p, 0, stars, val); }

/* ================================================================== segmented */

typedef struct { zl_ui_valobj v; char *items; } seg_t;

static int seg_count(const char *s) { int n = 1; for (; *s; s++) if (*s == '\n') n++; return n; }
static const char *seg_item(const char *s, int i, int *len)
{
	while (i-- > 0) { s = strchr(s, '\n'); if (!s) { *len = 0; return ""; } s++; }
	const char *e = strchr(s, '\n');
	*len = e ? (int)(e - s) : (int)strlen(s);
	return s;
}

static void seg_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	seg_t *s = (seg_t *)o;
	int n = seg_count(s->items), mx = 0;
	for (int i = 0; i < n; i++) { int l; const char *t = seg_item(s->items, i, &l); mx = ZMAX(mx, zl_ui_text_width(t, o->st.font, l)); }
	*w = (zl_coord)ZMIN(*w > 0 ? *w : 9999, n * (mx + 2 * G.theme.pad + 8)); *h = (zl_coord)(G.theme.touch - 4);
}

static void seg_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	seg_t *s = (seg_t *)o;
	const zl_ui_theme *t = &G.theme;
	int n = seg_count(s->items), w = zl_ui_aw(&o->a);
	zl_ui_draw_rect(d, &o->a, t->surface2, 255, o->st.radius);
	for (int i = 0; i < n; i++) {
		zl_ui_area c = { (zl_coord)(o->a.x0 + w * i / n), o->a.y0, (zl_coord)(o->a.x0 + w * (i + 1) / n), o->a.y1 };
		bool sel = i == s->v.val;
		if (sel) {
			zl_ui_area k = { (zl_coord)(c.x0 + 3), (zl_coord)(c.y0 + 3), (zl_coord)(c.x1 - 3), (zl_coord)(c.y1 - 3) };
			zl_ui_draw_shadow(d, &k, t->shadow, 40, o->st.radius - 2, 4);
			zl_ui_draw_rect(d, &k, t->dark ? t->primary : t->surface, 255, o->st.radius - 2);
		}
		int l; const char *txt = seg_item(s->items, i, &l);
		char b[48]; snprintf(b, sizeof b, "%.*s", l, txt);
		zl_ui_draw_text(d, &c, b, o->st.font, sel ? zl_ui_text_or(o, t->dark ? t->on_primary : t->text) : t->muted, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
	}
}

static void seg_event(zl_ui_obj *o, zl_ui_event *e)
{
	seg_t *s = (seg_t *)o;
	if (e->target != o) return;
	int n = seg_count(s->items);
	if (e->code == ZL_UI_EV_PRESSED) user_set(o, (e->x - o->a.x0) * n / ZMAX(1, zl_ui_aw(&o->a)));
	else if (e->code == ZL_UI_EV_KEY) { if (e->key == ZL_UI_KEY_RIGHT) user_set(o, s->v.val + 1); if (e->key == ZL_UI_KEY_LEFT) user_set(o, s->v.val - 1); }
}
static void seg_destroy(zl_ui_obj *o) { zl_ui_free(((seg_t *)o)->items); }
static void seg_style(zl_ui_obj *o) { o->st.radius = G.theme.radius; }
static void seg_init(zl_ui_obj *o) { o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE; }
static const zl_ui_class seg_class = { .name = "segmented", .value = 1, .size = sizeof(seg_t), .init = seg_init, .style = seg_style,
	.draw = seg_draw, .event = seg_event, .content = seg_content, .destroy = seg_destroy };

zl_ui_obj *zl_ui_segmented_create(zl_ui_obj *p, const char *items)
{
	zl_ui_obj *o = val_make(&seg_class, p, 0, seg_count(items) - 1, 0);
	if (o) ((seg_t *)o)->items = zl_ui_strdup(items);
	return o;
}

/* ================================================================== stepper */

static void step_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { (void)o; *w = (zl_coord)ZMIN(*w > 0 ? *w : 9999, G.theme.touch * 6); *h = (zl_coord)(G.theme.touch * 2 / 3); }
static void step_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const zl_ui_theme *t = &G.theme;
	int n = V(o)->max, cur = V(o)->val, h = zl_ui_ah(&o->a), r = h / 2 - 1, cy = (o->a.y0 + o->a.y1) / 2;
	int w = zl_ui_aw(&o->a) - 2 * r;
	for (int i = 0; i < n; i++) {
		int cx = o->a.x0 + r + (n > 1 ? w * i / (n - 1) : w / 2);
		if (i + 1 < n) {
			int nx = o->a.x0 + r + w * (i + 1) / (n - 1);
			zl_ui_draw_line(d, cx + r, cy, nx - r, cy, 2, i < cur ? o->st.accent : t->border, 255);
		}
		bool done = i < cur, now = i == cur;
		zl_ui_draw_circle(d, cx, cy, r, done || now ? o->st.accent : (t->dark ? t->surface2 : t->border), 255);
		if (now) zl_ui_draw_circle(d, cx, cy, r - 3, t->surface, 255);
		char b[12]; snprintf(b, sizeof b, "%d", i + 1);
		zl_ui_area c = { (zl_coord)(cx - r), (zl_coord)(cy - r), (zl_coord)(cx + r), (zl_coord)(cy + r) };
		zl_ui_draw_text(d, &c, done ? ZL_UI_SYM_OK : b, t->small, done ? t->on_primary : now ? o->st.accent : t->muted, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
	}
}
static void step_init(zl_ui_obj *o) { o->w = ZL_UI_FILL; }
static const zl_ui_class step_class = { .name = "stepper", .value = 1, .size = sizeof(zl_ui_valobj), .init = step_init, .draw = step_draw, .content = step_content };
zl_ui_obj *zl_ui_stepper_create(zl_ui_obj *p, int steps, int cur) { return val_make(&step_class, p, 0, steps, cur); }

/* ================================================================== color picker (hue ring) */

static void cp_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	int s = ZMIN(zl_ui_aw(&o->a), zl_ui_ah(&o->a)), cx = (o->a.x0 + o->a.x1) / 2, cy = (o->a.y0 + o->a.y1) / 2;
	int ro = s / 2 - 2, w = ZMAX(8, s / 7), ri = ro - w;
	zl_ui_area box = { (zl_coord)(cx - ro), (zl_coord)(cy - ro), (zl_coord)(cx + ro), (zl_coord)(cy + ro) }, cl;
	if (zl_ui_area_clip(&cl, &box, &d->clip))
		for (int y = cl.y0; y < cl.y1; y++)
			for (int x = cl.x0; x < cl.x1; x++) {
				float px = x + .5f - cx, py = y + .5f - cy, dist = sqrtf(px * px + py * py);
				float a = ZMIN(dist - ri + .5f, ro - dist + .5f);
				if (a <= 0) continue;
				float h = atan2f(py, px) * 180.f / PI + 90.f;
				if (h < 0) h += 360;
				zl_ui_draw_px(d, x, y, zl_ui_hsv((uint16_t)h, 100, 100), (uint8_t)(a >= 1 ? 255 : a * 255));
			}
	zl_color c = zl_ui_hsv((uint16_t)V(o)->val, 100, 100);
	zl_ui_draw_circle(d, cx, cy, ri - w / 2, c, 255);
	float ang = (V(o)->val - 90) * PI / 180.f;
	int kx = cx + (int)((ro - w / 2) * cosf(ang)), ky = cy + (int)((ro - w / 2) * sinf(ang));
	zl_ui_draw_circle(d, kx, ky, w / 2 + 3, G.knob, 255);
	zl_ui_draw_circle(d, kx, ky, w / 2, c, 255);
}
static void cp_event(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->target != o) return;
	if (e->code == ZL_UI_EV_PRESSED || e->code == ZL_UI_EV_PRESSING) {
		int cx = (o->a.x0 + o->a.x1) / 2, cy = (o->a.y0 + o->a.y1) / 2;
		float h = atan2f((float)(e->y - cy), (float)(e->x - cx)) * 180.f / PI + 90.f;
		if (h < 0) h += 360;
		user_set(o, (int32_t)h % 360);
	} else key_step(o, e);
}
static void cp_init(zl_ui_obj *o) { o->flags |= ZL_UI_CLICKABLE | ZL_UI_PRESS_LOCK | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE; }
static const zl_ui_class cp_class = { .name = "colorpicker", .keep_size = 1, .value = 1, .size = sizeof(zl_ui_valobj), .init = cp_init, .draw = cp_draw,
	.event = cp_event, .content = round_content };
zl_ui_obj *zl_ui_colorpicker_create(zl_ui_obj *p, uint16_t hue) { return val_make(&cp_class, p, 0, 359, hue); }
zl_color zl_ui_colorpicker_get(const zl_ui_obj *o) { return zl_ui_hsv((uint16_t)V(o)->val, 100, 100); }

/* ================================================================== joystick */

typedef struct { zl_ui_valobj v; int16_t jx, jy, sx, sy, fx, fy; } joy_t;     /* -100..100: the value, where the stick is drawn, where it was let go */

static void joy_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	joy_t *j = (joy_t *)o;
	const zl_ui_theme *t = &G.theme;
	int s = ZMIN(zl_ui_aw(&o->a), zl_ui_ah(&o->a)), cx = (o->a.x0 + o->a.x1) / 2, cy = (o->a.y0 + o->a.y1) / 2, R = s / 2 - 2;
	zl_ui_draw_circle(d, cx, cy, R, t->dark ? t->surface2 : t->border, 255);
	zl_ui_draw_circle(d, cx, cy, R - 3, t->surface, 255);
	for (int k = 0; k < 4; k++) {
		static const char *ar[] = { ZL_UI_SYM_UP, ZL_UI_SYM_RIGHT, ZL_UI_SYM_DOWN, ZL_UI_SYM_LEFT };
		static const int dx[] = { 0, 1, 0, -1 }, dy[] = { -1, 0, 1, 0 };
		int lx = cx + dx[k] * (R - t->small->line_h), ly = cy + dy[k] * (R - t->small->line_h);
		zl_ui_area a = { (zl_coord)(lx - 10), (zl_coord)(ly - 10), (zl_coord)(lx + 10), (zl_coord)(ly + 10) };
		zl_ui_draw_text(d, &a, ar[k], t->small, t->muted, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
	}
	int kr = R * 4 / 10, kx = cx + j->sx * (R - kr) / 100, ky = cy + j->sy * (R - kr) / 100;
	zl_ui_draw_circle(d, kx, ky + 2, kr, 0x000000, 50);
	zl_ui_draw_rect_grad(d, &(zl_ui_area){ (zl_coord)(kx - kr), (zl_coord)(ky - kr), (zl_coord)(kx + kr), (zl_coord)(ky + kr) },
	                     zl_ui_lighten(G.knob != 0xffffff ? G.knob : o->st.accent, 60), G.knob != 0xffffff ? G.knob : o->st.accent, 255, kr);
}

static void joy_anim(zl_ui_obj *o, int32_t v) { joy_t *j = (joy_t *)o; j->sx = (int16_t)(j->fx * v / 100); j->sy = (int16_t)(j->fy * v / 100); zl_ui_invalidate(o); }
/* param: x in the low, y in the high 16 bits */
static void joy_put(zl_ui_obj *o, int x, int y)
{
	joy_t *j = (joy_t *)o;
	if (x == j->jx && y == j->jy) return;
	j->jx = (int16_t)x; j->jy = (int16_t)y;
	zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, (int32_t)((uint32_t)(uint16_t)j->jx | (uint32_t)(uint16_t)j->jy << 16));
}

static void joy_event(zl_ui_obj *o, zl_ui_event *e)
{
	joy_t *j = (joy_t *)o;
	if (e->target != o) return;
	if (e->code == ZL_UI_EV_PRESSED || e->code == ZL_UI_EV_PRESSING) {
		zl_ui_anim_stop(o, joy_anim);
		int s = ZMIN(zl_ui_aw(&o->a), zl_ui_ah(&o->a)), R = s / 2 - 2, kr = R * 4 / 10;
		float dx = (float)(e->x - (o->a.x0 + o->a.x1) / 2), dy = (float)(e->y - (o->a.y0 + o->a.y1) / 2);
		float m = sqrtf(dx * dx + dy * dy), lim = (float)(R - kr);
		if (m > lim) { dx *= lim / m; dy *= lim / m; }
		j->sx = (int16_t)(dx * 100 / lim); j->sy = (int16_t)(dy * 100 / lim);
		zl_ui_invalidate(o);
		joy_put(o, j->sx, j->sy);
	} else if (e->code == ZL_UI_EV_RELEASED || e->code == ZL_UI_EV_PRESS_LOST) {     /* 0, 0 at once; only the picture takes its time */
		j->fx = j->sx; j->fy = j->sy;
		zl_ui_anim(o, joy_anim, 100, 0, 120, ZL_UI_EASE_OUT, false);
		joy_put(o, 0, 0);
	}
}
static void joy_init(zl_ui_obj *o) { o->flags |= ZL_UI_CLICKABLE | ZL_UI_PRESS_LOCK | ZL_UI_NO_PRESS_STYLE; }
static const zl_ui_class joy_class = { .name = "joystick", .keep_size = 1, .value = 1, .size = sizeof(joy_t), .init = joy_init, .draw = joy_draw,
	.event = joy_event, .content = round_content };
zl_ui_obj *zl_ui_joystick_create(zl_ui_obj *p) { return val_make(&joy_class, p, 0, 0, 0); }
void zl_ui_joystick_get(const zl_ui_obj *o, int *x, int *y) { *x = ((const joy_t *)o)->jx; *y = ((const joy_t *)o)->jy; }

/* ================================================================== spinner */

static void spin_anim(zl_ui_obj *o, int32_t v) { V(o)->val = v; zl_ui_invalidate(o); }
static void spinner_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { (void)o; *w = *h = (zl_coord)G.theme.touch; }
static void spinner_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	int s = ZMIN(zl_ui_aw(&o->a), zl_ui_ah(&o->a)), cx = (o->a.x0 + o->a.x1) / 2, cy = (o->a.y0 + o->a.y1) / 2;
	int w = ZMAX(3, s / 9), a = V(o)->val, len = 60 + (a % 180 < 90 ? a % 90 : 90 - a % 90);
	zl_ui_draw_arc(d, cx, cy, s / 2 - 1, w, 0, 360, G.theme.dark ? G.theme.surface2 : G.theme.border, 255, false);
	zl_ui_draw_arc(d, cx, cy, s / 2 - 1, w, a, a + len, o->st.accent, 255, true);
}
static const zl_ui_class spinner_class = { .name = "spinner", .keep_size = 1, .value = 1, .size = sizeof(zl_ui_valobj), .draw = spinner_draw, .content = spinner_content };
zl_ui_obj *zl_ui_spinner_create(zl_ui_obj *p)
{
	zl_ui_obj *o = val_make(&spinner_class, p, 0, 1 << 30, 0);
	if (o) zl_ui_anim(o, spin_anim, 0, 720, 1600, ZL_UI_EASE_LINEAR, true);
	return o;
}

/* ================================================================== level meter (VU) */

typedef struct { zl_ui_valobj v; uint8_t segs; } level_t;
static void level_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { (void)o; *w = (zl_coord)(G.theme.touch / 2); *h = (zl_coord)(G.theme.touch * 3); }
static void level_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	level_t *l = (level_t *)o;
	const zl_ui_theme *t = &G.theme;
	bool vt = vertical(o);
	int n = l->segs, len = vt ? zl_ui_ah(&o->a) : zl_ui_aw(&o->a), gap = 2, sz = (len - gap * (n - 1)) / n;
	int lit = (int)((int64_t)(l->v.val - l->v.min) * n / span_of(o));
	for (int i = 0; i < n; i++) {
		zl_color c = i >= n * 85 / 100 ? t->danger : i >= n * 65 / 100 ? t->warning : t->success;
		int p = i * (sz + gap);
		zl_ui_area a = vt ? (zl_ui_area){ o->a.x0, (zl_coord)(o->a.y1 - p - sz), o->a.x1, (zl_coord)(o->a.y1 - p) }
		                  : (zl_ui_area){ (zl_coord)(o->a.x0 + p), o->a.y0, (zl_coord)(o->a.x0 + p + sz), o->a.y1 };
		zl_ui_draw_rect(d, &a, i < lit ? c : (t->dark ? t->surface2 : t->border), 255, 2);
	}
}
static const zl_ui_class level_class = { .name = "level", .keep_size = 1, .value = 1, .size = sizeof(level_t), .draw = level_draw, .content = level_content };
zl_ui_obj *zl_ui_level_create(zl_ui_obj *p, int segs, int32_t val)
{
	zl_ui_obj *o = val_make(&level_class, p, 0, 100, val);
	if (o) ((level_t *)o)->segs = (uint8_t)ZCLAMP(segs, 2, 64);
	return o;
}

/* ================================================================== common value API */

bool zl_ui_is_value(const zl_ui_obj *o) { return o->cls->value; }

int32_t zl_ui_get_value(const zl_ui_obj *o) { return zl_ui_is_value(o) ? V(o)->val : 0; }

static void val_changed(zl_ui_obj *o) { if (o->cls->changed) o->cls->changed(o); else zl_ui_invalidate(o); }
static void val_anim(zl_ui_obj *o, int32_t v) { V(o)->val = v; val_changed(o); }

void zl_ui_set_value(zl_ui_obj *o, int32_t v, bool anim)
{
	if (!zl_ui_is_value(o)) return;
	v = clampv(o, v);
	if (o->cls->set) { o->cls->set(o, v, anim); return; }
	if (anim) zl_ui_anim(o, val_anim, V(o)->val, v, 300, ZL_UI_EASE_OUT, false);
	else { V(o)->val = v; val_changed(o); }
	if (o->cls == &spin_class) spin_show(o);
}

void zl_ui_set_range(zl_ui_obj *o, int32_t min, int32_t max)
{
	if (!zl_ui_is_value(o)) return;
	V(o)->min = min; V(o)->max = max; V(o)->val = clampv(o, V(o)->val);
	val_changed(o);
}
