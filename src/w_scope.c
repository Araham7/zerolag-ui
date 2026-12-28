/* w_scope.c: strip chart and scope for live signals.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_int.h"

#include <stdio.h>

enum { TRACES = 4, DIV_X = 10, DIV_Y = 8 };

typedef struct {
	zl_ui_obj o;
	int16_t *buf[TRACES];
	char *name[TRACES], *note;
	zl_color color[TRACES];
	int32_t min, max;
	int16_t last[TRACES], shown[TRACES];       /* newest sample, and the one the legend shows */
	int16_t points, pos, count, level;         /* pos = where the next sample goes */
	uint8_t mode, n, hold, wait, falling, own_color, blink;
	int8_t trig;
} scope_t;

/* ------------------------------------------------------------------ places */

static int legend_h(void) { return G.theme.small->line_h + 6; }
static zl_ui_area sc_plot(const zl_ui_obj *o)
{
	const scope_t *s = (const scope_t *)o;
	zl_ui_area a;
	zl_ui_inner(o, &a);
	a.y0 = (zl_coord)(a.y0 + legend_h());
	if (s->note) a.y1 = (zl_coord)(a.y1 - legend_h());
	return a;
}
static int sc_x(const scope_t *s, const zl_ui_area *p, int i) { return p->x0 + (int)((int32_t)i * (zl_ui_aw(p) - 1) / (s->points - 1)); }
static int sc_y(const scope_t *s, const zl_ui_area *p, int32_t v)
{
	int h = zl_ui_ah(p) - 1;
	int64_t y = p->y1 - 1 - ((int64_t)v - s->min) * h / ZMAX((int64_t)s->max - s->min, 1);
	return (int)ZCLAMP(y, p->y0 - 3, p->y1 + 2);           /* outside the range: just past the edge */
}
static int gap(const scope_t *s) { return s->points / 32 + 1; }

static void redraw_plot(zl_ui_obj *o) { zl_ui_area p = sc_plot(o); zl_ui_invalidate_part(o, &p); }
static void redraw_columns(zl_ui_obj *o, int i0, int i1)
{
	const scope_t *s = (const scope_t *)o;
	zl_ui_area p = sc_plot(o), a = p;
	a.x0 = (zl_coord)(sc_x(s, &p, ZMAX(i0, 0)) - 2);
	a.x1 = (zl_coord)(sc_x(s, &p, ZMIN(i1, s->points - 1)) + 4);
	if (zl_ui_area_clip(&a, &a, &p)) zl_ui_invalidate_part(o, &a);
}
static void redraw_legend(zl_ui_obj *o)
{
	zl_ui_area a;
	zl_ui_inner(o, &a);
	a.y1 = (zl_coord)(a.y0 + legend_h());
	zl_ui_invalidate_part(o, &a);
}

/* ------------------------------------------------------------------ drawing */

static zl_color sc_color(const scope_t *s, int i)
{
	const zl_ui_theme *t = &G.theme;
	zl_color c[TRACES] = { t->primary, t->warning, t->success, t->danger };
	return s->own_color >> i & 1 ? s->color[i] : c[i];
}

