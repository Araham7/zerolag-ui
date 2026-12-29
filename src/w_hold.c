/* w_hold.c: widgets that are there to hold other widgets: group box, grid box, split view,
 * drawer (from any edge), popup, carousel, wizard, side tabs.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin
 *
 * All but the grid box are one struct: a value (the page, open or not, where the divider is)
 * and pages. A page is a plain object, zl_ui_hold_page(); its room comes from room(). */
#include "zl_ui_int.h"

#include <stdio.h>

enum { GROUP, SPLIT, DRAWER, POPUP, CAROUSEL, WIZARD, SIDE };
#define PAGES 8

typedef struct hold {
	zl_ui_valobj v;
	uint8_t kind, n, how, grab, moved;                /* how: edge, or the divider lies */
	zl_ui_obj *page[PAGES], *scrim, *back, *next;
	char *name[PAGES], *icon[PAGES], *title, *done, *more;
	int16_t sx, sy, g0, g1;                           /* a drawer: how far it is off its place */
	int32_t pos;                                      /* a carousel: 256 = one page */
	uint32_t ms;
} hold_t;
#define H(o) ((hold_t *)(o))

static const zl_ui_class hold_class;

/* ---- places */
static int div_w(void) { return ZMAX(6, G.theme.touch / 4); }
static int grip_h(void) { return G.theme.pad + 4; }
static int side_w(void) { return G.theme.touch * 3 / 2; }
static int wiz_h(void) { return G.theme.small->line_h + G.theme.large->line_h + G.theme.pad; }

static void room(const zl_ui_obj *o, int i, int w, int h, zl_ui_area *r)
{
	const hold_t *s = H(o);
	const zl_ui_theme *t = &G.theme;
	int x0 = 0, y0 = 0, x1 = w, y1 = h;
	switch (s->kind) {
	case GROUP: x0 = 2; y0 = s->title ? t->normal->line_h : 2; x1 = w - 2; y1 = h - 2; break;
	case SPLIT: {
		int d = div_w(), len = (s->how ? h : w) - d, at = (int)((int64_t)len * s->v.val / 100);
		if (s->how) { if (i) y0 = at + d; else y1 = at; }
		else { if (i) x0 = at + d; else x1 = at; }
		break;
	}
	case DRAWER: if (s->how == ZL_UI_EDGE_BOTTOM) y0 = grip_h(); if (s->how == ZL_UI_EDGE_TOP) y1 = h - grip_h(); break;
	case POPUP: y0 = t->touch; break;
	case CAROUSEL: y1 = h - 2 * t->pad; break;
	case WIZARD: y0 = wiz_h(); y1 = h - t->touch - t->pad; break;
	case SIDE: x0 = side_w(); break;
	}
	*r = (zl_ui_area){ (zl_coord)x0, (zl_coord)y0, (zl_coord)ZMAX(x0, x1), (zl_coord)ZMAX(y0, y1) };
}
void zl_ui_hold_room(const zl_ui_obj *o, int page, zl_ui_area *r)
{
	room(o, page, (o->w > 0 ? o->w : zl_ui_aw(&o->a)) - 2 * o->st.pad, (o->h > 0 ? o->h : zl_ui_ah(&o->a)) - 2 * zl_ui_pad_v(o), r);
}
zl_ui_obj *zl_ui_hold_page(const zl_ui_obj *o, int i) { return o->cls == &hold_class && i >= 0 && i < H(o)->n ? H(o)->page[i] : NULL; }

