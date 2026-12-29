/* w_paint.c: a sheet to draw on with the finger, with a tool bar of its own.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin
 *
 * The drawing is in memory of yours (RGB565, w x h x 2 bytes); a second one of the same size
 * makes undo possible. Strokes go into it with zerolag-ui's own drawing functions. */
#include "zl_ui_int.h"

#include <math.h>

typedef struct {
	zl_ui_obj o;
	uint16_t *px, *old;
	zl_ui_image_dsc img;
	int16_t x0, y0, x1, y1, key;                    /* this stroke; the key of the bar under the finger, -1 */
	zl_color color, back;
	uint8_t tool, size, bar, down, can_undo;
	uint32_t rnd;
} paint_t;
#define P(o) ((paint_t *)(o))
static uint16_t to565(zl_color c) { return (uint16_t)((c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x001F)); }

static const zl_color COLORS[10] = { 0x111111, 0x7a7a7a, 0xffffff, 0xe02424, 0xff8a1f, 0xffd400, 0x22a84a, 0x1e88e5, 0x7c3aed, 0x8b5a2b };
enum { K_SIZE = ZL_UI_PAINT_TOOLS, K_UNDO, K_CLEAR, KEYS };

static int key_h(void) { return G.theme.touch * 7 / 8; }
static int bar_h(const zl_ui_obj *o) { return P(o)->bar ? 2 * key_h() : 0; }
static void sheet(const zl_ui_obj *o, zl_ui_area *a)
{
	zl_ui_area in;
	zl_ui_inner(o, &in);
	int h = zl_ui_ah(&in) - bar_h(o);
	int x = in.x0 + (zl_ui_aw(&in) - P(o)->img.w) / 2, y = in.y0 + (h - P(o)->img.h) / 2;
	*a = (zl_ui_area){ (zl_coord)ZMAX(x, in.x0), (zl_coord)ZMAX(y, in.y0), (zl_coord)ZMIN(ZMAX(x, in.x0) + P(o)->img.w, in.x1), (zl_coord)ZMIN(ZMAX(y, in.y0) + P(o)->img.h, in.y0 + h) };
}
/* key i of the upper row, or color i of the lower row */
static void key_area(const zl_ui_obj *o, int row, int i, int n, zl_ui_area *a)
{
	zl_ui_area in;
	zl_ui_inner(o, &in);
	int w = zl_ui_aw(&in), y = in.y1 - bar_h(o) + row * key_h();
	*a = (zl_ui_area){ (zl_coord)(in.x0 + w * i / n), (zl_coord)y, (zl_coord)(in.x0 + w * (i + 1) / n), (zl_coord)(y + key_h()) };
}

