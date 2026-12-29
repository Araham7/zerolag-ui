/* w_nav.c: list, dropdown, roller, tab view, tile view, page dots, window, message box,
 * toast, status bar, menu, tooltip, accordion. */
#include "zl_ui_int.h"

#include <stdio.h>

void zl_ui_buttons_check(zl_ui_obj *bm, int idx);

static int count_lines(const char *s) { int n = 1; for (; *s; s++) if (*s == '\n') n++; return n; }
static void nth_line(const char *s, int i, char *buf, size_t n)
{
	while (i-- > 0 && s) { s = strchr(s, '\n'); if (s) s++; }
	if (!s) { buf[0] = 0; return; }
	const char *e = strchr(s, '\n');
	snprintf(buf, n, "%.*s", e ? (int)(e - s) : (int)strlen(s), s);
}

/* ================================================================== list */

static void list_style(zl_ui_obj *o)
{
	o->st.bg = G.theme.surface; o->st.bg_opa = 255; o->st.radius = G.theme.radius; o->st.gap = 0;
	if (G.theme.dark) { o->st.border = G.theme.border; o->st.border_w = 1; }
}
static void list_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_COLUMN; o->cross = ZL_UI_PLACE_STRETCH; o->flags |= ZL_UI_SCROLLABLE; o->w = ZL_UI_FILL; }
static const zl_ui_class list_class = { .name = "list", .size = sizeof(zl_ui_obj), .init = list_init, .style = list_style };

static void row_post(zl_ui_obj *o, zl_ui_draw *d)
{
	if (!o->next) return;
	zl_ui_area l = { (zl_coord)(o->a.x0 + o->st.pad), (zl_coord)(o->a.y1 - 1), o->a.x1, o->a.y1 };
	zl_ui_draw_rect(d, &l, G.theme.border, 255, 0);
}
static void row_style(zl_ui_obj *o) { o->st.pad = G.theme.pad; o->st.pad_v = (uint8_t)(G.theme.pad * 2 / 3 + 2); o->st.gap = G.theme.gap; }
static void row_init(zl_ui_obj *o)
{
	o->layout = ZL_UI_LAYOUT_ROW; o->cross = ZL_UI_PLACE_CENTER; o->w = ZL_UI_FILL;
	o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE;
}
static const zl_ui_class list_class, row_class, mpage_class;
/* a row is tapped: its list (or menu) says which one, sections not counted */
static void row_event(zl_ui_obj *o, zl_ui_event *e)
{
	zl_ui_obj *l = o->parent;
	int i = 0;
	if (e->code != ZL_UI_EV_CLICKED || !l) return;
	for (zl_ui_obj *c = l->child; c && c != o; c = c->next) i += c->cls == &row_class;
	if (l->cls == &mpage_class && l->parent) l = l->parent->parent;      /* page, body, menu */
	else if (l->cls != &list_class) return;
	if (l) zl_ui_send(l, ZL_UI_EV_VALUE_CHANGED, i);
}
static const zl_ui_class row_class = { .event = row_event, .name = "list_row", .size = sizeof(zl_ui_obj), .init = row_init, .style = row_style, .draw_post = row_post };

zl_ui_obj *zl_ui_list_create(zl_ui_obj *parent) { return zl_ui_obj_make(&list_class, zl_ui_or_screen(parent)); }

zl_ui_obj *zl_ui_list_add(zl_ui_obj *list, const char *icon, const char *text, const char *detail)
{
	zl_ui_obj *r = zl_ui_obj_make(&row_class, list);
	if (!r) return NULL;
	r->min_w = 0;
	if (icon) { zl_ui_obj *i = zl_ui_label_create(r, icon); i->st.text = G.theme.primary; i->st.font = G.theme.large; }
	zl_ui_obj *t = zl_ui_label_create(r, text);
	zl_ui_label_set_mode(t, ZL_UI_LABEL_DOTS);
	t->w = 0; t->grow = 1;
	if (detail) { zl_ui_obj *dl = zl_ui_label_create(r, detail); dl->st.text = G.theme.muted; }
	return r;
}

static void sect_style(zl_ui_obj *o) { o->st.font = G.theme.small; o->st.text = G.theme.muted; o->st.pad = G.theme.pad; o->st.pad_v = (uint8_t)(G.theme.pad / 2 + 2);
	o->st.bg = G.theme.surface2; o->st.bg_opa = 140; }
static const zl_ui_class sect_class = { .name = "list_section", .size = sizeof(zl_ui_obj), .style = sect_style };
zl_ui_obj *zl_ui_list_section(zl_ui_obj *list, const char *title)
{
	zl_ui_obj *s = zl_ui_obj_make(&sect_class, list);
	if (!s) return NULL;
	s->w = ZL_UI_FILL;
	zl_ui_label_create(s, title);
	return s;
}

/* ================================================================== dropdown */

typedef struct { zl_ui_obj o; char *opts; int16_t sel; zl_ui_obj *popup, *label; } dd_t;