static void sc_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const scope_t *s = (const scope_t *)o;
	const zl_ui_theme *t = &G.theme;
	zl_ui_area p = sc_plot(o), in, save = d->clip;
	zl_ui_inner(o, &in);
	/* legend: a dot, the name and the last value of each trace */
	int x = in.x0, h = t->small->line_h;
	for (int i = 0; i < s->n; i++) {
		char b[48];
		snprintf(b, sizeof b, "%s %d", s->name[i] ? s->name[i] : "", s->shown[i]);
		zl_ui_area a = { (zl_coord)(x + 11), in.y0, in.x1, (zl_coord)(in.y0 + h) };
		zl_ui_draw_circle(d, x + 4, in.y0 + h / 2, 4, sc_color(s, i), 255);
		zl_ui_draw_text(d, &a, b, t->small, zl_ui_own_text(o), 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_DOTS);
		x += ZMAX(zl_ui_text_width(b, t->small, -1) + 21, zl_ui_aw(&in) / 4);
	}
	if (s->hold)
		for (int k = 0; k < 2; k++) {
			zl_ui_area b = { (zl_coord)(in.x1 - 10 + k * 6), (zl_coord)(in.y0 + 1), (zl_coord)(in.x1 - 6 + k * 6), (zl_coord)(in.y0 + h - 1) };
			zl_ui_draw_rect(d, &b, t->danger, 255, 1);
		}
	if (s->note) {
		zl_ui_area a = { in.x0, (zl_coord)(p.y1 + 5), in.x1, in.y1 };
		zl_ui_draw_text(d, &a, s->note, t->small, t->muted, 255, ZL_UI_ALIGN_RIGHT, 0);
	}
	if (!zl_ui_area_clip(&d->clip, &save, &p)) { d->clip = save; return; }

	int w = zl_ui_aw(&p) - 1, ph = zl_ui_ah(&p) - 1;
	for (int i = 0; i <= DIV_X; i++) {
		zl_ui_area a = { (zl_coord)(p.x0 + w * i / DIV_X), p.y0, 0, p.y1 };
		a.x1 = (zl_coord)(a.x0 + 1);
		zl_ui_draw_rect(d, &a, t->border, i % 5 ? 130 : 255, 0);
	}
	for (int i = 0; i <= DIV_Y; i++) {
		zl_ui_area a = { p.x0, (zl_coord)(p.y0 + ph * i / DIV_Y), p.x1, 0 };
		a.y1 = (zl_coord)(a.y0 + 1);
		zl_ui_draw_rect(d, &a, t->border, i % 4 ? 130 : 255, 0);
	}
	char b[12];
	zl_ui_area a = { (zl_coord)(p.x0 + 3), (zl_coord)(p.y0 + 2), p.x1, p.y1 };
	snprintf(b, sizeof b, "%ld", (long)s->max);
	zl_ui_draw_text(d, &a, b, t->small, t->muted, 255, ZL_UI_ALIGN_LEFT, 0);
	a.y0 = (zl_coord)(p.y1 - h - 1);
	snprintf(b, sizeof b, "%ld", (long)s->min);
	zl_ui_draw_text(d, &a, b, t->small, t->muted, 255, ZL_UI_ALIGN_LEFT, 0);

	if (s->trig >= 0 && s->trig < s->n) {                  /* level of the trigger */
		int y = sc_y(s, &p, s->level);
		for (int k = 0; k < 6; k++) zl_ui_draw_line(d, p.x0 + k, y - 5 + k, p.x0 + k, y + 5 - k, 1, sc_color(s, s->trig), 255);
	}

	/* only the samples of the columns that are drawn; a line needs its neighbours too */
	int per = s->points - 1, i0 = (int)((int32_t)(d->clip.x0 - p.x0 - 3) * per / w) - 1, i1 = (int)((int32_t)(d->clip.x1 - p.x0 + 3) * per / w) + 1;
	i0 = ZMAX(i0, 0); i1 = ZMIN(i1, per);
	bool roll = s->mode == ZL_UI_SCOPE_ROLL;
	for (int k = s->n - 1; k >= 0; k--) {
		zl_color c = sc_color(s, k);
		int px = 0, py = 0;
		bool have = false;
		for (int i = i0; i <= i1; i++) {
			int at = i;
			if (roll) {                                    /* column i = this many samples ago */
				int age = per - i;
				if (age >= s->count) { have = false; continue; }
				at = (s->pos - 1 - age + 2 * s->points) % s->points;
			} else if (i >= s->count || (i >= s->pos && i < s->pos + gap(s) && !s->wait)) { have = false; continue; }
			int cx = sc_x(s, &p, i), cy = sc_y(s, &p, s->buf[k][at]);
			if (have) zl_ui_draw_line(d, px, py, cx, cy, 2, c, 255);
			px = cx; py = cy; have = true;
		}
	}
	d->clip = save;
}

/* ------------------------------------------------------------------ class */

static void sc_event(zl_ui_obj *o, zl_ui_event *e)
{
	scope_t *s = (scope_t *)o;
	if (e->target != o || e->code != ZL_UI_EV_CLICKED) return;
	zl_ui_scope_hold(o, !s->hold);
	zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, s->hold);
}
static void sc_show(zl_ui_obj *o, int32_t v)               /* 4 times a second: numbers one can read */
{
	scope_t *s = (scope_t *)o;
	if (s->blink == (v > 0)) return;
	s->blink = v > 0;
	if (!memcmp(s->shown, s->last, sizeof s->last)) return;
	memcpy(s->shown, s->last, sizeof s->last);
	if (zl_ui_on_show(o)) redraw_legend(o);
}
static void sc_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { (void)o; *w = (zl_coord)(G.theme.touch * 6); *h = (zl_coord)(G.theme.touch * 4); }
static void sc_style(zl_ui_obj *o)
{
	const zl_ui_theme *t = &G.theme;
	o->st.bg = t->surface; o->st.bg_opa = 255; o->st.border = t->border; o->st.border_w = 1;
	o->st.radius = t->radius; o->st.pad = (uint8_t)(t->pad * 2 / 3 + 1);
}
static void sc_init(zl_ui_obj *o)
{
	((scope_t *)o)->trig = -1;
	o->w = ZL_UI_FILL;
	o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE;
	zl_ui_anim(o, sc_show, 0, 2, 500, ZL_UI_EASE_LINEAR, true);
}
static void sc_destroy(zl_ui_obj *o)
{
	scope_t *s = (scope_t *)o;
	for (int i = 0; i < TRACES; i++) { zl_ui_free(s->buf[i]); zl_ui_free(s->name[i]); }
	zl_ui_free(s->note);
}
static const zl_ui_class scope_class = { .name = "scope", .own_press = 1, .size = sizeof(scope_t), .init = sc_init, .style = sc_style, .draw = sc_draw,
	.event = sc_event, .content = sc_content, .destroy = sc_destroy };

