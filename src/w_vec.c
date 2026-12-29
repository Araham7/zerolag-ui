/* w_vec.c: fills shapes with curves and draws lines around them, with soft edges.
 * Each row of pixels is cut 5 times; between the crossings (by winding or even / odd) the exact width counts.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_vec.h"
#include <stdlib.h>

#define SUB 5
#define PI 3.14159265f

vmat vm_mul(vmat a, vmat b) { return (vmat){ a.a * b.a + a.c * b.b, a.b * b.a + a.d * b.b, a.a * b.c + a.c * b.d, a.b * b.c + a.d * b.d, a.a * b.e + a.c * b.f + a.e, a.b * b.e + a.d * b.f + a.f }; }
bool vm_inv(vmat m, vmat *o)
{
	float d = m.a * m.d - m.b * m.c;
	if (fabsf(d) < 1e-9f) return false;
	*o = (vmat){ m.d / d, -m.b / d, -m.c / d, m.a / d, (m.c * m.f - m.d * m.e) / d, (m.b * m.e - m.a * m.f) / d };
	return true;
}

/* ---- paths */
static bool grow(void **p, int *room, int need, size_t one)
{
	if (need <= *room) return true;
	int n = ZMAX(need, *room ? *room * 2 : 64);
	void *q = zl_ui_big_get((size_t)n * one);
	if (!q) return false;
	if (*p) { memcpy(q, *p, (size_t)*room * one); zl_ui_big_put(*p); }
	*p = q; *room = n;
	return true;
}
void vp_clear(vpath *p) { p->n = p->parts = 0; p->open = p->bad = false; p->cx = p->cy = p->sx = p->sy = 0; if (p->tol <= 0) p->tol = .2f; }
void vp_free(vpath *p) { zl_ui_big_put(p->p); zl_ui_big_put(p->end); memset(p, 0, sizeof *p); }
static void add(vpath *p, float x, float y)
{
	if (!(fabsf(x) < 1e6f) || !(fabsf(y) < 1e6f) || p->n > 200000 || !grow((void **)&p->p, &p->room, p->n + 1, sizeof *p->p)) { p->bad = true; return; }
	p->p[p->n++] = (vpt){ x, y }; p->end[p->parts - 1] = (uint32_t)p->n; p->cx = x; p->cy = y;
}
void vp_move(vpath *p, float x, float y)
{
	if (!grow((void **)&p->end, &p->proom, p->parts + 1, sizeof *p->end)) { p->bad = true; return; }
	p->parts++; p->open = true; p->sx = x; p->sy = y;
	add(p, x, y);
}
void vp_to(vpath *p, float x, float y) { if (!p->open) vp_move(p, p->sx, p->sy); if (p->open) add(p, x, y); }
void vp_curve(vpath *p, float x1, float y1, float x2, float y2, float x, float y)
{
	if (!p->open) vp_move(p, p->sx, p->sy);
	float x0 = p->cx, y0 = p->cy;
	/* so many pieces that none is further than tol from the curve */
	float ax = x0 - 2 * x1 + x2, ay = y0 - 2 * y1 + y2, bx = x1 - 2 * x2 + x, by = y1 - 2 * y2 + y, d = sqrtf(ZMAX(ax * ax + ay * ay, bx * bx + by * by)), nf = sqrtf(d * .75f / p->tol);
	int n = nf < 64 ? (int)nf + 1 : 64;
	for (int i = 1; i <= n; i++) {
		float t = (float)i / (float)n, u = 1 - t, a = u * u * u, b = 3 * u * u * t, c = 3 * u * t * t, e = t * t * t;
		add(p, a * x0 + b * x1 + c * x2 + e * x, a * y0 + b * y1 + c * y2 + e * y);
	}
}
void vp_arc(vpath *p, float rx, float ry, float turn, bool large, bool sweep, float x, float y)
{
	if (!p->open) vp_move(p, p->sx, p->sy);
	float x0 = p->cx, y0 = p->cy;
	rx = fabsf(rx); ry = fabsf(ry);
	if (rx < 1e-6f || ry < 1e-6f) { vp_to(p, x, y); return; }
	if (x0 == x && y0 == y) return;
	float co = cosf(turn * PI / 180), si = sinf(turn * PI / 180), dx = (x0 - x) / 2, dy = (y0 - y) / 2, u = co * dx + si * dy, v = -si * dx + co * dy, l = u * u / (rx * rx) + v * v / (ry * ry);
	if (l > 1) { rx *= sqrtf(l); ry *= sqrtf(l); }
	float q = rx * rx * v * v + ry * ry * u * u, k = q > 0 ? sqrtf(ZMAX(0, (rx * rx * ry * ry - q) / q)) : 0;
	if (large == sweep) k = -k;
	float cu = k * rx * v / ry, cv = -k * ry * u / rx, cx = co * cu - si * cv + (x0 + x) / 2, cy = si * cu + co * cv + (y0 + y) / 2;
	float a0 = atan2f((v - cv) / ry, (u - cu) / rx), a1 = atan2f((-v - cv) / ry, (-u - cu) / rx) - a0;
	if (sweep && a1 < 0) a1 += 2 * PI;
	if (!sweep && a1 > 0) a1 -= 2 * PI;
	int n = ZCLAMP((int)(fabsf(a1) * sqrtf(ZMAX(rx, ry) / (8 * p->tol))) + 1, 2, 128);
	for (int i = 1; i < n; i++) { float a = a0 + a1 * (float)i / (float)n, c = rx * cosf(a), s = ry * sinf(a); add(p, cx + co * c - si * s, cy + si * c + co * s); }
	add(p, x, y);
}
void vp_close(vpath *p)
{
	if (!p->open) return;
	p->end[p->parts - 1] |= 0x80000000u; p->open = false; p->cx = p->sx; p->cy = p->sy;
}
void vp_ellipse(vpath *p, float cx, float cy, float rx, float ry)
{
	vp_move(p, cx + rx, cy); vp_arc(p, rx, ry, 0, false, true, cx - rx, cy); vp_arc(p, rx, ry, 0, false, true, cx + rx, cy); vp_close(p);
}
void vp_rect(vpath *p, float x, float y, float w, float h, float rx, float ry)
{
	rx = ZMIN(rx, w / 2); ry = ZMIN(ry, h / 2);
	if (rx <= 0 || ry <= 0) { vp_move(p, x, y); vp_to(p, x + w, y); vp_to(p, x + w, y + h); vp_to(p, x, y + h); vp_close(p); return; }
	vp_move(p, x + rx, y); vp_to(p, x + w - rx, y); vp_arc(p, rx, ry, 0, false, true, x + w, y + ry); vp_to(p, x + w, y + h - ry); vp_arc(p, rx, ry, 0, false, true, x + w - rx, y + h);
	vp_to(p, x + rx, y + h); vp_arc(p, rx, ry, 0, false, true, x, y + h - ry); vp_to(p, x, y + ry); vp_arc(p, rx, ry, 0, false, true, x + rx, y); vp_close(p);
}
static int part(const vpath *p, int i, int *a, bool *closed) { *a = i ? (int)(p->end[i - 1] & 0x7fffffff) : 0; *closed = p->end[i] >> 31; return (int)(p->end[i] & 0x7fffffff); }

