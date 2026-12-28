/* w_shell.c: the frame of an app: app bar, bottom navigation, settings row, quick settings
 * tile, notification shade.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_int.h"

#include <stdio.h>

static void set_str(zl_ui_obj *o, char **p, const char *s)
{
	char *n = s ? zl_ui_strdup(s) : NULL;
	if (s && !n) return;
	zl_ui_free(*p);
	*p = n;
	zl_ui_invalidate(o);
	G.layout_dirty = true;
}
static int str_w(const char *s, const zl_ui_font *f) { return s ? zl_ui_text_width(s, f, -1) : 0; }

/* ================================================================== app bar */

typedef struct { zl_ui_obj o; char *icon; } icbtn_t;   /* round button with only an icon */

static void ib_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { (void)o; *w = *h = G.theme.touch; }
static void ib_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	int s = zl_ui_aw(&o->a) / 2, cx = o->a.x0 + s, cy = (o->a.y0 + o->a.y1) / 2;
	zl_color c = zl_ui_own_text(o);
	if (o->flags & ZL_UI_PRESSED) zl_ui_draw_circle(d, cx, cy, s, c, 40);
	zl_ui_draw_sym(d, cx, cy, s, ((icbtn_t *)o)->icon, G.theme.large, c);
}
static void ib_init(zl_ui_obj *o) { o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE; }
static void ib_style(zl_ui_obj *o) { o->st.radius = ZL_UI_RADIUS_FULL; }
static void ib_destroy(zl_ui_obj *o) { zl_ui_free(((icbtn_t *)o)->icon); }
static const zl_ui_class icbtn_class = { .name = "icon_button", .keep_size = 1, .size = sizeof(icbtn_t), .init = ib_init, .style = ib_style,
	.draw = ib_draw, .content = ib_content, .destroy = ib_destroy };
static zl_ui_obj *ib_make(zl_ui_obj *p, const char *icon)
{
	zl_ui_obj *o = zl_ui_obj_make(&icbtn_class, p);
	if (o) set_str(o, &((icbtn_t *)o)->icon, icon);
	return o;
}

typedef struct { zl_ui_obj o; zl_ui_obj *title; } appbar_t;

static void ab_nav(zl_ui_obj *b, zl_ui_event *e) { if (e->code == ZL_UI_EV_CLICKED) zl_ui_send(b->parent, ZL_UI_EV_CANCEL, 0); }
static void ab_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_ROW; o->cross = ZL_UI_PLACE_CENTER; o->w = ZL_UI_FILL; }
static void ab_style(zl_ui_obj *o)
{
	const zl_ui_theme *t = &G.theme;
	o->st.bg = t->surface; o->st.bg_opa = 255; o->st.font = t->large;
	o->st.pad = (uint8_t)(t->pad / 2); o->st.pad_v = (uint8_t)(t->pad / 3); o->st.gap = (uint8_t)(t->gap / 2);
}
static void ab_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	zl_ui_area l = { o->a.x0, (zl_coord)(o->a.y1 - 1), o->a.x1, o->a.y1 };
	zl_ui_draw_rect(d, &l, G.theme.border, 255, 0);
}
static const zl_ui_class appbar_class = { .name = "appbar", .size = sizeof(appbar_t), .init = ab_init, .style = ab_style, .draw = ab_draw };

