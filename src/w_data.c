/* w_data.c: chart, sparkline, pie, table, calendar, gauge, scale, analog clock,
 * 7-segment display, battery, signal bars, thermometer, compass, canvas, heatmap. */
#include "zl_ui_int.h"

#include <math.h>
#include <stdio.h>

#define V(o) ((zl_ui_valobj *)(o))
static const float PI = 3.14159265f;
static int span_of(const zl_ui_obj *o) { int s = V(o)->max - V(o)->min; return s ? s : 1; }
static zl_color track_c(void) { return G.theme.dark ? G.theme.surface2 : G.theme.border; }

static zl_ui_obj *val_make(const zl_ui_class *c, zl_ui_obj *parent, int32_t min, int32_t max, int32_t val)
{
	zl_ui_obj *o = zl_ui_obj_make(c, zl_ui_or_screen(parent));
	if (!o) return NULL;
	V(o)->min = min; V(o)->max = max; V(o)->val = ZCLAMP(val, min, max);
	return o;
}
static void round_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { (void)o; *w = *h = (zl_coord)(G.theme.touch * 3); }
static void text_at(zl_ui_draw *d, int cx, int cy, const char *s, const zl_ui_font *f, zl_color c)
{
	zl_ui_area a = { (zl_coord)(cx - 60), (zl_coord)(cy - f->line_h / 2), (zl_coord)(cx + 60), (zl_coord)(cy + f->line_h - f->line_h / 2) };
	zl_ui_draw_text(d, &a, s, f, c, 255, ZL_UI_ALIGN_CENTER, 0);
}

/* ================================================================== chart */

#define CHART_SERIES 4
typedef struct { zl_ui_obj o; uint8_t kind, ns, spark; int16_t points, min, max; int16_t *data[CHART_SERIES], *xs[CHART_SERIES], xmin, xmax; zl_color col[CHART_SERIES]; bool cursor; int16_t at; } chart_t;      /* at: point of the cursor + 1 */

static void chart_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { chart_t *c = (chart_t *)o; *w = (zl_coord)(*w > 0 ? *w : G.theme.touch * 6); *h = (zl_coord)(c->spark ? G.theme.touch : G.theme.touch * 4); }