/* ---- into the picture, or on the screen for what is not put down yet (dx, dy: where the sheet is) */
static void ellipse(zl_ui_draw *d, int x0, int y0, int x1, int y1, int w, zl_color c)
{
	float cx = (float)(x0 + x1) / 2, cy = (float)(y0 + y1) / 2, rx = (float)(x1 - x0) / 2, ry = (float)(y1 - y0) / 2;
	int px = 0, py = 0;
	for (int i = 0; i <= 48; i++) {
		float t = (float)i * 0.1308996939f;
		int x = (int)lroundf(cx + rx * cosf(t)), y = (int)lroundf(cy + ry * sinf(t));
		if (i) { zl_ui_draw_line(d, px, py, x, y, w, c, 255); if (w > 2) zl_ui_draw_circle(d, x, y, w / 2, c, 255); }
		px = x; py = y;
	}
}
static void shape(const paint_t *p, zl_ui_draw *d, int dx, int dy)
{
	int x0 = p->x0 + dx, y0 = p->y0 + dy, x1 = p->x1 + dx, y1 = p->y1 + dy, w = p->size;
	if (p->tool == ZL_UI_PAINT_LINE) {
		zl_ui_draw_line(d, x0, y0, x1, y1, w, p->color, 255);
		if (w > 2) { zl_ui_draw_circle(d, x0, y0, w / 2, p->color, 255); zl_ui_draw_circle(d, x1, y1, w / 2, p->color, 255); }
	} else if (p->tool == ZL_UI_PAINT_BOX) {
		zl_ui_area a = { (zl_coord)ZMIN(x0, x1), (zl_coord)ZMIN(y0, y1), (zl_coord)(ZMAX(x0, x1) + 1), (zl_coord)(ZMAX(y0, y1) + 1) };
		zl_ui_draw_border(d, &a, p->color, 255, 0, w);
	} else ellipse(d, x0, y0, x1, y1, w, p->color);
}
static zl_ui_draw into(paint_t *p)
{
	zl_ui_area a = { 0, 0, (zl_coord)p->img.w, (zl_coord)p->img.h };
	return (zl_ui_draw){ p->px, ZL_UI_FMT_RGB565, a, a, 255, NULL, NULL };
}
static void touch_up(zl_ui_obj *o, int x0, int y0, int x1, int y1)      /* this part of the sheet changed */
{
	paint_t *p = P(o);
	zl_ui_area s, a;
	int g = p->size + 3;
	sheet(o, &s);
	a = (zl_ui_area){ (zl_coord)(s.x0 + ZMIN(x0, x1) - g), (zl_coord)(s.y0 + ZMIN(y0, y1) - g), (zl_coord)(s.x0 + ZMAX(x0, x1) + g), (zl_coord)(s.y0 + ZMAX(y0, y1) + g) };
	if (zl_ui_area_clip(&a, &a, &s)) zl_ui_invalidate_area(&a);
}
static void dot(paint_t *p, zl_ui_draw *d, int x, int y, zl_color c)
{
	if (p->size > 2) zl_ui_draw_circle(d, x, y, p->size / 2, c, 255);
	else { zl_ui_area a = { (zl_coord)x, (zl_coord)y, (zl_coord)(x + p->size), (zl_coord)(y + p->size) }; zl_ui_draw_rect(d, &a, c, 255, 0); }
}
static void stroke(zl_ui_obj *o, int x, int y)
{
	paint_t *p = P(o);
	zl_ui_draw d = into(p);
	zl_color c = p->tool == ZL_UI_PAINT_ERASER ? p->back : p->color;
	if (p->tool == ZL_UI_PAINT_SPRAY) {
		int r = p->size + 4;
		for (int i = 0; i < r * 2; i++) {
			p->rnd = p->rnd * 1103515245u + 12345u;
			int u = (int)(p->rnd >> 16) % (2 * r + 1) - r, v = (int)(p->rnd >> 8 & 0xffff) % (2 * r + 1) - r;
			if (u * u + v * v > r * r) continue;
			zl_ui_area a = { (zl_coord)(x + u), (zl_coord)(y + v), (zl_coord)(x + u + 1), (zl_coord)(y + v + 1) };
			zl_ui_draw_rect(&d, &a, c, 255, 0);
		}
		touch_up(o, x - 4, y - 4, x + 4, y + 4);
	} else {
		if (p->tool == ZL_UI_PAINT_ERASER) p->size = (uint8_t)(p->size * 2);
		zl_ui_draw_line(&d, p->x1, p->y1, x, y, p->size, c, 255);
		dot(p, &d, x, y, c);
		touch_up(o, p->x1, p->y1, x, y);
		if (p->tool == ZL_UI_PAINT_ERASER) p->size /= 2;
	}
	p->x1 = (int16_t)x; p->y1 = (int16_t)y;
}
/* the bucket: rows of the same colour; what the list can not hold is found again from its neighbours */
static void bucket(paint_t *p, int x, int y)
{
	int w = p->img.w, h = p->img.h, n = 0, cap = 512;
	uint16_t to = to565(p->color), from = p->px[y * w + x];
	int16_t (*st)[2] = zl_ui_alloc((size_t)cap * sizeof *st);
	if (from == to || !st) { zl_ui_free(st); return; }
	st[n][0] = (int16_t)x; st[n++][1] = (int16_t)y;
	while (n) {
		x = st[--n][0]; y = st[n][1];
		uint16_t *r = p->px + y * w;
		if (r[x] != from) continue;
		int a = x, b = x;
		while (a > 0 && r[a - 1] == from) a--;
		while (b < w - 1 && r[b + 1] == from) b++;
		for (int i = a; i <= b; i++) r[i] = to;
		for (int k = -1; k <= 1; k += 2) {
			if (y + k < 0 || y + k >= h) continue;
			const uint16_t *q = r + k * w;
			for (int i = a; i <= b; i++) if (q[i] == from && (i == a || q[i - 1] != from) && n < cap) { st[n][0] = (int16_t)i; st[n++][1] = (int16_t)(y + k); }
		}
	}
	zl_ui_free(st);
}
static void keep(paint_t *p) { if (p->old) { memcpy(p->old, p->px, (size_t)p->img.w * p->img.h * 2); p->can_undo = 1; } }

