/* w_fx.c: effects on any widget together with all that is in it: turned, zoomed, blended with what is
 * behind it, cut by a mask, faded at an edge, blurred, or like frosted glass.
 * The widget is drawn once into a picture with see-through pixels (4 bytes for each, kept until something
 * in it changes); the picture is then put on the screen. The memory comes from zl_ui_pic_memory; when
 * there is not enough the widget is drawn as without effects.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_int.h"
#include <math.h>

typedef struct zl_ui_fxs {
	struct zl_ui_fxs *next;
	zl_ui_obj *o;
	int16_t angle, fade; uint16_t zoom;         /* tenths of a degree; 256 = 100 % */
	int8_t px, py; bool pivot;                  /* the point that stays, in % of the widget */
	uint8_t blend, sides, blur, glass;
	const zl_ui_image_dsc *mask;
	uint32_t *pic, *behind;                     /* a, r, g, b (already times a) of the widget; what is behind the glass */
	zl_ui_area pa, ba;                          /* where they are */
	bool pic_ok, behind_ok;
} fx_t;
#define FX ((fx_t *)G.fx)

static fx_t *of(const zl_ui_obj *o) { fx_t *f = FX; while (f && f->o != o) f = f->next; return f; }
static bool turned(const fx_t *f) { return f->angle % 3600 || f->zoom != 256; }
static bool needs_pic(const fx_t *f) { return turned(f) || f->blend || f->mask || f->fade || f->blur; }
static int reach(int r) { return 3 * ZMAX(1, r / 2); }                 /* three soft passes go so far */

/* ---- soft: three times the middle of 2 b + 1 pixels, in both directions */
static void soft_line(uint32_t *p, int n, int step, int b, uint32_t *t)
{
	unsigned s[4] = { 0, 0, 0, 0 }, w = (unsigned)(2 * b + 1), m = (1u << 20) / w;
	for (int i = 0; i < n; i++) t[i] = p[i * step];
	#define AT(i) t[(i) < 0 ? 0 : (i) >= n ? n - 1 : (i)]
	for (int i = -b; i <= b; i++) { uint32_t c = AT(i); for (int k = 0; k < 4; k++) s[k] += c >> (8 * k) & 255; }
	for (int i = 0; i < n; i++) {
		uint32_t v = 0;
		for (int k = 0; k < 4; k++) v |= ((s[k] * m + (1u << 19)) >> 20) << (8 * k);
		p[i * step] = v;
		uint32_t a = AT(i + b + 1), z = AT(i - b);
		for (int k = 0; k < 4; k++) s[k] += (a >> (8 * k) & 255) - (z >> (8 * k) & 255);
	}
	#undef AT
}
static bool soft(uint32_t *p, int w, int h, int r)
{
	int b = ZMAX(1, r / 2);
	uint32_t *t = zl_ui_big_get((size_t)ZMAX(w, h) * 4);
	if (!t) return false;
	for (int k = 0; k < 3; k++) for (int y = 0; y < h; y++) soft_line(p + (size_t)y * w, w, 1, b, t);
	for (int k = 0; k < 3; k++) for (int x = 0; x < w; x++) soft_line(p + x, h, w, b, t);
	zl_ui_big_put(t);
	return true;
}