static void dd_show(dd_t *d) { char b[64]; nth_line(d->opts, d->sel, b, sizeof b); zl_ui_label_set_text(d->label, b); }

static void dd_close(dd_t *d) { if (d->popup) { zl_ui_obj_del(d->popup); d->popup = NULL; } }

static void dd_pick(zl_ui_obj *row, zl_ui_event *e)
{
	if (e->code != ZL_UI_EV_CLICKED) return;
	dd_t *d = row->user;
	int idx = 0;
	for (zl_ui_obj *c = row->parent->child; c && c != row; c = c->next) idx++;
	dd_close(d);
	if (idx != d->sel) { d->sel = (int16_t)idx; dd_show(d); zl_ui_send(&d->o, ZL_UI_EV_VALUE_CHANGED, idx); }
}

static void dd_backdrop(zl_ui_obj *b, zl_ui_event *e) { if (e->code == ZL_UI_EV_CLICKED) dd_close(b->user); }

static void dd_open(dd_t *d)
{
	zl_ui_obj *bk = zl_ui_obj_create(zl_ui_top_layer());
	bk->w = zl_ui_display_get()->w; bk->h = zl_ui_display_get()->h;
	bk->flags |= ZL_UI_CLICKABLE | ZL_UI_NO_PRESS_STYLE;
	zl_ui_set_cb(bk, dd_backdrop, d);
	d->popup = bk;
	zl_ui_obj *l = zl_ui_list_create(bk);
	l->st.shadow = G.theme.shadow_size;
	int n = count_lines(d->opts), rowh = d->o.st.font->line_h + 2 * (G.theme.pad * 2 / 3 + 2);
	int below = zl_ui_display_get()->h - d->o.a.y1 - 8, want = ZMIN(n * rowh, rowh * 6);
	int h = ZMIN(want, ZMAX(below, d->o.a.y0 - 8));
	l->w = zl_ui_width(&d->o); l->h = (zl_coord)h;
	l->x = d->o.a.x0; l->y = (zl_coord)(below >= want || below >= d->o.a.y0 ? d->o.a.y1 + 4 : d->o.a.y0 - 4 - h);
	for (int i = 0; i < n; i++) {
		char b[64]; nth_line(d->opts, i, b, sizeof b);
		zl_ui_obj *r = zl_ui_list_add(l, i == d->sel ? ZL_UI_SYM_OK : NULL, b, NULL);
		zl_ui_set_cb(r, dd_pick, d);
	}
}

static void dd_event(zl_ui_obj *o, zl_ui_event *e)
{
	dd_t *d = (dd_t *)o;
	if (e->target != o) return;
	if (e->code == ZL_UI_EV_CLICKED) { if (d->popup) dd_close(d); else dd_open(d); }
	if (e->code == ZL_UI_EV_KEY) {
		int n = count_lines(d->opts);
		if (e->key == ZL_UI_KEY_DOWN || e->key == ZL_UI_KEY_RIGHT) d->sel = (int16_t)((d->sel + 1) % n);
		else if (e->key == ZL_UI_KEY_UP || e->key == ZL_UI_KEY_LEFT) d->sel = (int16_t)((d->sel + n - 1) % n);
		else return;
		dd_show(d); zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, d->sel);
	}
}
static void dd_destroy(zl_ui_obj *o) { dd_t *d = (dd_t *)o; dd_close(d); zl_ui_free(d->opts); }
static void dd_style(zl_ui_obj *o)
{
	const zl_ui_theme *t = &G.theme;
	o->st.bg = t->surface; o->st.bg_opa = 255; o->st.border = t->border; o->st.border_w = t->border_w;
	o->st.radius = t->radius; o->st.pad = t->pad; o->st.pad_v = (uint8_t)(t->pad / 2 + 2);
}
static void dd_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_ROW; o->cross = ZL_UI_PLACE_CENTER; o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE; o->min_w = (zl_coord)(G.theme.touch * 3); }
static const zl_ui_class dd_class = { .name = "dropdown", .size = sizeof(dd_t), .init = dd_init, .style = dd_style, .event = dd_event, .destroy = dd_destroy };

