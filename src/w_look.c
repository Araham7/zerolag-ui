/* w_look.c: how one widget looks, for each of its states: colour, gradient or picture behind
 * it, shadow, outline, border sides, corners, text colour, opacity, with a soft change from
 * one state to the next. Part of zerolag-ui. (c) 2026 Araham Abeddin
 *
 * A widget without a look of its own costs nothing: the looks are nodes of a list, and the
 * core only asks here when the widget has the "looked" bit. */
#include "zl_ui_int.h"

enum { HAS_FILL = 1, HAS_IMAGE = 2, HAS_SHADOW = 4, HAS_OUTLINE = 8, HAS_BORDER = 16, HAS_RADIUS = 32, HAS_TEXT = 64, HAS_OPA = 128 };
typedef struct {
	uint8_t has, radius, opa, sh_size, sh_opa, out_w, out_gap, bd_w, bd_sides, tile;
	int8_t sh_x, sh_y;
	zl_color sh_color, out_color, bd_color, text;
	const zl_ui_image_dsc *img;
	zl_ui_gradient g;                          /* stops 1 = one colour */
} look_t;
typedef struct zl_ui_looks {
	struct zl_ui_looks *next;
	zl_ui_obj *o;
	struct zl_ui_looks *base;                  /* its style */
	look_t *l[ZL_UI_STATES];
	uint16_t ms, ext;
	uint8_t from, to; bool run;                /* states (bits) and the change between them */
	uint32_t t0;
} looks_t;

static looks_t *find(const zl_ui_obj *o) { for (looks_t *n = G.looks; n; n = n->next) if (n->o == o) return n; return NULL; }

static uint8_t state_of(const zl_ui_obj *o)
{
	return (uint8_t)((o->flags & ZL_UI_CHECKED ? 1 << ZL_UI_STATE_CHECKED : 0) | (o->flags & ZL_UI_FOCUSED ? 1 << ZL_UI_STATE_FOCUSED : 0) |
		(o->flags & ZL_UI_PRESSED ? 1 << ZL_UI_STATE_PRESSED : 0) | (o->flags & ZL_UI_DISABLED ? 1 << ZL_UI_STATE_DISABLED : 0) | (G.hover == o ? 1 << ZL_UI_STATE_HOVER : 0));
}

/* the look in a state: normal, then what checked, focused, pressed, disabled change */
static void merge(const looks_t *n, uint8_t st, look_t *r)
{
	const zl_ui_obj *o = n->o;
	memset(r, 0, sizeof *r);
	r->radius = o->st.radius; r->opa = 255; r->text = o->st.text;
	r->sh_size = o->st.shadow; r->sh_opa = 70; r->sh_y = (int8_t)(o->st.shadow / 3); r->sh_color = G.theme.shadow;
	r->bd_w = o->st.border_w; r->bd_color = o->st.border; r->bd_sides = ZL_UI_SIDE_ALL;
	const looks_t *from[2] = { n->base, n };
	bool own_press = false;
	for (int k = 0; k < 2; k++) if (from[k] && from[k]->l[ZL_UI_STATE_PRESSED] && from[k]->l[ZL_UI_STATE_PRESSED]->has & (HAS_FILL | HAS_IMAGE)) own_press = true;
	static const uint8_t ORDER[ZL_UI_STATES] = { ZL_UI_STATE_NORMAL, ZL_UI_STATE_CHECKED, ZL_UI_STATE_HOVER, ZL_UI_STATE_FOCUSED, ZL_UI_STATE_PRESSED, ZL_UI_STATE_DISABLED };
	for (int i = 0; i < 2 * ZL_UI_STATES; i++) {                /* in each state first the style, then its own */
		int s = ORDER[i / 2];
		const look_t *l = from[i & 1] ? from[i & 1]->l[s] : NULL;
		if (!l || (s && !(st >> s & 1))) continue;
		if (l->has & HAS_FILL) { r->g = l->g; if (!(l->has & HAS_IMAGE)) { r->img = NULL; } }
		if (l->has & HAS_IMAGE) { r->img = l->img; r->tile = l->tile; }
		if (l->has & HAS_SHADOW) { r->sh_size = l->sh_size; r->sh_opa = l->sh_opa; r->sh_x = l->sh_x; r->sh_y = l->sh_y; r->sh_color = l->sh_color; }
		if (l->has & HAS_OUTLINE) { r->out_w = l->out_w; r->out_gap = l->out_gap; r->out_color = l->out_color; }
		if (l->has & HAS_BORDER) { r->bd_w = l->bd_w; r->bd_sides = l->bd_sides; r->bd_color = l->bd_color; }
		if (l->has & HAS_RADIUS) r->radius = l->radius;
		if (l->has & HAS_TEXT) r->text = l->text;
		if (l->has & HAS_OPA) r->opa = l->opa;
		r->has |= l->has;
	}
	if ((st >> ZL_UI_STATE_PRESSED & 1) && !own_press && !(o->flags & ZL_UI_NO_PRESS_STYLE))
		for (int i = 0; i < r->g.stops; i++) r->g.color[i] = G.theme.dark ? zl_ui_lighten(r->g.color[i], 40) : zl_ui_darken(r->g.color[i], 40);
}