zl_ui_obj *zl_ui_appbar_create(zl_ui_obj *parent, const char *nav, const char *title)
{
	zl_ui_obj *o = zl_ui_obj_make(&appbar_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	if (nav) { zl_ui_obj *b = ib_make(o, nav); if (b) zl_ui_set_cb(b, ab_nav, NULL); }
	else { zl_ui_obj *s = zl_ui_obj_create(o); if (s) { s->w = (zl_coord)(G.theme.pad / 2); s->h = G.theme.touch; } }
	zl_ui_obj *l = ((appbar_t *)o)->title = zl_ui_label_create(o, title);
	if (l) { zl_ui_label_set_mode(l, ZL_UI_LABEL_DOTS); l->w = 0; l->grow = 1; }
	return o;
}
void zl_ui_appbar_set_title(zl_ui_obj *o, const char *t) { zl_ui_label_set_text(((appbar_t *)o)->title, t); }
zl_ui_obj *zl_ui_appbar_action(zl_ui_obj *o, const char *icon) { return ib_make(o, icon); }

/* ================================================================== bottom navigation */

typedef struct { zl_ui_valobj v; int32_t shown; } nav_t;
typedef struct { zl_ui_obj o; char *icon, *text; int16_t badge; } navitem_t;

static int child_index(const zl_ui_obj *o)
{
	int i = 0;
	for (zl_ui_obj *c = o->parent->child; c && c != o; c = c->next) i += !c->dying;
	return i;
}

static void nav_changed(zl_ui_obj *o)          /* only the old and the new place */
{
	nav_t *n = (nav_t *)o;
	if (n->shown == n->v.val) return;
	zl_ui_invalidate(zl_ui_child(o, (int)n->shown));
	n->shown = n->v.val;
	zl_ui_invalidate(zl_ui_child(o, (int)n->shown));
}

static void ni_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const navitem_t *it = (const navitem_t *)o;
	const zl_ui_theme *t = &G.theme;
	bool sel = child_index(o) == ((nav_t *)o->parent)->v.val;
	int ih = t->large->line_h, th = it->text ? t->small->line_h : 0, gap = t->pad / 4;
	int cx = (o->a.x0 + o->a.x1) / 2, y = (o->a.y0 + o->a.y1 - ih - gap - th) / 2, r = ZMIN(ih * 5 / 4, zl_ui_aw(&o->a) / 2 - 1);
	zl_ui_area pill = { (zl_coord)(cx - r), (zl_coord)(y - 1), (zl_coord)(cx + r), (zl_coord)(y + ih + 1) };
	if (sel || (o->flags & ZL_UI_PRESSED)) zl_ui_draw_rect(d, &pill, o->parent->st.accent, sel ? 50 : 25, 1000);
	zl_color c = sel ? o->parent->st.accent : t->muted;
	zl_ui_draw_sym(d, cx, y + ih / 2, ih, it->icon, t->large, c);
	if (th) {
		zl_ui_area a = { o->a.x0, (zl_coord)(y + ih + gap), o->a.x1, (zl_coord)(y + ih + gap + th) };
		zl_ui_draw_text(d, &a, it->text, t->small, sel ? zl_ui_own_text(o) : c, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_DOTS);
	}
	if (it->badge) {
		char b[8] = "";
		if (it->badge > 0) snprintf(b, sizeof b, it->badge > 99 ? "99+" : "%d", it->badge);
		int h = it->badge < 0 ? ZMAX(6, ih / 3) : t->small->line_h, w = ZMAX(h, str_w(b, t->small) + h / 2), x = cx + ih / 3, top = ZMAX(y - 2, o->a.y0);
		zl_ui_area a = { (zl_coord)x, (zl_coord)top, (zl_coord)(x + w), (zl_coord)(top + h) };
		zl_ui_draw_rect(d, &a, t->danger, 255, 1000);
		if (b[0]) zl_ui_draw_text(d, &a, b, t->small, zl_ui_on_color(t->danger), 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
	}
}

static void ni_event(zl_ui_obj *o, zl_ui_event *e)
{
	zl_ui_obj *nav = o->parent;
	if (e->code != ZL_UI_EV_CLICKED || e->target != o) return;
	int i = child_index(o);
	if (i == ((nav_t *)nav)->v.val) return;
	((nav_t *)nav)->v.val = i;
	nav_changed(nav);
	zl_ui_send(nav, ZL_UI_EV_VALUE_CHANGED, i);
}
static void ni_init(zl_ui_obj *o) { o->w = 0; o->h = ZL_UI_FILL; o->grow = 1; o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE; }
static void ni_destroy(zl_ui_obj *o) { zl_ui_free(((navitem_t *)o)->icon); zl_ui_free(((navitem_t *)o)->text); }
static const zl_ui_class navitem_class = { .name = "nav_item", .size = sizeof(navitem_t), .init = ni_init, .draw = ni_draw, .event = ni_event, .destroy = ni_destroy };

static void nav_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	(void)o;
	int n = G.theme.large->line_h + G.theme.small->line_h + G.theme.pad / 4 + 2;
	*w = (zl_coord)ZMAX(*w, 0); *h = (zl_coord)ZMAX(n, G.theme.touch);
}
static void nav_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	zl_ui_area l = { o->a.x0, o->a.y0, o->a.x1, (zl_coord)(o->a.y0 + 1) };
	zl_ui_draw_rect(d, &l, G.theme.border, 255, 0);
}
static void nav_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_ROW; o->w = ZL_UI_FILL; ((nav_t *)o)->v.max = -1; }
static void nav_style(zl_ui_obj *o) { o->st.bg = G.theme.surface; o->st.bg_opa = 255; o->st.gap = 0; o->st.pad = 2; o->st.pad_v = (uint8_t)(G.theme.pad / 3 + 1); }
static const zl_ui_class nav_class = { .name = "bottomnav", .value = 1, .size = sizeof(nav_t), .init = nav_init, .style = nav_style, .draw = nav_draw,
	.content = nav_content, .changed = nav_changed };