void vp_trim(const vpath *p, float from, float to, bool each, vpath *o)
{
	float all = 0, done = 0;
	for (int k = 0; k < 2; k++) for (int i = 0; i < p->parts; i++) {
		int a; bool cl;
		int b = part(p, i, &a, &cl), n = b - a + cl;
		float len = 0;
		for (int j = 1; j < n; j++) { vpt u = p->p[a + j - 1], v = p->p[j == b - a ? a : a + j]; len += hypotf(v.x - u.x, v.y - u.y); }
		if (!k) { all += len; continue; }
		float whole = each ? len : all, base = each ? 0 : done;
		for (int turn = 0; turn < 2; turn++) {                       /* over the end: on from the start */
			float s = (from - (float)turn) * whole - base, e = (to - (float)turn) * whole - base, at = 0;
			bool pen = false;
			if (e <= 0 || s >= len || e <= s) continue;
			for (int j = 1; j < n; j++) {
				vpt u = p->p[a + j - 1], v = p->p[j == b - a ? a : a + j];
				float l = hypotf(v.x - u.x, v.y - u.y), x0 = ZMAX(s, at), x1 = ZMIN(e, at + l);
				if (l > 0 && x1 > x0) {
					float t = (x0 - at) / l, q = (x1 - at) / l;
					if (!pen) { vp_move(o, u.x + (v.x - u.x) * t, u.y + (v.y - u.y) * t); pen = true; }
					vp_to(o, u.x + (v.x - u.x) * q, u.y + (v.y - u.y) * q);
				}
				at += l;
			}
		}
		done += len;
	}
}