static void chart_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	chart_t *c = (chart_t *)o;
	zl_ui_area in; zl_ui_inner(o, &in);
	int w = zl_ui_aw(&in), h = zl_ui_ah(&in), rng = ZMAX(1, c->max - c->min);
	if (!c->spark)
		for (int k = 0; k <= 4; k++) {
			zl_ui_area l = { in.x0, (zl_coord)(in.y0 + h * k / 4), in.x1, (zl_coord)(in.y0 + h * k / 4 + 1) };
			zl_ui_draw_rect(d, &l, G.theme.border, k == 4 ? 255 : 120, 0);
		}
	for (int s = 0; s < c->ns; s++) {
		int16_t *v = c->data[s];
		if (!v) continue;
		zl_color sc = c->col[s] == ZL_UI_COLOR_PRIMARY ? G.theme.primary : c->col[s];
#define PX(i) (in.x0 + (c->points > 1 ? (int)((long)w * (i) / (c->points - 1)) : w / 2))
#define PY(i) (in.y1 - 1 - (int)((long)(ZCLAMP(v[i], c->min, c->max) - c->min) * (h - 1) / rng))
		if (c->kind == ZL_UI_CHART_BAR) {
			int bw = ZMAX(2, w / ZMAX(1, c->points) / (c->ns + 1));
			for (int i = 0; i < c->points; i++) {
				int x = in.x0 + w * i / c->points + bw / 2 + s * bw;
				zl_ui_area b = { (zl_coord)x, (zl_coord)PY(i), (zl_coord)(x + bw - 1), in.y1 };
				zl_ui_draw_rect(d, &b, sc, 255, bw / 3);
			}
			continue;
		}
		if (c->kind == ZL_UI_CHART_STACKED) {
			int bw = ZMAX(2, w * 2 / 3 / ZMAX(1, c->points));
			for (int i = 0; i < c->points; i++) {
				long lo = 0;
				for (int q = 0; q < s; q++) lo += c->data[q] ? ZMAX(0, c->data[q][i]) : 0;
				long a = ZCLAMP(lo - c->min, 0, rng), z = ZCLAMP(lo + ZMAX(0, v[i]) - c->min, 0, rng);
				int x = in.x0 + (int)((long)w * (2 * i + 1) / (2 * c->points)) - bw / 2;
				zl_ui_area b = { (zl_coord)x, (zl_coord)(in.y1 - z * h / rng), (zl_coord)(x + bw), (zl_coord)(in.y1 - a * h / rng) };
				if (b.y1 > b.y0) zl_ui_draw_rect(d, &b, sc, 255, 0);
			}
			continue;
		}
		if (c->kind == ZL_UI_CHART_SCATTER) {
			int rx = ZMAX(1, c->xmax - c->xmin), rad = ZMAX(2, G.theme.border_w + 2);
			for (int i = 0; i < c->points; i++) zl_ui_draw_circle(d, c->xs[s] ? in.x0 + (int)((long)w * (ZCLAMP(c->xs[s][i], c->xmin, c->xmax) - c->xmin) / rx) : PX(i), PY(i), rad, sc, 220);
			continue;
		}
		if (c->kind == ZL_UI_CHART_CURVE) {                 /* Catmull-Rom, in short straight pieces */
			int cw = ZMAX(2, G.theme.border_w + 1);
			for (int i = 0; i + 1 < c->points; i++) {
				int p0 = PY(i ? i - 1 : 0), p1 = PY(i), p2 = PY(i + 1), p3 = PY(i + 2 < c->points ? i + 2 : i + 1), xa = PX(i), xb = PX(i + 1), n = ZCLAMP((xb - xa) / 4, 1, 24), lx = xa, ly = p1;
				for (int k = 1; k <= n; k++) {
					float t = (float)k / n, y = .5f * (2 * p1 + (p2 - p0) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (3 * p1 - p0 - 3 * p2 + p3) * t * t * t);
					int x = xa + (xb - xa) * k / n, yy = ZCLAMP((int)(y + .5f), in.y0, in.y1 - 1);
					zl_ui_draw_line(d, lx, ly, x, yy, cw, sc, 255);
					lx = x; ly = yy;
				}
			}
			continue;
		}
		if (c->kind == ZL_UI_CHART_AREA)                   /* fill under the line, column by column */
			for (int i = 0; i + 1 < c->points; i++) {
				int x0 = PX(i), x1 = PX(i + 1), y0 = PY(i), y1 = PY(i + 1);
				for (int x = x0; x < x1; x++) {
					int y = y0 + (y1 - y0) * (x - x0) / ZMAX(1, x1 - x0);
					for (int yy = y; yy < in.y1; yy++) zl_ui_draw_px(d, x, yy, sc, (uint8_t)(110 - 90 * (yy - y) / ZMAX(1, in.y1 - y)));
				}
			}
		int lw = c->spark ? 2 : ZMAX(2, G.theme.border_w + 1);
		for (int i = 0; i + 1 < c->points; i++) zl_ui_draw_line(d, PX(i), PY(i), PX(i + 1), PY(i + 1), lw, sc, 255);
		if (c->spark && c->points) zl_ui_draw_circle(d, PX(c->points - 1), PY(c->points - 1), 3, sc, 255);
#undef PX
#undef PY
	}
}
/* the line of the cursor, a dot on each line and the values beside it */
static void chart_post(zl_ui_obj *o, zl_ui_draw *d)
{
	chart_t *c = (chart_t *)o;
	const zl_ui_theme *t = &G.theme;
	const zl_ui_font *f = t->small;
	if (!c->at || c->at > c->points) return;
	zl_ui_area in; zl_ui_inner(o, &in);
	int i = c->at - 1, w = zl_ui_aw(&in), h = zl_ui_ah(&in), rng = ZMAX(1, c->max - c->min);
	bool bars = c->kind == ZL_UI_CHART_BAR || c->kind == ZL_UI_CHART_STACKED;
	int x = bars ? in.x0 + (int)((long)w * (2 * i + 1) / (2 * c->points)) : in.x0 + (c->points > 1 ? (int)((long)w * i / (c->points - 1)) : w / 2);
	if (c->kind == ZL_UI_CHART_SCATTER && c->xs[0]) x = in.x0 + (int)((long)w * (ZCLAMP(c->xs[0][i], c->xmin, c->xmax) - c->xmin) / ZMAX(1, c->xmax - c->xmin));
	zl_ui_area l = { (zl_coord)x, in.y0, (zl_coord)(x + 1), in.y1 };
	zl_ui_draw_rect(d, &l, zl_ui_own_text(o), 160, 0);
	char b[CHART_SERIES][12];
	int bw = 0, n = 0;
	for (int s = 0; s < c->ns; s++) {
		if (!c->data[s]) continue;
		snprintf(b[s], sizeof b[s], "%d", c->data[s][i]);
		bw = ZMAX(bw, zl_ui_text_width(b[s], f, -1)); n++;
		if (!bars) { int y = in.y1 - 1 - (int)((long)(ZCLAMP(c->data[s][i], c->min, c->max) - c->min) * (h - 1) / rng); zl_ui_draw_circle(d, x, y, t->border_w + 3, t->surface, 255); zl_ui_draw_circle(d, x, y, t->border_w + 2, c->col[s], 255); }
	}
	if (!n) return;
	bw += f->line_h / 2 + 14;
	zl_ui_area a = { (zl_coord)(x + 6 + bw > in.x1 ? ZMAX(in.x0, x - 6 - bw) : x + 6), (zl_coord)(in.y0 + 2), 0, 0 };
	a.x1 = (zl_coord)(a.x0 + bw); a.y1 = (zl_coord)(a.y0 + n * f->line_h + 6);
	zl_ui_draw_rect(d, &a, t->surface, 235, 4); zl_ui_draw_border(d, &a, t->border, 255, 4, 1);
	for (int s = 0, y = a.y0 + 3; s < c->ns; s++) {
		if (!c->data[s]) continue;
		zl_ui_area q = { (zl_coord)(a.x0 + 10 + f->line_h / 2), (zl_coord)y, a.x1, (zl_coord)(y + f->line_h) };
		zl_ui_draw_circle(d, a.x0 + 5 + f->line_h / 4, y + f->line_h / 2, f->line_h / 4, c->col[s], 255);
		zl_ui_draw_text(d, &q, b[s], f, t->text, 255, ZL_UI_ALIGN_LEFT, 0);
		y += f->line_h;
	}
}
static void chart_event(zl_ui_obj *o, zl_ui_event *e)
{
	chart_t *c = (chart_t *)o;
	if (!c->cursor || e->target != o || c->points < 1) return;
	if (e->code == ZL_UI_EV_PRESSED || e->code == ZL_UI_EV_PRESSING) {
		zl_ui_area in; zl_ui_inner(o, &in);
		int w = ZMAX(1, zl_ui_aw(&in)), x = e->x - in.x0, i;
		if (c->kind == ZL_UI_CHART_SCATTER && c->xs[0]) {
			int v = c->xmin + (int)((long)x * (c->xmax - c->xmin) / w), best = 0x7fffffff;
			i = 0;
			for (int k = 0; k < c->points; k++) { int q = c->xs[0][k] > v ? c->xs[0][k] - v : v - c->xs[0][k]; if (q < best) { best = q; i = k; } }
		} else if (c->kind == ZL_UI_CHART_BAR || c->kind == ZL_UI_CHART_STACKED) i = (int)((long)x * c->points / w);
		else i = (int)(((long)x * (c->points - 1) * 2 + w) / (2 * w));
		i = ZCLAMP(i, 0, c->points - 1);
		if (i + 1 == c->at) return;
		c->at = (int16_t)(i + 1);
		zl_ui_invalidate(o);
		zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, i);
	}
}
void zl_ui_chart_set_cursor(zl_ui_obj *o, bool on)
{
	chart_t *c = (chart_t *)o;
	c->cursor = on; if (!on) c->at = 0;
	if (on) o->flags |= ZL_UI_CLICKABLE | ZL_UI_NO_PRESS_STYLE | ZL_UI_PRESS_LOCK; else o->flags &= ~(uint32_t)(ZL_UI_CLICKABLE | ZL_UI_PRESS_LOCK);
	zl_ui_invalidate(o);
}
void zl_ui_chart_show_cursor(zl_ui_obj *o, int i) { chart_t *c = (chart_t *)o; c->at = (int16_t)(i < 0 ? 0 : ZMIN(i, c->points - 1) + 1); zl_ui_invalidate(o); }
int zl_ui_chart_get_cursor(const zl_ui_obj *o) { return ((const chart_t *)o)->at - 1; }
static void chart_destroy(zl_ui_obj *o) { chart_t *c = (chart_t *)o; for (int i = 0; i < CHART_SERIES; i++) { zl_ui_free(c->data[i]); zl_ui_free(c->xs[i]); } }
static void chart_style(zl_ui_obj *o) { o->st.pad = 4; }
static void chart_init(zl_ui_obj *o) { o->w = ZL_UI_FILL; }
static const zl_ui_class chart_class = { .name = "chart", .size = sizeof(chart_t), .init = chart_init, .style = chart_style,
	.draw = chart_draw, .draw_post = chart_post, .event = chart_event, .content = chart_content, .destroy = chart_destroy };

zl_ui_obj *zl_ui_chart_create(zl_ui_obj *parent, uint8_t kind, int points)
{
	zl_ui_obj *o = zl_ui_obj_make(&chart_class, zl_ui_or_screen(parent));
	if (o) { chart_t *c = (chart_t *)o; c->kind = kind; c->points = (int16_t)points; c->min = c->xmin = 0; c->max = c->xmax = 100; }
	return o;
}
int zl_ui_chart_series(zl_ui_obj *o, zl_color col)
{
	chart_t *c = (chart_t *)o;
	if (c->ns >= CHART_SERIES) return -1;
	c->data[c->ns] = zl_ui_alloc(sizeof(int16_t) * (size_t)c->points);
	if (!c->data[c->ns]) return -1;
	c->col[c->ns] = col;
	return c->ns++;
}
void zl_ui_chart_push(zl_ui_obj *o, int s, int16_t v)
{
	chart_t *c = (chart_t *)o;
	if (s < 0 || s >= c->ns) return;
	memmove(c->data[s], c->data[s] + 1, sizeof(int16_t) * (size_t)(c->points - 1));
	c->data[s][c->points - 1] = v;
	zl_ui_invalidate(o);
}
void zl_ui_chart_set(zl_ui_obj *o, int s, int i, int16_t v)
{
	chart_t *c = (chart_t *)o;
	if (s < 0 || s >= c->ns || i < 0 || i >= c->points) return;
	c->data[s][i] = v;
	zl_ui_invalidate(o);
}
void zl_ui_chart_set_xy(zl_ui_obj *o, int s, int i, int16_t x, int16_t y)
{
	chart_t *c = (chart_t *)o;
	if (s < 0 || s >= c->ns || i < 0 || i >= c->points) return;
	if (!c->xs[s]) {
		if (!(c->xs[s] = zl_ui_alloc(sizeof(int16_t) * (size_t)c->points))) return;
		memset(c->xs[s], 0, sizeof(int16_t) * (size_t)c->points);
	}
	c->xs[s][i] = x;
	zl_ui_chart_set(o, s, i, y);
}
void zl_ui_chart_range_x(zl_ui_obj *o, int16_t mn, int16_t mx) { chart_t *c = (chart_t *)o; c->xmin = mn; c->xmax = mx; zl_ui_invalidate(o); }
void zl_ui_chart_range(zl_ui_obj *o, int16_t mn, int16_t mx) { chart_t *c = (chart_t *)o; c->min = mn; c->max = mx; zl_ui_invalidate(o); }
zl_ui_obj *zl_ui_sparkline_create(zl_ui_obj *parent, int points)
{
	zl_ui_obj *o = zl_ui_chart_create(parent, ZL_UI_CHART_AREA, points);
	if (o) { ((chart_t *)o)->spark = 1; zl_ui_chart_series(o, ZL_UI_COLOR_PRIMARY); }
	return o;
}