zl_ui_obj *zl_ui_bottomnav_create(zl_ui_obj *parent) { return zl_ui_obj_make(&nav_class, zl_ui_or_screen(parent)); }
void zl_ui_bottomnav_add(zl_ui_obj *nav, const char *icon, const char *text)
{
	zl_ui_obj *o = zl_ui_obj_make(&navitem_class, nav);
	if (!o) return;
	set_str(o, &((navitem_t *)o)->icon, icon); set_str(o, &((navitem_t *)o)->text, text);
	((nav_t *)nav)->v.max++;
}
void zl_ui_bottomnav_badge(zl_ui_obj *nav, int idx, int count)
{
	zl_ui_obj *o = zl_ui_child(nav, idx);
	if (!o || ((navitem_t *)o)->badge == count) return;
	((navitem_t *)o)->badge = (int16_t)ZCLAMP(count, -1, 1000);
	zl_ui_invalidate(o);
}

/* ================================================================== settings row */

typedef struct { zl_ui_obj o; char *icon, *title, *detail; zl_ui_obj *sw, *value; } srow_t;
typedef struct { zl_ui_obj o; char *text; } sval_t;

static int sr_icon(const srow_t *r) { return r->icon ? G.theme.large->line_h + G.theme.gap : 0; }

/* The text is drawn by the row itself; a spacer child keeps its place, so widgets the app
 * adds land at the right end. */
static void sp_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	const srow_t *r = (const srow_t *)o->parent;
	*w = 0; *h = (zl_coord)ZMAX(G.theme.normal->line_h + (r->detail ? G.theme.small->line_h + 1 : 0), G.theme.touch - 2 * zl_ui_pad_v(o->parent));
}
static const zl_ui_class spacer_class = { .name = "settings_text", .size = sizeof(zl_ui_obj), .content = sp_content };

static void sr_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const srow_t *r = (const srow_t *)o;
	const zl_ui_theme *t = &G.theme;
	if (!o->child) return;
	zl_ui_area a = o->child->a;
	int cy = (o->a.y0 + o->a.y1) / 2, h = t->normal->line_h, dh = r->detail ? t->small->line_h + 1 : 0;
	if (r->icon) zl_ui_draw_sym(d, a.x0 + t->large->line_h / 2, cy, t->large->line_h, r->icon, t->large, o->st.accent);
	a.x0 = (zl_coord)(a.x0 + sr_icon(r));
	a.y0 = (zl_coord)(cy - (h + dh) / 2); a.y1 = (zl_coord)(a.y0 + h);
	zl_ui_draw_text(d, &a, r->title, t->normal, o->st.text, 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_DOTS);
	if (dh) {
		a.y0 = a.y1; a.y1 = (zl_coord)(a.y0 + dh);
		zl_ui_draw_text(d, &a, r->detail, t->small, t->muted, 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_DOTS);
	}
	if (o->next) {
		zl_ui_area l = { (zl_coord)(o->child->a.x0 + sr_icon(r)), (zl_coord)(o->a.y1 - 1), o->a.x1, o->a.y1 };
		zl_ui_draw_rect(d, &l, t->border, 255, 0);
	}
}
static void sr_event(zl_ui_obj *o, zl_ui_event *e)
{
	zl_ui_obj *sw = ((srow_t *)o)->sw;
	if (e->target != o || e->code != ZL_UI_EV_CLICKED || !sw) return;
	sw->flags ^= ZL_UI_CHECKED;                /* like a tap on the switch: it slides and tells the app */
	zl_ui_send(sw, ZL_UI_EV_VALUE_CHANGED, 0);
}
static void sr_init(zl_ui_obj *o)
{
	o->layout = ZL_UI_LAYOUT_ROW; o->cross = ZL_UI_PLACE_CENTER; o->w = ZL_UI_FILL;
	o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE;
}
static void sr_style(zl_ui_obj *o)
{
	o->st.pad = G.theme.pad; o->st.pad_v = (uint8_t)(G.theme.pad * 2 / 3 + 1); o->st.gap = G.theme.gap;
	const zl_ui_obj *p = o->parent;            /* in a list or card its box shows; alone the row has its own */
	o->st.bg_opa = p && p->st.bg_opa && p->st.bg == G.theme.surface ? 0 : 255;
}
static void sr_destroy(zl_ui_obj *o) { srow_t *r = (srow_t *)o; zl_ui_free(r->icon); zl_ui_free(r->title); zl_ui_free(r->detail); }
static const zl_ui_class srow_class = { .name = "settings_row", .size = sizeof(srow_t), .init = sr_init, .style = sr_style, .draw = sr_draw,
	.event = sr_event, .destroy = sr_destroy };