static void hold_layout(zl_ui_obj *o)
{
	hold_t *s = H(o);
	zl_ui_area in, r;
	zl_ui_inner(o, &in);
	int w = zl_ui_aw(&in), h = zl_ui_ah(&in);
	for (int i = 0; i < s->n; i++) {
		zl_ui_obj *p = s->page[i];
		room(o, i, w, h, &r);
		p->x = r.x0; p->y = r.y0; p->w = zl_ui_aw(&r); p->h = zl_ui_ah(&r);
		if (s->kind == CAROUSEL) p->x = (zl_coord)(r.x0 + ((int64_t)i * 256 - s->pos) * w / 256);
	}
	if (s->kind == WIZARD && s->back && s->next) {
		int bw = (w - G.theme.pad) / 2;
		s->back->x = 0; s->next->x = (zl_coord)(w - bw);
		s->back->y = s->next->y = (zl_coord)(h - G.theme.touch);
		s->back->w = s->next->w = (zl_coord)bw; s->back->h = s->next->h = G.theme.touch;
	}
}

/* ---- the shadow over all that is behind an open drawer or popup; a tap on it closes */
typedef struct { zl_ui_obj o; zl_ui_obj *of; } scrim_t;
static void close_by_user(zl_ui_obj *o);
static void scrim_event(zl_ui_obj *o, zl_ui_event *e) { if (e->code == ZL_UI_EV_CLICKED && ((scrim_t *)o)->of) close_by_user(((scrim_t *)o)->of); }
static void scrim_init(zl_ui_obj *o)
{
	o->w = ZL_UI_FILL; o->h = ZL_UI_FILL;
	o->flags |= ZL_UI_FLOATING | ZL_UI_CLICKABLE | ZL_UI_NO_PRESS_STYLE;
}
static void scrim_style(zl_ui_obj *o) { o->st.bg = 0; o->st.bg_opa = 120; }
static void scrim_gone(zl_ui_obj *o) { if (((scrim_t *)o)->of) H(((scrim_t *)o)->of)->scrim = NULL; }
static const zl_ui_class scrim_class = { .name = "scrim", .touch_only = 1, .size = sizeof(scrim_t), .init = scrim_init, .style = scrim_style, .event = scrim_event, .destroy = scrim_gone };

static bool popping(const hold_t *s) { return s->kind == DRAWER || s->kind == POPUP; }

/* off: 0 at its place ... 256 out of sight */
static void slide(zl_ui_obj *o, int32_t off)
{
	hold_t *s = H(o);
	int w = o->w > 0 ? o->w : zl_ui_aw(&o->a), h = o->h > 0 ? o->h : zl_ui_ah(&o->a), dx = 0, dy = 0;
	if (s->kind == DRAWER) {
		if (s->how == ZL_UI_EDGE_LEFT) dx = -w * off / 256;
		if (s->how == ZL_UI_EDGE_RIGHT) dx = w * off / 256;
		if (s->how == ZL_UI_EDGE_TOP) dy = -h * off / 256;
		if (s->how == ZL_UI_EDGE_BOTTOM) dy = h * off / 256;
	}
	if (dx != s->sx || dy != s->sy) zl_ui_set_pos(o, (zl_coord)(o->x + dx - s->sx), (zl_coord)(o->y + dy - s->sy));
	s->sx = (int16_t)dx; s->sy = (int16_t)dy;
}
static int32_t slid(const zl_ui_obj *o)
{
	const hold_t *s = H(o);
	int w = o->w > 0 ? o->w : zl_ui_aw(&o->a), h = o->h > 0 ? o->h : zl_ui_ah(&o->a), d = s->sx ? s->sx : s->sy;
	return (d < 0 ? -d : d) * 256 / ZMAX(1, s->how == ZL_UI_EDGE_LEFT || s->how == ZL_UI_EDGE_RIGHT ? w : h);
}
static void sliding(zl_ui_obj *o, int32_t off)
{
	if (off < 256 || H(o)->v.val) { slide(o, off); return; }
	zl_ui_set_hidden(o, true);
	slide(o, 0);
}
static void open_now(zl_ui_obj *o, bool open, bool anim)
{
	hold_t *s = H(o);
	bool shown = !(o->flags & ZL_UI_HIDDEN);
	if (open) {
		if (!s->scrim && o->parent) { s->scrim = zl_ui_obj_make(&scrim_class, o->parent); if (s->scrim) ((scrim_t *)s->scrim)->of = o; }
		if (s->scrim) { zl_ui_set_hidden(s->scrim, false); zl_ui_move_to_front(s->scrim); }
		zl_ui_move_to_front(o);
		if (!shown) { slide(o, anim ? 256 : 0); zl_ui_set_hidden(o, false); }
	} else if (s->scrim) zl_ui_set_hidden(s->scrim, true);
	if (s->kind == POPUP || !anim) { zl_ui_anim_stop(o, sliding); if (!open) zl_ui_set_hidden(o, true); slide(o, 0); }
	else if (open || shown) zl_ui_anim(o, sliding, slid(o), open ? 0 : 256, 200, ZL_UI_EASE_OUT, false);
}

