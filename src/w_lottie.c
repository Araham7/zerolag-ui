/* w_lottie.c: plays Lottie animations (Bodymovin .json from After Effects, LottieFiles): shape, solid, group and
 * composition layers, pictures in the file, parents, masks, track mattes, fills, lines, dashes, gradients, trim, repeater, easing.
 * Not: text, pictures beside the file, effects, expressions, 3D layers.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_vec.h"

/* ---- JSON: every value one node, in one block of memory */
enum { J_NULL, J_NUM, J_STR, J_LIST, J_OBJ };
typedef struct zl_jn { const char *key; uint32_t next, child; float num; uint16_t klen; uint8_t type; } zl_jn;       /* a text: child = where, num = how long */
typedef struct { const char *s, *p, *e; zl_jn *n; uint32_t count, room; int deep; } jparse;
typedef struct { const zl_jn *n; const char *text; } jroot;

static void ws(jparse *j) { while (j->p < j->e && (*j->p == ' ' || *j->p == '\n' || *j->p == '\r' || *j->p == '\t')) j->p++; }
static uint32_t value(jparse *j)
{
	ws(j);
	if (j->p >= j->e || j->deep > 60 || j->count >= j->room) return 0;
	uint32_t me = j->count++;
	zl_jn v; memset(&v, 0, sizeof v);
	char c = *j->p;
	if (c == '{' || c == '[') {
		uint32_t last = 0;
		v.type = c == '{' ? J_OBJ : J_LIST; j->p++; j->deep++;
		for (;;) {
			const char *k = NULL; int kl = 0;
			ws(j);
			if (j->p >= j->e) return 0;
			if (*j->p == ',') { j->p++; continue; }
			if (*j->p == '}' || *j->p == ']') { j->p++; break; }
			if (c == '{') { if (*j->p != '"') return 0; k = ++j->p; while (j->p < j->e && *j->p != '"') { if (*j->p == '\\') j->p++; j->p++; } if (j->p >= j->e) return 0; kl = (int)(j->p - k); j->p++; ws(j); if (j->p >= j->e || *j->p != ':') return 0; j->p++; }
			uint32_t q = value(j);
			if (!q) return 0;
			if (j->n) { j->n[q].key = k; j->n[q].klen = (uint16_t)ZMIN(kl, 65535); if (last) j->n[last].next = q; else v.child = q; }
			last = q;
		}
		j->deep--;
	} else if (c == '"') {
		const char *s = ++j->p;
		while (j->p < j->e && *j->p != '"') { if (*j->p == '\\') j->p++; j->p++; }
		if (j->p >= j->e) return 0;
		v.type = J_STR; v.child = (uint32_t)(s - j->s); v.num = (float)(j->p - s); j->p++;
	} else if (c == 't' || c == 'f' || c == 'n') { v.type = c == 'n' ? J_NULL : J_NUM; v.num = c == 't'; while (j->p < j->e && *j->p >= 'a' && *j->p <= 'z') j->p++; }
	else {
		double x = 0, f = 1; bool neg = false, any = false;
		if (*j->p == '-') { neg = true; j->p++; }
		while (j->p < j->e && *j->p >= '0' && *j->p <= '9') { x = x * 10 + (*j->p++ - '0'); any = true; }
		if (j->p < j->e && *j->p == '.') { j->p++; while (j->p < j->e && *j->p >= '0' && *j->p <= '9') { x += (*j->p++ - '0') * (f *= .1); any = true; } }
		if (!any) return 0;
		if (j->p < j->e && (*j->p == 'e' || *j->p == 'E')) { int q = 0; bool m = false; j->p++; if (j->p < j->e && (*j->p == '-' || *j->p == '+')) m = *j->p++ == '-'; while (j->p < j->e && *j->p >= '0' && *j->p <= '9') { q = ZMIN(60, q * 10 + *j->p - '0'); j->p++; } while (q--) x = m ? x * .1 : x * 10; }
		v.type = J_NUM; v.num = (float)(neg ? -x : x);
	}
	if (j->n) { const char *k = j->n[me].key; uint16_t kl = j->n[me].klen; j->n[me] = v; j->n[me].key = k; j->n[me].klen = kl; }
	return me ? me : 0xffffffffu;
}

typedef struct { zl_ui_obj o; char *own; const char *s; size_t bytes; zl_jn *n; float w, h, fr, ip, op, at, speed; uint32_t t, *px; int pw, ph; bool play, loop, dirty; zl_ui_image_dsc *pics; int npics; } lot_t;
typedef struct { const zl_jn *all; const char *text; vpic pic; vpath path, cut; float f; int deep, ntrim; const zl_jn *assets, *trims[16]; float hh; const zl_ui_image_dsc *pics; } ctx;

static const zl_jn *kid(const ctx *c, const zl_jn *o) { return o && o->child && (o->type == J_OBJ || o->type == J_LIST) ? &c->all[o->child] : NULL; }
static const zl_jn *sib(const ctx *c, const zl_jn *o) { return o->next ? &c->all[o->next] : NULL; }
static const zl_jn *get(const ctx *c, const zl_jn *o, const char *k)
{
	size_t n = strlen(k);
	if (!o || o->type != J_OBJ) return NULL;
	for (const zl_jn *q = kid(c, o); q; q = sib(c, q)) if (q->klen == n && !memcmp(q->key, k, n)) return q;
	return NULL;
}
static float numb(const zl_jn *n, float def) { return n && n->type == J_NUM ? n->num : def; }
static float val(const ctx *c, const zl_jn *o, const char *k, float def) { return numb(get(c, o, k), def); }
static bool is(const ctx *c, const zl_jn *n, const char *t) { return n && n->type == J_STR && (size_t)n->num == strlen(t) && !memcmp(c->text + n->child, t, strlen(t)); }
static int list(const ctx *c, const zl_jn *n, float *o, int max)      /* numbers of a list, or one number */
{
	int i = 0;
	if (!n) return 0;
	if (n->type == J_NUM) { o[0] = n->num; return 1; }
	for (const zl_jn *q = kid(c, n); q && i < max; q = sib(c, q)) o[i++] = numb(q, 0);
	return i;
}