/* ------------------------------------------------------------------ API */

zl_ui_obj *zl_ui_scope_create(zl_ui_obj *parent, uint8_t mode, int points, int32_t min, int32_t max)
{
	zl_ui_obj *o = zl_ui_obj_make(&scope_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	scope_t *s = (scope_t *)o;
	s->mode = mode; s->points = (int16_t)ZCLAMP(points, 2, 4096); s->min = min; s->max = max;
	return o;
}
int zl_ui_scope_add_trace(zl_ui_obj *o, const char *name)
{
	scope_t *s = (scope_t *)o;
	if (s->n == TRACES || !(s->buf[s->n] = zl_ui_alloc((size_t)s->points * sizeof(int16_t)))) return -1;
	memset(s->buf[s->n], 0, (size_t)s->points * sizeof(int16_t));
	if (name) s->name[s->n] = zl_ui_strdup(name);
	zl_ui_invalidate(o);
	return s->n++;
}
void zl_ui_scope_trace_color(zl_ui_obj *o, int i, zl_color c)
{
	scope_t *s = (scope_t *)o;
	if (i < 0 || i >= TRACES) return;
	s->color[i] = c; s->own_color |= (uint8_t)(1 << i);
	zl_ui_invalidate(o);
}
void zl_ui_scope_add(zl_ui_obj *o, const int16_t *v)
{
	scope_t *s = (scope_t *)o;
	if (s->hold || !s->n) return;
	int16_t old = s->trig >= 0 && s->trig < s->n ? s->last[s->trig] : 0;
	memcpy(s->last, v, s->n * sizeof *v);
	if (s->wait) {                                         /* a full picture stands until the trigger comes */
		int16_t now = s->trig < s->n ? v[s->trig] : 0;
		bool go = s->trig < 0 || s->trig >= s->n || (s->falling ? old >= s->level && now < s->level : old <= s->level && now > s->level);
		if (!go) return;
		s->wait = 0; s->pos = 0;
	}
	int i = s->pos;
	for (int k = 0; k < s->n; k++) s->buf[k][i] = v[k];
	if (s->count <= i) s->count = (int16_t)(i + 1);
	s->pos = (int16_t)((i + 1) % s->points);
	if (s->mode == ZL_UI_SCOPE_ROLL) { redraw_plot(o); return; }
	if (!s->pos && s->trig >= 0) { s->wait = 1; redraw_columns(o, i - 1, s->points - 1); return; }
	redraw_columns(o, i - 1, i + gap(s) + 1);
	if (!s->pos) redraw_columns(o, 0, gap(s) + 1);         /* the gap is at the left end now */
}
void zl_ui_scope_trigger(zl_ui_obj *o, int trace, int16_t level, bool falling)
{
	scope_t *s = (scope_t *)o;
	s->trig = (int8_t)(trace >= 0 && trace < TRACES && s->mode == ZL_UI_SCOPE_SWEEP ? trace : -1);
	s->level = level; s->falling = falling;
	if (s->trig < 0) s->wait = 0;
	redraw_plot(o);
}
void zl_ui_scope_hold(zl_ui_obj *o, bool on)
{
	scope_t *s = (scope_t *)o;
	if (s->hold == on) return;
	s->hold = on;
	redraw_legend(o);
	if (!on && s->mode == ZL_UI_SCOPE_ROLL) s->count = 0, s->pos = 0;   /* time went on: old samples would lie */
	if (!on) redraw_plot(o);
}
void zl_ui_scope_note(zl_ui_obj *o, const char *text)
{
	scope_t *s = (scope_t *)o;
	zl_ui_free(s->note);
	s->note = text ? zl_ui_strdup(text) : NULL;
	zl_ui_invalidate(o);
}
void zl_ui_scope_clear(zl_ui_obj *o) { scope_t *s = (scope_t *)o; s->pos = s->count = 0; s->wait = 0; redraw_plot(o); }
