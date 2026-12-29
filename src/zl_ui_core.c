/* zl_ui_core.c: objects, layout, partial redraw, input, scrolling, focus, timers and
 * animations. One display; everything lives in static state or the pool. */
#include "zl_ui_int.h"
#include <math.h>

#include <stdarg.h>

zl_ui_state zl_ui_g;

/* ================================================================== objects */

static void obj_style(zl_ui_obj *o) { zl_ui_base_style(o); }
const zl_ui_class zl_ui_obj_class = { .name = "obj", .size = sizeof(zl_ui_obj), .style = obj_style };

void zl_ui_base_style(zl_ui_obj *o)
{
	const zl_ui_theme *t = &G.theme;
	zl_ui_style *s = &o->st;
	memset(s, 0, sizeof *s);
	s->bg = t->surface; s->bg2 = t->surface2; s->border = t->border; s->text = t->text;
	s->accent = t->primary; s->font = t->normal; s->opa = 255; s->gap = t->gap; s->pad_v = 255;
}

void zl_ui_apply_style(zl_ui_obj *o)
{
	zl_ui_base_style(o);
	if (o->cls->style) o->cls->style(o);
}

zl_ui_obj *zl_ui_obj_make(const zl_ui_class *c, zl_ui_obj *parent)
{
	zl_ui_obj *o = zl_ui_alloc(c->size);
	if (!o) return NULL;
	o->cls = c;
	o->w = o->h = ZL_UI_CONTENT;
	o->parent = parent;
	if (parent) {                                   /* append as last child (drawn on top) */
		zl_ui_obj **pp = &parent->child;
		while (*pp) pp = &(*pp)->next;
		*pp = o;
	}
	zl_ui_apply_style(o);
	if (c->init) c->init(o);
	G.layout_dirty = true;
	G.ownc_dirty = true;                             /* it may be inside a widget with its own colors */
	return o;
}

zl_ui_obj *zl_ui_obj_create(zl_ui_obj *parent) { return zl_ui_obj_make(&zl_ui_obj_class, zl_ui_or_screen(parent)); }

static bool in_tree(const zl_ui_obj *root, const zl_ui_obj *o)
{
	for (; o; o = o->parent) if (o == root) return true;
	return false;
}

static void forget(zl_ui_obj *o)
{
	if (in_tree(o, G.press)) G.press = NULL;
	if (in_tree(o, G.scroll)) { G.scroll = NULL; G.scrolling = false; }
	if (in_tree(o, G.focus)) G.focus = NULL;
	if (in_tree(o, G.hit)) G.hit = NULL;
	if (in_tree(o, G.click)) G.click = NULL;
	if (in_tree(o, G.hover)) G.hover = NULL;
	if (in_tree(o, G.group)) G.group = NULL;
	if (in_tree(o, G.pinch)) G.pinch = NULL;
	if (in_tree(o, G.fx_map)) G.fx_map = NULL;
}

static void del_rec(zl_ui_obj *o)
{
	zl_ui_obj *c = o->child;
	while (c) { zl_ui_obj *n = c->next; del_rec(c); c = n; }
	zl_ui_anim_stop(o, NULL);
	zl_ui_send(o, ZL_UI_EV_DELETE, 0);
	if (G.obj_gone) G.obj_gone(o);
	if (o->colored) G.ownc_fn(o, ZL_UI_OWNC_GONE);
	if (o->bound) G.bind_fn(o, true);
	if (o->extra) for (zl_ui_ext **p = &G.ext; *p; p = &(*p)->next) if ((*p)->o == o) { zl_ui_ext *e = *p; *p = e->next; zl_ui_free(e->track); zl_ui_free(e); break; }
	if (o->looked) G.look_fn(o, ZL_UI_LOOK_GONE, NULL, NULL);
	if (o->fxed) G.fx_fn(o, ZL_UI_FX_GONE, NULL, NULL);
	if (o->cls->destroy) o->cls->destroy(o);
	zl_ui_free(o);
}

/* Deleting from inside a callback (event, timer, animation) must not free an object that
 * the code around the callback still uses. So there the object is only marked "dying" and
 * hidden; it stays in the tree, and it is freed when the outermost callback returns.
 * A small table remembers where to look: an entry is a subtree that holds dying objects.
 * When the table is full, its entries are folded into their screens (a screen holds them
 * all), so any number of objects can wait. Nothing is allocated for this. */
static int event_depth;
#ifndef ZL_UI_MAX_DEFERRED
#define ZL_UI_MAX_DEFERRED 16
#endif
static zl_ui_obj *del_later[ZL_UI_MAX_DEFERRED];
static int ndel;
static bool flushing;

static zl_ui_obj *root_of(zl_ui_obj *o) { while (o->parent) o = o->parent; return o; }

static bool queue_scan(zl_ui_obj *o)
{
	for (int i = 0; i < ndel; i++) if (in_tree(del_later[i], o)) return true;   /* covered */
	if (ndel == ZL_UI_MAX_DEFERRED) {                  /* fold entries into their screens */
		int n = 0;
		for (int i = 0; i < ndel; i++) {
			zl_ui_obj *r = root_of(del_later[i]);
			int k = 0;
			while (k < n && del_later[k] != r) k++;
			if (k == n) del_later[n++] = r;
		}
		ndel = n;
		o = root_of(o);
		for (int i = 0; i < ndel; i++) if (del_later[i] == o) return true;
		if (ndel == ZL_UI_MAX_DEFERRED) return false;  /* 16 screens all waiting: give up */
	}
	for (int i = 0; i < ndel; i++)                     /* the new entry covers old ones */
		if (in_tree(o, del_later[i])) { del_later[i--] = del_later[--ndel]; }
	del_later[ndel++] = o;
	return true;
}

static void mark_dying(zl_ui_obj *o)
{
	o->dying = 1;
	for (zl_ui_obj *c = o->child; c; c = c->next) mark_dying(c);
}

static void unlink_free(zl_ui_obj *o)
{
	for (int i = 0; i < ndel; i++)                     /* entries inside o go with it */
		if (in_tree(o, del_later[i])) del_later[i--] = del_later[--ndel];
	zl_ui_invalidate(o);
	forget(o);
	if (o->parent) {
		zl_ui_obj **pp = &o->parent->child;
		while (*pp && *pp != o) pp = &(*pp)->next;
		if (*pp) *pp = o->next;
	}
	mark_dying(o);                                     /* a DELETE handler can't queue them again */
	del_rec(o);
	G.layout_dirty = true;
}

static bool defer(zl_ui_obj *o, zl_ui_obj *scan)
{
	if (!queue_scan(scan)) return false;
	o->dying = 1;
	o->flags |= ZL_UI_HIDDEN;
	zl_ui_invalidate(o);
	G.layout_dirty = true;
	if (in_tree(o, G.press)) G.press = NULL;           /* no more input for it */
	if (in_tree(o, G.focus)) G.focus = NULL;
	if (in_tree(o, G.hit)) G.hit = NULL;
	if (in_tree(o, G.click)) G.click = NULL;
	if (in_tree(o, G.hover)) G.hover = NULL;
	if (in_tree(o, G.group)) G.group = NULL;
	if (in_tree(o, G.pinch)) G.pinch = NULL;
	if (in_tree(o, G.fx_map)) G.fx_map = NULL;
	return true;
}

void zl_ui_obj_del(zl_ui_obj *o)
{
	if (!o || o == G.scr || o == G.top || o == G.old) return;
	if (o->dying) return;                              /* already on its way out */
	if (event_depth && defer(o, o)) return;
	unlink_free(o);
}

/* free everything dying under o (o included) */
static void sweep(zl_ui_obj *o)
{
	if (o->dying) { unlink_free(o); return; }
	zl_ui_obj *c = o->child;
	while (c) { zl_ui_obj *n = c->next; sweep(c); c = n; }
}

static void flush_deletes(void)
{
	if (flushing) return;
	flushing = true;
	while (ndel && !event_depth) {
		sweep(del_later[--ndel]);           /* entries never overlap, so it is still alive */
	}
	flushing = false;
}

void zl_ui_obj_clean(zl_ui_obj *o)
{
	if (!o || o->dying) return;
	if (event_depth && o->child) {                     /* inside a callback: free them after it */
		if (queue_scan(o)) {
			for (zl_ui_obj *c = o->child; c; c = c->next) {
				c->dying = 1; c->flags |= ZL_UI_HIDDEN;
				if (in_tree(c, G.press)) G.press = NULL;
				if (in_tree(c, G.focus)) G.focus = NULL;
			}
			zl_ui_invalidate(o);
			G.layout_dirty = true;
			o->scroll_x = o->scroll_y = 0;
			return;
		}
	}
	while (o->child) unlink_free(o->child);
	o->scroll_x = o->scroll_y = 0;
}

void zl_ui_move_to_front(zl_ui_obj *o)
{
	zl_ui_obj *p = o->parent;
	if (!p) return;
	zl_ui_obj **pp = &p->child;
	while (*pp && *pp != o) pp = &(*pp)->next;
	if (!*pp) return;
	*pp = o->next; o->next = NULL;
	pp = &p->child;
	while (*pp) pp = &(*pp)->next;
	*pp = o;
	zl_ui_invalidate(o);
}