/* ================================================================== pie / donut */

#define PIE_N 8
typedef struct { zl_ui_obj o; uint8_t n, donut; int32_t v[PIE_N]; zl_color c[PIE_N]; } pie_t;
static void pie_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	pie_t *p = (pie_t *)o;
	int s = ZMIN(zl_ui_aw(&o->a), zl_ui_ah(&o->a)), cx = (o->a.x0 + o->a.x1) / 2, cy = (o->a.y0 + o->a.y1) / 2, r = s / 2 - 1;
	long tot = 0;
	for (int i = 0; i < p->n; i++) tot += p->v[i];
	if (tot <= 0) { zl_ui_draw_arc(d, cx, cy, r, p->donut ? r / 3 : r, 0, 360, track_c(), 255, false); return; }
	long acc = 0;
	for (int i = 0; i < p->n; i++) {
		int a0 = -90 + (int)(acc * 360 / tot);
		acc += p->v[i];
		int a1 = -90 + (int)(acc * 360 / tot);
		if (a1 > a0) zl_ui_draw_arc(d, cx, cy, r, p->donut ? r / 3 : r, a0, a1, p->c[i], 255, false);
	}
	if (p->donut) {
		char b[24]; snprintf(b, sizeof b, "%ld", tot);
		text_at(d, cx, cy, b, G.theme.large, o->st.text);
	}
}
static const zl_ui_class pie_class = { .name = "pie", .keep_size = 1, .size = sizeof(pie_t), .draw = pie_draw, .content = round_content };
zl_ui_obj *zl_ui_pie_create(zl_ui_obj *parent, bool donut)
{
	zl_ui_obj *o = zl_ui_obj_make(&pie_class, zl_ui_or_screen(parent));
	if (o) ((pie_t *)o)->donut = donut;
	return o;
}
void zl_ui_pie_add(zl_ui_obj *o, int32_t v, zl_color c)
{
	pie_t *p = (pie_t *)o;
	if (p->n >= PIE_N) return;
	p->v[p->n] = v; p->c[p->n++] = c;
	zl_ui_invalidate(o);
}

/* ================================================================== table */

typedef struct { zl_color bg, text; uint8_t span; } cell_t;
typedef struct { zl_ui_obj o; int16_t rows, cols; char **cell; cell_t *more; uint8_t *share; int16_t sel; } table_t;
static int col_x(const table_t *t, int c, int w)
{
	if (!t->share) return w * c / t->cols;
	int a = 0, all = 0;
	for (int i = 0; i < t->cols; i++) { all += t->share[i]; if (i < c) a += t->share[i]; }
	return w * a / ZMAX(1, all);
}
/* the cell at a point: its first column when some are one */
static int cell_at(const table_t *t, int r, int x, int w)
{
	int c = 0;
	while (c < t->cols - 1 && x >= col_x(t, c + 1, w)) c++;
	if (t->more) for (int k = 0; k < c; k++) if (t->more[r * t->cols + k].span > c - k) return k;
	return c;
}
static int row_h(const zl_ui_obj *o) { return o->st.font->line_h + G.theme.pad; }
static void table_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { table_t *t = (table_t *)o; *w = (zl_coord)(*w > 0 ? *w : G.theme.touch * 6); *h = (zl_coord)(t->rows * row_h(o)); }
static void table_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	table_t *t = (table_t *)o;
	const zl_ui_theme *th = &G.theme;
	int rh = row_h(o), w = zl_ui_aw(&o->a);
	zl_ui_area hd = { o->a.x0, o->a.y0, o->a.x1, (zl_coord)(o->a.y0 + rh) };
	zl_ui_draw_rect(d, &hd, th->surface2, 255, 0);
	for (int r = 0; r < t->rows; r++) {
		int y = o->a.y0 + r * rh;
		if (r) { zl_ui_area l = { o->a.x0, (zl_coord)y, o->a.x1, (zl_coord)(y + 1) }; zl_ui_draw_rect(d, &l, th->border, 255, 0); }
		for (int c = 0; c < t->cols; c++) {
			const char *s = t->cell[r * t->cols + c];
			const cell_t *m = t->more ? &t->more[r * t->cols + c] : NULL;
			int n = m && m->span > 1 ? ZMIN(m->span, t->cols - c) : 1;
			zl_ui_area a = { (zl_coord)(o->a.x0 + col_x(t, c, w)), (zl_coord)y, (zl_coord)(o->a.x0 + col_x(t, c + n, w)), (zl_coord)(y + rh) };
			if (m && m->bg != ZL_UI_COLOR_PRIMARY) { zl_ui_area b = a; if (r) b.y0++; zl_ui_draw_rect(d, &b, m->bg, 255, 0); }
			if (t->sel == r * t->cols + c) zl_ui_draw_border(d, &a, o->st.accent, 255, 0, 2);
			int first = c;
			c += n - 1;
			if (!s) continue;
			a.x0 += th->pad / 2; a.x1 -= th->pad / 2;
			zl_ui_draw_text(d, &a, s, o->st.font, m && m->text != ZL_UI_COLOR_PRIMARY ? m->text : r ? zl_ui_own_text(o) : zl_ui_text_or(o, th->muted), 255, n > 1 ? ZL_UI_ALIGN_CENTER : first ? ZL_UI_ALIGN_RIGHT : ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_VCENTER | ZL_UI_TEXT_DOTS);
		}
	}
	zl_ui_draw_border(d, &o->a, th->border, 255, o->st.radius, 1);
}
static void table_destroy(zl_ui_obj *o) { table_t *t = (table_t *)o; if (t->cell) for (int i = 0; i < t->rows * t->cols; i++) zl_ui_free(t->cell[i]); zl_ui_free(t->cell); zl_ui_free(t->more); zl_ui_free(t->share); }
static void table_event(zl_ui_obj *o, zl_ui_event *e)
{
	table_t *t = (table_t *)o;
	if (e->target != o || e->code != ZL_UI_EV_CLICKED) return;
	int r = (e->y - o->a.y0) / row_h(o);
	if (r < 0 || r >= t->rows) return;
	t->sel = (int16_t)(r * t->cols + cell_at(t, r, e->x - o->a.x0, zl_ui_aw(&o->a)));
	zl_ui_invalidate(o);
	zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, t->sel);
}
static void table_style(zl_ui_obj *o) { o->st.bg = G.theme.surface; o->st.bg_opa = 255; o->st.radius = (uint8_t)(G.theme.radius / 2); }
static void table_init(zl_ui_obj *o) { o->w = ZL_UI_FILL; }
static const zl_ui_class table_class = { .name = "table", .size = sizeof(table_t), .init = table_init, .style = table_style,
	.draw = table_draw, .event = table_event, .content = table_content, .destroy = table_destroy };