zl_ui_obj *zl_ui_settings_row_create(zl_ui_obj *parent, const char *icon, const char *title, const char *detail)
{
	zl_ui_obj *o = zl_ui_obj_make(&srow_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	srow_t *r = (srow_t *)o;
	set_str(o, &r->icon, icon); set_str(o, &r->title, title); set_str(o, &r->detail, detail);
	zl_ui_obj *s = zl_ui_obj_make(&spacer_class, o);
	if (s) { s->w = 0; s->grow = 1; }
	return o;
}
void zl_ui_settings_row_set_detail(zl_ui_obj *o, const char *s) { set_str(o, &((srow_t *)o)->detail, s); }
zl_ui_obj *zl_ui_settings_row_switch(zl_ui_obj *o, bool on)
{
	zl_ui_obj *s = zl_ui_switch_create(o);
	if (!s) return NULL;
	zl_ui_set_checked(s, on);
	s->flags &= (uint16_t)~ZL_UI_FOCUSABLE;    /* keys: one stop for the row */
	((srow_t *)o)->sw = s;
	return s;
}

static int sv_arrow(void) { return G.theme.small->line_h / 2; }
static void sv_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	const zl_ui_font *f = G.theme.normal;
	*w = (zl_coord)(ZMIN(str_w(((sval_t *)o)->text, f), *w / 2) + G.theme.pad / 2 + sv_arrow()); *h = f->line_h;
}
static void sv_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const char *s = ((sval_t *)o)->text;
	int k = sv_arrow() / 2 + 1, x = o->a.x1 - 2, cy = (o->a.y0 + o->a.y1) / 2;
	zl_ui_area a = { o->a.x0, o->a.y0, (zl_coord)(o->a.x1 - sv_arrow() - G.theme.pad / 2), o->a.y1 };
	if (s) zl_ui_draw_text(d, &a, s, G.theme.normal, G.theme.muted, 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_DOTS | ZL_UI_TEXT_VCENTER);
	zl_ui_draw_line(d, x - k, cy - k, x, cy, 2, G.theme.muted, 255);
	zl_ui_draw_line(d, x, cy, x - k, cy + k, 2, G.theme.muted, 255);
}
static void sv_destroy(zl_ui_obj *o) { zl_ui_free(((sval_t *)o)->text); }
static const zl_ui_class sval_class = { .name = "settings_value", .keep_size = 1, .size = sizeof(sval_t), .content = sv_content, .draw = sv_draw, .destroy = sv_destroy };
void zl_ui_settings_row_value(zl_ui_obj *o, const char *value)
{
	srow_t *r = (srow_t *)o;
	if (!r->value) r->value = zl_ui_obj_make(&sval_class, o);
	if (r->value) set_str(r->value, &((sval_t *)r->value)->text, value);
}

/* ================================================================== quick settings tile */

typedef struct { zl_ui_obj o; char *icon, *title, *detail; } tile_t;