/* ---- draw */
static void sign(zl_ui_obj *o, zl_ui_draw *d, int k, const zl_ui_area *a, zl_color c)
{
	paint_t *p = P(o);
	int cx = (a->x0 + a->x1) / 2, cy = (a->y0 + a->y1) / 2, r = ZMIN(zl_ui_aw(a), zl_ui_ah(a)) / 4, w = ZMAX(2, r / 4);
	zl_ui_area b = { (zl_coord)(cx - r), (zl_coord)(cy - r), (zl_coord)(cx + r), (zl_coord)(cy + r) };
	switch (k) {
	case ZL_UI_PAINT_PEN: zl_ui_draw_line(d, cx - r / 2, cy + r / 2, cx + r, cy - r, w * 2, c, 255); zl_ui_draw_line(d, cx - r, cy + r, cx - r / 2, cy + r / 2, w, c, 255); break;
	case ZL_UI_PAINT_SPRAY: for (int i = 0; i < 9; i++) zl_ui_draw_circle(d, cx + (i * 5 % 9 - 4) * r / 4, cy + (i - 4) * r / 4, ZMAX(1, w / 2), c, 255); break;
	case ZL_UI_PAINT_ERASER: b.y0 = (zl_coord)(cy - r / 2); b.y1 = (zl_coord)(cy + r / 2 + 1); zl_ui_draw_border(d, &b, c, 255, 2, w); b.x1 = (zl_coord)(cx - r / 4); zl_ui_draw_rect(d, &b, c, 255, 2); break;
	case ZL_UI_PAINT_FILL: zl_ui_draw_circle(d, cx, cy + r / 3, r * 2 / 3, c, 255); zl_ui_draw_line(d, cx, cy - r, cx, cy, w * 2, c, 255); break;
	case ZL_UI_PAINT_LINE: zl_ui_draw_line(d, cx - r, cy + r, cx + r, cy - r, w, c, 255); break;
	case ZL_UI_PAINT_BOX: zl_ui_draw_border(d, &b, c, 255, 0, w); break;
	case ZL_UI_PAINT_CIRCLE: zl_ui_draw_arc(d, cx, cy, r, w, 0, 360, c, 255, false); break;
	case K_SIZE: zl_ui_draw_circle(d, cx, cy, ZMAX(1, ZMIN(p->size / 2, r)), c, 255); zl_ui_draw_arc(d, cx, cy, r + 2, 1, 0, 360, c, 120, false); break;
	case K_UNDO: zl_ui_draw_text(d, a, ZL_UI_SYM_ARROW_L, G.theme.large, c, p->can_undo ? 255 : 70, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER); break;
	default: zl_ui_draw_text(d, a, ZL_UI_SYM_CLOSE, G.theme.large, c, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
	}
}
static void paint_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	paint_t *p = P(o);
	const zl_ui_theme *t = &G.theme;
	zl_ui_area s, a;
	sheet(o, &s);
	zl_ui_area save = d->clip;
	if (zl_ui_area_clip(&d->clip, &save, &s)) {
		zl_ui_draw_image(d, s.x0, s.y0, &p->img, 0, 255);
		if (p->down && p->tool >= ZL_UI_PAINT_LINE) shape(p, d, s.x0, s.y0);
	}
	d->clip = save;
	if (!p->bar) return;
	for (int i = 0; i < KEYS; i++) {
		key_area(o, 0, i, KEYS, &a);
		bool on = i == p->tool;
		if (on || p->key == i) { zl_ui_area b = { (zl_coord)(a.x0 + 1), (zl_coord)(a.y0 + 2), (zl_coord)(a.x1 - 1), (zl_coord)(a.y1 - 2) }; zl_ui_draw_rect(d, &b, on ? o->st.accent : t->surface2, 255, t->radius / 2); }
		sign(o, d, i, &a, on ? t->on_primary : zl_ui_own_text(o));
	}
	for (int i = 0; i < 10; i++) {
		key_area(o, 1, i, 10, &a);
		int cx = (a.x0 + a.x1) / 2, cy = (a.y0 + a.y1) / 2, r = ZMIN(zl_ui_aw(&a), zl_ui_ah(&a)) / 2 - 4;
		if (COLORS[i] == p->color) zl_ui_draw_circle(d, cx, cy, r + 3, o->st.accent, 255);
		zl_ui_draw_circle(d, cx, cy, r + 1, t->border, 255); zl_ui_draw_circle(d, cx, cy, r, COLORS[i], 255);
	}
}