/* ---- pages */
static void car_pos(zl_ui_obj *o, int32_t v) { H(o)->pos = v; G.layout_dirty = true; zl_ui_invalidate(o); }

static void show_page(zl_ui_obj *o, bool anim)
{
	hold_t *s = H(o);
	if (popping(s)) { open_now(o, s->v.val != 0, anim); return; }
	if (s->kind == CAROUSEL) {
		if (anim) zl_ui_anim(o, car_pos, s->pos, s->v.val * 256, 250, ZL_UI_EASE_OUT, false);
		else { zl_ui_anim_stop(o, car_pos); s->pos = s->v.val * 256; }
	}
	if (s->kind == WIZARD || s->kind == SIDE)
		for (int i = 0; i < s->n; i++) zl_ui_set_hidden(s->page[i], i != s->v.val);
	if (s->kind == WIZARD && s->back && s->next) {
		zl_ui_set_hidden(s->back, s->v.val == 0);
		zl_ui_label_set_text(zl_ui_child(s->next, 0), s->v.val + 1 >= s->n ? (s->done ? s->done : "Done") : s->more ? s->more : "Next");
	}
	G.layout_dirty = true;
	zl_ui_invalidate(o);
}
static void hold_changed(zl_ui_obj *o) { show_page(o, false); }
static void user_page(zl_ui_obj *o, int32_t v)
{
	hold_t *s = H(o);
	v = ZCLAMP(v, s->v.min, s->v.max);
	if (v == s->v.val) { if (s->kind == CAROUSEL) show_page(o, true); return; }
	s->v.val = v;
	show_page(o, true);
	zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, v);
}
static void close_by_user(zl_ui_obj *o) { user_page(o, 0); }
void zl_ui_hold_show(zl_ui_obj *o, int v, bool anim)
{
	hold_t *s = H(o);
	if (o->cls != &hold_class) return;
	v = ZCLAMP(v, s->v.min, s->v.max);
	if (popping(s) && v == s->v.val && !(o->flags & ZL_UI_HIDDEN) == (v != 0)) return;
	s->v.val = v;
	show_page(o, anim);
}

zl_ui_obj *zl_ui_hold_add(zl_ui_obj *o, const char *icon, const char *name)
{
	hold_t *s = H(o);
	if (o->cls != &hold_class || s->n >= PAGES) return NULL;
	zl_ui_obj *p = zl_ui_obj_create(o);
	if (!p) return NULL;
	int i = s->n++;
	s->page[i] = p;
	if (name) s->name[i] = zl_ui_strdup(name);
	if (icon) s->icon[i] = zl_ui_strdup(icon);
	if (s->kind == CAROUSEL || s->kind == WIZARD || s->kind == SIDE) s->v.max = i;
	if (!popping(s)) show_page(o, false);
	return p;
}

/* the carousel goes on by itself */
static void car_auto(zl_ui_obj *o, int32_t v)
{
	hold_t *s = H(o);
	bool half = v >= 500;
	if (s->grab) return;
	if (!half && s->moved == 2 && s->n > 1) { s->v.val = (s->v.val + 1) % s->n; show_page(o, true); zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, s->v.val); }
	s->moved = half ? 2 : 0;
}