#define CHANGED() do { G.layout_dirty = true; zl_ui_invalidate(o); } while (0)
void zl_ui_set_pos(zl_ui_obj *o, zl_coord x, zl_coord y) { o->x = x; o->y = y; CHANGED(); }
void zl_ui_set_size(zl_ui_obj *o, zl_coord w, zl_coord h) { o->w = w; o->h = h; CHANGED(); }
void zl_ui_set_at(zl_ui_obj *o, uint8_t at, zl_coord dx, zl_coord dy) { o->at = at; o->x = dx; o->y = dy; CHANGED(); }
void zl_ui_set_layout(zl_ui_obj *o, uint8_t l, uint8_t place, uint8_t cross, bool wrap)
{ o->layout = l; o->place = place; o->cross = cross; o->wrap = wrap; CHANGED(); }
void zl_ui_set_grow(zl_ui_obj *o, uint8_t g) { o->grow = g; CHANGED(); }
void zl_ui_set_flag(zl_ui_obj *o, uint16_t f, bool on)
{
	uint16_t old = o->flags;
	if (o->dying) f &= (uint16_t)~ZL_UI_HIDDEN;        /* a deleted object stays hidden */
	o->flags = on ? (uint16_t)(o->flags | f) : (uint16_t)(o->flags & ~f);
	if (old != o->flags) { if (f & ZL_UI_HIDDEN) { G.layout_dirty = true; forget(o); } zl_ui_invalidate(o); }
}
bool zl_ui_has_flag(const zl_ui_obj *o, uint16_t f) { return (o->flags & f) != 0; }
void zl_ui_set_hidden(zl_ui_obj *o, bool h) { if (!h && !o->dying) { o->flags &= ~ZL_UI_HIDDEN; G.layout_dirty = true; } zl_ui_set_flag(o, ZL_UI_HIDDEN, h); }
void zl_ui_set_cb(zl_ui_obj *o, zl_ui_cb cb, void *user) { o->cb = cb; o->user = user; }
zl_coord zl_ui_width(const zl_ui_obj *o) { return (zl_coord)(o->a.x1 - o->a.x0); }
zl_coord zl_ui_height(const zl_ui_obj *o) { return (zl_coord)(o->a.y1 - o->a.y0); }
zl_ui_obj *zl_ui_child(const zl_ui_obj *o, int i)
{
	zl_ui_obj *c = o->child;                           /* deleted children don't count */
	if (i < 0) i += zl_ui_child_count(o);
	while (c && c->dying) c = c->next;
	while (c && i-- > 0) { c = c->next; while (c && c->dying) c = c->next; }
	return c;
}
int zl_ui_child_count(const zl_ui_obj *o) { int n = 0; for (zl_ui_obj *c = o->child; c; c = c->next) n += !c->dying; return n; }
void zl_ui_relayout(void) { G.layout_dirty = true; }

/* Style setters */
#define RESTYLE() do { G.layout_dirty = true; zl_ui_invalidate(o); } while (0)
void zl_ui_set_bg(zl_ui_obj *o, zl_color c, uint8_t opa) { o->st.bg = c; o->st.bg_opa = opa; o->st.grad = 0; zl_ui_invalidate(o); }
void zl_ui_set_gradient(zl_ui_obj *o, zl_color c2) { o->st.bg2 = c2; o->st.grad = 1; zl_ui_invalidate(o); }
void zl_ui_set_border(zl_ui_obj *o, zl_color c, uint8_t w) { o->st.border = c; o->st.border_w = w; zl_ui_invalidate(o); }
void zl_ui_set_radius(zl_ui_obj *o, uint8_t r) { o->st.radius = r; zl_ui_invalidate(o); }
void zl_ui_set_pad(zl_ui_obj *o, uint8_t pad, uint8_t gap) { o->st.pad = pad; o->st.gap = gap; RESTYLE(); }
void zl_ui_set_pad_v(zl_ui_obj *o, uint8_t pv) { o->st.pad_v = pv; RESTYLE(); }
void zl_ui_set_text_color(zl_ui_obj *o, zl_color c) { o->st.text = c; zl_ui_invalidate(o); }
void zl_ui_set_font(zl_ui_obj *o, const zl_ui_font *f) { o->st.font = f; RESTYLE(); }
void zl_ui_set_text_align(zl_ui_obj *o, uint8_t a) { o->st.text_align = a; zl_ui_invalidate(o); }
void zl_ui_set_accent(zl_ui_obj *o, zl_color c) { o->st.accent = c; zl_ui_invalidate(o); }
void zl_ui_set_opa(zl_ui_obj *o, uint8_t opa) { o->st.opa = opa; zl_ui_invalidate(o); }
void zl_ui_set_shadow(zl_ui_obj *o, uint8_t s) { o->st.shadow = s; zl_ui_invalidate(o); }

/* ================================================================== theme */

static void restyle(zl_ui_obj *o)
{
	zl_ui_apply_style(o);
	zl_ui_send(o, ZL_UI_EV_THEME, 0);
	for (zl_ui_obj *c = o->child; c; c = c->next) restyle(c);
}

static void screen_done(void);
void zl_ui_set_theme(const zl_ui_theme *t)
{
	G.theme = *t;
	if (G.old) screen_done();
	if (G.scr) { restyle(G.scr); G.scr->st.bg = t->bg; G.scr->st.bg_opa = 255; }
	if (G.top) restyle(G.top);
	if (G.ownc) G.ownc_fn(NULL, ZL_UI_OWNC_THEME);
	G.layout_dirty = true;
	zl_ui_area all = { 0, 0, G.disp->w, G.disp->h };
	zl_ui_invalidate_area(&all);
}
const zl_ui_theme *zl_ui_theme_get(void) { return &G.theme; }

/* ================================================================== init, screens */

static zl_ui_obj *make_screen(void)
{
	zl_ui_obj *s = zl_ui_obj_make(&zl_ui_obj_class, NULL);
	if (!s) return NULL;
	s->w = G.disp->w; s->h = G.disp->h;
	s->a = (zl_ui_area){ 0, 0, G.disp->w, G.disp->h };
	s->st.bg = G.theme.bg; s->st.bg_opa = 255;
	return s;
}

static void anims_timers_reset(void);

int zl_ui_init(zl_ui_display *disp, void *pool, size_t n)
{
	memset(&G, 0, sizeof G);
	anims_timers_reset();
	G.disp = disp;
	G.render_on_input = true;
	G.knob = 0xffffff;
	if (pool) zl_ui_mem_init(pool, n);
	zl_ui_theme_auto(&G.theme, disp->w, disp->h, false);
	G.scr = make_screen();
	G.top = zl_ui_obj_make(&zl_ui_obj_class, NULL);
	if (!G.scr || !G.top) return -1;
	G.top->w = disp->w; G.top->h = disp->h;
	G.top->a = G.scr->a;
	zl_ui_invalidate_area(&G.scr->a);
	return 0;
}

zl_ui_display *zl_ui_display_get(void) { return G.disp; }
zl_ui_obj *zl_ui_screen(void) { return G.scr; }
zl_ui_obj *zl_ui_top_layer(void) { return G.top; }
zl_ui_obj *zl_ui_screen_create(void) { return make_screen(); }
static zl_ui_area full_area(void) { return (zl_ui_area){ 0, 0, G.disp->w, G.disp->h }; }
static void screen_done(void)                          /* the movement is over: only the new screen is left */
{
	zl_ui_obj *old = G.old;
	zl_ui_area all = full_area();
	G.old = NULL;
	if (!old) return;
	old->a = G.scr->a = all;
	G.scr->st.opa = 255;
	G.layout_dirty = true;
	if (G.sc_del) zl_ui_obj_del(old);
	zl_ui_invalidate_area(&all);
	zl_ui_send(G.scr, ZL_UI_EV_SCREEN_LOADED, 0);
}
void zl_ui_screen_load(zl_ui_obj *s) { zl_ui_screen_load_anim(s, ZL_UI_SCR_NONE, 0, false); }
bool zl_ui_screen_moving(void) { return G.old != NULL; }

static void screen_place(uint32_t el)
{
	int t = el >= G.sc_ms ? 1024 : zl_ui_ease(ZL_UI_EASE_OUT, (int32_t)(el * 1024 / G.sc_ms));
	int k = G.sc_anim - ZL_UI_SCR_MOVE_LEFT, dir = k & 3, kind = k >> 2, W = G.disp->w, H = G.disp->h;
	zl_ui_area all = full_area();
	if (G.sc_anim == ZL_UI_SCR_FADE) G.scr->st.opa = (uint8_t)ZMIN(255, t / 4);
	else {
		int dx = dir == 0 ? -W : dir == 1 ? W : 0, dy = dir == 2 ? -H : dir == 3 ? H : 0;
		int ox = dx * t / 1024, oy = dy * t / 1024, nx = ox - dx, ny = oy - dy;
		if (kind == 1) ox = oy = 0;
		if (kind == 2) nx = ny = 0;
		G.old->a = (zl_ui_area){ (zl_coord)ox, (zl_coord)oy, (zl_coord)(ox + W), (zl_coord)(oy + H) };
		G.scr->a = (zl_ui_area){ (zl_coord)nx, (zl_coord)ny, (zl_coord)(nx + W), (zl_coord)(ny + H) };
		G.layout_dirty = true;
	}
	zl_ui_invalidate_area(&all);
}
void zl_ui_screen_load_anim(zl_ui_obj *s, uint8_t anim, uint32_t ms, bool del_old)
{
	if (!s) return;
	if (G.old) screen_done();                          /* the last one is still moving */
	if (s == G.scr) return;
	forget(G.scr);
	zl_ui_obj *old = G.scr;
	zl_ui_area all = full_area();
	G.scr = s;
	G.layout_dirty = true;
	if (anim == ZL_UI_SCR_NONE || anim > ZL_UI_SCR_AWAY_DOWN || !ms) {
		if (del_old) zl_ui_obj_del(old);
		zl_ui_invalidate_area(&all);
		zl_ui_send(s, ZL_UI_EV_SCREEN_LOADED, 0);
		return;
	}
	G.old = old; G.sc_anim = anim; G.sc_del = del_old; G.sc_t0 = G.now; G.sc_ms = ms;
	screen_place(0);
}
uint32_t zl_ui_now(void) { return G.now; }
void zl_ui_set_render_on_input(bool on) { G.render_on_input = on; }
const zl_ui_stats *zl_ui_stats_get(void) { return &G.stats; }
void zl_ui_set_clock_us(uint32_t (*us)(void)) { G.clock_us = us; }