/* ---- values that change in time */
static float ease(float x1, float y1, float x2, float y2, float x)      /* a curve from 0, 0 to 1, 1 */
{
	if (x1 == y1 && x2 == y2) return x;
	float lo = 0, hi = 1, t = x;
	for (int i = 0; i < 18; i++) { float u = 1 - t, v = 3 * u * u * t * x1 + 3 * u * t * t * x2 + t * t * t; if (fabsf(v - x) < 1e-4f) break; if (v < x) lo = t; else hi = t; t = (lo + hi) / 2; }
	float u = 1 - t;
	return 3 * u * u * t * y1 + 3 * u * t * t * y2 + t * t * t;
}
static float pick(const ctx *c, const zl_jn *o, const char *k, int i, float def) { float v[4]; int n = list(c, get(c, o, k), v, 4); return n ? v[ZMIN(i, n - 1)] : def; }
/* where we are between two keys: *a, *b and how far for number i; false = standing still at *a */
static bool keys(const ctx *c, const zl_jn *k, const zl_jn **a, const zl_jn **b)
{
	*a = kid(c, k); *b = NULL;
	if (!*a) return false;
	while ((*b = sib(c, *a)) != NULL && val(c, *b, "t", 0) <= c->f) *a = *b;
	return *b && val(c, *a, "t", 0) <= c->f && !val(c, *a, "h", 0);
}
static float along(const ctx *c, const zl_jn *a, const zl_jn *b, int i)
{
	float t0 = val(c, a, "t", 0), t1 = val(c, b, "t", 0), x = t1 > t0 ? (c->f - t0) / (t1 - t0) : 1;
	const zl_jn *o = get(c, a, "o"), *in = get(c, a, "i");
	if (!o || !in) return x;
	return ease(pick(c, o, "x", i, 0), pick(c, o, "y", i, 0), pick(c, in, "x", i, 1), pick(c, in, "y", i, 1), x);
}
static bool moving(const ctx *c, const zl_jn *k) { const zl_jn *f = k && k->type == J_LIST ? kid(c, k) : NULL; return f && f->type == J_OBJ; }
static int prop(const ctx *c, const zl_jn *p, float *o, int max)
{
	const zl_jn *k = p ? get(c, p, "k") : NULL, *a, *b;
	if (!k) return p && p->type != J_OBJ ? list(c, p, o, max) : 0;
	if (!moving(c, k)) return list(c, k, o, max);
	bool go = keys(c, k, &a, &b);
	const zl_jn *s = get(c, a, "s");
	if (!s && a != kid(c, k)) { for (const zl_jn *q = kid(c, k); q && q != a; q = sib(c, q)) if (get(c, q, "e")) s = get(c, q, "e"); else if (get(c, q, "s")) s = get(c, q, "s"); }      /* old files: the last key has no value */
	int n = list(c, s, o, max);
	if (!go) return n;
	const zl_jn *e = get(c, a, "e"); if (!e) e = get(c, b, "s");
	float v[8 * V_STOPS]; int m = list(c, e, v, ZMIN(8 * V_STOPS, max));
	const zl_jn *to = get(c, a, "to"), *ti = get(c, a, "ti");
	if (to && ti && n >= 2 && m >= 2) {                          /* a place that moves on a curve: even speed along it */
		float p1[3] = { 0, 0, 0 }, p2[3] = { 0, 0, 0 };
		list(c, to, p1, 3); list(c, ti, p2, 3);
		if (p1[0] != 0 || p1[1] != 0 || p2[0] != 0 || p2[1] != 0) {
			float t = along(c, a, b, 0), len[25], sum = 0, px = o[0], py = o[1], X[25], Y[25];
			for (int i = 0; i <= 24; i++) { float q = (float)i / 24, u = 1 - q; X[i] = u * u * u * o[0] + 3 * u * u * q * (o[0] + p1[0]) + 3 * u * q * q * (v[0] + p2[0]) + q * q * q * v[0]; Y[i] = u * u * u * o[1] + 3 * u * u * q * (o[1] + p1[1]) + 3 * u * q * q * (v[1] + p2[1]) + q * q * q * v[1]; sum += hypotf(X[i] - px, Y[i] - py); len[i] = sum; px = X[i]; py = Y[i]; }
			float want = t * sum; int i = 1; while (i < 24 && len[i] < want) i++;
			float l = len[i] - len[i - 1], q = l > 0 ? (want - len[i - 1]) / l : 0;
			o[0] = X[i - 1] + (X[i] - X[i - 1]) * q; o[1] = Y[i - 1] + (Y[i] - Y[i - 1]) * q;
			return n;
		}
	}
	float one_ = n > 4 ? along(c, a, b, 0) : 0;
	for (int i = 0; i < n && i < m; i++) o[i] += (v[i] - o[i]) * (n > 4 ? one_ : along(c, a, b, i));
	return n;
}
static float one(const ctx *c, const zl_jn *o, const char *k, float def) { float v[4]; return prop(c, get(c, o, k), v, 4) ? v[0] : def; }

#define RAD 0.01745329252f
static vmat place(const ctx *c, const zl_jn *t, float times)            /* a transform; times: how often (repeater) */
{
	float p[3] = { 0, 0, 0 }, a[3] = { 0, 0, 0 }, s[3] = { 100, 100, 100 };
	const zl_jn *pp = get(c, t, "p");
	if (pp && val(c, pp, "s", 0)) { p[0] = one(c, pp, "x", 0); p[1] = one(c, pp, "y", 0); } else prop(c, pp, p, 3);
	prop(c, get(c, t, "a"), a, 3); prop(c, get(c, t, "s"), s, 3);
	float r = one(c, t, "r", get(c, t, "rz") ? one(c, t, "rz", 0) : 0) * RAD, sk = one(c, t, "sk", 0) * RAD, sa = one(c, t, "sa", 0) * RAD, sx = s[0] / 100 * cosf(one(c, t, "ry", 0) * RAD), sy = s[1] / 100 * cosf(one(c, t, "rx", 0) * RAD);
	if (times != 1) { p[0] *= times; p[1] *= times; r *= times; sx = powf(fabsf(sx), times); sy = powf(fabsf(sy), times); }
	vmat m = { cosf(r), sinf(r), -sinf(r), cosf(r), p[0], p[1] };
	if (times != 1) { m.e += a[0]; m.f += a[1]; }
	if (sk != 0) { vmat u = { cosf(sa), sinf(sa), -sinf(sa), cosf(sa), 0, 0 }, w = { 1, 0, tanf(-sk), 1, 0, 0 }, v = { cosf(sa), -sinf(sa), sinf(sa), cosf(sa), 0, 0 }; m = vm_mul(m, vm_mul(u, vm_mul(w, v))); }
	return vm_mul(m, (vmat){ sx, 0, 0, sy, -a[0] * sx, -a[1] * sy });
}

