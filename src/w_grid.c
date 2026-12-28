/* w_grid.c: grid layout, margins, smallest and biggest height. Part of zerolag-ui.
 * (c) 2026 Araham Abeddin
 *
 * What only a few objects need lives in nodes of a list, not in every object. */
#include "zl_ui_int.h"

static zl_ui_ext *node(zl_ui_obj *o)
{
	if (!o) return NULL;
	zl_ui_ext *e = zl_ui_ext_of(o);
	if (e) return e;
	if (!(e = zl_ui_alloc(sizeof *e))) return NULL;
	memset(e, 0, sizeof *e);
	e->o = o; e->next = G.ext; e->ax = e->ay = ZL_UI_PLACE_STRETCH; e->col = -1; e->cs = e->rs = 1;
	G.ext = e; o->extra = 1;
	return e;
}
static void moved(zl_ui_obj *o) { G.layout_dirty = true; zl_ui_invalidate(o); }

void zl_ui_set_margin(zl_ui_obj *o, int left, int top, int right, int bottom)
{ zl_ui_ext *e = node(o); if (e) { e->ml = (zl_coord)left; e->mt = (zl_coord)top; e->mr = (zl_coord)right; e->mb = (zl_coord)bottom; moved(o); } }
void zl_ui_set_min_size(zl_ui_obj *o, zl_coord w, zl_coord h) { o->min_w = w; if (h || o->extra) { zl_ui_ext *e = node(o); if (e) e->min_h = h; } moved(o); }
void zl_ui_set_max_size(zl_ui_obj *o, zl_coord w, zl_coord h) { o->max_w = w; if (h || o->extra) { zl_ui_ext *e = node(o); if (e) e->max_h = h; } moved(o); }

#define TRACKS 24
typedef struct { zl_ui_obj *c; int8_t col, row, cs, rs; } cell_t;

/* the next child and its cell; free cells are taken from left to right */
static zl_ui_obj *next_cell(zl_ui_obj *c, int nc, int *at, cell_t *k)
{
	while (c && (c->flags & (ZL_UI_HIDDEN | ZL_UI_FLOATING))) c = c->next;
	if (!c) return NULL;
	const zl_ui_ext *e = zl_ui_ext_of(c);
	k->c = c; k->cs = e ? (int8_t)ZMAX(1, e->cs) : 1; k->rs = e ? (int8_t)ZMAX(1, e->rs) : 1;
	if (e && e->col >= 0) { k->col = e->col; k->row = e->row; }
	else {
		if (*at % nc + k->cs > nc) *at = (*at / nc + 1) * nc;
		k->col = (int8_t)(*at % nc); k->row = (int8_t)(*at / nc);
		*at += k->cs;
	}
	return c;
}

/* sizes of the columns (dir 0) or rows (dir 1); returns how long all are together */
static int tracks(zl_ui_obj *o, const zl_ui_ext *g, int dir, int avail, int iw, const int *colw, int *t, int *count)
{
	int n = dir ? g->nr : g->nc, gap = o->st.gap, fr = 0, sum = 0, at = 0;
	cell_t k;
	if (dir) for (zl_ui_obj *c = o->child; (c = next_cell(c, g->nc, &at, &k)); c = c->next) n = ZMAX(n, k.row + k.rs);      /* more rows than given */
	n = ZMIN(n, TRACKS); *count = n;
	const zl_coord *ask = dir ? g->track + g->nc : g->track;
	int given = dir ? g->nr : g->nc;
	for (int i = 0; i < n; i++) { zl_coord a = i < given ? ask[i] : ZL_UI_CONTENT; t[i] = a <= ZL_UI_FR(1) || a == ZL_UI_CONTENT ? 0 : zl_ui_size_eval(a, avail); }
	at = 0;
	for (int span = 1; span <= 2; span++) {              /* first what sits in one track, then what needs more */
		at = 0;
		for (zl_ui_obj *c = o->child; (c = next_cell(c, g->nc, &at, &k)); c = c->next) {
			int p = dir ? k.row : k.col, s = dir ? k.rs : k.cs, w, h, cw = iw, last = -1;
			if ((s > 1) != (span > 1) || p >= n) continue;
			if (dir && colw) { cw = -gap; for (int i = k.col; i < k.col + k.cs && i < g->nc; i++) cw += colw[i] + gap; }
			int have = -gap;
			for (int i = p; i < p + s && i < n; i++) { have += t[i] + gap; zl_coord a = i < given ? ask[i] : ZL_UI_CONTENT; if (a == ZL_UI_CONTENT) last = i; else if (a <= ZL_UI_FR(1) && (dir || avail <= 0)) last = i; }
			if (last < 0) continue;
			zl_ui_outer_size(c, ZMAX(cw, 0), 0, &w, &h);
			if ((dir ? c->h : c->w) < ZL_UI_CONTENT) continue;                                 /* a part of the cell: asks for nothing */
			t[last] += ZMAX(0, (dir ? h : w) - have);
		}
	}
	for (int i = 0; i < n; i++) { if (i < given && ask[i] <= ZL_UI_FR(1)) fr += ZL_UI_FR(0) - ask[i]; else sum += t[i]; }
	int left = avail - sum - gap * (n - 1), f = fr;
	if (fr && avail > 0) for (int i = 0; i < given && i < n; i++) if (ask[i] <= ZL_UI_FR(1)) { int q = ZL_UI_FR(0) - ask[i], a = ZMAX(0, left) * q / f; t[i] = a; left -= a; f -= q; }
	sum = -gap;
	for (int i = 0; i < n; i++) sum += t[i] + gap;
	return ZMAX(0, sum);
}