/* ---- the picture of the widget */
static void drop(fx_t *f, bool all)
{
	f->pic_ok = false; f->behind_ok = false;
	if (all) { zl_ui_big_put(f->pic); zl_ui_big_put(f->behind); f->pic = f->behind = NULL; }
}
/* the area of the widget with its shadow, outline, focus ring and soft edge */
static zl_ui_area around(const fx_t *f, bool flat)
{
	zl_ui_area a = zl_ui_draw_area(f->o);
	int r = f->blur && !flat ? reach(f->blur) : 0;
	return (zl_ui_area){ (zl_coord)(a.x0 - r), (zl_coord)(a.y0 - r), (zl_coord)(a.x1 + r), (zl_coord)(a.y1 + r) };
}
static unsigned mask_at(const fx_t *f, int x, int y)           /* 0 to 255; x, y on the screen */
{
	const zl_ui_area *a = &f->o->a;
	unsigned v = 255;
	int w = zl_ui_aw(a), h = zl_ui_ah(a);
	x -= a->x0; y -= a->y0;
	if (f->mask) {
		if (x < 0 || y < 0 || x >= w || y >= h) return 0;
		uint32_t c = zl_ui_image_pixel(f->mask, x * f->mask->w / w, y * f->mask->h / h);
		v = f->mask->fmt == ZL_UI_IMG_L8 || f->mask->fmt == ZL_UI_IMG_RGB565 || f->mask->fmt == ZL_UI_IMG_RGB888 || f->mask->fmt == ZL_UI_IMG_RGB332 ? ((c >> 16 & 255) * 77 + (c >> 8 & 255) * 151 + (c & 255) * 28) >> 8 : c >> 24;
	}
	if (f->fade > 0) {
		int d[4] = { x, y, w - 1 - x, h - 1 - y };         /* left, top, right, bottom */
		for (int k = 0; k < 4; k++) if (f->sides & 1 << k) { int t = ZCLAMP(d[k], 0, f->fade); v = v * (unsigned)t / (unsigned)f->fade; }
	}
	return v;
}
static bool make_pic(fx_t *f)
{
	zl_ui_area a = around(f, false);
	int w = zl_ui_aw(&a), h = zl_ui_ah(&a);
	size_t n = (size_t)w * (size_t)h;
	if (f->pic_ok && zl_ui_aw(&f->pa) == w && zl_ui_ah(&f->pa) == h) { f->pa = a; return true; }
	drop(f, true);
	if (w < 1 || h < 1) return false;
	uint32_t *p = zl_ui_big_get(n * 4), *q = p ? zl_ui_big_get(n * 4) : NULL;
	if (!q) { zl_ui_big_put(p); return false; }
	/* on black and on white: the difference tells how much one sees through */
	memset(p, 0, n * 4);
	for (size_t i = 0; i < n; i++) q[i] = 0xffffff;
	zl_ui_draw d = { p, ZL_UI_FMT_XRGB8888, a, a, 255, NULL, NULL };
	G.fx_deep++;
	zl_ui_draw_tree(f->o, &d, &a);
	d.buf = q; d.clip = a; d.opa = 255;
	zl_ui_draw_tree(f->o, &d, &a);
	G.fx_deep--;
	for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
		size_t i = (size_t)y * w + x;
		uint32_t b = p[i] & 0xffffff;
		int al = 255 - (int)((q[i] >> 8 & 255) - (b >> 8 & 255));
		unsigned hi = ZMAX(b >> 16, ZMAX(b >> 8 & 255, b & 255));
		p[i] = (uint32_t)ZMAX(ZCLAMP(al, 0, 255), (int)hi) << 24 | b;
	}
	zl_ui_big_put(q);
	if (f->blur) soft(p, w, h, f->blur);
	if (f->mask || f->fade > 0) for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
		uint32_t *c = p + (size_t)y * w + x, v = 0;
		unsigned m = *c ? mask_at(f, a.x0 + x, a.y0 + y) : 255;
		if (m == 255) continue;
		for (int k = 0; k < 32; k += 8) v |= ((*c >> k & 255) * m / 255) << k;
		*c = v;
	}
	f->pic = p; f->pa = a; f->pic_ok = true;
	return true;
}

/* ---- on the screen */
static zl_color blend(uint8_t how, zl_color d, zl_color s)
{
	zl_color o = 0;
	for (int k = 0; k < 24; k += 8) {
		int a = d >> k & 255, b = s >> k & 255, v;
		switch (how) {
		case ZL_UI_BLEND_ADD: v = ZMIN(255, a + b); break;
		case ZL_UI_BLEND_SUBTRACT: v = ZMAX(0, a - b); break;
		case ZL_UI_BLEND_MULTIPLY: v = a * b / 255; break;
		case ZL_UI_BLEND_SCREEN: v = 255 - (255 - a) * (255 - b) / 255; break;
		case ZL_UI_BLEND_DARKEN: v = ZMIN(a, b); break;
		case ZL_UI_BLEND_LIGHTEN: v = ZMAX(a, b); break;
		case ZL_UI_BLEND_DIFFERENCE: v = a > b ? a - b : b - a; break;
		default: v = b;
		}
		o |= (zl_color)v << k;
	}
	return o;
}
static zl_color under(const zl_ui_draw *d, int x, int y)
{
	size_t i = (size_t)(y - d->buf_a.y0) * (size_t)(d->buf_a.x1 - d->buf_a.x0) + (size_t)(x - d->buf_a.x0);
	if (d->fmt == ZL_UI_FMT_XRGB8888) return ((const uint32_t *)d->buf)[i] & 0xffffff;
	unsigned v = ((const uint16_t *)d->buf)[i];
	if (d->fmt == ZL_UI_FMT_RGB565_SWAP) v = (v >> 8 | v << 8) & 0xffff;
	unsigned r = v >> 11, g = v >> 5 & 63, b = v & 31;
	return (r << 3 | r >> 2) << 16 | (g << 2 | g >> 4) << 8 | (b << 3 | b >> 2);
}
static void dot(zl_ui_draw *d, int x, int y, uint32_t c, uint8_t how)      /* c: times its alpha */
{
	unsigned a = c >> 24;
	if (a < 2) return;
	zl_color s = a > 253 ? c & 0xffffff : ZMIN(255u, (c >> 16 & 255) * 255 / a) << 16 | ZMIN(255u, (c >> 8 & 255) * 255 / a) << 8 | ZMIN(255u, (c & 255) * 255 / a);
	bool full = d->gpu && d->gpu->full;
	if (how && !full) s = blend(how, under(d, x, y), s);
	if (full) zl_ui_draw_px(d, x, y, s, (uint8_t)a); else zl_ui_blend_px(d, x, y, s, a);
}