zl_ui_obj *zl_ui_dropdown_create(zl_ui_obj *parent, const char *opts, int sel)
{
	zl_ui_obj *o = zl_ui_obj_make(&dd_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	dd_t *d = (dd_t *)o;
	d->opts = zl_ui_strdup(opts); d->sel = (int16_t)sel;
	d->label = zl_ui_label_create(o, "");
	d->label->grow = 1;
	zl_ui_obj *ar = zl_ui_label_create(o, ZL_UI_SYM_DOWN);
	ar->st.text = G.theme.muted; ar->st.font = G.theme.small;
	dd_show(d);
	return o;
}

/* ================================================================== roller */

typedef struct { zl_ui_obj o; int16_t sel, rows, item_h; } roller_t;

static void roller_post(zl_ui_obj *o, zl_ui_draw *d)
{
	roller_t *r = (roller_t *)o;
	int cy = (o->a.y0 + o->a.y1) / 2;
	zl_ui_area band = { (zl_coord)(o->a.x0 + 4), (zl_coord)(cy - r->item_h / 2), (zl_coord)(o->a.x1 - 4), (zl_coord)(cy + r->item_h / 2) };
	zl_ui_draw_rect(d, &band, o->st.accent, 40, G.theme.radius / 2 + 2);
	zl_ui_draw_border(d, &band, o->st.accent, 140, G.theme.radius / 2 + 2, 1);
	/* fade the top and bottom */
	int h = zl_ui_ah(&o->a);
	for (int k = 0; k < h / 3; k++) {
		uint8_t a = (uint8_t)(200 - 200 * k / (h / 3));
		zl_ui_area t = { o->a.x0, (zl_coord)(o->a.y0 + k), o->a.x1, (zl_coord)(o->a.y0 + k + 1) };
		zl_ui_area b = { o->a.x0, (zl_coord)(o->a.y1 - k - 1), o->a.x1, (zl_coord)(o->a.y1 - k) };
		zl_ui_draw_rect(d, &t, o->st.bg, a, 0); zl_ui_draw_rect(d, &b, o->st.bg, a, 0);
	}
}

static void roller_layout(zl_ui_obj *o)
{
	roller_t *r = (roller_t *)o;
	r->item_h = (int16_t)(o->st.font->line_h + G.theme.pad);
	int pv = (zl_ui_ah(&o->a) - r->item_h) / 2;
	if (o->st.pad_v != pv) { o->st.pad_v = (uint8_t)ZMAX(0, pv); G.layout_dirty = true; }
	for (zl_ui_obj *c = o->child; c; c = c->next) { c->h = r->item_h; c->st.text = (c == zl_ui_child(o, r->sel)) ? G.theme.text : G.theme.muted; }
}

static void roller_event(zl_ui_obj *o, zl_ui_event *e)
{
	roller_t *r = (roller_t *)o;
	if (e->target != o) return;
	if (e->code == ZL_UI_EV_SCROLL && r->item_h) {
		int idx = (o->scroll_y + r->item_h / 2) / r->item_h;
		if (idx != r->sel) {
			zl_ui_obj *old = zl_ui_child(o, r->sel), *nw = zl_ui_child(o, idx);
			if (old) { old->st.text = G.theme.muted; zl_ui_invalidate(old); }
			if (nw) { nw->st.text = G.theme.text; zl_ui_invalidate(nw); }
			r->sel = (int16_t)idx;
			zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, idx);
		}
	} else if (e->code == ZL_UI_EV_KEY) {
		int n = zl_ui_child_count(o);
		if (e->key == ZL_UI_KEY_DOWN || e->key == ZL_UI_KEY_RIGHT) zl_ui_set_selected(o, ZMIN(n - 1, r->sel + 1), true);
		if (e->key == ZL_UI_KEY_UP || e->key == ZL_UI_KEY_LEFT) zl_ui_set_selected(o, ZMAX(0, r->sel - 1), true);
	}
}

static void roller_style(zl_ui_obj *o) { o->st.bg = G.theme.surface; o->st.bg_opa = 255; o->st.radius = G.theme.radius; o->st.gap = 0; o->st.font = G.theme.large; }
static void roller_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_COLUMN; o->cross = ZL_UI_PLACE_STRETCH; o->flags |= ZL_UI_SCROLLABLE | ZL_UI_SNAP | ZL_UI_FOCUSABLE; }
static const zl_ui_class roller_class = { .name = "roller", .keep_size = 1, .size = sizeof(roller_t), .init = roller_init, .style = roller_style,
	.draw_post = roller_post, .event = roller_event, .layout = roller_layout };