/* ---- filling */
typedef struct { float x, y0, y1, dx; int8_t dir; } edge;       /* x at y0, dx for each 1 of y */
typedef struct { edge *e; int n, room; float x0, y0, x1, y1; bool bad; } edges;
static void line(edges *s, vpt a, vpt b)
{
	s->x0 = ZMIN(s->x0, ZMIN(a.x, b.x)); s->x1 = ZMAX(s->x1, ZMAX(a.x, b.x)); s->y0 = ZMIN(s->y0, ZMIN(a.y, b.y)); s->y1 = ZMAX(s->y1, ZMAX(a.y, b.y));
	if (a.y == b.y || s->bad) return;
	if (!grow((void **)&s->e, &s->room, s->n + 1, sizeof *s->e)) { s->bad = true; return; }
	edge *e = &s->e[s->n++];
	e->dir = 1;
	if (a.y > b.y) { vpt t = a; a = b; b = t; e->dir = -1; }
	e->x = a.x; e->y0 = a.y; e->y1 = b.y; e->dx = (b.x - a.x) / (b.y - a.y);
}
static int by_y(const void *a, const void *b) { float p = ((const edge *)a)->y0, q = ((const edge *)b)->y0; return p < q ? -1 : p > q; }

static uint32_t paint_at(const vpaint *c, const vmat *inv, float x, float y)
{
	if (!c->kind || c->n < 2) return c->c[0];
	vpt p = vm_at(*inv, x, y);
	float t;
	if (c->kind == 1) { float dx = c->x1 - c->x0, dy = c->y1 - c->y0, l = dx * dx + dy * dy; t = l > 0 ? ((p.x - c->x0) * dx + (p.y - c->y0) * dy) / l : 1; }
	else {                                                   /* the point where the line from the focus meets the circle */
		float dx = p.x - c->fx, dy = p.y - c->fy, gx = c->fx - c->x0, gy = c->fy - c->y0, a = dx * dx + dy * dy, b = dx * gx + dy * gy, k = gx * gx + gy * gy - c->r * c->r, q = b * b - a * k;
		t = a <= 0 || c->r <= 0 ? 0 : a / ZMAX(1e-6f, -b + sqrtf(ZMAX(0, q)));
	}
	if (c->spread == 1) { t = fmodf(fabsf(t), 2); if (t > 1) t = 2 - t; } else if (c->spread == 2) t -= floorf(t);
	if (t <= c->at[0]) return c->c[0];
	for (int i = 1; i < c->n; i++) if (t <= c->at[i]) {
		float l = c->at[i] - c->at[i - 1], k = l > 0 ? (t - c->at[i - 1]) / l : 1;
		uint32_t a = c->c[i - 1], b = c->c[i], o = 0;
		for (int s = 0; s < 32; s += 8) { float u = (float)(a >> s & 255), v = (float)(b >> s & 255); o |= (uint32_t)(u + (v - u) * k + .5f) << s; }
		return o;
	}
	return c->c[c->n - 1];
}