typedef struct { float px, py, co, si, z; } turn_t;
static turn_t turn_of(const fx_t *f)
{
	const zl_ui_area *a = &f->o->a;
	float r = (float)f->angle * 0.001745329252f;
	turn_t t = { a->x0 + zl_ui_aw(a) * (f->pivot ? f->px : 50) * .01f, a->y0 + zl_ui_ah(a) * (f->pivot ? f->py : 50) * .01f, cosf(r), sinf(r), ZMAX(1, f->zoom) / 256.f };
	return t;
}
/* the box around the turned area */
static zl_ui_area box_of(const fx_t *f)
{
	zl_ui_area a = around(f, false);
	if (!turned(f)) return a;
	turn_t t = turn_of(f);
	float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
	for (int i = 0; i < 4; i++) {
		float x = (i & 1 ? a.x1 : a.x0) - t.px, y = (i & 2 ? a.y1 : a.y0) - t.py, u = t.px + (x * t.co - y * t.si) * t.z, v = t.py + (x * t.si + y * t.co) * t.z;
		x0 = ZMIN(x0, u); x1 = ZMAX(x1, u); y0 = ZMIN(y0, v); y1 = ZMAX(y1, v);
	}
	#define LIM(v) (zl_coord)ZCLAMP(v, -30000.f, 30000.f)
	return (zl_ui_area){ LIM(floorf(x0) - 1), LIM(floorf(y0) - 1), LIM(ceilf(x1) + 1), LIM(ceilf(y1) + 1) };
	#undef LIM
}

static void put_pic(const fx_t *f, zl_ui_draw *d, const zl_ui_area *cl)
{
	int w = zl_ui_aw(&f->pa), h = zl_ui_ah(&f->pa);
	uint8_t how = G.fx_deep ? 0 : f->blend;
	if (!turned(f)) {
		for (int y = cl->y0; y < cl->y1; y++) for (int x = cl->x0; x < cl->x1; x++) dot(d, x, y, f->pic[(size_t)(y - f->pa.y0) * w + (x - f->pa.x0)], how);
		return;
	}
	turn_t t = turn_of(f);
	int ux = (int)(t.co / t.z * 65536), uy = (int)(-t.si / t.z * 65536);
	for (int y = cl->y0; y < cl->y1; y++) {
		float x = cl->x0 + .5f - t.px, yy = y + .5f - t.py;
		int32_t u = (int32_t)(((x * t.co + yy * t.si) / t.z + t.px - f->pa.x0 - .5f) * 65536), v = (int32_t)(((-x * t.si + yy * t.co) / t.z + t.py - f->pa.y0 - .5f) * 65536);
		for (int xx = cl->x0; xx < cl->x1; xx++, u += ux, v += uy) {
			int iu = u >> 16, iv = v >> 16;
			if (iu < -1 || iv < -1 || iu >= w || iv >= h) continue;
			unsigned fu = u >> 8 & 255, fv = v >> 8 & 255, k[4] = { (256 - fu) * (256 - fv), fu * (256 - fv), (256 - fu) * fv, fu * fv }, s[4] = { 0, 0, 0, 0 };
			for (int i = 0; i < 4; i++) {
				int X = iu + (i & 1), Y = iv + (i >> 1);
				if (!k[i] || X < 0 || Y < 0 || X >= w || Y >= h) continue;
				uint32_t c = f->pic[(size_t)Y * w + X];
				for (int q = 0; q < 4; q++) s[q] += (c >> (8 * q) & 255) * k[i];
			}
			dot(d, xx, y, (s[3] + 32768) >> 16 << 24 | (s[2] + 32768) >> 16 << 16 | (s[1] + 32768) >> 16 << 8 | (s[0] + 32768) >> 16, how);
		}
	}
}