zl_ui_obj *zl_ui_table_create(zl_ui_obj *parent, int rows, int cols)
{
	zl_ui_obj *o = zl_ui_obj_make(&table_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	table_t *t = (table_t *)o;
	t->rows = (int16_t)rows; t->cols = (int16_t)cols; t->sel = -1;
	t->cell = zl_ui_alloc(sizeof(char *) * (size_t)(rows * cols));
	return o;
}
void zl_ui_table_set(zl_ui_obj *o, int r, int c, const char *s)
{
	table_t *t = (table_t *)o;
	if (!t->cell || r < 0 || c < 0 || r >= t->rows || c >= t->cols) return;
	char *n = zl_ui_strdup(s);
	zl_ui_free(t->cell[r * t->cols + c]);
	t->cell[r * t->cols + c] = n;
	zl_ui_invalidate(o);
}

static cell_t *cell_more(zl_ui_obj *o, int r, int c)
{
	table_t *t = (table_t *)o;
	if (r < 0 || c < 0 || r >= t->rows || c >= t->cols) return NULL;
	if (!t->more) {
		if (!(t->more = zl_ui_alloc(sizeof(cell_t) * (size_t)(t->rows * t->cols)))) return NULL;
		for (int i = 0; i < t->rows * t->cols; i++) t->more[i] = (cell_t){ ZL_UI_COLOR_PRIMARY, ZL_UI_COLOR_PRIMARY, 1 };
	}
	zl_ui_invalidate(o);
	return &t->more[r * t->cols + c];
}
void zl_ui_table_merge(zl_ui_obj *o, int r, int c, int n) { cell_t *m = cell_more(o, r, c); if (m) m->span = (uint8_t)ZCLAMP(n, 1, 255); }
void zl_ui_table_cell_color(zl_ui_obj *o, int r, int c, zl_color bg, zl_color text) { cell_t *m = cell_more(o, r, c); if (m) { m->bg = bg; m->text = text; } }
void zl_ui_table_col_width(zl_ui_obj *o, int c, uint8_t share)
{
	table_t *t = (table_t *)o;
	if (c < 0 || c >= t->cols) return;
	if (!t->share) { if (!(t->share = zl_ui_alloc((size_t)t->cols))) return; memset(t->share, 1, (size_t)t->cols); }
	t->share[c] = ZMAX(1, share);
	zl_ui_invalidate(o);
}
void zl_ui_table_set_clickable(zl_ui_obj *o, bool on) { zl_ui_set_flag(o, ZL_UI_CLICKABLE | ZL_UI_NO_PRESS_STYLE, on); if (!on) ((table_t *)o)->sel = -1; }
int zl_ui_table_selected(const zl_ui_obj *o) { return ((const table_t *)o)->sel; }

/* ================================================================== calendar */

typedef struct { int16_t y; int8_t m, d; zl_color c; } mark_t;
typedef struct { zl_ui_obj o; int16_t y; int8_t m, d; mark_t *mark; uint16_t nmark, cap; const char *const *names; } cal_t;
static int dim(int y, int m) { static const int n[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 }; return m == 2 && ((y % 4 == 0 && y % 100) || y % 400 == 0) ? 29 : n[m - 1]; }
static int dow(int y, int m, int d)   /* 0 = Monday */
{
	static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
	if (m < 3) y -= 1;
	int w = (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;   /* 0 = Sunday */
	return (w + 6) % 7;
}
static void cal_geom(const zl_ui_obj *o, int *cw, int *ch, int *top)
{
	*cw = zl_ui_aw(&o->a) / 7; *top = o->st.font->line_h * 2 + G.theme.pad * 2; *ch = (zl_ui_ah(&o->a) - *top) / 6;
}
static void cal_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { *w = (zl_coord)(*w > 0 ? ZMIN(*w, G.theme.touch * 9) : G.theme.touch * 7); *h = (zl_coord)(*w * 6 / 7 + o->st.font->line_h * 2 + G.theme.pad * 2); }
static void cal_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	cal_t *c = (cal_t *)o;
	const zl_ui_theme *t = &G.theme;
	static const char *mn[] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
	static const char *wd[] = { "Mo", "Tu", "We", "Th", "Fr", "Sa", "Su" };
	int cw, ch, top;
	cal_geom(o, &cw, &ch, &top);
	char b[64]; snprintf(b, sizeof b, "%s %d", c->names ? c->names[c->m - 1] : mn[c->m - 1], c->y);
	zl_ui_area hd = { o->a.x0, (zl_coord)(o->a.y0 + t->pad / 2), o->a.x1, (zl_coord)(o->a.y0 + t->pad / 2 + o->st.font->line_h) };
	zl_ui_draw_text(d, &hd, b, o->st.font, zl_ui_own_text(o), 255, ZL_UI_ALIGN_CENTER, 0);
	zl_ui_draw_text(d, &(zl_ui_area){ (zl_coord)(o->a.x0 + t->pad), hd.y0, (zl_coord)(o->a.x0 + cw), hd.y1 }, ZL_UI_SYM_LEFT, o->st.font, o->st.accent, 255, ZL_UI_ALIGN_LEFT, 0);
	zl_ui_draw_text(d, &(zl_ui_area){ (zl_coord)(o->a.x1 - cw), hd.y0, (zl_coord)(o->a.x1 - t->pad), hd.y1 }, ZL_UI_SYM_RIGHT, o->st.font, o->st.accent, 255, ZL_UI_ALIGN_RIGHT, 0);
	for (int i = 0; i < 7; i++) {
		zl_ui_area a = { (zl_coord)(o->a.x0 + i * cw), (zl_coord)(o->a.y0 + top - o->st.font->line_h - t->pad / 2), (zl_coord)(o->a.x0 + (i + 1) * cw), (zl_coord)(o->a.y0 + top) };
		zl_ui_draw_text(d, &a, c->names ? c->names[12 + i] : wd[i], t->small, i >= 5 ? t->danger : t->muted, 255, ZL_UI_ALIGN_CENTER, 0);
	}
	int first = dow(c->y, c->m, 1), n = dim(c->y, c->m);
	for (int day = 1; day <= n; day++) {
		int k = first + day - 1, col = k % 7, row = k / 7;
		zl_ui_area a = { (zl_coord)(o->a.x0 + col * cw), (zl_coord)(o->a.y0 + top + row * ch), (zl_coord)(o->a.x0 + (col + 1) * cw), (zl_coord)(o->a.y0 + top + (row + 1) * ch) };
		bool sel = day == c->d;
		if (sel) zl_ui_draw_circle(d, (a.x0 + a.x1) / 2, (a.y0 + a.y1) / 2, ZMIN(cw, ch) / 2 - 2, o->st.accent, 255);
		snprintf(b, sizeof b, "%d", day);
		zl_ui_draw_text(d, &a, b, o->st.font, sel ? t->on_primary : col >= 5 ? t->danger : zl_ui_own_text(o), 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
		int nm = 0, r = ZMAX(2, ZMIN(cw, ch) / 14), x;                /* up to three dots */
		for (int q = 0; q < c->nmark; q++) nm += c->mark[q].d == day && c->mark[q].m == c->m && (!c->mark[q].y || c->mark[q].y == c->y);
		nm = ZMIN(nm, 3); x = (a.x0 + a.x1) / 2 - (nm - 1) * (r * 3) / 2;
		for (int q = 0; q < c->nmark && nm; q++) if (c->mark[q].d == day && c->mark[q].m == c->m && (!c->mark[q].y || c->mark[q].y == c->y)) { zl_ui_draw_circle(d, x, a.y1 - r - 1, r, c->mark[q].c, 255); x += r * 3; nm--; }
	}
}
static void cal_destroy(zl_ui_obj *o) { zl_ui_free(((cal_t *)o)->mark); }
static void cal_event(zl_ui_obj *o, zl_ui_event *e)
{
	cal_t *c = (cal_t *)o;
	if (e->target != o || e->code != ZL_UI_EV_CLICKED) return;
	int cw, ch, top;
	cal_geom(o, &cw, &ch, &top);
	int x = e->x - o->a.x0, y = e->y - o->a.y0;
	if (y < top - o->st.font->line_h) {
		if (x < cw) { if (--c->m < 1) { c->m = 12; c->y--; } }
		else if (x > zl_ui_aw(&o->a) - cw) { if (++c->m > 12) { c->m = 1; c->y++; } }
		else return;
		c->d = (int8_t)ZMIN(c->d, dim(c->y, c->m));
		zl_ui_invalidate(o);
		return;
	}
	if (y < top) return;
	int k = (y - top) / ch * 7 + x / cw, day = k - dow(c->y, c->m, 1) + 1;
	if (day < 1 || day > dim(c->y, c->m)) return;
	c->d = (int8_t)day;
	zl_ui_invalidate(o);
	zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, day);
}
static void cal_style(zl_ui_obj *o) { o->st.bg = G.theme.surface; o->st.bg_opa = 255; o->st.radius = G.theme.radius; }
static void cal_init(zl_ui_obj *o) { o->flags |= ZL_UI_CLICKABLE | ZL_UI_NO_PRESS_STYLE; o->w = ZL_UI_FILL; }
static const zl_ui_class cal_class = { .name = "calendar", .size = sizeof(cal_t), .init = cal_init, .style = cal_style,
	.draw = cal_draw, .event = cal_event, .content = cal_content, .destroy = cal_destroy };
zl_ui_obj *zl_ui_calendar_create(zl_ui_obj *parent, int y, int m, int d)
{
	zl_ui_obj *o = zl_ui_obj_make(&cal_class, zl_ui_or_screen(parent));
	if (o) { cal_t *c = (cal_t *)o; c->y = (int16_t)y; c->m = (int8_t)ZCLAMP(m, 1, 12); c->d = (int8_t)d; }
	return o;
}
void zl_ui_calendar_mark(zl_ui_obj *o, int y, int m, int d, zl_color col)
{
	cal_t *c = (cal_t *)o;
	if (c->nmark == c->cap) {
		mark_t *n = zl_ui_alloc(sizeof(mark_t) * (size_t)(c->cap + 8));
		if (!n) return;
		if (c->mark) memcpy(n, c->mark, sizeof(mark_t) * c->nmark);
		zl_ui_free(c->mark); c->mark = n; c->cap = (uint16_t)(c->cap + 8);
	}
	c->mark[c->nmark++] = (mark_t){ (int16_t)y, (int8_t)m, (int8_t)d, col };
	zl_ui_invalidate(o);
}
void zl_ui_calendar_clear_marks(zl_ui_obj *o) { ((cal_t *)o)->nmark = 0; zl_ui_invalidate(o); }
void zl_ui_calendar_set_names(zl_ui_obj *o, const char *const *names) { ((cal_t *)o)->names = names; zl_ui_invalidate(o); }
void zl_ui_calendar_get(const zl_ui_obj *o, int *y, int *m, int *d) { const cal_t *c = (const cal_t *)o; *y = c->y; *m = c->m; *d = c->d; }

/* ================================================================== gauge */

typedef struct { zl_ui_valobj v; char unit[12]; } gauge_t;
static void gauge_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	gauge_t *g = (gauge_t *)o;
	const zl_ui_theme *t = &G.theme;
	int s = ZMIN(zl_ui_aw(&o->a), zl_ui_ah(&o->a)), cx = (o->a.x0 + o->a.x1) / 2, cy = (o->a.y0 + o->a.y1) / 2, r = s / 2 - 2;
	int w = ZMAX(4, s / 16);
	zl_ui_draw_arc(d, cx, cy, r, w, 135, 135 + 270 * 6 / 10, t->success, 255, false);
	zl_ui_draw_arc(d, cx, cy, r, w, 135 + 270 * 6 / 10, 135 + 270 * 85 / 100, t->warning, 255, false);
	zl_ui_draw_arc(d, cx, cy, r, w, 135 + 270 * 85 / 100, 405, t->danger, 255, false);
	for (int k = 0; k <= 20; k++) {
		float a = (135 + 270.f * k / 20) * PI / 180;
		int r0 = r - w - 3, r1 = r0 - (k % 5 ? s / 30 : s / 14);
		zl_ui_draw_line(d, cx + (int)(r0 * cosf(a)), cy + (int)(r0 * sinf(a)), cx + (int)(r1 * cosf(a)), cy + (int)(r1 * sinf(a)), k % 5 ? 1 : 2, t->muted, 255);
		if (k % 5 == 0 && s > 120) {
			char b[24]; snprintf(b, sizeof b, "%ld", (long)(g->v.min + (long)span_of(o) * k / 20));
			int rl = r1 - t->small->line_h * 3 / 4;
			text_at(d, cx + (int)(rl * cosf(a)), cy + (int)(rl * sinf(a)), b, t->small, t->muted);
		}
	}
	float a = (135 + 270.f * (g->v.val - g->v.min) / span_of(o)) * PI / 180;
	zl_ui_draw_line(d, cx, cy, cx + (int)((r - w - s / 10) * cosf(a)), cy + (int)((r - w - s / 10) * sinf(a)), ZMAX(2, s / 60), o->st.accent, 255);
	zl_ui_draw_circle(d, cx, cy, ZMAX(4, s / 22), o->st.accent, 255);
	char b[24]; snprintf(b, sizeof b, "%ld", (long)g->v.val);
	text_at(d, cx, cy + r / 2, b, s > 160 ? t->title : t->large, o->st.text);
	text_at(d, cx, cy + r / 2 + (s > 160 ? t->title : t->large)->line_h, g->unit, t->small, t->muted);
}
static const zl_ui_class gauge_class = { .name = "gauge", .keep_size = 1, .size = sizeof(gauge_t), .value = 1, .draw = gauge_draw, .content = round_content };
zl_ui_obj *zl_ui_gauge_create(zl_ui_obj *parent, int32_t min, int32_t max, int32_t val, const char *unit)
{
	zl_ui_obj *o = val_make(&gauge_class, parent, min, max, val);
	if (o && unit) snprintf(((gauge_t *)o)->unit, sizeof ((gauge_t *)o)->unit, "%s", unit);
	return o;
}