zl_ui_obj *zl_ui_roller_create(zl_ui_obj *parent, const char *opts, int sel, int rows)
{
	zl_ui_obj *o = zl_ui_obj_make(&roller_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	roller_t *r = (roller_t *)o;
	r->rows = (int16_t)(rows ? rows : 3);
	r->item_h = (int16_t)(o->st.font->line_h + G.theme.pad);
	int n = count_lines(opts), mw = 0;
	for (int i = 0; i < n; i++) {
		char b[64]; nth_line(opts, i, b, sizeof b);
		zl_ui_obj *l = zl_ui_label_create(o, b);
		zl_ui_set_text_align(l, ZL_UI_ALIGN_CENTER);
		l->st.font = G.theme.large;
		mw = ZMAX(mw, zl_ui_text_width(b, G.theme.large, -1));
	}
	o->w = (zl_coord)(mw + 4 * G.theme.pad);
	o->h = (zl_coord)(r->item_h * r->rows);
	r->sel = -1;
	zl_ui_set_selected(o, sel, false);
	return o;
}

/* ================================================================== tile view, tab view, dots */

static void tile_init(zl_ui_obj *o)
{
	o->layout = ZL_UI_LAYOUT_ROW; o->w = ZL_UI_FILL; o->h = ZL_UI_FILL;
	o->flags |= ZL_UI_SCROLLABLE | ZL_UI_SCROLL_X | ZL_UI_SNAP;
}
static void tile_style(zl_ui_obj *o) { o->st.gap = 0; }
static const zl_ui_class tile_class = { .name = "tileview", .size = sizeof(zl_ui_obj), .init = tile_init, .style = tile_style };
zl_ui_obj *zl_ui_tileview_create(zl_ui_obj *parent) { return zl_ui_obj_make(&tile_class, zl_ui_or_screen(parent)); }
zl_ui_obj *zl_ui_tileview_add(zl_ui_obj *tv)
{
	zl_ui_obj *t = zl_ui_obj_create(tv);
	t->w = ZL_UI_FILL; t->h = ZL_UI_FILL;
	t->layout = ZL_UI_LAYOUT_COLUMN; t->st.pad = G.theme.pad;
	return t;
}

typedef struct { zl_ui_obj o; zl_ui_obj *bar, *tiles; char *names; } tabs_t;

static void tabs_bar_cb(zl_ui_obj *bar, zl_ui_event *e)
{
	if (e->code != ZL_UI_EV_VALUE_CHANGED) return;
	tabs_t *t = (tabs_t *)bar->parent;
	zl_ui_area in; zl_ui_inner(t->tiles, &in);
	zl_ui_scroll_to(t->tiles, (zl_coord)(e->param * zl_ui_aw(&in)), 0, true);
	zl_ui_send(&t->o, ZL_UI_EV_VALUE_CHANGED, e->param);
}

static void tabs_tiles_cb(zl_ui_obj *tiles, zl_ui_event *e)
{
	if (e->code != ZL_UI_EV_SCROLL) return;
	tabs_t *t = (tabs_t *)tiles->parent;
	zl_ui_area in; zl_ui_inner(tiles, &in);
	int w = ZMAX(1, zl_ui_aw(&in)), idx = (tiles->scroll_x + w / 2) / w;
	zl_ui_buttons_check(t->bar, idx);
}

static void tabs_destroy(zl_ui_obj *o) { zl_ui_free(((tabs_t *)o)->names); }
static void tabs_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_COLUMN; o->cross = ZL_UI_PLACE_STRETCH; o->w = ZL_UI_FILL; o->h = ZL_UI_FILL; }
static void tabs_style(zl_ui_obj *o) { o->st.gap = 0; }
static const zl_ui_class tabs_class = { .name = "tabview", .size = sizeof(tabs_t), .init = tabs_init, .style = tabs_style, .destroy = tabs_destroy };

zl_ui_obj *zl_ui_tabview_create(zl_ui_obj *parent)
{
	zl_ui_obj *o = zl_ui_obj_make(&tabs_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	tabs_t *t = (tabs_t *)o;
	t->bar = zl_ui_buttons_create(o, "");
	zl_ui_buttons_set_checkable(t->bar, true);
	t->bar->st.pad = 4; t->bar->st.bg = G.theme.surface; t->bar->st.bg_opa = 255;
	t->bar->h = (zl_coord)(G.theme.touch + 8);
	zl_ui_set_cb(t->bar, tabs_bar_cb, NULL);
	t->tiles = zl_ui_tileview_create(o);
	t->tiles->h = 0; t->tiles->grow = 1;
	zl_ui_set_cb(t->tiles, tabs_tiles_cb, NULL);
	return o;
}

zl_ui_obj *zl_ui_tabview_add(zl_ui_obj *o, const char *name)
{
	tabs_t *t = (tabs_t *)o;
	size_t a = t->names ? strlen(t->names) : 0, b = strlen(name);
	char *n = zl_ui_alloc(a + b + 2);
	if (!n) return NULL;
	if (a) { memcpy(n, t->names, a); n[a++] = '\n'; }
	memcpy(n + a, name, b + 1);
	zl_ui_free(t->names); t->names = n;
	zl_ui_buttons_set_map(t->bar, n);
	return zl_ui_tileview_add(t->tiles);
}

typedef struct { zl_ui_obj o; int16_t n, cur; } dots_t;
static void dots_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { dots_t *d = (dots_t *)o; int s = G.theme.pad; *w = (zl_coord)(d->n * s * 2); *h = (zl_coord)s; }
static void dots_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	dots_t *t = (dots_t *)o;
	int s = G.theme.pad, cy = (o->a.y0 + o->a.y1) / 2, x = o->a.x0 + (zl_ui_aw(&o->a) - t->n * s * 2) / 2 + s;
	for (int i = 0; i < t->n; i++)
		zl_ui_draw_circle(d, x + i * 2 * s, cy, i == t->cur ? s / 2 + 1 : s / 3 + 1, i == t->cur ? o->st.accent : G.theme.muted, i == t->cur ? 255 : 140);
}
static const zl_ui_class dots_class = { .name = "dots", .keep_size = 1, .size = sizeof(dots_t), .draw = dots_draw, .content = dots_content };
zl_ui_obj *zl_ui_dots_create(zl_ui_obj *parent, int n, int cur)
{
	zl_ui_obj *o = zl_ui_obj_make(&dots_class, zl_ui_or_screen(parent));
	if (o) { ((dots_t *)o)->n = (int16_t)n; ((dots_t *)o)->cur = (int16_t)cur; }
	return o;
}