/* ---- paths */
static void curve(vpath *o, vmat m, float x1, float y1, float x2, float y2, float x, float y) { vpt a = vm_at(m, x1, y1), b = vm_at(m, x2, y2), e = vm_at(m, x, y); vp_curve(o, a.x, a.y, b.x, b.y, e.x, e.y); }
static void ellipse(vpath *o, vmat m, float x, float y, float rx, float ry)
{
	const float k = .5522848f; vpt a = vm_at(m, x, y - ry);
	vp_move(o, a.x, a.y); curve(o, m, x + k * rx, y - ry, x + rx, y - k * ry, x + rx, y); curve(o, m, x + rx, y + k * ry, x + k * rx, y + ry, x, y + ry);
	curve(o, m, x - k * rx, y + ry, x - rx, y + k * ry, x - rx, y); curve(o, m, x - rx, y - k * ry, x - k * rx, y - ry, x, y - ry); vp_close(o);
}
static void to(vpath *o, vmat m, float x, float y, bool first) { vpt p = vm_at(m, x, y); if (first) vp_move(o, p.x, p.y); else vp_to(o, p.x, p.y); }
static void round_box(vpath *o, vmat m, float x, float y, float w, float h, float r)
{
	r = ZMIN(r, ZMIN(w, h) / 2); const float k = .4477152f * r;
	if (r <= 0) { to(o, m, x + w, y, true); to(o, m, x + w, y + h, false); to(o, m, x, y + h, false); to(o, m, x, y, false); vp_close(o); return; }
	to(o, m, x + w, y + r, true); to(o, m, x + w, y + h - r, false); curve(o, m, x + w, y + h - k, x + w - k, y + h, x + w - r, y + h); to(o, m, x + r, y + h, false); curve(o, m, x + k, y + h, x, y + h - k, x, y + h - r);
	to(o, m, x, y + r, false); curve(o, m, x, y + k, x + k, y, x + r, y); to(o, m, x + w - r, y, false); curve(o, m, x + w - k, y, x + w, y + k, x + w, y + r); vp_close(o);
}
/* a drawn shape { v, i, o, c }; between two of them when b is there */
static void bezier(const ctx *c, const zl_jn *a, const zl_jn *b, float t, vpath *o, vmat m)
{
	if (a && a->type == J_LIST) a = kid(c, a);
	if (b && b->type == J_LIST) b = kid(c, b);
	if (!a) return;
	const zl_jn *q[6] = { kid(c, get(c, a, "v")), kid(c, get(c, a, "i")), kid(c, get(c, a, "o")), NULL, NULL, NULL };
	if (b) { q[3] = kid(c, get(c, b, "v")); q[4] = kid(c, get(c, b, "i")); q[5] = kid(c, get(c, b, "o")); }
	float f[6] = { 0, 0, 0, 0, 0, 0 }, l[6] = { 0, 0, 0, 0, 0, 0 }; bool first = true, closed = val(c, a, "c", 0) != 0;
	while (q[0] && q[1] && q[2]) {
		float p[6] = { 0, 0, 0, 0, 0, 0 };                    /* point, its way in, its way out */
		for (int i = 0; i < 3; i++) { list(c, q[i], p + 2 * i, 2); if (b && q[i + 3]) { float r[2] = { 0, 0 }; list(c, q[i + 3], r, 2); p[2 * i] += (r[0] - p[2 * i]) * t; p[2 * i + 1] += (r[1] - p[2 * i + 1]) * t; } }
		if (first) { to(o, m, p[0], p[1], true); memcpy(f, p, sizeof f); first = false; }
		else curve(o, m, l[0] + l[4], l[1] + l[5], p[0] + p[2], p[1] + p[3], p[0], p[1]);
		memcpy(l, p, sizeof l);
		for (int i = 0; i < 6; i++) if (q[i]) q[i] = sib(c, q[i]);
	}
	if (!first && closed) { curve(o, m, l[0] + l[4], l[1] + l[5], f[0] + f[2], f[1] + f[3], f[0], f[1]); vp_close(o); }
}
static void drawn(const ctx *c, const zl_jn *ks, vpath *o, vmat m)
{
	const zl_jn *k = get(c, ks, "k"), *a, *b;
	if (!k) return;
	if (k->type == J_LIST && kid(c, k) && get(c, kid(c, k), "t")) {
		bool go = keys(c, k, &a, &b); const zl_jn *s = get(c, a, "s"), *e = get(c, a, "e");
		if (!s) { for (const zl_jn *q = kid(c, k); q && q != a; q = sib(c, q)) s = get(c, q, "e") ? get(c, q, "e") : get(c, q, "s"); }
		if (!e && b) e = get(c, b, "s");
		bezier(c, s, go ? e : NULL, go ? along(c, a, b, 0) : 0, o, m);
	} else bezier(c, k, NULL, 0, o, m);
}
static void star(const ctx *c, const zl_jn *s, vpath *o, vmat m)
{
	float p[2] = { 0, 0 }; prop(c, get(c, s, "p"), p, 2);
	int n = ZCLAMP((int)(one(c, s, "pt", 5) + .5f), 2, 200); bool st = val(c, s, "sy", 1) < 2;
	float r = one(c, s, "r", 0) - 90, oR = one(c, s, "or", 0), iR = st ? one(c, s, "ir", 0) : 0, os = one(c, s, "os", 0) / 100, is_ = st ? one(c, s, "is", 0) / 100 : 0, d = val(c, s, "d", 1) == 3 ? -1.f : 1.f;
	int k = st ? 2 * n : n; float step = 2 * 3.14159265f / (float)k * d, px = 0, py = 0, pr = 0;
	for (int i = 0; i <= k; i++) {
		bool in = st && (i & 1); float a = r * RAD + step * (float)i, R = in ? iR : oR, x = p[0] + R * cosf(a), y = p[1] + R * sinf(a), rr = (in ? is_ : os) * 2 * 3.14159265f * R / ((float)k * (st ? 2 : 2)) , tx = -sinf(a) * d, ty = cosf(a) * d;
		if (!i) to(o, m, x, y, true);
		else { float b = r * RAD + step * (float)(i - 1), ux = -sinf(b) * d, uy = cosf(b) * d; if (pr != 0 || rr != 0) curve(o, m, px + ux * pr, py + uy * pr, x - tx * rr, y - ty * rr, x, y); else to(o, m, x, y, false); }
		px = x; py = y; pr = rr;
	}
	vp_close(o);
}