static int mixi(int a, int b, int t) { return a + (b - a) * t / 255; }

static void fill(zl_ui_obj *o, zl_ui_draw *d, const look_t *l, uint8_t opa)
{
	int r = l->radius == ZL_UI_RADIUS_FULL ? 10000 : l->radius;
	if (l->g.stops == 1) zl_ui_draw_rect(d, &o->a, l->g.color[0], opa, r);
	else if (l->g.stops) zl_ui_draw_gradient(d, &o->a, &l->g, opa, r);
	else if (o->st.bg_opa) {                       /* the widget's own */
		if (o->st.grad) zl_ui_draw_rect_grad(d, &o->a, o->st.bg, o->st.bg2, zl_ui_opa_mul(opa, o->st.bg_opa), r);
		else zl_ui_draw_rect(d, &o->a, o->st.bg, zl_ui_opa_mul(opa, o->st.bg_opa), r);
	}
	if (l->img) {
		zl_ui_area save = d->clip;
		int w = l->img->w, h = l->img->h;
		if (zl_ui_area_clip(&d->clip, &d->clip, &o->a) && w && h) {
			if (l->tile) {
				for (int y = o->a.y0; y < d->clip.y1; y += h) if (y + h > d->clip.y0)
					for (int x = o->a.x0; x < d->clip.x1; x += w) if (x + w > d->clip.x0) zl_ui_draw_image(d, x, y, l->img, G.theme.text, opa);
			} else zl_ui_draw_image(d, o->a.x0 + (zl_ui_aw(&o->a) - w) / 2, o->a.y0 + (zl_ui_ah(&o->a) - h) / 2, l->img, G.theme.text, opa);
		}
		d->clip = save;
	}
}