/* ================================================================== window */

typedef struct { zl_ui_obj o; zl_ui_obj *head, *content; } win_t;
static void win_back(zl_ui_obj *b, zl_ui_event *e) { if (e->code == ZL_UI_EV_CLICKED) zl_ui_send(b->user, ZL_UI_EV_CANCEL, 0); }
static void win_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_COLUMN; o->cross = ZL_UI_PLACE_STRETCH; o->w = ZL_UI_FILL; o->h = ZL_UI_FILL; }
static void win_style(zl_ui_obj *o) { o->st.gap = 0; o->st.bg = G.theme.bg; o->st.bg_opa = 255; }
static const zl_ui_class win_class = { .name = "window", .size = sizeof(win_t), .init = win_init, .style = win_style };

zl_ui_obj *zl_ui_window_create(zl_ui_obj *parent, const char *title, bool back)
{
	zl_ui_obj *o = zl_ui_obj_make(&win_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	win_t *w = (win_t *)o;
	const zl_ui_theme *t = &G.theme;
	w->head = zl_ui_obj_create(o);
	zl_ui_set_layout(w->head, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_START, ZL_UI_PLACE_CENTER, false);
	w->head->w = ZL_UI_FILL; w->head->h = (zl_coord)(t->touch + t->pad);
	w->head->st.bg = t->primary; w->head->st.bg_opa = 255; w->head->st.text = t->on_primary; w->head->st.pad = t->pad;
	if (back) {
		zl_ui_obj *b = zl_ui_button_create(w->head, ZL_UI_SYM_ARROW_L);
		zl_ui_button_set_kind(b, ZL_UI_BTN_TEXT);
		b->st.text = t->on_primary;
		zl_ui_set_cb(b, win_back, o);
	}
	zl_ui_obj *l = zl_ui_label_create(w->head, title);
	l->st.font = t->large;
	w->content = zl_ui_obj_create(o);
	w->content->w = ZL_UI_FILL; w->content->h = 0; w->content->grow = 1;
	zl_ui_set_layout(w->content, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	w->content->st.pad = t->pad;
	w->content->flags |= ZL_UI_SCROLLABLE;
	return o;
}
zl_ui_obj *zl_ui_window_content(zl_ui_obj *o) { return ((win_t *)o)->content; }

/* ================================================================== message box */

static void mb_btn(zl_ui_obj *b, zl_ui_event *e)
{
	if (e->code != ZL_UI_EV_VALUE_CHANGED) return;
	zl_ui_obj *mb = b->user;
	if (mb->cb) zl_ui_send(mb, ZL_UI_EV_VALUE_CHANGED, e->param);
	else zl_ui_msgbox_close(mb);
}
static void mb_style(zl_ui_obj *o) { o->st.bg = 0x000000; o->st.bg_opa = 110; }
static void mb_init(zl_ui_obj *o) { o->flags |= ZL_UI_CLICKABLE | ZL_UI_NO_PRESS_STYLE; }
static const zl_ui_class mb_class = { .name = "msgbox", .size = sizeof(zl_ui_obj), .init = mb_init, .style = mb_style };

zl_ui_obj *zl_ui_msgbox_create(const char *title, const char *text, const char *buttons)
{
	zl_ui_obj *mb = zl_ui_obj_make(&mb_class, zl_ui_top_layer());
	if (!mb) return NULL;
	const zl_ui_theme *t = &G.theme;
	mb->w = zl_ui_display_get()->w; mb->h = zl_ui_display_get()->h;
	zl_ui_obj *c = zl_ui_card_create(mb);
	zl_ui_set_at(c, ZL_UI_AT_CENTER, 0, 0);
	c->w = (zl_coord)ZMIN(zl_ui_display_get()->w * 88 / 100, t->touch * 9);
	c->st.shadow = t->shadow_size * 2;
	if (title) { zl_ui_obj *l = zl_ui_label_create(c, title); l->st.font = t->large; }
	if (text) { zl_ui_obj *l = zl_ui_label_create(c, text); l->w = ZL_UI_FILL; l->st.text = t->muted; }
	if (buttons) {
		zl_ui_obj *b = zl_ui_buttons_create(c, buttons);
		b->h = (zl_coord)t->touch;
		zl_ui_set_cb(b, mb_btn, mb);
	}
	return mb;
}
void zl_ui_msgbox_close(zl_ui_obj *mb) { zl_ui_obj_del(mb); }

/* ================================================================== toast */

static void toast_anim(zl_ui_obj *o, int32_t v)
{
	int32_t ms = (int32_t)(intptr_t)o->user;
	uint8_t a = (uint8_t)(v < 150 ? v * 255 / 150 : v > ms - 250 ? ZMAX(0, (ms - v) * 255 / 250) : 255);
	zl_ui_set_opa(o, a);
	if (v >= ms) zl_ui_obj_del(o);
}
static void toast_style(zl_ui_obj *o)
{
	o->st.bg = G.theme.dark ? 0xe8ecf3 : 0x222a38; o->st.bg_opa = 235; o->st.text = G.theme.dark ? 0x111111 : 0xffffff;
	o->st.radius = ZL_UI_RADIUS_FULL; o->st.pad = (uint8_t)(G.theme.pad * 3 / 2); o->st.pad_v = G.theme.pad;
}
static const zl_ui_class toast_class = { .name = "toast", .size = sizeof(zl_ui_obj), .style = toast_style };
zl_ui_obj *zl_ui_toast_show(const char *text, uint32_t ms)
{
	zl_ui_obj *o = zl_ui_obj_make(&toast_class, zl_ui_top_layer());
	if (!o) return NULL;
	zl_ui_label_create(o, text);
	zl_ui_set_at(o, ZL_UI_AT_BOTTOM_MID, 0, (zl_coord)(-G.theme.touch));
	o->max_w = (zl_coord)(zl_ui_display_get()->w * 9 / 10);
	o->user = (void *)(intptr_t)(ms + 400);
	zl_ui_anim(o, toast_anim, 0, (int32_t)ms + 400, ms + 400, ZL_UI_EASE_LINEAR, false);
	return o;
}

/* ================================================================== status bar */

typedef struct { zl_ui_obj o; zl_ui_obj *time, *sig, *bat; } sb_t;
static void sb_style(zl_ui_obj *o) { o->st.font = G.theme.small; o->st.pad = G.theme.pad; o->st.pad_v = 3; o->st.bg = G.theme.surface; o->st.bg_opa = 255; }
static void sb_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_ROW; o->cross = ZL_UI_PLACE_CENTER; o->w = ZL_UI_FILL; }
static const zl_ui_class sb_class = { .name = "statusbar", .size = sizeof(sb_t), .init = sb_init, .style = sb_style };
zl_ui_obj *zl_ui_statusbar_create(zl_ui_obj *parent)
{
	zl_ui_obj *o = zl_ui_obj_make(&sb_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	sb_t *s = (sb_t *)o;
	s->time = zl_ui_label_create(o, "00:00");
	s->time->grow = 1;
	s->sig = zl_ui_signal_create(o, 4);
	s->bat = zl_ui_battery_create(o, 100, false);
	return o;
}
void zl_ui_statusbar_set(zl_ui_obj *o, const char *time, int bars, int bat)
{
	sb_t *s = (sb_t *)o;
	zl_ui_label_set_text(s->time, time);
	zl_ui_set_value(s->sig, bars, false);
	zl_ui_set_value(s->bat, bat, false);
}

/* ================================================================== menu (pages with back) */

typedef struct { zl_ui_obj o; zl_ui_obj *back, *title, *body, *stack[8]; int depth; } menu_t;
typedef struct { zl_ui_obj o; char *title; } mpage_t;

static void mpage_destroy(zl_ui_obj *o) { zl_ui_free(((mpage_t *)o)->title); }
static void mpage_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_COLUMN; o->cross = ZL_UI_PLACE_STRETCH; o->w = ZL_UI_FILL; }
static const zl_ui_class mpage_class = { .name = "menu_page", .size = sizeof(mpage_t), .init = mpage_init, .destroy = mpage_destroy };

static void menu_show(menu_t *m)
{
	zl_ui_obj *p = m->stack[m->depth];
	for (zl_ui_obj *c = m->body->child; c; c = c->next) zl_ui_set_hidden(c, c != p);
	zl_ui_label_set_text(m->title, ((mpage_t *)p)->title);
	zl_ui_set_hidden(m->back, m->depth == 0);
	m->body->scroll_y = 0;
}
static void menu_back(zl_ui_obj *b, zl_ui_event *e)
{
	if (e->code != ZL_UI_EV_CLICKED) return;
	menu_t *m = b->user;
	if (m->depth > 0) { m->depth--; menu_show(m); }
}
static void menu_go(zl_ui_obj *row, zl_ui_event *e)
{
	if (e->code != ZL_UI_EV_CLICKED || !row->user) return;
	zl_ui_obj *to = row->user;
	menu_t *m = (menu_t *)to->parent->parent;
	if (m->depth < 7) { m->stack[++m->depth] = to; menu_show(m); }
}
static void menu_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_COLUMN; o->cross = ZL_UI_PLACE_STRETCH; o->w = ZL_UI_FILL; o->h = ZL_UI_FILL; }
static void menu_style(zl_ui_obj *o) { o->st.gap = 0; }
static const zl_ui_class menu_class = { .name = "menu", .size = sizeof(menu_t), .init = menu_init, .style = menu_style };