/* ================================================================== dirty areas */

static long area_size(const zl_ui_area *a) { return (long)(a->x1 - a->x0) * (a->y1 - a->y0); }
static zl_ui_area area_union(const zl_ui_area *a, const zl_ui_area *b)
{
	zl_ui_area r = { ZMIN(a->x0, b->x0), ZMIN(a->y0, b->y0), ZMAX(a->x1, b->x1), ZMAX(a->y1, b->y1) };
	return r;
}

/* Shaped screens: the box of what is visible of a (false: nothing). */
static bool visible_box(zl_ui_area *a)
{
	const uint16_t *v = G.disp->visible;
	if (!v) return true;
	int x0 = a->x1, x1 = a->x0, y0 = -1, y1 = -1;
	for (int y = a->y0; y < a->y1; y++) {
		int s = ZMAX(v[2 * y], a->x0), e = ZMIN(v[2 * y + 1], a->x1);
		if (s >= e) continue;
		if (y0 < 0) y0 = y;
		y1 = y + 1;
		x0 = ZMIN(x0, s); x1 = ZMAX(x1, e);
	}
	if (y0 < 0) return false;
	a->x0 = (zl_coord)x0; a->x1 = (zl_coord)x1; a->y0 = (zl_coord)y0; a->y1 = (zl_coord)y1;
	return true;
}

void zl_ui_display_set_visible(const uint16_t *rows)
{
	if (!G.disp) return;
	G.disp->visible = rows;
	zl_ui_area all = { 0, 0, G.disp->w, G.disp->h };
	G.ndirty = 0;
	zl_ui_invalidate_area(&all);
}

void zl_ui_invalidate_area(const zl_ui_area *a0)
{
	if (!G.disp) return;
	zl_ui_area scr = { 0, 0, G.disp->w, G.disp->h }, a;
	if (!zl_ui_area_clip(&a, a0, &scr)) return;
	if (!visible_box(&a)) return;
	for (int i = 0; i < G.ndirty; i++) {             /* join with one it touches if that is cheap */
		zl_ui_area u = area_union(&G.dirty[i], &a);
		if (area_size(&u) <= area_size(&G.dirty[i]) + area_size(&a) + 64) {
			G.dirty[i] = G.dirty[--G.ndirty];
			zl_ui_invalidate_area(&u);
			return;
		}
	}
	if (G.ndirty == ZL_UI_MAX_DIRTY) {                /* full: merge into the best one */
		int best = 0; long bg = -1;
		for (int i = 0; i < G.ndirty; i++) {
			zl_ui_area u = area_union(&G.dirty[i], &a);
			long g = area_size(&u) - area_size(&G.dirty[i]);
			if (bg < 0 || g < bg) { bg = g; best = i; }
		}
		zl_ui_area u = area_union(&G.dirty[best], &a);
		G.dirty[best] = G.dirty[--G.ndirty];
		zl_ui_invalidate_area(&u);
		return;
	}
	G.dirty[G.ndirty++] = a;
}

static void grow(zl_ui_area *a, int n) { a->x0 -= n; a->y0 -= n; a->x1 += n; a->y1 += n; }
/* a of object o, cut to its parents (what can be seen of it) */
static void invalidate_clipped(const zl_ui_obj *o, zl_ui_area a)
{
	if (o->fxed) { G.fx_fn((zl_ui_obj *)o, ZL_UI_FX_CHANGED, NULL, NULL); G.fx_fn((zl_ui_obj *)o, ZL_UI_FX_AREA, NULL, &a); }
	for (zl_ui_obj *p = o->parent; p; p = p->parent) {
		if (!(p->flags & ZL_UI_NO_CLIP) && !zl_ui_area_clip(&a, &a, &p->a)) return;
		if (p->fxed) { G.fx_fn(p, ZL_UI_FX_CHANGED, NULL, NULL); G.fx_fn(p, ZL_UI_FX_AREA, NULL, &a); }      /* the whole turned box */
	}
	if (a.x1 > a.x0) zl_ui_invalidate_area(&a);
}

/* with its shadow, outline and focus ring */
zl_ui_area zl_ui_draw_area(const zl_ui_obj *o)
{
	zl_ui_area a = o->a;
	int s = o->st.shadow;
	if (s) { a.x0 -= s; a.y0 -= s; a.x1 += s; a.y1 += s + s / 3; }
	if (o->looked) grow(&a, G.look_fn((zl_ui_obj *)o, ZL_UI_LOOK_EXT, NULL, NULL));
	if (o->flags & ZL_UI_FOCUSED) { a.x0 -= 4; a.y0 -= 4; a.x1 += 4; a.y1 += 4; }
	return a;
}

void zl_ui_invalidate(zl_ui_obj *o)
{
	if (!o || G.in_refresh) return;
	invalidate_clipped(o, zl_ui_draw_area(o));
}

void zl_ui_invalidate_part(const zl_ui_obj *o, const zl_ui_area *part)
{
	zl_ui_area a;
	if (!G.in_refresh && zl_ui_area_clip(&a, part, &o->a)) invalidate_clipped(o, a);
}

/* On the active screen or the top layer, and no parent hidden? (Animations skip the rest.) */
bool zl_ui_on_show(const zl_ui_obj *o)
{
	for (;; o = o->parent) {
		if (o->flags & ZL_UI_HIDDEN) return false;
		if (!o->parent) return o == G.scr || o == G.top || o == G.old;
	}
}

/* ================================================================== layout */

int zl_ui_size_eval(zl_coord v, int parent)
{
	if (v >= 0) return v;
	if (v == ZL_UI_CONTENT) return -1;
	return parent * (-v - 2) / 100;
}

int zl_ui_pad_v(const zl_ui_obj *o) { return o->st.pad_v == 255 ? o->st.pad : o->st.pad_v; }

void zl_ui_inner(const zl_ui_obj *o, zl_ui_area *in)
{
	int p = o->st.pad, pv = zl_ui_pad_v(o);
	in->x0 = (zl_coord)(o->a.x0 + p); in->x1 = (zl_coord)(o->a.x1 - p);
	in->y0 = (zl_coord)(o->a.y0 + pv); in->y1 = (zl_coord)(o->a.y1 - pv);
	if (in->x1 < in->x0) in->x1 = in->x0;
	if (in->y1 < in->y0) in->y1 = in->y0;
}

static bool in_flow(const zl_ui_obj *c) { return !(c->flags & (ZL_UI_HIDDEN | ZL_UI_FLOATING)); }

static void obj_size(zl_ui_obj *o, int pw, int ph, int *w, int *h);

static void content_size(zl_ui_obj *o, int aw, int ah, int *cw, int *ch)
{
	if (o->cls->content) {
		zl_coord w = (zl_coord)ZMAX(aw, 0), hh = (zl_coord)ZMAX(ah, 0);
		o->cls->content(o, &w, &hh);
		*cw = w; *ch = hh;
		return;
	}
	if (o->layout == ZL_UI_LAYOUT_GRID && G.grid_fn) { G.grid_fn(o, NULL, aw, ah, false, cw, ch); return; }
	int sw = 0, sh = 0, mw = 0, mh = 0, n = 0, gap = o->st.gap;
	int lw = 0, lh = 0;                                /* current wrap line */
	for (zl_ui_obj *c = o->child; c; c = c->next) {
		if (c->flags & ZL_UI_HIDDEN) continue;
		int w, h;
		zl_ui_outer_size(c, aw, ah, &w, &h);
		if (c->flags & ZL_UI_FLOATING) continue;
		if (o->layout == ZL_UI_LAYOUT_NONE) {
			if (c->at == ZL_UI_AT_TOP_LEFT) { mw = ZMAX(mw, c->x + w); mh = ZMAX(mh, c->y + h); }
			else { mw = ZMAX(mw, w); mh = ZMAX(mh, h); }
		} else if (o->layout == ZL_UI_LAYOUT_ROW) {
			if (o->wrap && n && lw + gap + w > aw) { mw = ZMAX(mw, lw); sh += lh + gap; lw = lh = 0; n = 0; }
			lw += (n ? gap : 0) + w; lh = ZMAX(lh, h); n++;
		} else {
			sh += (n ? gap : 0) + h; mw = ZMAX(mw, w); n++;
		}
	}
	if (o->layout == ZL_UI_LAYOUT_ROW) { sw = ZMAX(mw, lw); sh += lh; *cw = sw; *ch = sh; }
	else if (o->layout == ZL_UI_LAYOUT_COLUMN) { *cw = mw; *ch = sh; }
	else { *cw = mw; *ch = mh; }
}