/* what is behind the glass, soft; then only in the shape of the widget */
static void put_glass(fx_t *f, zl_ui_draw *d, const zl_ui_area *clip)
{
	zl_ui_obj *o = f->o, *root = o;
	zl_ui_area a = o->a, cl;
	if (G.fx_deep || (d->gpu && d->gpu->full) || !zl_ui_area_clip(&cl, &a, clip)) return;
	int r = reach(f->glass), w = zl_ui_aw(&a) + 2 * r, h = zl_ui_ah(&a) + 2 * r;
	zl_ui_area b = { (zl_coord)(a.x0 - r), (zl_coord)(a.y0 - r), (zl_coord)(a.x1 + r), (zl_coord)(a.y1 + r) };
	if (!f->behind_ok || memcmp(&b, &f->ba, sizeof b)) {
		zl_ui_big_put(f->behind);
		size_t n = (size_t)w * (size_t)h;
		f->behind_ok = false; f->behind = zl_ui_big_get(n * 4);
		if (!f->behind) return;
		memset(f->behind, 0, n * 4);
		while (root->parent) root = root->parent;
		zl_ui_draw q = { f->behind, ZL_UI_FMT_XRGB8888, b, b, 255, NULL, NULL };
		G.fx_deep++; G.fx_stop = o; G.fx_stopped = false;
		if (root != G.scr) zl_ui_draw_tree(G.scr, &q, &b);
		if (!G.fx_stopped) { q.clip = b; q.opa = 255; zl_ui_draw_tree(root, &q, &b); }
		G.fx_stop = NULL; G.fx_stopped = false; G.fx_deep--;
		/* outside of the screen: the colour of its edge, not black */
		int sx0 = ZMAX(0, -b.x0), sx1 = ZMIN(w, G.disp->w - b.x0), sy0 = ZMAX(0, -b.y0), sy1 = ZMIN(h, G.disp->h - b.y0);
		if (sx1 > sx0 && sy1 > sy0) for (int y = 0; y < h; y++) for (int x = 0; x < w; x++)
			if (x < sx0 || x >= sx1 || y < sy0 || y >= sy1) f->behind[(size_t)y * w + x] = f->behind[(size_t)ZCLAMP(y, sy0, sy1 - 1) * w + ZCLAMP(x, sx0, sx1 - 1)];
		soft(f->behind, w, h, f->glass);
		f->ba = b; f->behind_ok = true;
	}
	int rad = o->looked ? G.look_fn(o, ZL_UI_LOOK_RADIUS, NULL, NULL) : o->st.radius, m = ZMIN(zl_ui_aw(&a), zl_ui_ah(&a)) / 2;
	rad = rad == ZL_UI_RADIUS_FULL ? m : ZCLAMP(rad, 0, m);
	for (int y = cl.y0; y < cl.y1; y++) for (int x = cl.x0; x < cl.x1; x++) {
		unsigned c = 255;
		int ex = ZMAX(a.x0 + rad - x - 1, x - (a.x1 - rad)), ey = ZMAX(a.y0 + rad - y - 1, y - (a.y1 - rad));
		if (ex >= 0 && ey >= 0) { float e = rad + .5f - sqrtf((ex + .5f) * (ex + .5f) + (ey + .5f) * (ey + .5f)); if (e <= 0) continue; if (e < 1) c = (unsigned)(e * 255); }
		zl_ui_blend_px(d, x, y, f->behind[(size_t)(y - b.y0) * w + (x - b.x0)] & 0xffffff, c);
	}
}