zl_ui_obj *zl_ui_menu_create(zl_ui_obj *parent, const char *title)
{
	zl_ui_obj *o = zl_ui_obj_make(&menu_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	menu_t *m = (menu_t *)o;
	const zl_ui_theme *t = &G.theme;
	zl_ui_obj *h = zl_ui_obj_create(o);
	zl_ui_set_layout(h, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_START, ZL_UI_PLACE_CENTER, false);
	h->w = ZL_UI_FILL; h->h = (zl_coord)(t->touch + t->pad / 2); h->st.pad = t->pad / 2;
	m->back = zl_ui_button_create(h, ZL_UI_SYM_ARROW_L);
	zl_ui_button_set_kind(m->back, ZL_UI_BTN_TEXT);
	zl_ui_set_cb(m->back, menu_back, m);
	m->title = zl_ui_label_create(h, title);
	m->title->st.font = t->large;
	m->body = zl_ui_list_create(o);
	m->body->h = 0; m->body->grow = 1;
	m->stack[0] = zl_ui_menu_page(o, title);
	menu_show(m);
	return o;
}
zl_ui_obj *zl_ui_menu_page(zl_ui_obj *o, const char *title)
{
	menu_t *m = (menu_t *)o;
	zl_ui_obj *p = zl_ui_obj_make(&mpage_class, m->body);
	if (!p) return NULL;
	((mpage_t *)p)->title = zl_ui_strdup(title);
	p->flags |= ZL_UI_HIDDEN;
	return p;
}
zl_ui_obj *zl_ui_menu_root(zl_ui_obj *o) { return ((menu_t *)o)->stack[0]; }
zl_ui_obj *zl_ui_menu_link(zl_ui_obj *page, const char *icon, const char *text, zl_ui_obj *to)
{
	zl_ui_obj *r = zl_ui_list_add(page, icon, text, to ? ZL_UI_SYM_RIGHT : NULL);
	if (r) { r->user = to; zl_ui_set_cb(r, menu_go, to); }
	return r;
}

/* ================================================================== tooltip */

typedef struct { zl_ui_obj o; zl_ui_obj *anchor; } tip_t;
static void tip_layout(zl_ui_obj *o)
{
	tip_t *t = (tip_t *)o;
	if (!t->anchor) return;
	int w = zl_ui_aw(&o->a), h = zl_ui_ah(&o->a), x = (t->anchor->a.x0 + t->anchor->a.x1 - w) / 2, y = t->anchor->a.y0 - h - 8;
	x = ZCLAMP(x, 2, zl_ui_display_get()->w - w - 2);
	if (y < 2) y = t->anchor->a.y1 + 8;
	if (o->x != x || o->y != y) { o->x = (zl_coord)x; o->y = (zl_coord)y; G.layout_dirty = true; }
}
static void tip_post(zl_ui_obj *o, zl_ui_draw *d)
{
	tip_t *t = (tip_t *)o;
	if (!t->anchor) return;
	int cx = ZCLAMP((t->anchor->a.x0 + t->anchor->a.x1) / 2, o->a.x0 + 10, o->a.x1 - 10);
	bool above = o->a.y1 <= t->anchor->a.y0;
	int y = above ? o->a.y1 : o->a.y0 - 1;
	zl_ui_area save = d->clip; d->clip = d->buf_a;   /* may draw outside its box, never outside the buffer */
	for (int k = 0; k < 7; k++) {
		zl_ui_area r = { (zl_coord)(cx - 7 + k), (zl_coord)(above ? y + k : y - k), (zl_coord)(cx + 7 - k), (zl_coord)(above ? y + k + 1 : y - k + 1) };
		zl_ui_draw_rect(d, &r, o->st.bg, o->st.bg_opa, 0);
	}
	d->clip = save;
}
static const zl_ui_class tip_class = { .name = "tooltip", .size = sizeof(tip_t), .style = toast_style, .layout = tip_layout, .draw_post = tip_post };
zl_ui_obj *zl_ui_tooltip_create(zl_ui_obj *anchor, const char *text)
{
	zl_ui_obj *o = zl_ui_obj_make(&tip_class, zl_ui_top_layer());
	if (!o) return NULL;
	((tip_t *)o)->anchor = anchor;
	o->st.radius = (uint8_t)G.theme.radius; o->st.font = G.theme.small; o->st.pad_v = (uint8_t)(G.theme.pad / 2);
	o->flags |= ZL_UI_NO_CLIP;
	zl_ui_label_create(o, text);
	o->max_w = (zl_coord)(zl_ui_display_get()->w * 8 / 10);
	return o;
}

/* ================================================================== accordion */

typedef struct { zl_ui_obj o; zl_ui_obj *head, *arrow, *content; } acc_t;
static void acc_toggle(zl_ui_obj *h, zl_ui_event *e)
{
	if (e->code != ZL_UI_EV_CLICKED) return;
	acc_t *a = (acc_t *)h->parent;
	bool open = zl_ui_has_flag(a->content, ZL_UI_HIDDEN);
	zl_ui_set_hidden(a->content, !open);
	zl_ui_label_set_text(a->arrow, open ? ZL_UI_SYM_UP : ZL_UI_SYM_DOWN);
	zl_ui_send(&a->o, ZL_UI_EV_VALUE_CHANGED, open);
}
static void acc_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_COLUMN; o->cross = ZL_UI_PLACE_STRETCH; o->w = ZL_UI_FILL; }
static void acc_style(zl_ui_obj *o) { o->st.bg = G.theme.surface; o->st.bg_opa = 255; o->st.radius = G.theme.radius; o->st.gap = 0;
	o->st.border = G.theme.border; o->st.border_w = 1; }