static void obj_size(zl_ui_obj *o, int pw, int ph, int *w, int *h)
{
	int w0 = zl_ui_size_eval(o->w, pw), h0 = zl_ui_size_eval(o->h, ph);
	int padh = 2 * o->st.pad, padv = 2 * zl_ui_pad_v(o);
	if (w0 < 0 || h0 < 0) {
		int cw, ch;
		content_size(o, (w0 >= 0 ? w0 : pw) - padh, (h0 >= 0 ? h0 : ph) - padv, &cw, &ch);
		if (w0 < 0) w0 = cw + padh;
		if (h0 < 0) h0 = ch + padv;
	}
	if (o->min_w > 0 && w0 < o->min_w) w0 = o->min_w;
	if (o->max_w > 0 && w0 > o->max_w) w0 = o->max_w;
	if (o->extra) { const zl_ui_ext *e = zl_ui_ext_of(o); if (e->min_h > 0 && h0 < e->min_h) h0 = e->min_h; if (e->max_h > 0 && h0 > e->max_h) h0 = e->max_h; }
	*w = w0; *h = h0;
}
void zl_ui_outer_size(zl_ui_obj *o, int pw, int ph, int *w, int *h)
{
	const zl_ui_ext *e = zl_ui_ext_of(o);
	if (!e) { obj_size(o, pw, ph, w, h); return; }
	obj_size(o, ZMAX(0, pw - e->ml - e->mr), ZMAX(0, ph - e->mt - e->mb), w, h);
	*w += e->ml + e->mr; *h += e->mt + e->mb;
}

static bool is_rtl(const zl_ui_obj *o) { for (; o; o = o->parent) if (o->rtl) return true; return false; }
static void set_area(zl_ui_obj *c, int x, int y, int w, int h)
{
	if (G.any_rtl && c->parent && is_rtl(c->parent)) {   /* mirrored in the parent */
		zl_ui_area in; zl_ui_inner(c->parent, &in);
		x = in.x0 + in.x1 - x - w;
	}
	zl_ui_area na = { (zl_coord)x, (zl_coord)y, (zl_coord)(x + w), (zl_coord)(y + h) };
	if (memcmp(&na, &c->a, sizeof na)) {
		zl_ui_invalidate(c);
		c->a = na;
		zl_ui_invalidate(c);
	}
}

void zl_ui_place_outer(zl_ui_obj *o, int x, int y, int w, int h)
{
	const zl_ui_ext *e = zl_ui_ext_of(o);
	if (e) { x += e->ml; y += e->mt; w = ZMAX(0, w - e->ml - e->mr); h = ZMAX(0, h - e->mt - e->mb); }
	set_area(o, x, y, w, h);
}
void zl_ui_set_rtl(zl_ui_obj *o, bool on) { if (!o || o->rtl == on) return; o->rtl = on; if (on) G.any_rtl = true; CHANGED(); }

static void layout_obj(zl_ui_obj *o);

static void flex(zl_ui_obj *o, const zl_ui_area *in, int *ext_m, int *ext_c)
{
	bool row = o->layout == ZL_UI_LAYOUT_ROW;
	int iw = zl_ui_aw(in), ih = zl_ui_ah(in), M = row ? iw : ih, C = row ? ih : iw, gap = o->st.gap;
	int cross_off = 0;
	zl_ui_obj *c = o->child;
	while (c) {
		/* find the items of this line */
		int n = 0, sum = 0, grow = 0, lc = 0;
		zl_ui_obj *e = c;
		for (; e; e = e->next) {
			if (!in_flow(e)) continue;
			int w, h;
			zl_ui_outer_size(e, iw, ih, &w, &h);
			int m = row ? w : h, cs = row ? h : w;
			if (o->wrap && n && sum + gap + m > M) break;
			sum += (n ? gap : 0) + m; grow += e->grow; lc = ZMAX(lc, cs); n++;
		}
		int free_ = M - sum, start = 0, g = gap;
		if (grow > 0 && free_ > 0) free_ = free_;      /* given to growing items below */
		else if (free_ > 0) {
			if (o->place == ZL_UI_PLACE_CENTER) start = free_ / 2;
			else if (o->place == ZL_UI_PLACE_END) start = free_;
			else if (o->place == ZL_UI_PLACE_BETWEEN && n > 1) g = gap + free_ / (n - 1);
			else if (o->place == ZL_UI_PLACE_EVENLY) { start = free_ / (n + 1); g = gap + start; }
		}
		int line_c = o->wrap ? lc : C, pos = start, left = free_, gleft = grow;
		for (; c != e; c = c->next) {
			if (!in_flow(c)) continue;
			int w, h;
			zl_ui_outer_size(c, iw, ih, &w, &h);
			int m = row ? w : h, cs = row ? h : w;
			if (grow > 0 && left > 0 && c->grow) { int add = left * c->grow / gleft; m += add; left -= add; gleft -= c->grow; }
			int cp = 0;
			if (o->cross == ZL_UI_PLACE_CENTER) cp = (line_c - cs) / 2;
			else if (o->cross == ZL_UI_PLACE_END) cp = line_c - cs;
			else if (o->cross == ZL_UI_PLACE_STRETCH && !c->cls->keep_size) cs = line_c;
			int x = row ? pos : cross_off + cp, y = row ? cross_off + cp : pos;
			zl_ui_place_outer(c, in->x0 + x - o->scroll_x, in->y0 + y - o->scroll_y, row ? m : cs, row ? cs : m);
			pos += m + g;
			*ext_m = ZMAX(*ext_m, pos - g);
		}
		*ext_c = ZMAX(*ext_c, cross_off + (o->wrap ? lc : lc));
		cross_off += line_c + gap;
		if (!o->wrap) break;
	}
}

static void layout_obj(zl_ui_obj *o)
{
	zl_ui_area in;
	zl_ui_inner(o, &in);
	int iw = zl_ui_aw(&in), ih = zl_ui_ah(&in), cw = 0, ch = 0;
	if (o->layout == ZL_UI_LAYOUT_GRID) { if (G.grid_fn) G.grid_fn(o, &in, iw, ih, true, &cw, &ch); }
	else if (o->layout != ZL_UI_LAYOUT_NONE) {
		int em = 0, ec = 0;
		flex(o, &in, &em, &ec);
		cw = o->layout == ZL_UI_LAYOUT_ROW ? em : ec;
		ch = o->layout == ZL_UI_LAYOUT_ROW ? ec : em;
	}
	for (zl_ui_obj *c = o->child; c; c = c->next) {
		if (c->flags & ZL_UI_HIDDEN) continue;
		if (o->layout != ZL_UI_LAYOUT_NONE && !(c->flags & ZL_UI_FLOATING)) continue;
		int w, h;
		zl_ui_outer_size(c, iw, ih, &w, &h);
		int col = c->at % 3, rw = c->at / 3;
		int x = (col == 0 ? 0 : col == 1 ? (iw - w) / 2 : iw - w) + c->x;
		int y = (rw == 0 ? 0 : rw == 1 ? (ih - h) / 2 : ih - h) + c->y;
		bool flt = c->flags & ZL_UI_FLOATING;
		zl_ui_place_outer(c, in.x0 + x - (flt ? 0 : o->scroll_x), in.y0 + y - (flt ? 0 : o->scroll_y), w, h);
		if (!flt) { cw = ZMAX(cw, x + w); ch = ZMAX(ch, y + h); }
	}
	if (G.obj_gone && (o->content_w != cw || o->content_h != ch)) G.layout_dirty = true;   /* attached scroll bars look again */
	o->content_w = (zl_coord)cw; o->content_h = (zl_coord)ch;
	int mx = ZMAX(0, cw - iw), my = ZMAX(0, ch - ih);
	if (o->scroll_x > mx || o->scroll_y > my) {       /* content got smaller: scroll back */
		o->scroll_x = (zl_coord)ZMIN(o->scroll_x, mx); o->scroll_y = (zl_coord)ZMIN(o->scroll_y, my);
		G.layout_dirty = true;
	}
	for (zl_ui_obj *c = o->child; c; c = c->next) {
		if (c->flags & ZL_UI_HIDDEN) continue;
		if (c->cls->layout) c->cls->layout(c);
		layout_obj(c);
	}
}

void zl_ui_layout_all(void)
{
	for (int i = 0; i < 4 && G.layout_dirty; i++) {
		G.layout_dirty = false;
		layout_obj(G.scr);
		if (G.old) layout_obj(G.old);
		layout_obj(G.top);
	}
}

/* ================================================================== drawing the tree */