/* the shapes in `it` before `end`, with the groups in it */
static void trim(ctx *c, const zl_jn *s, vpath *o);
static void collect(ctx *c, const zl_jn *it, const zl_jn *end, vmat m, vpath *o)
{
	if (c->deep > 24) return;
	for (const zl_jn *s = it; s && s != end; s = sib(c, s)) {
		const zl_jn *ty = get(c, s, "ty");
		if (val(c, s, "hd", 0)) continue;
		if (is(c, ty, "tm")) trim(c, s, o);
		else if (is(c, ty, "sh")) drawn(c, get(c, s, "ks"), o, m);
		else if (is(c, ty, "rc") || is(c, ty, "el")) {
			float p[2] = { 0, 0 }, z[2] = { 0, 0 }; prop(c, get(c, s, "p"), p, 2); prop(c, get(c, s, "s"), z, 2);
			if (is(c, ty, "el")) ellipse(o, m, p[0], p[1], z[0] / 2, z[1] / 2); else round_box(o, m, p[0] - z[0] / 2, p[1] - z[1] / 2, z[0], z[1], one(c, s, "r", 0));
		} else if (is(c, ty, "sr")) star(c, s, o, m);
		else if (is(c, ty, "gr")) {
			const zl_jn *in = kid(c, get(c, s, "it")), *t = NULL;
			for (const zl_jn *q = in; q; q = sib(c, q)) if (is(c, get(c, q, "ty"), "tr")) t = q;
			c->deep++; collect(c, in, NULL, t ? vm_mul(m, place(c, t, 1)) : m, o); c->deep--;
		}
	}
}
/* cuts a part out of the lines */
static void trim(ctx *c, const zl_jn *s, vpath *o)
{
	{
		float a = one(c, s, "s", 0) / 100, b = one(c, s, "e", 100) / 100, q = one(c, s, "o", 0) / 360;
		if (a > b) { float t = a; a = b; b = t; }
		if (b - a >= .9999f) return;
		a += q; b += q; q = floorf(a); a -= q; b -= q;
		vp_clear(&c->cut); if (b > a) vp_trim(o, a, b, val(c, s, "m", 1) < 2, &c->cut);
		vpath t = *o; *o = c->cut; c->cut = t; o->tol = t.tol;
	}
}

static bool paint_of(ctx *c, const zl_jn *s, vmat m, vpaint *p)
{
	const zl_jn *ty = get(c, s, "ty");
	memset(p, 0, sizeof *p);
	if (is(c, ty, "fl") || is(c, ty, "st")) {
		float v[4] = { 0, 0, 0, 1 }; prop(c, get(c, s, "c"), v, 4);
		float k = v[0] > 1 || v[1] > 1 || v[2] > 1 ? 1 : 255;
		p->c[0] = 0xff000000u | (uint32_t)(ZCLAMP(v[0] * k, 0, 255) + .5f) << 16 | (uint32_t)(ZCLAMP(v[1] * k, 0, 255) + .5f) << 8 | (uint32_t)(ZCLAMP(v[2] * k, 0, 255) + .5f);
		return true;
	}
	const zl_jn *g = get(c, s, "g"); float v[8 * V_STOPS], a[2] = { 0, 0 }, b[2] = { 0, 0 };
	int n = ZMIN((int)val(c, g, "p", 0), V_STOPS), got = prop(c, get(c, g, "k"), v, 8 * V_STOPS), np = (int)val(c, g, "p", 0);
	if (n < 1 || got < 4 * n) return false;
	prop(c, get(c, s, "s"), a, 2); prop(c, get(c, s, "e"), b, 2);
	p->kind = val(c, s, "t", 1) == 2 ? 2 : 1; p->n = (uint8_t)n; p->m = m; p->x0 = p->fx = a[0]; p->y0 = p->fy = a[1]; p->x1 = b[0]; p->y1 = b[1]; p->r = hypotf(b[0] - a[0], b[1] - a[1]);
	if (p->kind == 2) { float h = ZCLAMP(one(c, s, "h", 0) / 100, -.99f, .99f), q = atan2f(b[1] - a[1], b[0] - a[0]) + one(c, s, "a", 0) * RAD; p->fx += cosf(q) * h * p->r; p->fy += sinf(q) * h * p->r; }
	for (int i = 0; i < n; i++) {
		float al = 1, at = v[4 * i];
		const float *q = v + 4 * np; int na = (got - 4 * np) / 2;         /* then pairs: where, how solid */
		if (na > 0) { al = q[2 * na - 1]; for (int j = 0; j < na; j++) if (at <= q[2 * j]) { al = j && q[2 * j] > q[2 * j - 2] ? q[2 * j - 1] + (q[2 * j + 1] - q[2 * j - 1]) * (at - q[2 * j - 2]) / (q[2 * j] - q[2 * j - 2]) : q[2 * j + 1]; break; } }
		p->at[i] = at; p->c[i] = (uint32_t)(ZCLAMP(al, 0, 1) * 255 + .5f) << 24 | (uint32_t)(ZCLAMP(v[4 * i + 1], 0, 1) * 255 + .5f) << 16 | (uint32_t)(ZCLAMP(v[4 * i + 2], 0, 1) * 255 + .5f) << 8 | (uint32_t)(ZCLAMP(v[4 * i + 3], 0, 1) * 255 + .5f);
	}
	return true;
}