/* ================================================================== scale (linear ticks) */

typedef struct { zl_ui_valobj v; uint8_t major, minor, vert; } scale_t;
static void scale_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	scale_t *s = (scale_t *)o;
	int th = G.theme.small->line_h + G.theme.pad + 4;
	if (s->vert) { *w = (zl_coord)(th + 20); *h = (zl_coord)(G.theme.touch * 4); } else { *w = (zl_coord)(*w > 0 ? *w : G.theme.touch * 6); *h = (zl_coord)th; }
}
static void scale_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	scale_t *s = (scale_t *)o;
	const zl_ui_theme *t = &G.theme;
	int n = s->major * s->minor, len = s->vert ? zl_ui_ah(&o->a) - t->small->line_h : zl_ui_aw(&o->a) - 24;
	for (int k = 0; k <= n; k++) {
		bool maj = k % s->minor == 0;
		int p = len * k / ZMAX(1, n), tl = maj ? t->pad : t->pad / 2;
		if (s->vert) {
			int y = o->a.y1 - t->small->line_h / 2 - p;
			zl_ui_draw_line(d, o->a.x0, y, o->a.x0 + tl, y, maj ? 2 : 1, maj ? zl_ui_own_text(o) : t->muted, 255);
			if (maj) { char b[24]; snprintf(b, sizeof b, "%ld", (long)(s->v.min + (long)span_of(o) * k / n));
				zl_ui_draw_text(d, &(zl_ui_area){ (zl_coord)(o->a.x0 + t->pad + 4), (zl_coord)(y - t->small->line_h / 2), o->a.x1, (zl_coord)(y + t->small->line_h) }, b, t->small, t->muted, 255, ZL_UI_ALIGN_LEFT, 0); }
		} else {
			int x = o->a.x0 + 12 + p;
			zl_ui_draw_line(d, x, o->a.y0, x, o->a.y0 + tl, maj ? 2 : 1, maj ? zl_ui_own_text(o) : t->muted, 255);
			if (maj) { char b[24]; snprintf(b, sizeof b, "%ld", (long)(s->v.min + (long)span_of(o) * k / n));
				text_at(d, x, o->a.y0 + t->pad + 4 + t->small->line_h / 2, b, t->small, t->muted); }
		}
	}
}
static const zl_ui_class scale_class = { .name = "scale", .size = sizeof(scale_t), .value = 1, .draw = scale_draw, .content = scale_content };
zl_ui_obj *zl_ui_scale_create(zl_ui_obj *parent, int32_t min, int32_t max, int major, int minor, bool vert)
{
	zl_ui_obj *o = val_make(&scale_class, parent, min, max, min);
	if (o) { scale_t *s = (scale_t *)o; s->major = (uint8_t)ZMAX(1, major); s->minor = (uint8_t)ZMAX(1, minor); s->vert = vert; }
	return o;
}