static void draw_tree(zl_ui_obj *o, zl_ui_draw *d, const zl_ui_area *clip);
/* a widget with colors of its own: they take the place of the theme's while it is drawn */
static void draw_colored(zl_ui_obj *o, zl_ui_draw *d, const zl_ui_area *clip)
{
	zl_color k = G.knob, keep[12];
	zl_ui_theme *t = &G.theme;
	memcpy(keep, &t->bg, sizeof keep);               /* the 12 colors are the first fields */
	G.ownc_fn(o, ZL_UI_OWNC_PATCH);
	o->colored = 0;
	draw_tree(o, d, clip);
	o->colored = 1;
	memcpy(&t->bg, keep, sizeof keep);
	G.knob = k;
}

static void draw_tree(zl_ui_obj *o, zl_ui_draw *d, const zl_ui_area *clip)
{
	if (o->flags & ZL_UI_HIDDEN) return;
	if (o->colored) { draw_colored(o, d, clip); return; }
	if (G.fx) {
		if (o == G.fx_stop) G.fx_stopped = true;
		if (G.fx_stopped) return;
		zl_ui_area c = *clip;
		if (o->fxed && G.fx_fn(o, ZL_UI_FX_DRAW, d, &c)) return;
	}
	zl_ui_area ext = zl_ui_draw_area(o), cl;
	if (!zl_ui_area_clip(&cl, &ext, clip)) return;
	uint8_t save_opa = d->opa;
	d->opa = zl_ui_opa_mul(d->opa, o->st.opa);
	if (o->flags & ZL_UI_DISABLED) d->opa = zl_ui_opa_mul(d->opa, 128);
	if (d->opa < 2) { d->opa = save_opa; return; }
	d->clip = cl;
	zl_color text = o->st.text;
	if (o->looked) { zl_color t = text; G.look_fn(o, ZL_UI_LOOK_DRAW, d, &t); o->st.text = t; }
	else zl_ui_draw_obj_box(o, d);
	if (o->cls->draw) o->cls->draw(o, d);
	zl_ui_area ccl;
	bool show_children = (o->flags & ZL_UI_NO_CLIP) ? zl_ui_area_clip(&ccl, &ext, clip) || true
	                                               : zl_ui_area_clip(&ccl, &o->a, clip);
	if (o->flags & ZL_UI_NO_CLIP) ccl = *clip;
	if (show_children)
		for (zl_ui_obj *c = o->child; c; c = c->next) draw_tree(c, d, &ccl);
	if (G.fx_stopped) { d->opa = save_opa; o->st.text = text; return; }
	d->clip = cl;
	if (o->cls->draw_post) o->cls->draw_post(o, d);
	o->st.text = text;
	/* scroll bar while this one scrolls */
	if ((o->flags & ZL_UI_SCROLLABLE) && G.scroll == o && !o->own_bar) {
		zl_ui_area in; zl_ui_inner(o, &in);
		int vh = zl_ui_ah(&o->a), ch = o->content_h + 2 * zl_ui_pad_v(o);
		if (ch > vh && !(o->flags & ZL_UI_SCROLL_X)) {
			int bh = ZMAX(vh * vh / ch, 16), by = o->a.y0 + (vh - bh) * o->scroll_y / ZMAX(1, ch - vh);
			zl_ui_area b = { (zl_coord)(o->a.x1 - 6), (zl_coord)by, (zl_coord)(o->a.x1 - 2), (zl_coord)(by + bh) };
			zl_ui_draw_rect(d, &b, G.theme.muted, 160, 2);
		}
	}
	if ((o->flags & ZL_UI_FOCUSED) && G.key_nav) {
		zl_ui_area f = { (zl_coord)(o->a.x0 - 3), (zl_coord)(o->a.y0 - 3), (zl_coord)(o->a.x1 + 3), (zl_coord)(o->a.y1 + 3) };
		zl_ui_area save = d->clip; d->clip = *clip;
		int r = o->st.radius == ZL_UI_RADIUS_FULL ? 10000 : o->st.radius + 3;
		zl_ui_draw_border(d, &f, G.theme.primary, 200, r, 2);
		d->clip = save;
	}
	d->opa = save_opa;
}

void zl_ui_draw_tree(zl_ui_obj *o, zl_ui_draw *d, const zl_ui_area *clip) { draw_tree(o, d, clip); }

/* Shaped screens: the next strip of area a from row y. It takes rows while they fit in the
 * buffer and the box around their visible parts stays tight (at most 1/16 of it outside the
 * glass), so a round screen sends little more than the circle. false: rows y.. are hidden
 * up to *next. */
static bool shaped_strip(const zl_ui_area *a, int y, uint32_t buf_px, zl_ui_area *box, int *next)
{
	const uint16_t *v = G.disp->visible;
	while (y < a->y1 && ZMAX(v[2 * y], a->x0) >= ZMIN(v[2 * y + 1], a->x1)) y++;   /* hidden rows */
	if (y >= a->y1) { *next = a->y1; return false; }
	int x0 = ZMAX(v[2 * y], a->x0), x1 = ZMIN(v[2 * y + 1], a->x1), n = 1;
	long vis = x1 - x0;
	while (y + n < a->y1) {
		int s = ZMAX(v[2 * (y + n)], a->x0), e = ZMIN(v[2 * (y + n) + 1], a->x1);
		if (s >= e) break;
		int nx0 = ZMIN(x0, s), nx1 = ZMAX(x1, e);
		long bx = (long)(nx1 - nx0) * (n + 1), nv = vis + (e - s);
		if ((uint32_t)bx > buf_px || (bx - nv) * 16 > bx) break;
		x0 = nx0; x1 = nx1; vis = nv; n++;
	}
	box->x0 = (zl_coord)x0; box->x1 = (zl_coord)x1; box->y0 = (zl_coord)y; box->y1 = (zl_coord)(y + n);
	*next = y + n;
	return true;
}

void zl_ui_refresh(void)
{
	if (!G.disp || G.in_refresh) return;
	flush_deletes();
	if (G.layout_dirty) zl_ui_layout_all();
	if (G.fx && G.ndirty) G.fx_fn(NULL, ZL_UI_FX_DIRTY, NULL, NULL);
	if (!G.ndirty) return;
	if (G.ownc && G.ownc_dirty) G.ownc_fn(NULL, ZL_UI_OWNC_AGAIN);
	G.ownc_dirty = false;
	uint32_t t0 = G.clock_us ? G.clock_us() : 0;
	G.in_refresh = true;
	zl_ui_display *ds = G.disp;
	for (int i = 0; i < G.ndirty; i++) {
		zl_ui_area a = G.dirty[i];
		int w = a.x1 - a.x0, rows = (int)(ds->buf_px / (uint32_t)w);
		if (rows < 1) rows = 1;
		if (ds->gpu && ds->gpu->full) rows = a.y1 - a.y0;     /* the GPU target holds the whole screen */
		bool shaped = ds->visible && !(ds->gpu && ds->gpu->full);
		for (int y = a.y0, next; y < a.y1; y = next) {
			zl_ui_area box = { a.x0, (zl_coord)y, a.x1, (zl_coord)ZMIN(y + rows, a.y1) };
			next = box.y1;
			if (shaped && !shaped_strip(&a, y, ds->buf_px, &box, &next)) continue;   /* not on the glass */
			void *buf = (ds->buf2 && G.buf_idx) ? ds->buf2 : ds->buf;
			if (ds->wait) ds->wait(ds, buf);
			zl_ui_draw d = { buf, ds->fmt, box, { 0, 0, 0, 0 }, 255, ds->gpu, ds->visible };
			d.clip = d.buf_a;
			if (d.gpu && d.gpu->begin) d.gpu->begin(d.gpu, &d);
			bool under = G.old && G.sc_anim < ZL_UI_SCR_AWAY_LEFT;
			if (under) draw_tree(G.old, &d, &d.buf_a);
			draw_tree(G.scr, &d, &d.buf_a);
			if (G.old && !under) draw_tree(G.old, &d, &d.buf_a);
			draw_tree(G.top, &d, &d.buf_a);
			if (d.gpu && d.gpu->end) d.gpu->end(d.gpu, &d);
			ds->flush(ds, &d.buf_a, buf);
			G.stats.flushes++;
			G.stats.px_drawn += (uint32_t)(w * (d.buf_a.y1 - d.buf_a.y0));
			if (ds->buf2) G.buf_idx ^= 1;
		}
	}
	G.ndirty = 0;
	G.in_refresh = false;
	G.stats.frames++;
	if (ds->frame) ds->frame(ds);
	if (G.clock_us) G.stats.last_render_us = G.clock_us() - t0;
}

/* ================================================================== events */

void zl_ui_send(zl_ui_obj *o, uint8_t code, int32_t param)
{
	if (o->bound && code == ZL_UI_EV_VALUE_CHANGED) G.bind_fn(o, false);
	if (!o) return;
	zl_ui_event e = { code, o, G.px, G.py, 0, param };
	event_depth++;
	G.ownc_dirty = true;                             /* a widget may take colors from the theme here */
	for (zl_ui_obj *p = o; p; p = p->parent) {
		if (p->cls->event) p->cls->event(p, &e);
		if (p->cb) p->cb(p, &e);
		if (!(p->flags & ZL_UI_BUBBLE) || code == ZL_UI_EV_DELETE) break;
	}
	event_depth--;
}