static void shapes(ctx *c, const zl_jn *it, const zl_jn *end, vmat m, float opa)
{
	int n = 0, was = c->ntrim;
	if (c->deep > 24) return;
	for (const zl_jn *s = it; s && s != end; s = sib(c, s)) n++;
	const zl_jn **l = zl_ui_big_get((size_t)(n + 1) * sizeof *l);
	if (!l) return;
	n = 0; for (const zl_jn *s = it; s && s != end; s = sib(c, s)) l[n++] = s;
	while (n--) {                                                /* the last one is at the bottom */
		const zl_jn *s = l[n], *ty = get(c, s, "ty");
		if (val(c, s, "hd", 0)) continue;
		if (is(c, ty, "tm")) { if (c->ntrim < 16) c->trims[c->ntrim++] = s; }          /* on all that stands before it */
		else if (is(c, ty, "gr")) {
			const zl_jn *in = kid(c, get(c, s, "it")), *t = NULL;
			for (const zl_jn *q = in; q; q = sib(c, q)) if (is(c, get(c, q, "ty"), "tr")) t = q;
			c->deep++; shapes(c, in, NULL, t ? vm_mul(m, place(c, t, 1)) : m, t ? opa * one(c, t, "o", 100) / 100 : opa); c->deep--;
		} else if (is(c, ty, "rp")) {
			int k = ZCLAMP((int)(one(c, s, "c", 1) + .5f), 0, 64); const zl_jn *t = get(c, s, "tr"); float off = one(c, s, "o", 0), so = one(c, t, "so", 100) / 100, eo = one(c, t, "eo", 100) / 100;
			c->deep++;
			for (int i = 0; i < k; i++) { int q = val(c, s, "m", 1) == 1 ? k - 1 - i : i; shapes(c, it, s, vm_mul(m, place(c, t, (float)q + off + 1e-6f)), opa * (so + (eo - so) * (k > 1 ? (float)q / (float)(k - 1) : 0))); }
			c->deep--;
			break;
		} else {
			bool f = is(c, ty, "fl") || is(c, ty, "gf"), k = is(c, ty, "st") || is(c, ty, "gs"); vpaint p;
			if ((!f && !k) || !paint_of(c, s, m, &p)) continue;
			vp_clear(&c->path); c->path.tol = ZCLAMP(.12f / ZMAX(1e-4f, vm_scale(m)), 1e-5f, 1e5f);
			collect(c, it, s, VM_ONE, &c->path);
			for (int i = c->ntrim; i--;) trim(c, c->trims[i], &c->path);
			float o = opa * one(c, s, "o", 100) / 100;
			if (f) { vec_fill(&c->pic, &c->path, m, &p, o, val(c, s, "r", 1) == 2); continue; }
			float dash[8]; vline v = { one(c, s, "w", 1), val(c, s, "ml", 4), (uint8_t)ZCLAMP((int)val(c, s, "lc", 1) - 1, 0, 2), (uint8_t)ZCLAMP((int)val(c, s, "lj", 1) - 1, 0, 2), dash, 0, 0 };
			for (const zl_jn *q = kid(c, get(c, s, "d")); q; q = sib(c, q)) { float x = one(c, q, "v", 0); if (is(c, get(c, q, "n"), "o")) v.dash_at = x; else if (v.ndash < 8) dash[v.ndash++] = ZMAX(0, x); }
			vec_line(&c->pic, &c->path, m, &v, &p, o);
		}
	}
	c->ntrim = was; zl_ui_big_put(l);
}