static const zl_ui_class acc_class = { .name = "accordion", .size = sizeof(acc_t), .init = acc_init, .style = acc_style };
zl_ui_obj *zl_ui_accordion_create(zl_ui_obj *parent, const char *title, bool open)
{
	zl_ui_obj *o = zl_ui_obj_make(&acc_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	acc_t *a = (acc_t *)o;
	a->head = zl_ui_obj_make(&row_class, o);
	zl_ui_obj *t = zl_ui_label_create(a->head, title);
	t->grow = 1; t->w = 0;
	a->arrow = zl_ui_label_create(a->head, open ? ZL_UI_SYM_UP : ZL_UI_SYM_DOWN);
	a->arrow->st.text = G.theme.muted;
	zl_ui_set_cb(a->head, acc_toggle, NULL);
	a->content = zl_ui_obj_create(o);
	zl_ui_set_layout(a->content, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	a->content->w = ZL_UI_FILL; a->content->st.pad = G.theme.pad;
	if (!open) a->content->flags |= ZL_UI_HIDDEN;
	return o;
}
zl_ui_obj *zl_ui_accordion_content(zl_ui_obj *o) { return ((acc_t *)o)->content; }

/* ================================================================== selection API */

bool zl_ui_is_choice(const zl_ui_obj *o) { return o->cls == &dd_class || o->cls == &roller_class || o->cls == &tabs_class || o->cls == &dots_class || !strcmp(o->cls->name, "buttons"); }
int zl_ui_get_selected(const zl_ui_obj *o)
{
	if (o->cls == &dd_class) return ((const dd_t *)o)->sel;
	if (o->cls == &roller_class) return ((const roller_t *)o)->sel;
	if (o->cls == &tabs_class) return zl_ui_buttons_selected(((const tabs_t *)o)->bar) < 0 ? 0 : zl_ui_buttons_selected(((const tabs_t *)o)->bar);
	if (o->cls == &dots_class) return ((const dots_t *)o)->cur;
	if (!strcmp(o->cls->name, "buttons")) return zl_ui_buttons_selected(o);
	return zl_ui_get_value(o);
}

void zl_ui_set_selected(zl_ui_obj *o, int idx, bool anim)
{
	if (o->cls == &dd_class) { ((dd_t *)o)->sel = (int16_t)idx; dd_show((dd_t *)o); }
	else if (o->cls == &roller_class) {
		roller_t *r = (roller_t *)o;
		if (G.layout_dirty) zl_ui_layout_all();
		if (r->sel < 0) r->sel = 0;
		zl_ui_scroll_to(o, 0, (zl_coord)(idx * r->item_h), anim);
		if (!anim) {                                       /* scroll may not fire before first layout */
			zl_ui_obj *c = zl_ui_child(o, r->sel); if (c) c->st.text = G.theme.muted;
			r->sel = (int16_t)idx;
			c = zl_ui_child(o, idx); if (c) c->st.text = G.theme.text;
		}
	} else if (o->cls == &tabs_class) {
		tabs_t *t = (tabs_t *)o;
			zl_ui_buttons_check(t->bar, idx);
		if (G.layout_dirty) zl_ui_layout_all();
		zl_ui_area in; zl_ui_inner(t->tiles, &in);
		zl_ui_scroll_to(t->tiles, (zl_coord)(idx * zl_ui_aw(&in)), 0, anim);
	} else if (o->cls == &dots_class) { ((dots_t *)o)->cur = (int16_t)idx; zl_ui_invalidate(o); }
	else zl_ui_set_value(o, idx, anim);
}

const char *zl_ui_get_selected_text(const zl_ui_obj *o, char *buf, size_t n)
{
	buf[0] = 0;
	if (o->cls == &dd_class) nth_line(((const dd_t *)o)->opts, ((const dd_t *)o)->sel, buf, n);
	else if (o->cls == &roller_class) { zl_ui_obj *c = zl_ui_child(o, ((const roller_t *)o)->sel); if (c) snprintf(buf, n, "%s", zl_ui_label_get_text(c)); }
	return buf;
}