static void send_key(zl_ui_obj *o, uint32_t key)
{
	zl_ui_event e = { ZL_UI_EV_KEY, o, G.px, G.py, key, 0 };
	event_depth++;
	for (zl_ui_obj *p = o; p; p = p->parent) {
		if (p->cls->event) p->cls->event(p, &e);
		if (p->cb) p->cb(p, &e);
		if (!(p->flags & ZL_UI_BUBBLE)) break;
	}
	event_depth--;
}

/* ================================================================== pointer input */

static zl_ui_obj *hit(zl_ui_obj *o, int x, int y)
{
	if ((o->flags & ZL_UI_HIDDEN) || o->cls->ghost) return NULL;
	if (o->fxed) { zl_ui_area p = { (zl_coord)x, (zl_coord)y, 0, 0 }; G.fx_fn(o, ZL_UI_FX_POINT, NULL, &p); x = p.x0; y = p.y0; }
	bool inside = zl_ui_area_in(&o->a, x, y);
	if (!inside && !(o->flags & ZL_UI_NO_CLIP)) return NULL;
	zl_ui_obj *best = NULL;
	for (zl_ui_obj *c = o->child; c; c = c->next) { zl_ui_obj *r = hit(c, x, y); if (r) best = r; }
	return best ? best : inside ? o : NULL;
}

/* a point on the glass to the place in widget o when everything around it is straight */
static void straight(zl_ui_obj *o, zl_coord *x, zl_coord *y)
{
	if (!o) return;
	straight(o->parent, x, y);
	if (o->fxed) { zl_ui_area p = { *x, *y, 0, 0 }; G.fx_fn(o, ZL_UI_FX_POINT, NULL, &p); *x = p.x0; *y = p.y0; }
}

static bool can_scroll(const zl_ui_obj *o)
{
	zl_ui_area in; zl_ui_inner(o, &in);
	return (o->flags & ZL_UI_SCROLL_X) ? o->content_w > zl_ui_aw(&in) : o->content_h > zl_ui_ah(&in);
}

static void scroll_set(zl_ui_obj *o, int x, int y)
{
	zl_ui_area in; zl_ui_inner(o, &in);
	int mx = ZMAX(0, o->content_w - zl_ui_aw(&in)), my = ZMAX(0, o->content_h - zl_ui_ah(&in));
	x = ZCLAMP(x, 0, mx); y = ZCLAMP(y, 0, my);
	if (x == o->scroll_x && y == o->scroll_y) return;
	o->scroll_x = (zl_coord)x; o->scroll_y = (zl_coord)y;
	G.layout_dirty = true;
	zl_ui_invalidate(o);
	zl_ui_send(o, ZL_UI_EV_SCROLL, 0);
}

static void anim_scroll_x(zl_ui_obj *o, int32_t v) { scroll_set(o, v, o->scroll_y); }
static void anim_scroll_y(zl_ui_obj *o, int32_t v) { scroll_set(o, o->scroll_x, v); }

void zl_ui_scroll_to(zl_ui_obj *o, zl_coord x, zl_coord y, bool anim)
{
	if (G.layout_dirty) zl_ui_layout_all();
	if (!anim) { scroll_set(o, x, y); return; }
	zl_ui_anim_stop(o, anim_scroll_x); zl_ui_anim_stop(o, anim_scroll_y);
	if (x != o->scroll_x) zl_ui_anim(o, anim_scroll_x, o->scroll_x, x, 250, ZL_UI_EASE_OUT, false);
	if (y != o->scroll_y) zl_ui_anim(o, anim_scroll_y, o->scroll_y, y, 250, ZL_UI_EASE_OUT, false);
}

void zl_ui_scroll_into_view(zl_ui_obj *c, bool anim)
{
	zl_ui_obj *p = c->parent;
	while (p && !(p->flags & ZL_UI_SCROLLABLE)) p = p->parent;
	if (!p) return;
	if (G.layout_dirty) zl_ui_layout_all();
	zl_ui_area in; zl_ui_inner(p, &in);
	int y = p->scroll_y, x = p->scroll_x;
	if (c->a.y0 < in.y0) y -= in.y0 - c->a.y0;
	else if (c->a.y1 > in.y1) y += c->a.y1 - in.y1;
	if (c->a.x0 < in.x0) x -= in.x0 - c->a.x0;
	else if (c->a.x1 > in.x1) x += c->a.x1 - in.x1;
	zl_ui_scroll_to(p, (zl_coord)x, (zl_coord)y, anim);
}

static void snap(zl_ui_obj *o)
{
	zl_ui_area in; zl_ui_inner(o, &in);
	bool hx = o->flags & ZL_UI_SCROLL_X;
	zl_ui_obj *f = o->child;
	while (f && (f->flags & (ZL_UI_HIDDEN | ZL_UI_FLOATING))) f = f->next;
	int page = f ? (hx ? zl_ui_aw(&f->a) : zl_ui_ah(&f->a)) + o->st.gap : (hx ? zl_ui_aw(&in) : zl_ui_ah(&in));
	int cur = hx ? o->scroll_x : o->scroll_y, v = hx ? G.vx : G.vy;
	if (page <= 0) return;
	int idx = (cur + page / 2) / page;
	if (v > 2 && cur < idx * page + page / 4) idx = cur / page;       /* flicked back */
	else if (v < -2) idx = cur / page + 1;
	int t = idx * page;
	zl_ui_scroll_to(o, hx ? (zl_coord)t : o->scroll_x, hx ? o->scroll_y : (zl_coord)t, true);
}

/* the finger left the screen: was it a quick straight drag that nothing used? */
static bool swipe(void)
{
	int dx = G.px - G.sx, dy = G.py - G.sy, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
	bool hor = ax > ay;
	if (!G.hit || ZMAX(ax, ay) < ZL_UI_SWIPE_MIN || ZMAX(ax, ay) < 2 * ZMIN(ax, ay) || G.now - G.press_t > 700) return false;
	if (G.press && (G.press->flags & ZL_UI_PRESS_LOCK)) return false;                       /* a slider and the like */
	if (G.scrolling && G.scroll && !!(G.scroll->flags & ZL_UI_SCROLL_X) == hor) return false;   /* it scrolled that way */
	int dir = hor ? (dx < 0 ? ZL_UI_SWIPE_LEFT : ZL_UI_SWIPE_RIGHT) : dy < 0 ? ZL_UI_SWIPE_UP : ZL_UI_SWIPE_DOWN;
	zl_ui_event e = { ZL_UI_EV_SWIPE, G.hit, G.px, G.py, 0, dir };
	for (zl_ui_obj *p = G.hit; p && G.hit; p = p->parent) {
		if (p->cls->event) p->cls->event(p, &e);
		if (p->cb) p->cb(p, &e);
	}
	return true;
}

static void many_clicks(zl_ui_obj *p)
{
	G.clicks = G.click == p && G.now - G.click_t <= ZL_UI_DOUBLE_CLICK_MS ? (uint8_t)(G.clicks % 3 + 1) : 1;
	G.click = p; G.click_t = G.now;
	if (G.clicks > 1) zl_ui_send(p, G.clicks == 2 ? ZL_UI_EV_DOUBLE_CLICKED : ZL_UI_EV_TRIPLE_CLICKED, 0);
}

static void press_redraw(zl_ui_obj *o) { if (!o->cls->own_press || o->looked) zl_ui_invalidate(o); }