static void ti_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	const tile_t *t = (const tile_t *)o;
	int tw = ZMAX(str_w(t->title, G.theme.normal), str_w(t->detail, G.theme.small));
	*w = (zl_coord)ZMAX(tw + G.theme.large->line_h + o->st.gap, G.theme.touch * 3);
	*h = (zl_coord)(G.theme.normal->line_h + G.theme.small->line_h);
}
static void ti_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const tile_t *ti = (const tile_t *)o;
	const zl_ui_theme *t = &G.theme;
	bool on = o->flags & ZL_UI_CHECKED;
	zl_color bg = on ? o->st.accent : t->surface2, c = on ? zl_ui_text_or(o, zl_ui_on_color(bg)) : zl_ui_own_text(o);
	if (o->flags & ZL_UI_PRESSED) bg = zl_ui_mix(bg, c, 40);
	zl_ui_draw_rect(d, &o->a, bg, 255, o->st.radius);
	zl_ui_area in;
	zl_ui_inner(o, &in);
	int is = t->large->line_h, cy = (in.y0 + in.y1) / 2, h = t->normal->line_h, dh = ti->detail ? t->small->line_h : 0;
	if (ti->icon) { zl_ui_draw_sym(d, in.x0 + is / 2, cy, is, ti->icon, t->large, c); in.x0 = (zl_coord)(in.x0 + is + o->st.gap); }
	in.y0 = (zl_coord)(cy - (h + dh) / 2); in.y1 = (zl_coord)(in.y0 + h);
	zl_ui_draw_text(d, &in, ti->title, t->normal, c, 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_DOTS);
	if (!dh) return;
	in.y0 = in.y1; in.y1 = (zl_coord)(in.y0 + dh);
	zl_ui_draw_text(d, &in, ti->detail, t->small, c, 190, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_DOTS);
}
static void ti_init(zl_ui_obj *o) { o->flags |= ZL_UI_CLICKABLE | ZL_UI_CHECKABLE | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE; }
static void ti_style(zl_ui_obj *o) { o->st.radius = G.theme.radius ? (uint8_t)(G.theme.radius * 3 / 2) : 0; o->st.pad = G.theme.pad; o->st.pad_v = (uint8_t)(G.theme.pad * 2 / 3); }
static void ti_destroy(zl_ui_obj *o) { tile_t *t = (tile_t *)o; zl_ui_free(t->icon); zl_ui_free(t->title); zl_ui_free(t->detail); }
static const zl_ui_class qtile_class = { .name = "tile", .size = sizeof(tile_t), .init = ti_init, .style = ti_style, .draw = ti_draw,
	.content = ti_content, .destroy = ti_destroy };