/* ---- layers */
static uint32_t *sheet(ctx *c)
{
	size_t n = (size_t)c->pic.w * (size_t)c->pic.h * 4;
	uint32_t *was = c->pic.px, *p = zl_ui_big_get(n);
	if (!p) return NULL;
	memset(p, 0, n); c->pic.px = p;
	return was;
}
static void put(uint32_t *o, const uint32_t *s, size_t n, float opa, const uint8_t *mask)
{
	unsigned a = (unsigned)(ZCLAMP(opa, 0, 1) * 256 + .5f);
	for (; n; n--, s++, o++) {
		unsigned k = mask ? a * *mask++ / 255 : a;
		if (!*s || !k) continue;
		unsigned u = 255 - ((*s >> 24) * k >> 8); uint32_t r = 0;
		for (int q = 0; q < 32; q += 8) r |= ZMIN(255u, ((*s >> q & 255) * k >> 8) + ((*o >> q & 255) * u + 127) / 255) << q;
		*o = r;
	}
}
static const zl_jn *by_ind(const ctx *c, const zl_jn *layers, float ind) { for (const zl_jn *l = kid(c, layers); l; l = sib(c, l)) if (val(c, l, "ind", -1) == ind) return l; return NULL; }
static vmat where(const ctx *c, const zl_jn *layers, const zl_jn *l)
{
	vmat m = place(c, get(c, l, "ks"), 1);
	for (int i = 0; i < 24; i++) { const zl_jn *p = get(c, l, "parent"); if (!p || !(l = by_ind(c, layers, numb(p, -2)))) break; m = vm_mul(place(c, get(c, l, "ks"), 1), m); }
	return m;
}
static void layers(ctx *c, const zl_jn *all, vmat m, float opa);
/* a picture, turned and zoomed; smaller than half: the middle of some points */
static void image(ctx *c, const zl_ui_image_dsc *p, vmat m, float opa)
{
	vmat v; float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
	if (!vm_inv(m, &v)) return;
	for (int i = 0; i < 4; i++) { vpt q = vm_at(m, i & 1 ? p->w : 0, i & 2 ? p->h : 0); x0 = ZMIN(x0, q.x); x1 = ZMAX(x1, q.x); y0 = ZMIN(y0, q.y); y1 = ZMAX(y1, q.y); }
	int X0 = (int)ZCLAMP(x0, 0, (float)c->pic.w), X1 = (int)ZCLAMP(x1 + 1, 0, (float)c->pic.w), Y0 = (int)ZCLAMP(y0, 0, (float)c->pic.h), Y1 = (int)ZCLAMP(y1 + 1, 0, (float)c->pic.h), n = ZCLAMP((int)(vm_scale(v) + .5f), 2, 4);
	if (c->pic.x1) { X0 = ZMAX(X0, c->pic.x0); Y0 = ZMAX(Y0, c->pic.y0); X1 = ZMIN(X1, c->pic.x1); Y1 = ZMIN(Y1, c->pic.y1); }
	unsigned o = (unsigned)(ZCLAMP(opa, 0, 1) * 256 + .5f);
	for (int y = Y0; y < Y1; y++) for (int x = X0; x < X1; x++) {
		unsigned s[4] = { 0, 0, 0, 0 };
		for (int k = 0; k < n * n; k++) { vpt q = vm_at(v, (float)x + ((float)(k % n) + .5f) / (float)n, (float)y + ((float)(k / n) + .5f) / (float)n); if (q.x < 0 || q.y < 0 || q.x >= p->w || q.y >= p->h) continue; uint32_t z = zl_ui_image_pixel(p, (int)q.x, (int)q.y); unsigned a = z >> 24; s[3] += a; for (int i = 0; i < 3; i++) s[i] += (z >> (8 * i) & 255) * a / 255; }
		if (!s[3]) continue;
		uint32_t *d = c->pic.px + (size_t)y * (size_t)c->pic.w + x, r = 0; unsigned nn = (unsigned)(n * n), u = 255 - (s[3] / nn * o >> 8);
		for (int i = 0; i < 4; i++) r |= ZMIN(255u, (s[i] / nn * o >> 8) + ((*d >> (8 * i) & 255) * u + 127) / 255) << (8 * i);
		*d = r;
	}
}
/* a composition shows only what is in its box (when it is not turned) */
static void clip(ctx *c, vmat m, float w, float h)
{
	if (fabsf(m.b) > 1e-4f || fabsf(m.c) > 1e-4f || w <= 0 || h <= 0) return;
	vpt a = vm_at(m, 0, 0), b = vm_at(m, w, h);
	int x0 = (int)(ZCLAMP(ZMIN(a.x, b.x), 0, 4096) + .5f), y0 = (int)(ZCLAMP(ZMIN(a.y, b.y), 0, 4096) + .5f), x1 = (int)(ZCLAMP(ZMAX(a.x, b.x), 0, 4096) + .5f), y1 = (int)(ZCLAMP(ZMAX(a.y, b.y), 0, 4096) + .5f);
	if (c->pic.x1) { x0 = ZMAX(x0, c->pic.x0); y0 = ZMAX(y0, c->pic.y0); x1 = ZMIN(x1, c->pic.x1); y1 = ZMIN(y1, c->pic.y1); }
	c->pic.x0 = x0; c->pic.y0 = y0; c->pic.x1 = ZMAX(1, x1); c->pic.y1 = y1;
}
static void inside(ctx *c, const zl_jn *l, vmat m, float opa)
{
	int ty = (int)val(c, l, "ty", -1); float f = c->f, st = val(c, l, "st", 0), sr = val(c, l, "sr", 1);
	if (ty == 4) shapes(c, kid(c, get(c, l, "shapes")), NULL, m, opa);
	else if (ty == 1) {
		const zl_jn *h = get(c, l, "sc"); vpaint p; memset(&p, 0, sizeof p); p.c[0] = 0xff000000u;
		if (!h || h->type != J_STR || h->num < 7) return;
		{ uint32_t v = 0; for (int i = 1; i < 7; i++) { char x = c->text[h->child + (uint32_t)i]; v = v << 4 | (uint32_t)(x >= 'a' ? x - 'a' + 10 : x >= 'A' ? x - 'A' + 10 : x - '0'); } p.c[0] |= v & 0xffffff; }
		vp_clear(&c->path); vp_rect(&c->path, 0, 0, val(c, l, "sw", 0), val(c, l, "sh", 0), 0, 0); vec_fill(&c->pic, &c->path, m, &p, opa, false);
	} else if (ty == 2 && c->pics) {
		const zl_jn *id = get(c, l, "refId"); int k = 0;
		for (const zl_jn *a = kid(c, c->assets); a && id; a = sib(c, a), k++) { const zl_jn *q = get(c, a, "id"); if (q && q->type == J_STR && q->num == id->num && !memcmp(c->text + q->child, c->text + id->child, (size_t)id->num)) { if (c->pics[k].data) image(c, &c->pics[k], vm_mul(m, (vmat){ val(c, a, "w", c->pics[k].w) / c->pics[k].w, 0, 0, val(c, a, "h", c->pics[k].h) / c->pics[k].h, 0, 0 }), opa); break; } }
	} else if (ty == 0) {
		const zl_jn *id = get(c, l, "refId"), *a = kid(c, c->assets);
		if (!id || c->deep > 10) return;
		for (; a; a = sib(c, a)) { const zl_jn *q = get(c, a, "id"); if (q && q->type == J_STR && q->num == id->num && !memcmp(c->text + q->child, c->text + id->child, (size_t)id->num)) break; }
		if (!a) return;
		if (get(c, l, "tm")) { float t = one(c, l, "tm", 0); c->f = t * c->hh; } else c->f = (f - st) / (sr != 0 ? sr : 1);      /* hh: frames in a second */
		int k0 = c->pic.x0, k1 = c->pic.y0, k2 = c->pic.x1, k3 = c->pic.y1; clip(c, m, val(c, l, "w", 0), val(c, l, "h", 0));
		int nt = c->ntrim; c->ntrim = 0; c->deep++; layers(c, get(c, a, "layers"), m, opa); c->deep--; c->ntrim = nt;
		c->pic.x0 = k0; c->pic.y0 = k1; c->pic.x1 = k2; c->pic.y1 = k3;
		c->f = f;
	}
}
static void layers(ctx *c, const zl_jn *all, vmat m, float opa)
{
	int n = 0;
	for (const zl_jn *q = kid(c, all); q; q = sib(c, q)) n++;
	const zl_jn **l = zl_ui_big_get((size_t)(n + 1) * sizeof *l);
	if (!l) return;
	n = 0; for (const zl_jn *q = kid(c, all); q; q = sib(c, q)) l[n++] = q;
	while (n--) {
		const zl_jn *q = l[n]; int ty = (int)val(c, q, "ty", -1);
		if (ty == 3 || val(c, q, "td", 0) || val(c, q, "hd", 0) || c->f < val(c, q, "ip", 0) || c->f >= val(c, q, "op", 1e9f)) continue;
		float o = opa * ZCLAMP(one(c, get(c, q, "ks"), "o", 100) / 100, 0, 1);
		if (o <= 0) continue;
		vmat w = vm_mul(m, where(c, all, q));
		int tt = (int)val(c, q, "tt", 0); const zl_jn *mat = NULL, *ms = kid(c, get(c, q, "masksProperties")); bool cut = false;
		if (tt) { const zl_jn *tp = get(c, q, "tp"); mat = tp ? by_ind(c, all, numb(tp, -2)) : n ? l[n - 1] : NULL; }
		for (const zl_jn *k = ms; k; k = sib(c, k)) cut = cut || !is(c, get(c, k, "mode"), "n");
		if (o >= .998f && !mat && !cut) { inside(c, q, w, 1); continue; }
		uint32_t *was = sheet(c); size_t px = (size_t)c->pic.w * (size_t)c->pic.h;
		if (!was) { inside(c, q, w, o); continue; }
		inside(c, q, w, 1);
		uint8_t *mask = NULL;
		if (cut || mat) mask = zl_ui_big_get(px);
		if (mask) {
			memset(mask, 255, px);
			uint32_t *body = c->pic.px;
			if (cut) {                                        /* masks: each adds to, or cuts from, what one sees */
				bool first = true;
				for (const zl_jn *k = ms; k; k = sib(c, k)) {
					const zl_jn *mo = get(c, k, "mode");
					if (is(c, mo, "n")) continue;
					bool sub = is(c, mo, "s"), inter = is(c, mo, "i"), inv = val(c, k, "inv", 0) != 0; float mo_ = one(c, k, "o", 100) / 100; vpaint p;
					if (first && !sub && !inter) memset(mask, 0, px);
					first = false;
					if (!sheet(c)) continue;
					memset(&p, 0, sizeof p); p.c[0] = 0xffffffffu;
					vp_clear(&c->path); c->path.tol = ZCLAMP(.12f / ZMAX(1e-4f, vm_scale(w)), 1e-5f, 1e5f);
					drawn(c, get(c, k, "pt"), &c->path, VM_ONE); vec_fill(&c->pic, &c->path, w, &p, 1, false);
					for (size_t i = 0; i < px; i++) { unsigned a = c->pic.px[i] >> 24; if (inv) a = 255 - a; a = (unsigned)((float)a * mo_); mask[i] = (uint8_t)(sub ? mask[i] * (255 - a) / 255 : inter ? mask[i] * a / 255 : 255 - (255 - mask[i]) * (255 - a) / 255); }
					zl_ui_big_put(c->pic.px); c->pic.px = body;
				}
			}
			if (mat && sheet(c)) {
				float mo = ZCLAMP(one(c, get(c, mat, "ks"), "o", 100) / 100, 0, 1);
				if (c->f >= val(c, mat, "ip", 0) && c->f < val(c, mat, "op", 1e9f)) inside(c, mat, vm_mul(m, where(c, all, mat)), mo);
				for (size_t i = 0; i < px; i++) { uint32_t v = c->pic.px[i]; unsigned a = tt >= 3 ? ((v >> 16 & 255) * 77 + (v >> 8 & 255) * 151 + (v & 255) * 28) >> 8 : v >> 24; if (tt == 2 || tt == 4) a = 255 - a; mask[i] = (uint8_t)(mask[i] * a / 255); }
				zl_ui_big_put(c->pic.px); c->pic.px = body;
			}
		}
		put(was, c->pic.px, px, o, mask);
		zl_ui_big_put(mask); zl_ui_big_put(c->pic.px); c->pic.px = was;
	}
	zl_ui_big_put(l);
}