void zl_ui_pointer(zl_coord x, zl_coord y, bool down)
{
	if (G.old) down = false;                           /* screens are moving: no touch */
	G.rx = x; G.ry = y;
	if (G.fx && G.down) straight(G.fx_map, &x, &y);    /* the drag goes on in the turned widget where it began */
	int dx = x - G.px, dy = y - G.py;
	G.px = x; G.py = y;
	event_depth++;
	if (down && !G.down) {
		G.down = true; G.scrolling = false; G.long_sent = false; G.key_nav = false;
		G.sx = x; G.sy = y; G.press_t = G.move_t = G.now; G.vx = G.vy = 0;
		zl_ui_obj *h = NULL;
		if (G.top->child) { h = hit(G.top, x, y); if (h == G.top) h = NULL; }
		if (!h) h = hit(G.scr, x, y);
		G.press = NULL; G.scroll = NULL; G.hit = h; G.fx_map = h;
		if (G.fx) { straight(h, &x, &y); G.px = G.sx = x; G.py = G.sy = y; }
		for (zl_ui_obj *p = h; p; p = p->parent)
			if ((p->flags & ZL_UI_CLICKABLE) && !(p->flags & ZL_UI_DISABLED)) { G.press = p; break; }
		for (zl_ui_obj *p = h; p; p = p->parent)
			if ((p->flags & ZL_UI_SCROLLABLE) && can_scroll(p)) { G.scroll = p; break; }
		if (G.scroll) { zl_ui_anim_stop(G.scroll, anim_scroll_x); zl_ui_anim_stop(G.scroll, anim_scroll_y); }
		if (G.press) {
			G.press_inside = true;
			G.press->flags |= ZL_UI_PRESSED;
			press_redraw(G.press);
			if (G.press->flags & ZL_UI_FOCUSABLE) zl_ui_focus(G.press);
			zl_ui_send(G.press, ZL_UI_EV_PRESSED, 0);
		}
	} else if (down && G.down) {
		if (dx || dy) {
			uint32_t dt = G.now - G.move_t;
			G.vx = dx; G.vy = dy;
			if (dt > 40) G.vx = G.vy = 0;
			G.move_t = G.now;
		}
		bool lock = G.press && (G.press->flags & ZL_UI_PRESS_LOCK);
		if (!G.scrolling && G.scroll && !lock) {
			bool hx = G.scroll->flags & ZL_UI_SCROLL_X;
			int dist = hx ? x - G.sx : y - G.sy;
			if (dist > ZL_UI_SCROLL_THRESHOLD || dist < -ZL_UI_SCROLL_THRESHOLD) {
				G.scrolling = true;
				if (G.press) {
					G.press->flags &= ~ZL_UI_PRESSED;
					press_redraw(G.press);
					zl_ui_send(G.press, ZL_UI_EV_PRESS_LOST, 0);
					G.press = NULL;
				}
				dx = hx ? x - G.sx : 0; dy = hx ? 0 : y - G.sy;   /* move by the whole drag so far */
				dx = dx > 0 ? dx - ZL_UI_SCROLL_THRESHOLD : dx < 0 ? dx + ZL_UI_SCROLL_THRESHOLD : 0;
				dy = dy > 0 ? dy - ZL_UI_SCROLL_THRESHOLD : dy < 0 ? dy + ZL_UI_SCROLL_THRESHOLD : 0;
			}
		}
		if (G.scrolling && G.scroll) {
			bool hx = G.scroll->flags & ZL_UI_SCROLL_X;
			scroll_set(G.scroll, G.scroll->scroll_x - (hx ? dx : 0), G.scroll->scroll_y - (hx ? 0 : dy));
		} else if (G.press) {
			bool in = zl_ui_area_in(&G.press->a, x, y);
			if (!lock && in != G.press_inside) {
				G.press_inside = in;
				if (in) G.press->flags |= ZL_UI_PRESSED; else G.press->flags &= ~ZL_UI_PRESSED;
				press_redraw(G.press);
			}
			if (lock || in) zl_ui_send(G.press, ZL_UI_EV_PRESSING, 0);
		}
	} else if (!down && G.down) {
		G.down = false;
		bool swiped = swipe();
		if (G.scrolling && G.scroll) {
			zl_ui_obj *s = G.scroll;
			bool hx = s->flags & ZL_UI_SCROLL_X;
			if (s->flags & ZL_UI_SNAP) snap(s);
			else {
				int v = hx ? G.vx : G.vy;
				if (v > 3 || v < -3) {
					int to = (hx ? s->scroll_x : s->scroll_y) - v * 12;
					zl_ui_scroll_to(s, hx ? (zl_coord)to : s->scroll_x, hx ? s->scroll_y : (zl_coord)to, true);
				}
			}
			G.scrolling = false;
			zl_ui_obj *old = G.scroll; G.scroll = NULL; zl_ui_invalidate(old);
		} else if (G.scroll && (G.scroll->flags & ZL_UI_SNAP)) {
			G.scroll = NULL;
		}
		if (G.press) {
			zl_ui_obj *p = G.press;
			bool in = zl_ui_area_in(&p->a, x, y) || (p->flags & ZL_UI_PRESS_LOCK);
			p->flags &= ~ZL_UI_PRESSED;
			press_redraw(p);
			zl_ui_send(p, ZL_UI_EV_RELEASED, 0);
			if (in && !G.long_sent && !swiped && G.press == p) {
				if (p->flags & ZL_UI_CHECKABLE) {
					p->flags ^= ZL_UI_CHECKED;
					zl_ui_send(p, ZL_UI_EV_VALUE_CHANGED, 0);
				}
				if (G.press == p) zl_ui_send(p, ZL_UI_EV_CLICKED, 0);
				if (G.press == p) many_clicks(p);
			}
			G.press = NULL;
		}
		G.scroll = NULL;
	}
	event_depth--;
	flush_deletes();
	if (G.render_on_input) zl_ui_refresh();
}

/* ================================================================== keys and focus */

void zl_ui_focus_group(zl_ui_obj *o)
{
	G.group = o;
	if (o && G.focus && !in_tree(o, G.focus)) zl_ui_focus(NULL);
}
void zl_ui_hover(zl_coord x, zl_coord y)
{
	zl_ui_obj *h = NULL;
	if (x >= 0 && !G.down && !G.old) {
		if (G.top->child) { h = hit(G.top, x, y); if (h == G.top) h = NULL; }
		if (!h) h = hit(G.scr, x, y);
		while (h && !(h->flags & ZL_UI_CLICKABLE) && !h->looked) h = h->parent;      /* a text in a button is the button */
	}
	if (h == G.hover) return;
	zl_ui_obj *was = G.hover;
	G.px = x; G.py = y;
	event_depth++;
	G.hover = h;
	if (was) { if (was->looked) zl_ui_invalidate(was); zl_ui_send(was, ZL_UI_EV_HOVER_OUT, 0); }
	if (G.hover) { if (G.hover->looked) zl_ui_invalidate(G.hover); zl_ui_send(G.hover, ZL_UI_EV_HOVER_IN, 0); }
	event_depth--;
	flush_deletes();
}
static void up_all(uint8_t code, int32_t param)          /* to the widget between the fingers and all around it */
{
	zl_ui_event e = { code, G.pinch, G.px, G.py, 0, param };
	event_depth++;
	for (zl_ui_obj *p = G.pinch; p && G.pinch; p = p->parent) {
		if (p->cls->event) p->cls->event(p, &e);
		if (p->cb) p->cb(p, &e);
	}
	event_depth--;
	flush_deletes();
}
void zl_ui_touch(const zl_coord *x, const zl_coord *y, int n)
{
	if (n >= 2) {
		float dx = (float)(x[1] - x[0]), dy = (float)(y[1] - y[0]), d = sqrtf(dx * dx + dy * dy), a = atan2f(dy, dx) * 572.957795f;
		if (G.touches != 2) {
			if (G.down) {                                  /* the first finger does not click */
				if (G.press) { zl_ui_obj *p = G.press; G.press = NULL; p->flags &= ~ZL_UI_PRESSED; press_redraw(p); zl_ui_send(p, ZL_UI_EV_PRESS_LOST, 0); }
				G.scroll = NULL; G.scrolling = false; G.hit = NULL; G.down = false;
			}
			G.touches = 2; G.pinch_d = ZMAX(d, 1.f); G.pinch_a = a;
			G.px = (zl_coord)((x[0] + x[1]) / 2); G.py = (zl_coord)((y[0] + y[1]) / 2);
			zl_ui_obj *h = NULL;
			if (G.top->child) { h = hit(G.top, G.px, G.py); if (h == G.top) h = NULL; }
			G.pinch = h ? h : hit(G.scr, G.px, G.py);
			up_all(ZL_UI_EV_PINCH, 0);                         /* 0: they came down */
		} else {
			float t = a - G.pinch_a;
			while (t > 1800) t -= 3600;
			while (t < -1800) t += 3600;
			up_all(ZL_UI_EV_PINCH, (int32_t)(d * 256 / G.pinch_d));
			up_all(ZL_UI_EV_ROTATE, (int32_t)t);
		}
		return;
	}
	if (G.touches == 2) { if (!n) { G.touches = 0; G.pinch = NULL; } return; }     /* one finger left: wait until it is up too */
	if (n) zl_ui_pointer(x[0], y[0], true); else zl_ui_pointer(G.rx, G.ry, false);
}

static void collect(zl_ui_obj *o, zl_ui_obj **list, int *n, int max)
{
	if (o->flags & (ZL_UI_HIDDEN | ZL_UI_DISABLED)) return;
	if (o->cls->touch_only) ;
	else if ((o->flags & (ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE)) && *n < max && o->cls != &zl_ui_obj_class) list[(*n)++] = o;
	else if ((o->flags & ZL_UI_CLICKABLE) && *n < max) list[(*n)++] = o;
	for (zl_ui_obj *c = o->child; c; c = c->next) collect(c, list, n, max);
}

void zl_ui_focus(zl_ui_obj *o)
{
	if (G.focus == o) return;
	if (G.focus) {
		zl_ui_obj *old = G.focus;
		zl_ui_invalidate(old);
		old->flags &= ~ZL_UI_FOCUSED;
		G.focus = NULL;
		zl_ui_send(old, ZL_UI_EV_DEFOCUSED, 0);
	}
	G.focus = o;
	if (o) { o->flags |= ZL_UI_FOCUSED; zl_ui_invalidate(o); zl_ui_send(o, ZL_UI_EV_FOCUSED, 0); }
}
zl_ui_obj *zl_ui_focused(void) { return G.focus; }

void zl_ui_key(uint32_t key)
{
	event_depth++;
	if (key == ZL_UI_KEY_NEXT || key == ZL_UI_KEY_PREV) {
		zl_ui_obj *list[96];
		int n = 0, cur = -1;
		collect(G.top, list, &n, 96);                  /* a popup keeps the focus; a toast has none */
		if (!n) collect(G.group ? G.group : G.scr, list, &n, 96);
		for (int i = 0; i < n; i++) if (list[i] == G.focus) cur = i;
		G.key_nav = true;
		if (n) {
			int nx = cur < 0 ? 0 : (cur + (key == ZL_UI_KEY_NEXT ? 1 : n - 1)) % n;
			zl_ui_focus(list[nx]);
			zl_ui_scroll_into_view(list[nx], true);
		}
	} else if (G.focus) {
		zl_ui_obj *f = G.focus;
		if (key == ZL_UI_KEY_ENTER && (f->flags & ZL_UI_CLICKABLE)) {
			send_key(f, key);
			if (G.focus == f && (f->flags & ZL_UI_CHECKABLE)) { f->flags ^= ZL_UI_CHECKED; zl_ui_invalidate(f); zl_ui_send(f, ZL_UI_EV_VALUE_CHANGED, 0); }
			if (G.focus == f) zl_ui_send(f, ZL_UI_EV_CLICKED, 0);
		} else send_key(f, key);
	}
	event_depth--;
	flush_deletes();
	if (G.render_on_input) zl_ui_refresh();
}