/* ---- called by the core */
static int hook(zl_ui_obj *o, int what, zl_ui_draw *d, zl_ui_area *a)
{
	if (what == ZL_UI_FX_DIRTY) {               /* before a redraw: glass over something that changes is drawn again too */
		for (int k = 0; k < 2; k++) for (fx_t *f = FX; f; f = f->next) {
			if (!f->glass || !zl_ui_on_show(f->o)) continue;
			int r = reach(f->glass);
			zl_ui_area b = { (zl_coord)(f->o->a.x0 - r), (zl_coord)(f->o->a.y0 - r), (zl_coord)(f->o->a.x1 + r), (zl_coord)(f->o->a.y1 + r) }, x;
			for (int i = 0; i < G.ndirty; i++) if (zl_ui_area_clip(&x, &b, &G.dirty[i])) { f->behind_ok = false; zl_ui_invalidate_area(&f->o->a); break; }
		}
		return 0;
	}
	fx_t *f = of(o);
	if (!f) return 0;
	switch (what) {
	case ZL_UI_FX_GONE:
		for (fx_t **p = (fx_t **)&G.fx; *p; p = &(*p)->next) if (*p == f) { *p = f->next; break; }
		drop(f, true); zl_ui_free(f);
		return 0;
	case ZL_UI_FX_CHANGED: f->pic_ok = false; return 0;
	case ZL_UI_FX_AREA: *a = box_of(f); return 0;
	case ZL_UI_FX_POINT:                        /* a finger on the turned widget: where that is when it is straight */
		if (turned(f)) {
			turn_t t = turn_of(f);
			float x = a->x0 + .5f - t.px, y = a->y0 + .5f - t.py;
			a->x0 = (zl_coord)floorf((x * t.co + y * t.si) / t.z + t.px); a->y0 = (zl_coord)floorf((-x * t.si + y * t.co) / t.z + t.py);
		}
		return 0;
	case ZL_UI_FX_DRAW: {                       /* 1 = done */
		zl_ui_area b, cl;
		if (f->glass && !needs_pic(f)) put_glass(f, d, a);
		if (!needs_pic(f)) return 0;
		b = box_of(f);
		if (!zl_ui_area_clip(&cl, &b, a)) return 1;
		o->fxed = 0;
		bool ok = make_pic(f);
		o->fxed = 1;
		if (!ok) return 0;
		zl_ui_area keep = d->clip;
		d->clip = cl; put_pic(f, d, &cl); d->clip = keep;
		return 1;
	}
	}
	return 0;
}

static fx_t *get(zl_ui_obj *o)
{
	if (!o) return NULL;
	fx_t *f = o->fxed ? of(o) : NULL;
	if (!f) {
		if (!(f = zl_ui_alloc(sizeof *f))) return NULL;
		memset(f, 0, sizeof *f);
		f->o = o; f->zoom = 256; f->next = FX;
		G.fx = f; G.fx_fn = hook; o->fxed = 1;
	}
	return f;
}
/* what is on the screen now and what comes: both are drawn again. again: the picture itself changes */
#define SET(cond, again, ...) do { fx_t *f = get(o); if (!f || !(cond)) return; bool ok = f->pic_ok; zl_ui_invalidate(o); __VA_ARGS__; zl_ui_invalidate(o); f->pic_ok = ok && !(again); } while (0)

void zl_ui_fx_turn(zl_ui_obj *o, int32_t angle) { SET(f->angle != (int16_t)(angle % 3600), false, f->angle = (int16_t)(angle % 3600)); }
void zl_ui_fx_zoom(zl_ui_obj *o, int32_t zoom) { zoom = ZCLAMP(zoom, 1, 4096); SET(f->zoom != zoom, false, f->zoom = (uint16_t)zoom); }
void zl_ui_fx_pivot(zl_ui_obj *o, int x, int y) { SET(true, false, f->px = (int8_t)ZCLAMP(x, -100, 127); f->py = (int8_t)ZCLAMP(y, -100, 127); f->pivot = true); }
void zl_ui_fx_blend(zl_ui_obj *o, uint8_t mode) { SET(f->blend != mode, false, f->blend = mode); }
void zl_ui_fx_mask(zl_ui_obj *o, const zl_ui_image_dsc *img) { SET(f->mask != img, true, f->mask = img && img->w && img->h ? img : NULL); }
void zl_ui_fx_fade(zl_ui_obj *o, uint8_t sides, int px) { SET(true, true, f->sides = sides; f->fade = (int16_t)ZCLAMP(px, 0, 4000)); }
void zl_ui_fx_blur(zl_ui_obj *o, int32_t px) { px = ZCLAMP(px, 0, 60); SET(f->blur != px, true, f->blur = (uint8_t)px); }
void zl_ui_fx_glass(zl_ui_obj *o, int32_t px) { px = ZCLAMP(px, 0, 60); SET(f->glass != px, false, f->glass = (uint8_t)px; f->behind_ok = false); }
void zl_ui_fx_clear(zl_ui_obj *o)
{
	if (!o || !o->fxed) return;
	zl_ui_invalidate(o);
	hook(o, ZL_UI_FX_GONE, NULL, NULL);
	o->fxed = 0;
	zl_ui_invalidate(o);
}