static void fill(vpic *o, edges *s, const vpaint *c, float opa, bool evenodd)
{
	int x0 = (int)ZCLAMP(floorf(s->x0), 0.f, (float)o->w), x1 = (int)ZCLAMP(ceilf(s->x1), 0.f, (float)o->w), y0 = (int)ZCLAMP(floorf(s->y0), 0.f, (float)o->h), y1 = (int)ZCLAMP(ceilf(s->y1), 0.f, (float)o->h);
	vmat inv = VM_ONE;
	if (o->x1) { x0 = ZMAX(x0, o->x0); y0 = ZMAX(y0, o->y0); x1 = ZMIN(x1, o->x1); y1 = ZMIN(y1, o->y1); }
	if (s->bad) { o->bad = true; return; }
	if (!s->n || x1 <= x0 || y1 <= y0 || opa <= 0 || (c->kind && !vm_inv(c->m, &inv))) return;
	qsort(s->e, (size_t)s->n, sizeof *s->e, by_y);
	float *cov = zl_ui_big_get((size_t)(x1 - x0 + 2) * sizeof *cov);
	int *act = zl_ui_big_get((size_t)s->n * sizeof *act), na = 0, next = 0;
	typedef struct { float x; int d; } cross;
	cross *cr = zl_ui_big_get((size_t)s->n * sizeof *cr);
	if (!cov || !act || !cr) { o->bad = true; goto out; }
	for (int y = y0; y < y1; y++) {
		bool any = false;
		memset(cov, 0, (size_t)(x1 - x0 + 2) * sizeof *cov);
		for (int q = 0; q < SUB; q++) {
			float yy = (float)y + ((float)q + .5f) / SUB;
			while (next < s->n && s->e[next].y0 <= yy) act[na++] = next++;
			int n = 0;
			for (int i = 0; i < na;) {
				const edge *e = &s->e[act[i]];
				if (e->y1 <= yy) { act[i] = act[--na]; continue; }
				float x = e->x + (yy - e->y0) * e->dx;
				int j = n++;
				while (j > 0 && cr[j - 1].x > x) { cr[j] = cr[j - 1]; j--; }
				cr[j].x = x; cr[j].d = e->dir; i++;
			}
			int w = 0;
			for (int i = 0; i + 1 < n; i++) {
				w += evenodd ? 1 : cr[i].d;
				if (evenodd ? !(w & 1) : !w) continue;
				float a = ZMAX(cr[i].x, (float)x0) - (float)x0, b = ZMIN(cr[i + 1].x, (float)x1) - (float)x0;
				if (b <= a) continue;
				any = true;
				int ia = (int)a, ib = (int)b;                /* cov holds changes: whole pixels cost nothing */
				if (ia == ib) { float m = b - a; cov[ia] += m; cov[ia + 1] -= m; continue; }
				float fa = 1 - (a - (float)ia), fb = b - (float)ib;
				cov[ia] += fa; cov[ia + 1] += 1 - fa; cov[ib] -= 1 - fb; cov[ib + 1] -= fb;
			}
		}
		if (!any) continue;
		float run = 0;
		uint32_t *p = o->px + (size_t)y * (size_t)o->w + x0;
		for (int x = x0; x < x1; x++, p++) {
			run += cov[x - x0];
			float k = run * (1.f / SUB);
			if (k < .004f) continue;
			if (o->mask) { uint8_t m = o->mask[(size_t)y * (size_t)o->w + (size_t)x]; if (!m) continue; k *= (float)m * (1 / 255.f); }
			uint32_t v = paint_at(c, &inv, (float)x + .5f, (float)y + .5f), d = *p, r = 0;
			unsigned a = (unsigned)((float)(v >> 24) * ZMIN(k, 1.f) * opa + .5f);
			if (!a) continue;
			unsigned na_ = 255 - a;
			for (int b = 0; b < 24; b += 8) r |= (((v >> b & 255) * a + (d >> b & 255) * na_ + 127) / 255) << b;
			*p = r | (a + ((d >> 24) * na_ + 127) / 255) << 24;
		}
	}
out:
	zl_ui_big_put(cov); zl_ui_big_put(act); zl_ui_big_put(cr);
}
#define EDGES { NULL, 0, 0, 1e9f, 1e9f, -1e9f, -1e9f, false }