zl_ui_obj *zl_ui_tile_create(zl_ui_obj *parent, const char *icon, const char *title, bool on)
{
	zl_ui_obj *o = zl_ui_obj_make(&qtile_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	set_str(o, &((tile_t *)o)->icon, icon); set_str(o, &((tile_t *)o)->title, title);
	zl_ui_set_checked(o, on);
	return o;
}
void zl_ui_tile_set_detail(zl_ui_obj *o, const char *s) { set_str(o, &((tile_t *)o)->detail, s); }

/* ================================================================== notification shade */

typedef struct { zl_ui_obj o; char *icon, *title, *text, *time; int16_t dx, x0; } note_t;

static void no_shift(zl_ui_obj *o, int32_t v) { ((note_t *)o)->dx = (int16_t)v; zl_ui_invalidate(o); }
static void no_leave(zl_ui_obj *o, int32_t v)
{
	no_shift(o, v);
	if (v > -zl_ui_aw(&o->a) && v < zl_ui_aw(&o->a)) return;
	zl_ui_send(o, ZL_UI_EV_CANCEL, 0);
	zl_ui_obj_del(o);
}

static void no_event(zl_ui_obj *o, zl_ui_event *e)
{
	note_t *n = (note_t *)o;
	if (e->target != o) return;
	if (e->code == ZL_UI_EV_PRESSED) n->x0 = e->x;
	else if (e->code == ZL_UI_EV_PRESSING) {
		int dx = e->x - n->x0;
		if (!(o->flags & ZL_UI_PRESS_LOCK) && dx < ZL_UI_SCROLL_THRESHOLD && dx > -ZL_UI_SCROLL_THRESHOLD) return;
		o->flags |= ZL_UI_PRESS_LOCK;          /* sideways: the list does not scroll now, */
		G.long_sent = true;                    /* and letting go is not a click */
		no_shift(o, dx);
	} else if (e->code == ZL_UI_EV_RELEASED && (o->flags & ZL_UI_PRESS_LOCK)) {
		int w = zl_ui_aw(&o->a);
		o->flags &= (uint16_t)~ZL_UI_PRESS_LOCK;
		if (n->dx > w / 3 || n->dx < -w / 3) zl_ui_anim(o, no_leave, n->dx, n->dx > 0 ? w : -w, 120, ZL_UI_EASE_OUT, false);
		else zl_ui_anim(o, no_shift, n->dx, 0, 150, ZL_UI_EASE_OUT, false);
	} else if (e->code == ZL_UI_EV_KEY && (e->key == ZL_UI_KEY_DEL || e->key == ZL_UI_KEY_BACKSPACE)) {
		zl_ui_send(o, ZL_UI_EV_CANCEL, 0);
		zl_ui_obj_del(o);
	}
}

static int no_left(const note_t *n) { return n->icon ? G.theme.large->line_h + G.theme.gap : 0; }
static void no_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	const note_t *n = (const note_t *)o;
	zl_coord tw = 0, th = 0;
	if (n->text) zl_ui_text_size(n->text, G.theme.small, (zl_coord)ZMAX(*w - no_left(n), 1), true, &tw, &th);
	*h = (zl_coord)(G.theme.normal->line_h + th);
}
static void no_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const note_t *n = (const note_t *)o;
	const zl_ui_theme *t = &G.theme;
	int w = ZMAX(1, zl_ui_aw(&o->a)), off = n->dx < 0 ? -n->dx : n->dx;
	uint8_t save = d->opa;
	d->opa = zl_ui_opa_mul(d->opa, (uint8_t)(255 - ZMIN(off, w) * 200 / w));   /* fades on its way out */
	zl_ui_area b = o->a, in;
	zl_ui_inner(o, &in);
	b.x0 += n->dx; b.x1 += n->dx; in.x0 += n->dx; in.x1 += n->dx;
	zl_ui_draw_rect(d, &b, (o->flags & ZL_UI_PRESSED) ? zl_ui_mix(t->surface, t->text, 20) : t->surface, 255, o->st.radius);
	if (t->dark) zl_ui_draw_border(d, &b, t->border, 255, o->st.radius, 1);
	int h = t->normal->line_h, tw = str_w(n->time, t->small);
	if (n->icon) zl_ui_draw_sym(d, in.x0 + t->large->line_h / 2, in.y0 + h / 2, t->large->line_h, n->icon, t->large, o->st.accent);
	in.x0 = (zl_coord)(in.x0 + no_left(n));
	zl_ui_area a = { in.x0, in.y0, (zl_coord)(in.x1 - tw - t->gap / 2), (zl_coord)(in.y0 + h) };
	zl_ui_draw_text(d, &a, n->title, t->normal, zl_ui_own_text(o), 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_DOTS);
	a.x0 = (zl_coord)(in.x1 - tw); a.x1 = in.x1;
	if (n->time) zl_ui_draw_text(d, &a, n->time, t->small, t->muted, 255, ZL_UI_ALIGN_RIGHT, ZL_UI_TEXT_VCENTER);
	in.y0 = (zl_coord)(in.y0 + h);
	if (n->text) zl_ui_draw_text(d, &in, n->text, t->small, t->muted, 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_WRAP);
	d->opa = save;
}
static void no_init(zl_ui_obj *o) { o->w = ZL_UI_FILL; o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE; }
static void no_style(zl_ui_obj *o) { o->st.radius = G.theme.radius; o->st.pad = G.theme.pad; o->st.pad_v = (uint8_t)(G.theme.pad * 2 / 3); }
static void no_destroy(zl_ui_obj *o) { note_t *n = (note_t *)o; zl_ui_free(n->icon); zl_ui_free(n->title); zl_ui_free(n->text); zl_ui_free(n->time); }
static const zl_ui_class note_class = { .name = "note", .size = sizeof(note_t), .init = no_init, .style = no_style, .draw = no_draw,
	.event = no_event, .content = no_content, .destroy = no_destroy };

/* The shade is a screen-high sheet in the top layer. Closed, it sits above the screen with
 * only its lower edge on it: a thin invisible strip to grab. y goes from closed_y() to 0. */
typedef struct { zl_ui_obj o; zl_ui_obj *body, *tiles, *notes; char *clear, *empty; zl_coord gy, y0; uint8_t open, moved; } shade_t;