/* ---- touch */
static void changed(zl_ui_obj *o) { zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, 0); }
static void bar_dirty(zl_ui_obj *o) { zl_ui_area a; if (!P(o)->bar) return; zl_ui_inner(o, &a); a.y0 = (zl_coord)(a.y1 - bar_h(o)); zl_ui_invalidate_area(&a); }

static void paint_event(zl_ui_obj *o, zl_ui_event *e)
{
	paint_t *p = P(o);
	zl_ui_area s, in;
	if (e->target != o || !p->px) return;
	sheet(o, &s); zl_ui_inner(o, &in);
	int x = e->x - s.x0, y = e->y - s.y0;
	bool at_bar = p->bar && e->y >= in.y1 - bar_h(o), on = x >= 0 && y >= 0 && x < zl_ui_aw(&s) && y < zl_ui_ah(&s);
	switch (e->code) {
	case ZL_UI_EV_PRESSED:
		p->key = -1; p->down = 0;
		if (at_bar) { if (e->y < in.y1 - key_h()) { p->key = (int16_t)((e->x - in.x0) * KEYS / ZMAX(1, zl_ui_aw(&in))); bar_dirty(o); } break; }
		if (!on) break;
		p->down = 1; p->x0 = p->x1 = (int16_t)x; p->y0 = p->y1 = (int16_t)y;
		if (p->tool == ZL_UI_PAINT_FILL) { keep(p); bucket(p, x, y); zl_ui_invalidate(o); }
		else if (p->tool < ZL_UI_PAINT_LINE) { keep(p); stroke(o, x, y); }
		break;
	case ZL_UI_EV_PRESSING:
		if (!p->down || (x == p->x1 && y == p->y1 && p->tool != ZL_UI_PAINT_SPRAY) || p->tool == ZL_UI_PAINT_FILL) break;
		if (p->tool < ZL_UI_PAINT_LINE) stroke(o, x, y);
		else { touch_up(o, p->x0, p->y0, p->x1, p->y1); p->x1 = (int16_t)x; p->y1 = (int16_t)y; touch_up(o, p->x0, p->y0, x, y); }
		break;
	case ZL_UI_EV_RELEASED: case ZL_UI_EV_PRESS_LOST:
		if (p->down) {
			p->down = 0;
			if (p->tool >= ZL_UI_PAINT_LINE) { zl_ui_draw d = into(p); keep(p); shape(p, &d, 0, 0); touch_up(o, p->x0, p->y0, p->x1, p->y1); }
			bar_dirty(o); changed(o);
		} else if (at_bar && e->code == ZL_UI_EV_RELEASED) {
			int w = ZMAX(1, zl_ui_aw(&in)), k = (e->x - in.x0) * KEYS / w, c = ZCLAMP((e->x - in.x0) * 10 / w, 0, 9);
			if (e->y >= in.y1 - key_h()) p->color = COLORS[c];
			else if (k != p->key) { }
			else if (k < ZL_UI_PAINT_TOOLS) p->tool = (uint8_t)k;
			else if (k == K_SIZE) p->size = (uint8_t)(p->size < 3 ? 3 : p->size < 6 ? 6 : p->size < 12 ? 12 : p->size < 20 ? 20 : 1);
			else if (k == K_UNDO) zl_ui_paint_undo(o);
			else zl_ui_paint_clear(o);
		}
		p->key = -1; bar_dirty(o);
		break;
	default: break;
	}
}
static void paint_init(zl_ui_obj *o)
{
	paint_t *p = P(o);
	p->color = COLORS[0]; p->back = 0xffffff; p->size = 3; p->key = -1; p->rnd = 1; p->bar = 1;
	o->flags |= ZL_UI_CLICKABLE | ZL_UI_NO_PRESS_STYLE | ZL_UI_PRESS_LOCK;
}
static void paint_style(zl_ui_obj *o) { o->st.bg = G.theme.surface; o->st.bg_opa = 255; }
static void paint_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { *w = (zl_coord)P(o)->img.w; *h = (zl_coord)(P(o)->img.h + bar_h(o)); }
static const zl_ui_class paint_class = { .name = "paint", .keep_size = 1, .size = sizeof(paint_t), .init = paint_init, .style = paint_style, .draw = paint_draw, .event = paint_event, .content = paint_content };