/* ---- draw */
static void hold_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	hold_t *s = H(o);
	const zl_ui_theme *t = &G.theme;
	zl_ui_area in, r;
	zl_ui_inner(o, &in);
	int w = zl_ui_aw(&in), h = zl_ui_ah(&in);
	zl_color ink = zl_ui_own_text(o);
	switch (s->kind) {
	case GROUP: {
		int lh = s->title ? t->normal->line_h : 0;
		r = in; r.y0 = (zl_coord)(in.y0 + lh / 2);
		zl_ui_draw_border(d, &r, t->border, 255, t->radius, ZMAX(1, t->touch / 32));
		if (!s->title) break;
		int tw = ZMIN(zl_ui_text_width(s->title, t->normal, -1), w - 4 * t->pad);
		const zl_ui_obj *b = o;
		while (b && b->st.bg_opa < 128) b = b->parent;
		r = (zl_ui_area){ (zl_coord)(in.x0 + t->pad), in.y0, (zl_coord)(in.x0 + 2 * t->pad + tw), (zl_coord)(in.y0 + lh) };
		zl_ui_draw_rect(d, &r, b ? b->st.bg : t->bg, 255, 0);
		r.x0 = (zl_coord)(r.x0 + t->pad / 2);
		zl_ui_draw_text(d, &r, s->title, t->normal, o->st.accent, 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_DOTS);
		break;
	}
	case SPLIT: {
		zl_ui_area a, b;
		room(o, 0, w, h, &a); room(o, 1, w, h, &b);
		r = s->how ? (zl_ui_area){ in.x0, (zl_coord)(in.y0 + a.y1), in.x1, (zl_coord)(in.y0 + b.y0) } : (zl_ui_area){ (zl_coord)(in.x0 + a.x1), in.y0, (zl_coord)(in.x0 + b.x0), in.y1 };
		zl_ui_draw_rect(d, &r, s->grab ? o->st.accent : t->dark ? t->surface2 : t->border, 255, 0);
		int cx = (r.x0 + r.x1) / 2, cy = (r.y0 + r.y1) / 2, k = ZMAX(1, div_w() / 5);
		for (int i = -1; i <= 1; i++) zl_ui_draw_circle(d, cx + (s->how ? i * k * 4 : 0), cy + (s->how ? 0 : i * k * 4), k, s->grab ? zl_ui_on_color(o->st.accent) : t->muted, 255);
		break;
	}
	case DRAWER:
		if (s->how == ZL_UI_EDGE_BOTTOM || s->how == ZL_UI_EDGE_TOP) {
			int g = grip_h(), y = s->how == ZL_UI_EDGE_BOTTOM ? in.y0 + g / 2 : in.y1 - g / 2, l = ZMIN(w / 3, t->touch) / 2, cx = (in.x0 + in.x1) / 2;
			r = (zl_ui_area){ (zl_coord)(cx - l), (zl_coord)(y - 2), (zl_coord)(cx + l), (zl_coord)(y + 2) };
			zl_ui_draw_rect(d, &r, t->muted, 160, 2);
		}
		break;
	case POPUP:
		r = (zl_ui_area){ (zl_coord)(in.x0 + t->pad), in.y0, (zl_coord)(in.x1 - t->touch), (zl_coord)(in.y0 + t->touch) };
		if (s->title) zl_ui_draw_text(d, &r, s->title, t->large, ink, 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_VCENTER | ZL_UI_TEXT_DOTS);
		if (s->grab) zl_ui_draw_circle(d, in.x1 - t->touch / 2, in.y0 + t->touch / 2, t->touch / 2 - 2, t->muted, 60);
		zl_ui_draw_sym(d, in.x1 - t->touch / 2, in.y0 + t->touch / 2, t->touch / 2, ZL_UI_SYM_CLOSE, t->large, t->muted);
		r = (zl_ui_area){ in.x0, (zl_coord)(in.y0 + t->touch - 1), in.x1, (zl_coord)(in.y0 + t->touch) };
		zl_ui_draw_rect(d, &r, t->border, 255, 0);
		break;
	case WIZARD: {
		char b[48];
		snprintf(b, sizeof b, "%d / %d", (int)s->v.val + 1, s->n);
		r = (zl_ui_area){ in.x0, in.y0, in.x1, (zl_coord)(in.y0 + t->small->line_h) };
		zl_ui_draw_text(d, &r, b, t->small, t->muted, 255, ZL_UI_ALIGN_LEFT, 0);
		r.y0 = r.y1; r.y1 = (zl_coord)(r.y0 + t->large->line_h);
		if (s->n && s->name[s->v.val]) zl_ui_draw_text(d, &r, s->name[s->v.val], t->large, ink, 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_DOTS);
		int y = in.y0 + wiz_h() - t->pad / 2 - 2, g = 4, n = ZMAX(1, s->n);
		for (int i = 0; i < n; i++) {
			r = (zl_ui_area){ (zl_coord)(in.x0 + (w + g) * i / n), (zl_coord)y, (zl_coord)(in.x0 + (w + g) * (i + 1) / n - g), (zl_coord)(y + 4) };
			zl_ui_draw_rect(d, &r, i <= s->v.val ? o->st.accent : t->dark ? t->surface2 : t->border, 255, 2);
		}
		break;
	}
	case SIDE: {
		int sw = side_w(), ih = s->n ? ZMIN(h / s->n, t->touch * 3 / 2) : 0;
		r = (zl_ui_area){ in.x0, in.y0, (zl_coord)(in.x0 + sw), in.y1 };
		zl_ui_draw_rect(d, &r, t->surface, 255, 0);
		r.x0 = (zl_coord)(r.x1 - 1); zl_ui_draw_rect(d, &r, t->border, 255, 0);
		for (int i = 0; i < s->n; i++) {
			bool sel = i == s->v.val, both = s->icon[i] && s->name[i] && ih > t->large->line_h + t->small->line_h;
			int y = in.y0 + i * ih, cx = in.x0 + sw / 2, ic = s->icon[i] ? t->large->line_h : 0, th = both || !ic ? t->small->line_h : 0, top = y + (ih - ic - th) / 2;
			zl_color c = sel ? o->st.accent : t->muted;
			r = (zl_ui_area){ in.x0, (zl_coord)y, (zl_coord)(in.x0 + sw - 1), (zl_coord)(y + ih) };
			if (sel) { zl_ui_draw_rect(d, &r, o->st.accent, 40, 0); r.x1 = (zl_coord)(r.x0 + 3); zl_ui_draw_rect(d, &r, o->st.accent, 255, 0); }
			if (ic) zl_ui_draw_sym(d, cx, top + ic / 2, ic, s->icon[i], t->large, c);
			r = (zl_ui_area){ (zl_coord)(in.x0 + 3), (zl_coord)(top + ic), (zl_coord)(in.x0 + sw - 2), (zl_coord)(top + ic + th) };
			if (th && s->name[i]) zl_ui_draw_text(d, &r, s->name[i], t->small, sel ? ink : c, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_DOTS);
		}
		break;
	}
	}
}
static void hold_post(zl_ui_obj *o, zl_ui_draw *d)      /* the dots lie over the pages */
{
	hold_t *s = H(o);
	if (s->kind != CAROUSEL) return;
	int p = G.theme.pad, x = (o->a.x0 + o->a.x1) / 2 - (s->n - 1) * p, y = o->a.y1 - zl_ui_pad_v(o) - p;
	for (int i = 0; i < s->n; i++) zl_ui_draw_circle(d, x + i * 2 * p, y, i == s->v.val ? p / 2 : p / 3, i == s->v.val ? o->st.accent : G.theme.muted, i == s->v.val ? 255 : 140);
}