static int grab_h(void) { return G.theme.touch / 2; }
static zl_coord closed_y(void) { return (zl_coord)(grab_h() - G.disp->h); }

static void sh_move(zl_ui_obj *o, int32_t y)
{
	shade_t *s = (shade_t *)o;
	bool shut = y <= closed_y();
	o->st.bg_opa = shut ? 0 : 255;
	if (shut == !(s->body->flags & ZL_UI_HIDDEN)) zl_ui_set_hidden(s->body, shut);   /* nothing to draw or focus */
	if (o->y != y) zl_ui_set_pos(o, 0, (zl_coord)ZCLAMP(y, closed_y(), 0));
}

void zl_ui_shade_open(zl_ui_obj *o, bool open)
{
	shade_t *s = (shade_t *)o;
	bool was = s->open;
	s->open = open;
	if (open) zl_ui_move_to_front(o);
	zl_ui_anim(o, sh_move, o->y, open ? 0 : closed_y(), 200, ZL_UI_EASE_OUT, false);
	if (was != open) zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, open);
}
bool zl_ui_shade_is_open(const zl_ui_obj *o) { return ((const shade_t *)o)->open; }

static bool on_clear(const zl_ui_obj *o, int x)
{
	const shade_t *s = (const shade_t *)o;
	return zl_ui_shade_count(o) && x > o->a.x1 - str_w(s->clear, G.theme.small) - 2 * G.theme.pad;
}

static void sh_event(zl_ui_obj *o, zl_ui_event *e)
{
	shade_t *s = (shade_t *)o;
	if (e->target != o) {                      /* bubbled up from a note or a tile */
		if (e->code == ZL_UI_EV_KEY && e->key == ZL_UI_KEY_ESC) zl_ui_shade_open(o, false);
		return;
	}
	if (e->code == ZL_UI_EV_PRESSED) { zl_ui_anim_stop(o, sh_move); s->gy = e->y; s->y0 = o->y; s->moved = 0; }
	else if (e->code == ZL_UI_EV_PRESSING) {
		int dy = e->y - s->gy;
		if (dy > 3 || dy < -3) s->moved = 1;
		if (s->moved) sh_move(o, ZCLAMP(s->y0 + dy, closed_y(), 0));
	} else if (e->code == ZL_UI_EV_RELEASED) {
		if (!s->moved) {
			if (s->open && e->y > o->a.y1 - G.theme.touch) {
				if (on_clear(o, e->x)) zl_ui_shade_clear(o);
				else zl_ui_shade_open(o, false);
			}
			return;
		}
		bool open = G.vy > 2 ? true : G.vy < -2 ? false : o->y > closed_y() / 2;   /* a flick decides, else the half way */
		zl_ui_shade_open(o, open);
	} else if (e->code == ZL_UI_EV_KEY && e->key == ZL_UI_KEY_ESC) zl_ui_shade_open(o, false);
}

static void sh_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const shade_t *s = (const shade_t *)o;
	const zl_ui_theme *t = &G.theme;
	if (s->body->flags & ZL_UI_HIDDEN) return;
	int cx = (o->a.x0 + o->a.x1) / 2, y1 = o->a.y1;
	zl_ui_area h = { (zl_coord)(cx - t->touch / 2), (zl_coord)(y1 - t->touch / 2 - 2), (zl_coord)(cx + t->touch / 2), (zl_coord)(y1 - t->touch / 2 + 2) };
	zl_ui_draw_rect(d, &h, t->muted, 255, 2);
	zl_ui_area a = { (zl_coord)(o->a.x0 + t->pad), (zl_coord)(y1 - t->touch), (zl_coord)(o->a.x1 - t->pad), (zl_coord)y1 };
	if (zl_ui_shade_count(o)) zl_ui_draw_text(d, &a, s->clear, t->small, o->st.accent, 255, ZL_UI_ALIGN_RIGHT, ZL_UI_TEXT_VCENTER);
	else {
		zl_ui_area b = { a.x0, s->notes->a.y0, a.x1, s->notes->a.y1 };
		zl_ui_draw_text(d, &b, s->empty, t->normal, t->muted, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
	}
}
static void sh_init(zl_ui_obj *o)
{
	o->w = ZL_UI_FILL; o->h = ZL_UI_FILL; o->y = closed_y(); o->st.bg_opa = 0;
	o->flags |= ZL_UI_CLICKABLE | ZL_UI_PRESS_LOCK | ZL_UI_NO_PRESS_STYLE;
}
static void sh_style(zl_ui_obj *o)
{
	shade_t *s = (shade_t *)o;
	o->st.bg = G.theme.bg; o->st.bg_opa = o->y > closed_y() ? 255 : 0;
	if (s->body) s->body->h = (zl_coord)(G.disp->h - G.theme.touch);
}
static void sh_destroy(zl_ui_obj *o) { zl_ui_free(((shade_t *)o)->clear); zl_ui_free(((shade_t *)o)->empty); }
static const zl_ui_class shade_class = { .name = "shade", .touch_only = 1, .size = sizeof(shade_t), .init = sh_init, .style = sh_style,
	.draw = sh_draw, .event = sh_event, .destroy = sh_destroy };