zl_ui_obj *zl_ui_paint_create(zl_ui_obj *parent, int w, int h, uint16_t *px, uint16_t *undo)
{
	zl_ui_obj *o = zl_ui_obj_make(&paint_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	P(o)->px = px; P(o)->old = undo;
	P(o)->img = (zl_ui_image_dsc){ px ? (uint16_t)w : 0, px ? (uint16_t)h : 0, ZL_UI_IMG_RGB565, px };
	return o;
}
void zl_ui_paint_set_bar(zl_ui_obj *o, bool on) { P(o)->bar = on; G.layout_dirty = true; zl_ui_invalidate(o); }
void zl_ui_paint_set_tool(zl_ui_obj *o, uint8_t tool) { if (tool < ZL_UI_PAINT_TOOLS) P(o)->tool = tool; zl_ui_invalidate(o); }
void zl_ui_paint_set_color(zl_ui_obj *o, zl_color c) { P(o)->color = c; zl_ui_invalidate(o); }
void zl_ui_paint_set_size(zl_ui_obj *o, int px) { P(o)->size = (uint8_t)ZCLAMP(px, 1, 60); zl_ui_invalidate(o); }
void zl_ui_paint_set_back(zl_ui_obj *o, zl_color c) { P(o)->back = c; }
int zl_ui_paint_bar_height(void) { return 2 * key_h(); }
void zl_ui_paint_clear(zl_ui_obj *o)
{
	paint_t *p = P(o);
	if (!p->px) return;
	keep(p);
	uint16_t c = to565(p->back);
	for (size_t i = 0, n = (size_t)p->img.w * p->img.h; i < n; i++) p->px[i] = c;
	zl_ui_invalidate(o); changed(o);
}
bool zl_ui_paint_undo(zl_ui_obj *o)                    /* twice: it is there again */
{
	paint_t *p = P(o);
	if (!p->old || !p->can_undo) return false;
	for (size_t i = 0, n = (size_t)p->img.w * p->img.h; i < n; i++) { uint16_t t = p->px[i]; p->px[i] = p->old[i]; p->old[i] = t; }
	zl_ui_invalidate(o); changed(o);
	return true;
}
const zl_ui_image_dsc *zl_ui_paint_image(const zl_ui_obj *o) { return &((const paint_t *)o)->img; }