/* ---- the widget */
static void draw_frame(lot_t *g)
{
	int w = zl_ui_aw(&g->o.a), h = zl_ui_ah(&g->o.a);
	if (!g->n || w < 1 || h < 1 || w > 4096 || h > 4096) return;
	if (g->pw != w || g->ph != h) { zl_ui_big_put(g->px); g->px = zl_ui_big_get((size_t)w * (size_t)h * 4); g->pw = w; g->ph = h; }
	g->dirty = false;
	if (!g->px) return;
	memset(g->px, 0, (size_t)w * (size_t)h * 4);
	ctx c; memset(&c, 0, sizeof c);
	c.all = g->n; c.text = g->s; c.pic.px = g->px; c.pic.w = w; c.pic.h = h; c.f = g->at; c.hh = g->fr; c.pics = g->pics;
	const zl_jn *root = &g->n[1]; c.assets = get(&c, root, "assets");
	float k = ZMIN((float)w / g->w, (float)h / g->h);
	vmat m = { k, 0, 0, k, ((float)w - g->w * k) / 2, ((float)h - g->h * k) / 2 };
	clip(&c, m, g->w, g->h);
	layers(&c, get(&c, root, "layers"), m, 1);
	vp_free(&c.path); vp_free(&c.cut);
	vec_straight(g->px, (size_t)w * (size_t)h);
}
static void lot_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	lot_t *g = (lot_t *)o;
	if (g->dirty || g->pw != zl_ui_aw(&o->a) || g->ph != zl_ui_ah(&o->a)) draw_frame(g);
	if (!g->px) return;
	zl_ui_image_dsc m = { (uint16_t)g->pw, (uint16_t)g->ph, ZL_UI_IMG_ARGB8888, g->px };
	zl_ui_draw_image(d, o->a.x0, o->a.y0, &m, 0, 255);
}
static void set_at(lot_t *g, float f) { if ((int)(f * 4) == (int)(g->at * 4)) { g->at = f; return; } g->at = f; g->dirty = true; zl_ui_invalidate(&g->o); }
static void lot_tick(zl_ui_obj *o, int32_t v)          /* an endless animation is the clock */
{
	lot_t *g = (lot_t *)o;
	(void)v;
	uint32_t now = G.now, dt = now - g->t;
	g->t = now;
	if (!g->play || !g->n || !zl_ui_on_show(&g->o)) return;
	float f = g->at + (float)ZMIN(dt, 1000u) * g->fr * g->speed / 1000, len = g->op - g->ip;
	if (f >= g->op) {
		if (g->loop) f = g->ip + fmodf(f - g->ip, len);
		else { set_at(g, g->op - .01f); g->play = false; zl_ui_send(&g->o, ZL_UI_EV_READY, 0); return; }
	}
	if (f < g->ip) f = g->op - fmodf(g->ip - f, len) - .01f;
	set_at(g, f);
}
static void lot_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { lot_t *g = (lot_t *)o; *w = (zl_coord)(g->n ? g->w : 64); *h = (zl_coord)(g->n ? g->h : 64); }
static void lot_gone(zl_ui_obj *o) { lot_t *g = (lot_t *)o; zl_ui_big_put(g->px); for (int i = 0; i < g->npics; i++) if (g->pics[i].data) zl_ui_pic_free(&g->pics[i]);
	zl_ui_big_put(g->pics); zl_ui_big_put(g->n); zl_ui_big_put(g->own); }