/* ================================================================== timers and animations */

static struct { uint32_t period, last; zl_ui_timer_cb cb; void *user; } timers[ZL_UI_MAX_TIMERS];

int zl_ui_timer_add(uint32_t period, zl_ui_timer_cb cb, void *user)
{
	for (int i = 0; i < ZL_UI_MAX_TIMERS; i++)
		if (!timers[i].cb) { timers[i].period = period; timers[i].last = G.now; timers[i].cb = cb; timers[i].user = user; return i; }
	return -1;
}
void zl_ui_timer_del(int id) { if (id >= 0 && id < ZL_UI_MAX_TIMERS) timers[id].cb = NULL; }

void zl_ui_timer_tick(uint32_t now)
{
	for (int i = 0; i < ZL_UI_MAX_TIMERS; i++)
		if (timers[i].cb && now - timers[i].last >= timers[i].period) { timers[i].last = now; timers[i].cb(timers[i].user); }
}

static struct { zl_ui_obj *o; zl_ui_anim_cb cb; int32_t from, to; uint32_t t0, ms; uint8_t ease, repeat, on; } anims[ZL_UI_MAX_ANIMS];

int zl_ui_anim(zl_ui_obj *o, zl_ui_anim_cb cb, int32_t from, int32_t to, uint32_t ms, uint8_t ease, bool repeat)
{
	zl_ui_anim_stop(o, cb);
	for (int i = 0; i < ZL_UI_MAX_ANIMS; i++)
		if (!anims[i].on) {
			anims[i].o = o; anims[i].cb = cb; anims[i].from = from; anims[i].to = to; anims[i].t0 = G.now;
			anims[i].ms = ms ? ms : 1; anims[i].ease = ease; anims[i].repeat = repeat; anims[i].on = 1;
			cb(o, from);
			return i;
		}
	cb(o, to);                                         /* no slot: jump to the end */
	return -1;
}

void zl_ui_anim_stop(zl_ui_obj *o, zl_ui_anim_cb cb)
{
	for (int i = 0; i < ZL_UI_MAX_ANIMS; i++)
		if (anims[i].on && anims[i].o == o && (!cb || anims[i].cb == cb)) anims[i].on = 0;
}

int32_t zl_ui_ease(uint8_t e, int32_t t)               /* t, result 0..1024 */
{
	switch (e) {
	case ZL_UI_EASE_OUT: { int32_t u = 1024 - t; return 1024 - u * u / 1024 * u / 1024; }
	case ZL_UI_EASE_IN_OUT:
		if (t < 512) return 4 * t * t / 1024 * t / 1024;
		else { int32_t u = 1024 - t; return 1024 - 4 * u * u / 1024 * u / 1024; }
	case ZL_UI_EASE_BOUNCE: {
		int32_t u = 1024 - t, v = 1024 - u * u / 1024 * u / 1024;
		return t > 700 ? v + (int32_t)((1024 - t) * (t - 700) / 1200) : v;
	}
	case ZL_UI_EASE_IN: return t * t / 1024 * t / 1024;
	case ZL_UI_EASE_BACK: { int64_t u = t - 1024; return (int32_t)(1024 + 2766 * u * u * u / 1024 / 1024 / 1024 + 1742 * u * u / 1024 / 1024); }
	default: return e >= ZL_UI_EASE_CURVE && G.curve_fn ? G.curve_fn(e, t) : t;
	}
}

void zl_ui_anim_tick(uint32_t now)
{
	for (int i = 0; i < ZL_UI_MAX_ANIMS; i++) {
		if (!anims[i].on) continue;
		uint32_t el = now - anims[i].t0;
		int32_t t = el >= anims[i].ms ? 1024 : (int32_t)(el * 1024 / anims[i].ms);
		int32_t v = anims[i].from + (int32_t)((int64_t)(anims[i].to - anims[i].from) * zl_ui_ease(anims[i].ease, t) / 1024);
		zl_ui_obj *o = anims[i].o; zl_ui_anim_cb cb = anims[i].cb;
		if (t >= 1024) { if (anims[i].repeat) anims[i].t0 = now; else anims[i].on = 0; }
		cb(o, v);
	}
}

static void anims_timers_reset(void) { memset(anims, 0, sizeof anims); memset(timers, 0, sizeof timers); ndel = 0; event_depth = 0; flushing = false; }

/* ================================================================== several tasks */

static void (*lock_fn)(bool take);
static struct { void (*fn)(void *user); void *user; } jobs[16];
static uint8_t n_jobs;
void zl_ui_set_lock(void (*f)(bool take)) { lock_fn = f; }
void zl_ui_lock(void) { if (lock_fn) lock_fn(true); }
void zl_ui_unlock(void) { if (lock_fn) lock_fn(false); }
bool zl_ui_async(void (*fn)(void *user), void *user)
{
	zl_ui_lock();
	bool ok = fn && n_jobs < 16;
	if (ok) { jobs[n_jobs].fn = fn; jobs[n_jobs++].user = user; }
	zl_ui_unlock();
	return ok;
}
static void run_jobs(void)
{
	for (int n = n_jobs; n > 0 && n_jobs; n--) {            /* what a job adds waits for the next tick */
		void (*fn)(void *user) = jobs[0].fn;
		void *user = jobs[0].user;
		n_jobs--;
		memmove(jobs, jobs + 1, n_jobs * sizeof *jobs);
		fn(user);
	}
}

void zl_ui_tick(uint32_t now)
{
	zl_ui_lock();
	G.now = now;
	event_depth++;
	run_jobs();
	if (G.down && G.press && !G.scrolling && !G.long_sent && now - G.press_t >= ZL_UI_LONG_PRESS_MS) {
		G.long_sent = true; G.repeat_t = now;
		zl_ui_send(G.press, ZL_UI_EV_LONG_PRESSED, 0);
	} else if (G.down && G.press && G.long_sent && G.press_inside && now - G.repeat_t >= ZL_UI_REPEAT_MS) {
		G.repeat_t = now;
		zl_ui_send(G.press, ZL_UI_EV_LONG_REPEAT, 0);
	}
	if (G.old) { if (now - G.sc_t0 >= G.sc_ms) screen_done(); else screen_place(now - G.sc_t0); }
	zl_ui_timer_tick(now);
	zl_ui_anim_tick(now);
	if (G.looks) G.look_fn(NULL, ZL_UI_LOOK_TICK, NULL, NULL);
	event_depth--;
	flush_deletes();
	zl_ui_refresh();
	zl_ui_unlock();
}

/* ================================================================== picture of an object, contexts */

bool zl_ui_snapshot(zl_ui_obj *o, uint8_t fmt, void *px, size_t bytes)
{
	if (G.layout_dirty) zl_ui_layout_all();
	int w = zl_ui_aw(&o->a), h = zl_ui_ah(&o->a);
	size_t n = (size_t)w * (size_t)h * (fmt == ZL_UI_FMT_XRGB8888 ? 4 : 2);
	if (w < 1 || h < 1 || n > bytes || G.in_refresh) return false;
	memset(px, 0, n);
	if (G.ownc && G.ownc_dirty) G.ownc_fn(NULL, ZL_UI_OWNC_AGAIN);
	zl_ui_draw d = { px, fmt, o->a, o->a, 255, NULL, NULL };
	G.in_refresh = true;
	draw_tree(o, &d, &d.buf_a);
	G.in_refresh = false;
	return true;
}

typedef struct { zl_ui_state g; int event_depth, ndel; zl_ui_obj *del[ZL_UI_MAX_DEFERRED]; char timers[sizeof timers], anims[sizeof anims]; } ctx_t;
size_t zl_ui_context_size(void) { return sizeof(ctx_t) + zl_ui_mem_state(NULL, NULL); }
void zl_ui_context(void *save, const void *load)
{
	static zl_ui_state empty;
	if (save) {
		ctx_t *c = save;
		c->g = G; c->event_depth = event_depth; c->ndel = ndel;
		memcpy(c->del, del_later, sizeof del_later); memcpy(c->timers, timers, sizeof timers); memcpy(c->anims, anims, sizeof anims);
		zl_ui_mem_state(c + 1, NULL);
	}
	if (load) {
		const ctx_t *c = load;
		G = c->g; event_depth = c->event_depth; ndel = c->ndel;
		memcpy(del_later, c->del, sizeof del_later); memcpy(timers, c->timers, sizeof timers); memcpy(anims, c->anims, sizeof anims);
		zl_ui_mem_state(NULL, c + 1);
	} else { G = empty; event_depth = ndel = 0; memset(timers, 0, sizeof timers); memset(anims, 0, sizeof anims); }
}