void vec_fill(vpic *o, const vpath *p, vmat m, const vpaint *c, float opa, bool evenodd)
{
	edges s = EDGES;
	if (p->bad) o->bad = true;
	for (int i = 0; i < p->parts; i++) {
		int a; bool cl;
		int b = part(p, i, &a, &cl);
		if (b - a < 2) continue;
		vpt f = vm_at(m, p->p[a].x, p->p[a].y), l = f;
		for (int j = a + 1; j < b; j++) { vpt q = vm_at(m, p->p[j].x, p->p[j].y); line(&s, l, q); l = q; }
		line(&s, l, f);
	}
	fill(o, &s, c, opa, evenodd);
	zl_ui_big_put(s.e);
}

/* ---- lines: a box for each piece, and something at each corner; all turn the same way, so they add up */
static void poly(edges *s, vmat m, const vpt *p, int n)
{
	float area = 0;
	vpt q[34];
	for (int i = 0; i < n; i++) q[i] = vm_at(m, p[i].x, p[i].y);
	for (int i = 0; i < n; i++) { vpt a = q[i], b = q[(i + 1) % n]; area += a.x * b.y - b.x * a.y; }
	for (int i = 0; i < n; i++) if (area > 0) line(s, q[i], q[(i + 1) % n]); else line(s, q[(i + 1) % n], q[i]);
}
static void round_at(edges *s, vmat m, vpt c, float r)
{
	vpt q[32];
	int n = ZCLAMP((int)(sqrtf(r * vm_scale(m)) * 5) + 4, 6, 32);
	for (int i = 0; i < n; i++) q[i] = (vpt){ c.x + r * cosf(2 * PI * (float)i / (float)n), c.y + r * sinf(2 * PI * (float)i / (float)n) };
	poly(s, m, q, n);
}
static void corner(edges *s, vmat m, vpt a, vpt c, vpt b, const vline *l)
{
	float r = l->width / 2, la = hypotf(c.x - a.x, c.y - a.y), lb = hypotf(b.x - c.x, b.y - c.y);
	if (la <= 0 || lb <= 0) return;
	if (l->join == 1) { round_at(s, m, c, r); return; }
	float ux = (c.x - a.x) / la, uy = (c.y - a.y) / la, vx = (b.x - c.x) / lb, vy = (b.y - c.y) / lb, cr = ux * vy - uy * vx, co = ux * vx + uy * vy, side = cr > 0 ? 1.f : -1.f;
	if (fabsf(cr) < 1e-5f && co > 0) return;
	vpt q[4] = { c, { c.x + side * uy * r, c.y - side * ux * r }, { 0, 0 }, { c.x + side * vy * r, c.y - side * vx * r } };
	float half = sqrtf(ZMAX(0, (1 + co) / 2));               /* cos of half the turn; miter = 1 / half */
	if (l->join == 0 && half > 0 && 1 / half <= l->miter) {
		float mx = q[1].x + q[3].x - 2 * c.x, my = q[1].y + q[3].y - 2 * c.y, ml = hypotf(mx, my);
		if (ml > 0) { q[2] = (vpt){ c.x + mx / ml * r / half, c.y + my / ml * r / half }; poly(s, m, q, 4); return; }
	}
	q[2] = q[3]; poly(s, m, q, 3);
}
static void stroke(edges *s, vmat m, const vpt *p, int n, bool closed, const vline *l)
{
	float r = l->width / 2;
	if (n == 1 || (n == 2 && p[0].x == p[1].x && p[0].y == p[1].y)) { if (l->cap == 1) round_at(s, m, p[0], r); else if (l->cap == 2) { vpt q[4] = { { p[0].x - r, p[0].y - r }, { p[0].x + r, p[0].y - r }, { p[0].x + r, p[0].y + r }, { p[0].x - r, p[0].y + r } }; poly(s, m, q, 4); } return; }
	int segs = closed ? n : n - 1;
	for (int i = 0; i < segs; i++) {
		vpt a = p[i], b = p[(i + 1) % n];
		float d = hypotf(b.x - a.x, b.y - a.y);
		if (d <= 0) continue;
		float ux = (b.x - a.x) / d, uy = (b.y - a.y) / d;
		if (!closed && l->cap == 2 && !i) { a.x -= ux * r; a.y -= uy * r; }
		if (!closed && l->cap == 2 && i == segs - 1) { b.x += ux * r; b.y += uy * r; }
		vpt q[4] = { { a.x + uy * r, a.y - ux * r }, { b.x + uy * r, b.y - ux * r }, { b.x - uy * r, b.y + ux * r }, { a.x - uy * r, a.y + ux * r } };
		poly(s, m, q, 4);
		if (closed || i < segs - 1) corner(s, m, p[i], p[(i + 1) % n], p[(i + 2) % n], l);
	}
	if (!closed && l->cap == 1) { round_at(s, m, p[0], r); round_at(s, m, p[n - 1], r); }
}
void vec_line(vpic *o, const vpath *p, vmat m, const vline *l0, const vpaint *c, float opa)
{
	edges s = EDGES;
	vline l = *l0;
	float px = l.width * vm_scale(m), sum = 0;
	if (p->bad) o->bad = true;
	if (px <= 0) return;
	if (px < 1) { opa *= px; l.width /= px; }                 /* thinner than a pixel: one pixel, paler */
	for (int i = 0; i < l.ndash; i++) sum += l.dash[i];
	vpath cut = { 0 };
	for (int i = 0; i < p->parts; i++) {
		int a; bool cl;
		int b = part(p, i, &a, &cl);
		vpt *q = p->p + a;
		int n = b - a;
		while (cl && n > 1 && q[n - 1].x == q[0].x && q[n - 1].y == q[0].y) n--;
		if (sum <= 0) { stroke(&s, m, q, n, cl && n > 2, &l); continue; }
		/* dashes */
		int k = 0; float left, off = fmodf(l.dash_at, sum * 2);
		if (off < 0) off += sum * 2;
		while (off >= l.dash[k % l.ndash]) { off -= l.dash[k % l.ndash]; k++; }
		left = l.dash[k % l.ndash] - off;
		vp_clear(&cut); if (!(k & 1)) vp_move(&cut, q[0].x, q[0].y);
		for (int j = 1, guard = 0; j < n + cl; j++) {
			vpt u = q[j - 1], v = q[j % n];
			float d = hypotf(v.x - u.x, v.y - u.y), at = 0;
			while (d - at > left && guard++ < 20000) {
				at += left; k++;
				float x = u.x + (v.x - u.x) * at / d, y = u.y + (v.y - u.y) * at / d;
				if (k & 1) vp_to(&cut, x, y); else vp_move(&cut, x, y);
				left = l.dash[k % l.ndash];
			}
			left -= d - at;
			if (!(k & 1)) vp_to(&cut, v.x, v.y);
		}
		for (int z = 0; z < cut.parts; z++) { int e; bool no; int f = part(&cut, z, &e, &no); stroke(&s, m, cut.p + e, f - e, false, &l); }
	}
	vp_free(&cut);
	fill(o, &s, c, opa, false);
	zl_ui_big_put(s.e);
}

void vec_straight(uint32_t *p, size_t n)
{
	for (; n; n--, p++) {
		unsigned a = *p >> 24;
		if (a == 255 || !a) continue;
		uint32_t c = *p & 0xff000000u;
		for (int k = 0; k < 24; k += 8) c |= ZMIN(255u, ((*p >> k & 255) * 255 + a / 2) / a) << k;
		*p = c;
	}
}