static void lot_init(zl_ui_obj *o) { o->flags &= ~(ZL_UI_CLICKABLE | ZL_UI_SCROLLABLE); }
static void lot_style(zl_ui_obj *o) { zl_ui_base_style(o); o->st.bg_opa = 0; o->st.border_w = 0; o->st.pad = 0; }
static const zl_ui_class lot_class = { .name = "lottie", .size = sizeof(lot_t), .init = lot_init, .style = lot_style, .draw = lot_draw, .content = lot_content, .destroy = lot_gone };

static void open_it(lot_t *g)
{
	jparse j; memset(&j, 0, sizeof j);
	j.s = j.p = g->s; j.e = g->s + g->bytes; j.count = 1; j.room = 4000000;
	if (!g->s || !value(&j)) return;                          /* first count, then keep */
	size_t n = (size_t)j.count * sizeof(zl_jn);
	zl_jn *all = zl_ui_big_get(n);
	if (!all) return;
	memset(all, 0, n);
	j.p = j.s; j.n = all; j.room = j.count; j.count = 1; j.deep = 0;
	value(&j);
	ctx c; memset(&c, 0, sizeof c); c.all = all; c.text = g->s;
	g->w = val(&c, &all[1], "w", 0); g->h = val(&c, &all[1], "h", 0); g->fr = val(&c, &all[1], "fr", 30); g->ip = val(&c, &all[1], "ip", 0); g->op = val(&c, &all[1], "op", 0);
	if (g->w <= 0 || g->h <= 0 || g->op <= g->ip || g->fr <= 0 || !get(&c, &all[1], "layers")) { zl_ui_big_put(all); return; }
	g->n = all; g->at = g->ip; g->dirty = true;
	/* pictures in the file: "data:image/png;base64,..." */
	const zl_jn *as = get(&c, &all[1], "assets"); int cnt = 0; bool any = false;
	for (const zl_jn *a = kid(&c, as); a; a = sib(&c, a)) { const zl_jn *p = get(&c, a, "p"); cnt++; any = any || (p && p->type == J_STR && p->num > 30 && !memcmp(g->s + p->child, "data:", 5)); }
	if (!any || !(g->pics = zl_ui_big_get((size_t)cnt * sizeof *g->pics))) return;
	memset(g->pics, 0, (size_t)cnt * sizeof *g->pics); g->npics = cnt; cnt = 0;
	for (const zl_jn *a = kid(&c, as); a; a = sib(&c, a), cnt++) {
		const zl_jn *p = get(&c, a, "p");
		if (!p || p->type != J_STR || p->num < 30 || memcmp(g->s + p->child, "data:", 5)) continue;
		const char *s = g->s + p->child, *e = s; while (e < g->s + g->bytes && *e != '"') e++;      /* a float does not hold a long length exactly */
		while (s < e && *s != ',') s++;
		uint8_t *b = zl_ui_big_get((size_t)(e - s) * 3 / 4 + 4); size_t k = 0; uint32_t v = 0; int bits = 0;
		if (!b) continue;
		for (s++; s < e; s++) { int q = *s >= 'A' && *s <= 'Z' ? *s - 'A' : *s >= 'a' && *s <= 'z' ? *s - 'a' + 26 : *s >= '0' && *s <= '9' ? *s - '0' + 52 : *s == '+' ? 62 : *s == '/' ? 63 : -1; if (q < 0) continue; v = v << 6 | (uint32_t)q; bits += 6; if (bits >= 8) { bits -= 8; b[k++] = (uint8_t)(v >> bits); } }
		zl_ui_pic_decode(b, k, ZL_UI_IMG_ARGB8888, &g->pics[cnt]); zl_ui_big_put(b);
	}
}
zl_ui_obj *zl_ui_lottie_create_data(zl_ui_obj *parent, const char *json, size_t bytes)
{
	zl_ui_obj *o = zl_ui_obj_make(&lot_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	lot_t *g = (lot_t *)o;
	g->s = json; g->bytes = bytes ? bytes : json ? strlen(json) : 0; g->play = g->loop = true; g->speed = 1; g->t = G.now;
	if (json) open_it(g);
	zl_ui_anim(o, lot_tick, 0, 32000, 32000, ZL_UI_EASE_LINEAR, true);
	return o;
}
zl_ui_obj *zl_ui_lottie_create(zl_ui_obj *parent, const char *path)
{
	zl_ui_obj *o = zl_ui_lottie_create_data(parent, NULL, 0);
	if (o) { lot_t *g = (lot_t *)o; g->own = (char *)zl_ui_file_all(path, &g->bytes); g->s = g->own; open_it(g); }
	return o;
}
bool zl_ui_lottie_ok(const zl_ui_obj *o) { return ((const lot_t *)o)->n != NULL; }
void zl_ui_lottie_play(zl_ui_obj *o, bool on) { lot_t *g = (lot_t *)o; if (on && !g->loop && g->at >= g->op - .5f) set_at(g, g->ip); g->play = on; }
void zl_ui_lottie_loop(zl_ui_obj *o, bool on) { ((lot_t *)o)->loop = on; }
void zl_ui_lottie_speed(zl_ui_obj *o, int percent) { ((lot_t *)o)->speed = (float)ZCLAMP(percent, -1000, 1000) / 100; }
int zl_ui_lottie_frames(const zl_ui_obj *o) { const lot_t *g = (const lot_t *)o; return g->n ? (int)(g->op - g->ip + .5f) : 0; }
void zl_ui_lottie_set_frame(zl_ui_obj *o, int32_t frame) { lot_t *g = (lot_t *)o; if (!g->n) return; float f = g->ip + (float)ZCLAMP(frame, 0, zl_ui_lottie_frames(o) - 1); g->at = -1e6f; set_at(g, f); }
int zl_ui_lottie_get_frame(const zl_ui_obj *o) { const lot_t *g = (const lot_t *)o; return g->n ? (int)(g->at - g->ip) : 0; }