/* place: put the children there; else only measure */
static void grid(zl_ui_obj *o, const zl_ui_area *in, int aw, int ah, bool place, int *w, int *h)
{
	const zl_ui_ext *g = zl_ui_ext_of(o);
	int cw[TRACKS], rh[TRACKS], nc, nr, at = 0, gap = o->st.gap;
	*w = *h = 0;
	if (!g || !g->nc) return;
	*w = tracks(o, g, 0, aw, aw, NULL, cw, &nc);
	*h = tracks(o, g, 1, place ? ah : 0, aw, cw, rh, &nr);
	if (!place) return;
	cell_t k;
	for (zl_ui_obj *c = o->child; (c = next_cell(c, g->nc, &at, &k)); c = c->next) {
		const zl_ui_ext *e = zl_ui_ext_of(c);
		int x = 0, y = 0, W = -gap, H = -gap, cwid, chei, ax = e ? e->ax : ZL_UI_PLACE_STRETCH, ay = e ? e->ay : ZL_UI_PLACE_STRETCH;
		for (int i = 0; i < k.col && i < nc; i++) x += cw[i] + gap;
		for (int i = 0; i < k.row && i < nr; i++) y += rh[i] + gap;
		for (int i = k.col; i < k.col + k.cs && i < nc; i++) W += cw[i] + gap;
		for (int i = k.row; i < k.row + k.rs && i < nr; i++) H += rh[i] + gap;
		zl_ui_outer_size(c, ZMAX(0, W), ZMAX(0, H), &cwid, &chei);
		if (c->cls->keep_size) { if (ax == ZL_UI_PLACE_STRETCH) ax = ZL_UI_PLACE_CENTER; if (ay == ZL_UI_PLACE_STRETCH) ay = ZL_UI_PLACE_CENTER; }
		if (ax == ZL_UI_PLACE_STRETCH) cwid = W; else if (ax == ZL_UI_PLACE_CENTER) x += (W - cwid) / 2; else if (ax == ZL_UI_PLACE_END) x += W - cwid;
		if (ay == ZL_UI_PLACE_STRETCH) chei = H; else if (ay == ZL_UI_PLACE_CENTER) y += (H - chei) / 2; else if (ay == ZL_UI_PLACE_END) y += H - chei;
		zl_ui_place_outer(c, in->x0 + x - o->scroll_x, in->y0 + y - o->scroll_y, ZMAX(0, cwid), ZMAX(0, chei));
	}
}

bool zl_ui_set_grid(zl_ui_obj *o, const zl_coord *cols, int nc, const zl_coord *rows, int nr)
{
	zl_ui_ext *e = node(o);
	if (!e || nc < 1 || nc > TRACKS || nr < 0 || nr > TRACKS) return false;
	zl_coord *t = zl_ui_alloc(sizeof(zl_coord) * (size_t)(nc + nr));
	if (!t) return false;
	memcpy(t, cols, sizeof(zl_coord) * (size_t)nc);
	if (nr) memcpy(t + nc, rows, sizeof(zl_coord) * (size_t)nr);
	zl_ui_free(e->track);
	e->track = t; e->nc = (uint8_t)nc; e->nr = (uint8_t)nr;
	G.grid_fn = grid; o->layout = ZL_UI_LAYOUT_GRID;
	moved(o);
	return true;
}
void zl_ui_set_cell(zl_ui_obj *o, int col, int row, int cols, int rows)
{ zl_ui_ext *e = node(o); if (e) { e->col = (int8_t)col; e->row = (int8_t)row; e->cs = (uint8_t)ZCLAMP(cols, 1, TRACKS); e->rs = (uint8_t)ZCLAMP(rows, 1, TRACKS); moved(o); } }
void zl_ui_set_cell_place(zl_ui_obj *o, uint8_t across, uint8_t down) { zl_ui_ext *e = node(o); if (e) { e->ax = across; e->ay = down; moved(o); } }