/* ---- touch */
static void hold_event(zl_ui_obj *o, zl_ui_event *e)
{
	hold_t *s = H(o);
	zl_ui_area in;
	zl_ui_inner(o, &in);
	int x = e->x - in.x0, y = e->y - in.y0, w = ZMAX(1, zl_ui_aw(&in)), h = ZMAX(1, zl_ui_ah(&in));
	if (e->code == ZL_UI_EV_SWIPE) {                         /* also from a widget inside */
		static const uint8_t away[4] = { ZL_UI_SWIPE_LEFT, ZL_UI_SWIPE_RIGHT, ZL_UI_SWIPE_UP, ZL_UI_SWIPE_DOWN };
		if (s->kind == DRAWER && e->param == away[s->how & 3]) close_by_user(o);
		if (s->kind == CAROUSEL && e->param == ZL_UI_SWIPE_LEFT) user_page(o, s->v.val + 1);
		if (s->kind == CAROUSEL && e->param == ZL_UI_SWIPE_RIGHT) user_page(o, s->v.val - 1);
		return;
	}
	if (e->target != o) return;
	if (e->code == ZL_UI_EV_KEY) {
		if (popping(s) && e->key == ZL_UI_KEY_ESC) close_by_user(o);
		else if (s->kind == SPLIT) user_page(o, s->v.val + (e->key == ZL_UI_KEY_RIGHT || e->key == ZL_UI_KEY_DOWN ? 5 : e->key == ZL_UI_KEY_LEFT || e->key == ZL_UI_KEY_UP ? -5 : 0));
		else if (s->kind == SIDE || s->kind == CAROUSEL) user_page(o, s->v.val + (e->key == ZL_UI_KEY_RIGHT || e->key == ZL_UI_KEY_DOWN ? 1 : e->key == ZL_UI_KEY_LEFT || e->key == ZL_UI_KEY_UP ? -1 : 0));
		return;
	}
	int along = s->kind == SPLIT ? (s->how ? y : x) : 0;
	switch (e->code) {
	case ZL_UI_EV_PRESSED:
		s->g0 = e->x; s->g1 = e->y; s->grab = 0;
		if (s->kind == SPLIT) {
			int at = (int)((int64_t)((s->how ? h : w) - div_w()) * s->v.val / 100);
			s->grab = along >= at - 6 && along < at + div_w() + 6;
			s->g0 = (int16_t)(along - at);
		} else if (s->kind == POPUP) s->grab = x > w - G.theme.touch && y < G.theme.touch;
		else if (s->kind == DRAWER || s->kind == CAROUSEL) s->grab = 1;
		if (s->grab && s->kind != DRAWER) zl_ui_invalidate(o);
		break;
	case ZL_UI_EV_PRESSING:
		if (!s->grab) break;
		if (s->kind == SPLIT) user_page(o, (int32_t)((int64_t)(along - s->g0) * 100 / ZMAX(1, (s->how ? h : w) - div_w())));
		else if (s->kind == CAROUSEL) { zl_ui_anim_stop(o, car_pos); car_pos(o, ZCLAMP(s->v.val * 256 - (e->x - s->g0) * 256 / w, -64, (s->n - 1) * 256 + 64)); }
		else if (s->kind == DRAWER) {
			int dx = e->x - s->g0, dy = e->y - s->g1, q = s->how == ZL_UI_EDGE_LEFT ? -dx : s->how == ZL_UI_EDGE_RIGHT ? dx : s->how == ZL_UI_EDGE_TOP ? -dy : dy;
			slide(o, ZCLAMP(q * 256 / (s->how == ZL_UI_EDGE_LEFT || s->how == ZL_UI_EDGE_RIGHT ? w : h), 0, 256));
		}
		break;
	case ZL_UI_EV_RELEASED: case ZL_UI_EV_PRESS_LOST: {
		bool was = s->grab;
		s->grab = 0;
		if (!was) break;
		if (s->kind == DRAWER) { if (slid(o) > 85) close_by_user(o); else if (slid(o)) zl_ui_anim(o, sliding, slid(o), 0, 150, ZL_UI_EASE_OUT, false); }
		else if (s->kind == CAROUSEL) { int d = e->x - s->g0; user_page(o, s->v.val + (d < -w / 5 || (d < -8 && G.vx < -2) ? 1 : d > w / 5 || (d > 8 && G.vx > 2) ? -1 : 0)); }
		else if (s->kind == POPUP) { zl_ui_invalidate(o); if (e->code == ZL_UI_EV_RELEASED && x > w - G.theme.touch && y < G.theme.touch) close_by_user(o); }
		else zl_ui_invalidate(o);
		break;
	}
	case ZL_UI_EV_CLICKED:
		if (s->kind == SIDE && x < side_w() && s->n) { int ih = ZMIN(h / s->n, G.theme.touch * 3 / 2), i = y / ZMAX(1, ih); if (i >= 0 && i < s->n) user_page(o, i); }
		break;
	default: break;
	}
}