/* ================================================================== analog clock */

typedef struct { zl_ui_obj o; int8_t h, m, s; } clock_t_;
static void clock_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	clock_t_ *c = (clock_t_ *)o;
	const zl_ui_theme *t = &G.theme;
	int sz = ZMIN(zl_ui_aw(&o->a), zl_ui_ah(&o->a)), cx = (o->a.x0 + o->a.x1) / 2, cy = (o->a.y0 + o->a.y1) / 2, r = sz / 2 - 2;
	zl_ui_draw_circle(d, cx, cy, r, track_c(), 255);
	zl_ui_draw_circle(d, cx, cy, r - 3, t->surface, 255);
	for (int k = 0; k < 60; k++) {
		float a = k * 6 * PI / 180;
		int r0 = r - 6, r1 = r0 - (k % 5 ? 3 : sz / 18);
		zl_ui_draw_line(d, cx + (int)(r0 * cosf(a)), cy + (int)(r0 * sinf(a)), cx + (int)(r1 * cosf(a)), cy + (int)(r1 * sinf(a)), k % 5 ? 1 : 2, k % 5 ? t->muted : zl_ui_own_text(o), 255);
	}
	if (sz > 100) {
		static const char *nums[] = { "3", "6", "9", "12" };
		for (int k = 0; k < 4; k++) { float a = k * 90 * PI / 180; int rl = r - sz / 18 - 6 - t->normal->line_h * 2 / 3;
			text_at(d, cx + (int)(rl * cosf(a)), cy + (int)(rl * sinf(a)), nums[k], t->normal, zl_ui_own_text(o)); }
	}
	float ah = ((c->h % 12) * 30 + c->m * .5f - 90) * PI / 180, am = (c->m * 6 + c->s * .1f - 90) * PI / 180, as = (c->s * 6 - 90) * PI / 180;
	zl_ui_draw_line(d, cx, cy, cx + (int)(r * .5f * cosf(ah)), cy + (int)(r * .5f * sinf(ah)), ZMAX(3, sz / 30), zl_ui_own_text(o), 255);
	zl_ui_draw_line(d, cx, cy, cx + (int)(r * .75f * cosf(am)), cy + (int)(r * .75f * sinf(am)), ZMAX(2, sz / 45), zl_ui_own_text(o), 255);
	zl_ui_draw_line(d, cx - (int)(r * .15f * cosf(as)), cy - (int)(r * .15f * sinf(as)), cx + (int)(r * .82f * cosf(as)), cy + (int)(r * .82f * sinf(as)), 1, t->danger, 255);
	zl_ui_draw_circle(d, cx, cy, ZMAX(3, sz / 40), t->danger, 255);
}
static const zl_ui_class clock_class = { .name = "clock", .keep_size = 1, .size = sizeof(clock_t_), .draw = clock_draw, .content = round_content };
zl_ui_obj *zl_ui_clock_create(zl_ui_obj *parent, int h, int m, int s)
{
	zl_ui_obj *o = zl_ui_obj_make(&clock_class, zl_ui_or_screen(parent));
	if (o) zl_ui_clock_set(o, h, m, s);
	return o;
}
void zl_ui_clock_set(zl_ui_obj *o, int h, int m, int s) { clock_t_ *c = (clock_t_ *)o; c->h = (int8_t)h; c->m = (int8_t)m; c->s = (int8_t)s; zl_ui_invalidate(o); }

/* ================================================================== 7-segment display */