static void draw(zl_ui_obj *o, zl_ui_draw *d, zl_color *text)
{
	looks_t *n = find(o);
	uint8_t st = state_of(o);
	if (!n) return;
	if (st != n->to) {
		if (n->ms) {
			uint32_t el = n->run ? G.now - n->t0 : n->ms;
			n->t0 = st == n->from && el < n->ms ? G.now - (n->ms - el) : G.now;       /* back again halfway: from where it is */
			n->from = n->to; n->run = true;
		}
		n->to = st;
	}
	int t = 255;
	if (n->run) { uint32_t el = G.now - n->t0; t = el >= n->ms ? 255 : (int)(el * 255 / n->ms); }
	look_t a, b;
	merge(n, n->to, &b);
	if (t < 255) {
		merge(n, n->from, &a);
		look_t m = b;
#define I(f) m.f = (uint8_t)mixi(a.f, b.f, t)
#define C(f, wa, wb) m.f = !(wa) ? b.f : !(wb) ? a.f : zl_ui_mix(a.f, b.f, (uint8_t)t)
		if (a.radius != ZL_UI_RADIUS_FULL && b.radius != ZL_UI_RADIUS_FULL) I(radius);
		I(opa); I(sh_size); I(sh_opa); I(out_w); I(out_gap); I(bd_w);
		m.sh_x = (int8_t)mixi(a.sh_x, b.sh_x, t); m.sh_y = (int8_t)mixi(a.sh_y, b.sh_y, t);
		C(sh_color, a.sh_size, b.sh_size); C(out_color, a.out_w, b.out_w); C(bd_color, a.bd_w, b.bd_w); m.text = zl_ui_mix(a.text, b.text, (uint8_t)t);
#undef I
#undef C
		b.radius = a.radius = m.radius;
		look_t f = b; b = m; b.g = f.g; b.img = f.img;
	}
	int r = b.radius == ZL_UI_RADIUS_FULL ? 10000 : b.radius;
	d->opa = zl_ui_opa_mul(d->opa, b.opa);
	if (b.sh_size || (b.has & HAS_SHADOW && b.sh_opa)) zl_ui_draw_shadow_at(d, &o->a, b.sh_color, b.sh_opa, r, ZMAX(1, b.sh_size), b.sh_x, b.sh_y);
	if (b.out_w) {
		int e = b.out_w + b.out_gap;
		zl_ui_area f = { (zl_coord)(o->a.x0 - e), (zl_coord)(o->a.y0 - e), (zl_coord)(o->a.x1 + e), (zl_coord)(o->a.y1 + e) };
		zl_ui_draw_border(d, &f, b.out_color, 255, r ? r + e : 0, b.out_w);
	}
	if (t < 255) { fill(o, d, &a, 255); fill(o, d, &b, (uint8_t)t); } else fill(o, d, &b, 255);
	if (b.bd_w && b.bd_sides == ZL_UI_SIDE_ALL) zl_ui_draw_border(d, &o->a, b.bd_color, 255, r, b.bd_w);
	else if (b.bd_w) {
		int w = b.bd_w, k = ZMAX(w, ZMIN(r, ZMIN(zl_ui_aw(&o->a), zl_ui_ah(&o->a)) / 2));   /* a side with its part of the round corners */
		const zl_ui_area *q = &o->a;
		zl_ui_area s[4] = { { q->x0, (zl_coord)(q->y0 + (b.bd_sides & ZL_UI_SIDE_TOP ? 0 : k)), (zl_coord)(q->x0 + w), (zl_coord)(q->y1 - (b.bd_sides & ZL_UI_SIDE_BOTTOM ? 0 : k)) },
			{ q->x0, q->y0, q->x1, (zl_coord)(q->y0 + w) }, { (zl_coord)(q->x1 - w), q->y0, q->x1, q->y1 }, { q->x0, (zl_coord)(q->y1 - w), q->x1, q->y1 } };
		s[0].y0 = q->y0; s[0].y1 = q->y1;
		for (int i = 0; i < 4; i++) if (b.bd_sides >> i & 1) {
			zl_ui_area save = d->clip, c = s[i];
			if (r) { if (i == 0) c.x1 = (zl_coord)(q->x0 + k); if (i == 1) c.y1 = (zl_coord)(q->y0 + k); if (i == 2) c.x0 = (zl_coord)(q->x1 - k); if (i == 3) c.y0 = (zl_coord)(q->y1 - k); }
			if (zl_ui_area_clip(&d->clip, &d->clip, &c)) zl_ui_draw_border(d, &o->a, b.bd_color, 255, r, w);
			d->clip = save;
			if (!r) continue;
		}
	}
	*text = b.text;
}

static int ext_of(const looks_t *n)
{
	int e = n->o->st.shadow + n->o->st.shadow / 3;
	if (n->base) e = ZMAX(e, ext_of(n->base));
	for (int s = 0; s < ZL_UI_STATES; s++) if (n->l[s]) {
		const look_t *l = n->l[s];
		int x = l->sh_x < 0 ? -l->sh_x : l->sh_x, y = l->sh_y < 0 ? -l->sh_y : l->sh_y;
		if (l->has & HAS_SHADOW) e = ZMAX(e, ZMAX(1, l->sh_size) + ZMAX(x, y));
		if (l->has & HAS_OUTLINE) e = ZMAX(e, l->out_w + l->out_gap);
	}
	return e;
}

static int hook(zl_ui_obj *o, int what, zl_ui_draw *d, zl_color *text)
{
	if (what == ZL_UI_LOOK_RADIUS) { looks_t *n = find(o); look_t r; if (!n) return o->st.radius; merge(n, state_of(o), &r); return r.radius; }
	if (what == ZL_UI_LOOK_DRAW) { draw(o, d, text); return 0; }
	if (what == ZL_UI_LOOK_EXT) { looks_t *n = find(o); return n ? n->ext : 0; }
	if (what == ZL_UI_LOOK_TICK) {
		for (looks_t *n = G.looks; n; n = n->next) if (n->run) { if (G.now - n->t0 >= n->ms) n->run = false; zl_ui_invalidate(n->o); }
		return 0;
	}
	for (looks_t **p = &G.looks; *p; p = &(*p)->next) if ((*p)->o == o) {        /* gone */
		looks_t *n = *p; *p = n->next;
		for (looks_t *u = G.looks; u; u = u->next) if (u->base == n) { zl_ui_invalidate(u->o); u->base = NULL; u->ext = (uint16_t)ext_of(u); zl_ui_invalidate(u->o); }
		for (int s = 0; s < ZL_UI_STATES; s++) zl_ui_free(n->l[s]);
		zl_ui_free(n); o->looked = 0;
		break;
	}
	return 0;
}