static void wiz_back(zl_ui_obj *b, zl_ui_event *e) { if (e->code == ZL_UI_EV_CLICKED) user_page(b->parent, H(b->parent)->v.val - 1); }
static void wiz_next(zl_ui_obj *b, zl_ui_event *e)
{
	hold_t *s = H(b->parent);
	if (e->code != ZL_UI_EV_CLICKED) return;
	if (s->v.val + 1 >= s->n) zl_ui_send(b->parent, ZL_UI_EV_READY, 0);
	else user_page(b->parent, s->v.val + 1);
}

/* ---- class */
static void hold_set(zl_ui_obj *o, int32_t v, bool anim) { zl_ui_hold_show(o, (int)v, anim); }
static void hold_init(zl_ui_obj *o) { o->w = ZL_UI_FILL; o->h = ZL_UI_FILL; }
static void hold_style(zl_ui_obj *o)
{
	const zl_ui_theme *t = &G.theme;
	o->st.pad = 0; o->st.gap = 0;
	if (!popping(H(o))) return;
	o->st.bg = t->surface; o->st.bg_opa = 255; o->st.shadow = t->shadow_size;
	o->st.radius = H(o)->kind == POPUP ? t->radius : 0;
	if (t->dark) { o->st.border = t->border; o->st.border_w = 1; }
}
static void hold_gone(zl_ui_obj *o)
{
	hold_t *s = H(o);
	for (int i = 0; i < s->n; i++) { zl_ui_free(s->name[i]); zl_ui_free(s->icon[i]); }
	zl_ui_free(s->title); zl_ui_free(s->done); zl_ui_free(s->more);
	if (s->scrim) { ((scrim_t *)s->scrim)->of = NULL; zl_ui_invalidate(s->scrim); s->scrim->flags |= ZL_UI_HIDDEN; s->scrim = NULL; }
}
static const zl_ui_class hold_class = { .name = "hold", .value = 1, .set = hold_set, .size = sizeof(hold_t), .init = hold_init, .style = hold_style, .layout = hold_layout,
	.draw = hold_draw, .draw_post = hold_post, .event = hold_event, .destroy = hold_gone, .changed = hold_changed };