typedef struct { zl_ui_obj o; char text[24]; int16_t dh; } seg7_t;
static uint8_t seg_bits(char c)   /* bits a b c d e f g */
{
	static const uint8_t dig[] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
	if (c >= '0' && c <= '9') return dig[c - '0'];
	switch (c) {
	case '-': return 0x40; case 'A': case 'a': return 0x77; case 'b': case 'B': return 0x7C; case 'C': case 'c': return 0x39;
	case 'd': case 'D': return 0x5E; case 'E': case 'e': return 0x79; case 'F': case 'f': return 0x71; case 'H': case 'h': return 0x76;
	case 'L': case 'l': return 0x38; case 'P': case 'p': return 0x73; case 'o': case 'O': return 0x5C; case 'u': case 'U': return 0x3E;
	case '_': return 0x08; default: return 0;
	}
}
static int seg_w(int dh, char c) { return c == ':' || c == '.' ? dh / 4 : dh * 6 / 10; }
static void seg7_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	seg7_t *s = (seg7_t *)o;
	int x = 0;
	for (const char *p = s->text; *p; p++) x += seg_w(s->dh, *p) + s->dh / 10;
	*w = (zl_coord)x; *h = s->dh;
}
static void seg7_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	seg7_t *s = (seg7_t *)o;
	int DH = s->dh, x = o->a.x0, y = o->a.y0, t = ZMAX(2, DH / 9);
	zl_color on = o->st.accent, off = zl_ui_mix(G.theme.bg, on, 26);
	for (const char *p = s->text; *p; p++) {
		int DW = seg_w(DH, *p);
		if (*p == ':' || *p == '.') {
			if (*p == ':') zl_ui_draw_circle(d, x + DW / 2, y + DH / 3, t * 2 / 3 + 1, on, 255);
			zl_ui_draw_circle(d, x + DW / 2, y + (*p == ':' ? DH * 2 / 3 : DH - t), t * 2 / 3 + 1, on, 255);
		} else {
			uint8_t b = seg_bits(*p);
			int m = DH / 2;
			zl_ui_area sg[7] = {
				{ (zl_coord)(x + t), (zl_coord)y, (zl_coord)(x + DW - t), (zl_coord)(y + t) },
				{ (zl_coord)(x + DW - t), (zl_coord)(y + t / 2 + 1), (zl_coord)(x + DW), (zl_coord)(y + m - 1) },
				{ (zl_coord)(x + DW - t), (zl_coord)(y + m + 1), (zl_coord)(x + DW), (zl_coord)(y + DH - t / 2 - 1) },
				{ (zl_coord)(x + t), (zl_coord)(y + DH - t), (zl_coord)(x + DW - t), (zl_coord)(y + DH) },
				{ (zl_coord)x, (zl_coord)(y + m + 1), (zl_coord)(x + t), (zl_coord)(y + DH - t / 2 - 1) },
				{ (zl_coord)x, (zl_coord)(y + t / 2 + 1), (zl_coord)(x + t), (zl_coord)(y + m - 1) },
				{ (zl_coord)(x + t), (zl_coord)(y + m - t / 2), (zl_coord)(x + DW - t), (zl_coord)(y + m - t / 2 + t) } };
			for (int k = 0; k < 7; k++) zl_ui_draw_rect(d, &sg[k], (b >> k) & 1 ? on : off, 255, t / 2);
		}
		x += DW + DH / 10;
	}
}
static void seg7_init(zl_ui_obj *o) { o->st.accent = 0xff3b30; }
static const zl_ui_class seg7_class = { .name = "segment_display", .keep_size = 1, .size = sizeof(seg7_t), .init = seg7_init, .draw = seg7_draw, .content = seg7_content };
zl_ui_obj *zl_ui_segment_display_create(zl_ui_obj *parent, const char *text, int dh)
{
	zl_ui_obj *o = zl_ui_obj_make(&seg7_class, zl_ui_or_screen(parent));
	if (o) { ((seg7_t *)o)->dh = (int16_t)(dh > 0 ? dh : G.theme.touch); zl_ui_segment_display_set(o, text); }
	return o;
}
void zl_ui_segment_display_set(zl_ui_obj *o, const char *t)
{
	seg7_t *s = (seg7_t *)o;
	snprintf(s->text, sizeof s->text, "%s", t);
	G.layout_dirty = true;
	zl_ui_invalidate(o);
}

/* ================================================================== battery, signal */

typedef struct { zl_ui_valobj v; uint8_t charging; } bat_t;
static void bat_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { int lh = G.theme.small->line_h; (void)o; *w = (zl_coord)(lh * 2); *h = (zl_coord)lh; }
static void bat_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	bat_t *b = (bat_t *)o;
	const zl_ui_theme *t = &G.theme;
	int h = zl_ui_ah(&o->a), w = zl_ui_aw(&o->a), bh = h * 6 / 10, y = o->a.y0 + (h - bh) / 2, nub = ZMAX(2, w / 12);
	zl_ui_area body = { o->a.x0, (zl_coord)y, (zl_coord)(o->a.x1 - nub), (zl_coord)(y + bh) };
	zl_ui_draw_border(d, &body, o->st.text, 255, bh / 4, ZMAX(1, h / 12));
	zl_ui_area n = { (zl_coord)(o->a.x1 - nub), (zl_coord)(y + bh / 3), o->a.x1, (zl_coord)(y + bh * 2 / 3) };
	zl_ui_draw_rect(d, &n, o->st.text, 255, 1);
	int in = ZMAX(2, h / 8), fw = (zl_ui_aw(&body) - 2 * in) * b->v.val / 100;
	zl_color c = b->v.val <= 15 ? t->danger : b->v.val <= 35 ? t->warning : t->success;
	zl_ui_area f = { (zl_coord)(body.x0 + in), (zl_coord)(body.y0 + in), (zl_coord)(body.x0 + in + fw), (zl_coord)(body.y1 - in) };
	zl_ui_draw_rect(d, &f, c, 255, 1);
	if (b->charging) zl_ui_draw_text(d, &body, ZL_UI_SYM_BOLT, t->small, o->st.text, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
}
static const zl_ui_class bat_class = { .name = "battery", .keep_size = 1, .size = sizeof(bat_t), .value = 1, .draw = bat_draw, .content = bat_content };
zl_ui_obj *zl_ui_battery_create(zl_ui_obj *parent, int pct, bool charging)
{
	zl_ui_obj *o = val_make(&bat_class, parent, 0, 100, pct);
	if (o) ((bat_t *)o)->charging = charging;
	return o;
}

static void sig_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { int lh = G.theme.small->line_h; (void)o; *w = (zl_coord)lh; *h = (zl_coord)lh; }
static void sig_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	int h = zl_ui_ah(&o->a), w = zl_ui_aw(&o->a), bw = w / 4;
	for (int i = 0; i < 4; i++) {
		int bh = h * (i + 1) / 5;
		zl_ui_area a = { (zl_coord)(o->a.x0 + i * bw), (zl_coord)(o->a.y1 - h / 10 - bh), (zl_coord)(o->a.x0 + i * bw + bw - 1), (zl_coord)(o->a.y1 - h / 10) };
		zl_ui_draw_rect(d, &a, o->st.text, i < V(o)->val ? 255 : 60, 1);
	}
}
static const zl_ui_class sig_class = { .name = "signal", .keep_size = 1, .size = sizeof(zl_ui_valobj), .value = 1, .draw = sig_draw, .content = sig_content };
zl_ui_obj *zl_ui_signal_create(zl_ui_obj *parent, int bars) { return val_make(&sig_class, parent, 0, 4, bars); }

/* ================================================================== thermometer */