static looks_t *node(zl_ui_obj *o)
{
	looks_t *n = o->looked ? find(o) : NULL;
	if (n || !(n = zl_ui_alloc(sizeof *n))) return n;
	memset(n, 0, sizeof *n);
	n->o = o; n->next = G.looks; n->to = state_of(o);
	G.looks = n; G.look_fn = hook; o->looked = 1;
	return n;
}
static look_t *at(zl_ui_obj *o, uint8_t state, uint8_t has)
{
	looks_t *n = o && state < ZL_UI_STATES ? node(o) : NULL;
	if (!n) return NULL;
	if (!n->l[state]) { if (!(n->l[state] = zl_ui_alloc(sizeof(look_t)))) return NULL; memset(n->l[state], 0, sizeof(look_t)); }
	zl_ui_invalidate(o);
	n->l[state]->has |= has;
	return n->l[state];
}
static void done(zl_ui_obj *o)
{
	looks_t *n = find(o);
	if (n) n->ext = (uint16_t)ext_of(n);
	zl_ui_invalidate(o);
	if (n) for (looks_t *u = G.looks; u; u = u->next) if (u->base == n) { zl_ui_invalidate(u->o); u->ext = (uint16_t)ext_of(u); u->ms = u->ms ? u->ms : n->ms; zl_ui_invalidate(u->o); }
}

void zl_ui_look_fill(zl_ui_obj *o, uint8_t state, zl_color c) { look_t *l = at(o, state, HAS_FILL); if (l) { l->g.stops = 1; l->g.color[0] = c; done(o); } }
void zl_ui_look_gradient(zl_ui_obj *o, uint8_t state, const zl_ui_gradient *g) { look_t *l = at(o, state, HAS_FILL); if (l) { l->g = *g; if (l->g.stops > ZL_UI_STOPS) l->g.stops = ZL_UI_STOPS; done(o); } }
void zl_ui_look_image(zl_ui_obj *o, uint8_t state, const zl_ui_image_dsc *img, bool tile) { look_t *l = at(o, state, HAS_IMAGE); if (l) { l->img = img; l->tile = tile; done(o); } }
void zl_ui_look_shadow(zl_ui_obj *o, uint8_t state, zl_color c, uint8_t opa, uint8_t size, int8_t dx, int8_t dy)
{ look_t *l = at(o, state, HAS_SHADOW); if (l) { l->sh_color = c; l->sh_opa = opa; l->sh_size = size; l->sh_x = dx; l->sh_y = dy; done(o); } }
void zl_ui_look_outline(zl_ui_obj *o, uint8_t state, zl_color c, uint8_t width, uint8_t gap) { look_t *l = at(o, state, HAS_OUTLINE); if (l) { l->out_color = c; l->out_w = width; l->out_gap = gap; done(o); } }
void zl_ui_look_border(zl_ui_obj *o, uint8_t state, zl_color c, uint8_t width, uint8_t sides) { look_t *l = at(o, state, HAS_BORDER); if (l) { l->bd_color = c; l->bd_w = width; l->bd_sides = sides & ZL_UI_SIDE_ALL; done(o); } }
void zl_ui_look_radius(zl_ui_obj *o, uint8_t state, uint8_t r) { look_t *l = at(o, state, HAS_RADIUS); if (l) { l->radius = r; done(o); } }
void zl_ui_look_text(zl_ui_obj *o, uint8_t state, zl_color c) { look_t *l = at(o, state, HAS_TEXT); if (l) { l->text = c; done(o); } }
void zl_ui_look_opa(zl_ui_obj *o, uint8_t state, uint8_t opa) { look_t *l = at(o, state, HAS_OPA); if (l) { l->opa = opa; done(o); } }
void zl_ui_look_transition(zl_ui_obj *o, uint16_t ms) { looks_t *n = o ? node(o) : NULL; if (n) n->ms = ms; }
void zl_ui_look_clear(zl_ui_obj *o) { if (o && o->looked) { zl_ui_invalidate(o); hook(o, ZL_UI_LOOK_GONE, NULL, NULL); } }

/* a style is an object that is on no screen */
zl_ui_obj *zl_ui_style_create(void)
{
	zl_ui_obj *o = zl_ui_obj_make(&zl_ui_obj_class, NULL);
	if (o && !node(o)) { zl_ui_free(o); return NULL; }
	return o;
}
void zl_ui_add_style(zl_ui_obj *o, zl_ui_obj *style)
{
	looks_t *n = o && (style || o->looked) ? node(o) : NULL, *s = style ? find(style) : NULL;
	if (!n || n == s) return;
	zl_ui_invalidate(o);
	n->base = s;
	if (s && !n->ms) n->ms = s->ms;
	done(o);
}