static void body_style(zl_ui_obj *o) { o->st.pad = G.theme.pad; o->st.gap = G.theme.gap; }
static void body_init(zl_ui_obj *o) { o->w = ZL_UI_FILL; o->layout = ZL_UI_LAYOUT_COLUMN; o->cross = ZL_UI_PLACE_STRETCH; o->flags |= ZL_UI_BUBBLE; }
static const zl_ui_class body_class = { .name = "shade_body", .size = sizeof(zl_ui_obj), .init = body_init, .style = body_style };
static void part_style(zl_ui_obj *o) { o->st.gap = (uint8_t)(G.theme.gap * 2 / 3); }
static void part_init(zl_ui_obj *o) { o->w = ZL_UI_FILL; o->flags |= ZL_UI_BUBBLE; }
static const zl_ui_class part_class = { .name = "shade_part", .size = sizeof(zl_ui_obj), .init = part_init, .style = part_style };

zl_ui_obj *zl_ui_shade_create(void)
{
	zl_ui_obj *o = zl_ui_obj_make(&shade_class, zl_ui_top_layer());
	if (!o) return NULL;
	shade_t *s = (shade_t *)o;
	s->body = zl_ui_obj_make(&body_class, o);
	s->tiles = s->body ? zl_ui_obj_make(&part_class, s->body) : NULL;
	s->notes = s->body ? zl_ui_obj_make(&part_class, s->body) : NULL;
	if (!s->tiles || !s->notes) { if (s->body) zl_ui_obj_del(s->body); s->body = NULL; zl_ui_obj_del(o); return NULL; }
	s->body->h = (zl_coord)(G.disp->h - G.theme.touch);
	s->body->flags |= ZL_UI_HIDDEN;
	zl_ui_set_layout(s->tiles, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_START, ZL_UI_PLACE_CENTER, true);
	zl_ui_set_layout(s->notes, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	s->notes->h = 0; s->notes->grow = 1;
	s->notes->flags |= ZL_UI_SCROLLABLE;
	zl_ui_shade_set_texts(o, "Clear all", "No notifications");
	return o;
}
zl_ui_obj *zl_ui_shade_tiles(zl_ui_obj *o) { return ((shade_t *)o)->tiles; }
zl_ui_obj *zl_ui_shade_notify(zl_ui_obj *o, const char *icon, const char *title, const char *text, const char *time)
{
	zl_ui_obj *notes = ((shade_t *)o)->notes, *c = zl_ui_obj_make(&note_class, notes);
	if (!c) return NULL;
	note_t *n = (note_t *)c;
	set_str(c, &n->icon, icon); set_str(c, &n->title, title); set_str(c, &n->text, text); set_str(c, &n->time, time);
	c->flags |= ZL_UI_BUBBLE;
	if (notes->child != c) {                   /* the newest one first */
		zl_ui_obj *p = notes->child;
		while (p->next != c) p = p->next;
		p->next = NULL; c->next = notes->child; notes->child = c;
	}
	zl_ui_invalidate(o);
	return c;
}
int zl_ui_shade_count(const zl_ui_obj *o) { return zl_ui_child_count(((const shade_t *)o)->notes); }
void zl_ui_shade_clear(zl_ui_obj *o) { zl_ui_obj_clean(((shade_t *)o)->notes); zl_ui_invalidate(o); }
void zl_ui_shade_set_texts(zl_ui_obj *o, const char *clear, const char *empty) { set_str(o, &((shade_t *)o)->clear, clear); set_str(o, &((shade_t *)o)->empty, empty); }