static zl_ui_obj *make(zl_ui_obj *parent, int kind, int how, const char *title, int pages)
{
	zl_ui_obj *o = zl_ui_obj_make(&hold_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	hold_t *s = H(o);
	s->kind = (uint8_t)kind; s->how = (uint8_t)how;
	s->title = title && *title ? zl_ui_strdup(title) : NULL;
	hold_style(o);
	if (kind != GROUP) o->flags |= ZL_UI_CLICKABLE | ZL_UI_NO_PRESS_STYLE;
	if (kind == SPLIT || kind == SIDE || kind == CAROUSEL) o->flags |= ZL_UI_FOCUSABLE;
	if (kind == SPLIT || kind == DRAWER || kind == CAROUSEL) o->flags |= ZL_UI_PRESS_LOCK;
	if (popping(s)) o->flags |= ZL_UI_FLOATING | ZL_UI_HIDDEN;
	while (pages-- > 0) zl_ui_hold_add(o, NULL, NULL);
	return o;
}

zl_ui_obj *zl_ui_groupbox_create(zl_ui_obj *parent, const char *title) { return make(parent, GROUP, 0, title, 1); }
zl_ui_obj *zl_ui_split_create(zl_ui_obj *parent, bool on_top, int percent)
{
	zl_ui_obj *o = make(parent, SPLIT, on_top, NULL, 2);
	if (o) { H(o)->v.min = 10; H(o)->v.max = 90; H(o)->v.val = ZCLAMP(percent, 10, 90); }
	return o;
}
zl_ui_obj *zl_ui_drawer_create(zl_ui_obj *parent, uint8_t edge, bool open)
{
	zl_ui_obj *o = make(parent, DRAWER, edge & 3, NULL, 1);
	if (o) { H(o)->v.max = 1; if (open) zl_ui_hold_show(o, 1, false); }
	return o;
}
zl_ui_obj *zl_ui_popup_create(zl_ui_obj *parent, const char *title, bool open)
{
	zl_ui_obj *o = make(parent, POPUP, 0, title, 1);
	if (o) { H(o)->v.max = 1; if (open) zl_ui_hold_show(o, 1, false); }
	return o;
}
zl_ui_obj *zl_ui_carousel_create(zl_ui_obj *parent, uint32_t auto_ms)
{
	zl_ui_obj *o = make(parent, CAROUSEL, 0, NULL, 0);
	if (o && auto_ms) zl_ui_anim(o, car_auto, 0, 1000, ZMAX(500, auto_ms), ZL_UI_EASE_LINEAR, true);
	return o;
}
zl_ui_obj *zl_ui_wizard_create(zl_ui_obj *parent, const char *back, const char *next, const char *done)
{
	zl_ui_obj *o = make(parent, WIZARD, 0, NULL, 0);
	if (!o) return NULL;
	hold_t *s = H(o);
	s->more = next ? zl_ui_strdup(next) : NULL; s->done = done ? zl_ui_strdup(done) : NULL;
	s->back = zl_ui_button_create(o, back ? back : "Back");
	s->next = zl_ui_button_create(o, next ? next : "Next");
	if (s->back) { zl_ui_button_set_kind(s->back, ZL_UI_BTN_OUTLINE); zl_ui_set_cb(s->back, wiz_back, NULL); }
	if (s->next) zl_ui_set_cb(s->next, wiz_next, NULL);
	show_page(o, false);
	return o;
}
zl_ui_obj *zl_ui_sidetabs_create(zl_ui_obj *parent) { return make(parent, SIDE, 0, NULL, 0); }

/* columns of the same width; the children fill them one after another */
zl_ui_obj *zl_ui_gridbox_create(zl_ui_obj *parent, int cols, int gap)
{
	zl_ui_obj *o = zl_ui_obj_create(zl_ui_or_screen(parent));
	zl_coord c[12];
	if (!o) return NULL;
	cols = ZCLAMP(cols, 1, 12);
	for (int i = 0; i < cols; i++) c[i] = ZL_UI_FR(1);
	o->w = ZL_UI_FILL; o->st.gap = (uint8_t)ZCLAMP(gap, 0, 255);
	o->flags |= ZL_UI_SCROLLABLE;
	zl_ui_set_grid(o, c, cols, NULL, 0);
	return o;
}