static void th_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { (void)o; *w = (zl_coord)(G.theme.touch * 2 + G.theme.pad); *h = (zl_coord)(G.theme.touch * 4); }
static void th_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const zl_ui_theme *t = &G.theme;
	int w = zl_ui_aw(&o->a), tw = ZMAX(8, w / 4), br = tw, cx = o->a.x0 + br + 2, by = o->a.y1 - br - 2;
	int top = o->a.y0 + tw / 2 + 2, len = by - top;
	zl_ui_area tube = { (zl_coord)(cx - tw / 2), (zl_coord)(top - tw / 2), (zl_coord)(cx + tw / 2), (zl_coord)by };
	zl_ui_draw_rect(d, &tube, track_c(), 255, tw / 2);
	zl_ui_draw_circle(d, cx, by, br, track_c(), 255);
	int lvl = (int)((long)(V(o)->val - V(o)->min) * len / span_of(o));
	zl_ui_area f = { (zl_coord)(cx - tw / 2 + 3), (zl_coord)(by - lvl), (zl_coord)(cx + tw / 2 - 3), (zl_coord)by };
	zl_color c = zl_ui_mix(0x2f8ce4, t->danger, (uint8_t)(255 * (V(o)->val - V(o)->min) / span_of(o)));
	zl_ui_draw_rect(d, &f, c, 255, tw / 2 - 3);
	zl_ui_draw_circle(d, cx, by, br - 3, c, 255);
	for (int k = 0; k <= 5; k++) {
		int y = by - len * k / 5;
		zl_ui_draw_line(d, cx + tw / 2 + 3, y, cx + tw / 2 + 3 + t->pad / 2 + 2, y, 1, t->muted, 255);
		char b[24]; snprintf(b, sizeof b, "%ld" ZL_UI_SYM_DEGREE, (long)(V(o)->min + (long)span_of(o) * k / 5));
		zl_ui_draw_text(d, &(zl_ui_area){ (zl_coord)(cx + tw / 2 + t->pad + 4), (zl_coord)(y - t->small->line_h / 2), o->a.x1, (zl_coord)(y + t->small->line_h) }, b, t->small, t->muted, 255, ZL_UI_ALIGN_LEFT, 0);
	}
}
static const zl_ui_class th_class = { .name = "thermometer", .keep_size = 1, .size = sizeof(zl_ui_valobj), .value = 1, .draw = th_draw, .content = th_content };
zl_ui_obj *zl_ui_thermometer_create(zl_ui_obj *parent, int32_t min, int32_t max, int32_t val) { return val_make(&th_class, parent, min, max, val); }

/* ================================================================== compass */

static void comp_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const zl_ui_theme *t = &G.theme;
	int s = ZMIN(zl_ui_aw(&o->a), zl_ui_ah(&o->a)), cx = (o->a.x0 + o->a.x1) / 2, cy = (o->a.y0 + o->a.y1) / 2, r = s / 2 - 2;
	zl_ui_draw_circle(d, cx, cy, r, track_c(), 255);
	zl_ui_draw_circle(d, cx, cy, r - 3, t->surface, 255);
	int hd = V(o)->val;
	static const char *dir[] = { "N", "E", "S", "W" };
	for (int k = 0; k < 72; k++) {                        /* the card turns, the needle points up */
		float a = (k * 5 - hd - 90) * PI / 180;
		int r0 = r - 5, r1 = r0 - (k % 18 == 0 ? s / 14 : k % 2 ? 2 : 5);
		zl_ui_draw_line(d, cx + (int)(r0 * cosf(a)), cy + (int)(r0 * sinf(a)), cx + (int)(r1 * cosf(a)), cy + (int)(r1 * sinf(a)), 1, t->muted, 255);
		if (k % 18 == 0) { int rl = r1 - t->normal->line_h * 2 / 3; text_at(d, cx + (int)(rl * cosf(a)), cy + (int)(rl * sinf(a)), dir[k / 18], t->normal, k ? zl_ui_own_text(o) : t->danger); }
	}
	int nl = r * 55 / 100;
	zl_ui_draw_line(d, cx, cy, cx, cy - nl, ZMAX(3, s / 30), t->danger, 255);
	zl_ui_draw_line(d, cx, cy, cx, cy + nl, ZMAX(3, s / 30), t->muted, 255);
	zl_ui_draw_circle(d, cx, cy, ZMAX(3, s / 25), zl_ui_own_text(o), 255);
	char b[24]; snprintf(b, sizeof b, "%d" ZL_UI_SYM_DEGREE, hd);
	text_at(d, cx, cy + r * 6 / 10, b, t->small, zl_ui_own_text(o));
}
static const zl_ui_class comp_class = { .name = "compass", .keep_size = 1, .size = sizeof(zl_ui_valobj), .value = 1, .draw = comp_draw, .content = round_content };
zl_ui_obj *zl_ui_compass_create(zl_ui_obj *parent, int hd) { return val_make(&comp_class, parent, 0, 359, ((hd % 360) + 360) % 360); }

/* ================================================================== canvas */

typedef struct { zl_ui_obj o; uint32_t *px; zl_coord cw, ch; } canvas_t;
static void canvas_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { canvas_t *c = (canvas_t *)o; *w = c->cw; *h = c->ch; }
static void canvas_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	canvas_t *c = (canvas_t *)o;
	zl_ui_image_dsc img = { (uint16_t)c->cw, (uint16_t)c->ch, ZL_UI_IMG_ARGB8888, c->px };
	/* XRGB has no alpha: draw as opaque pixels */
	zl_ui_area a = { o->a.x0, o->a.y0, (zl_coord)(o->a.x0 + c->cw), (zl_coord)(o->a.y0 + c->ch) }, cl;
	if (!zl_ui_area_clip(&cl, &a, &d->clip)) return;
	(void)img;
	for (int y = cl.y0; y < cl.y1; y++)
		for (int x = cl.x0; x < cl.x1; x++) zl_ui_draw_px(d, x, y, c->px[(size_t)(y - a.y0) * c->cw + (x - a.x0)] & 0xffffff, 255);
}
static const zl_ui_class canvas_class = { .name = "canvas", .keep_size = 1, .size = sizeof(canvas_t), .draw = canvas_draw, .content = canvas_content };
zl_ui_obj *zl_ui_canvas_create(zl_ui_obj *parent, zl_coord w, zl_coord h, uint32_t *px)
{
	zl_ui_obj *o = zl_ui_obj_make(&canvas_class, zl_ui_or_screen(parent));
	if (o) { canvas_t *c = (canvas_t *)o; c->px = px; c->cw = w; c->ch = h; }
	return o;
}

/* ================================================================== heatmap */

typedef struct { zl_ui_obj o; int16_t cols, rows; const uint8_t *cells; } heat_t;
static zl_color heat_c(uint8_t v)
{
	static const zl_color st[] = { 0x2b3a8c, 0x2f8ce4, 0x22c58b, 0xf5d031, 0xf2662d, 0xd0202c };
	int i = v * 5 / 256, f = (v * 5 % 256);
	return zl_ui_mix(st[i], st[i + 1], (uint8_t)f);
}
static void heat_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { heat_t *t = (heat_t *)o; *w = (zl_coord)(*w > 0 ? *w : t->cols * 16); *h = (zl_coord)(*w * t->rows / ZMAX(1, t->cols)); }
static void heat_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	heat_t *t = (heat_t *)o;
	if (!t->cells) return;
	int w = zl_ui_aw(&o->a), h = zl_ui_ah(&o->a);
	for (int r = 0; r < t->rows; r++)
		for (int c = 0; c < t->cols; c++) {
			zl_ui_area a = { (zl_coord)(o->a.x0 + w * c / t->cols), (zl_coord)(o->a.y0 + h * r / t->rows), (zl_coord)(o->a.x0 + w * (c + 1) / t->cols - 1), (zl_coord)(o->a.y0 + h * (r + 1) / t->rows - 1) };
			zl_ui_draw_rect(d, &a, heat_c(t->cells[r * t->cols + c]), 255, 2);
		}
}
static void heat_init(zl_ui_obj *o) { o->w = ZL_UI_FILL; }
static const zl_ui_class heat_class = { .name = "heatmap", .size = sizeof(heat_t), .init = heat_init, .draw = heat_draw, .content = heat_content };
zl_ui_obj *zl_ui_heatmap_create(zl_ui_obj *parent, int cols, int rows, const uint8_t *cells)
{
	zl_ui_obj *o = zl_ui_obj_make(&heat_class, zl_ui_or_screen(parent));
	if (o) { heat_t *t = (heat_t *)o; t->cols = (int16_t)cols; t->rows = (int16_t)rows; t->cells = cells; }
	return o;
}
