/* w_svg.c: SVG pictures drawn on the board, sharp at every size: shapes, curves, lines with dashes, gradients,
 * groups, transforms, <use>, simple style sheets. Not: text, filters, clip paths, scripts.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_vec.h"
#include <stdlib.h>

typedef struct { const char *p; int n; } str;
typedef struct {                                            /* what the parts of a group take over from it */
	vmat m;
	uint32_t fill, line, color;                             /* a, r, g, b */
	str fill_url, line_url;                                 /* a gradient's name */
	bool no_fill, no_line, evenodd, hidden;
	float opa, fill_opa, line_opa;
	vline l; float dash[12];
} look;
typedef struct { const char *s, *e, *css, *css_e; vpic pic; vpath path; float vw, vh; uint32_t color; int deep; } doc;

static bool eq(str a, const char *b) { int n = (int)strlen(b); return a.n == n && !memcmp(a.p, b, (size_t)n); }
static bool sp(char c) { return c == ' ' || c == '\n' || c == '\t' || c == '\r'; }
static str trim(str s) { while (s.n && sp(*s.p)) { s.p++; s.n--; } while (s.n && sp(s.p[s.n - 1])) s.n--; return s; }

/* ---- numbers. No strtod: the text is not closed by a 0 and a comma may stand for a point in some languages */
static bool num(const char **p, const char *e, float *o)
{
	const char *s = *p;
	while (s < e && (sp(*s) || *s == ',')) s++;
	const char *a = s;
	float v = 0, f = 1; bool neg = false, any = false;
	if (s < e && (*s == '-' || *s == '+')) neg = *s++ == '-';
	while (s < e && *s >= '0' && *s <= '9') { v = v * 10 + (float)(*s++ - '0'); any = true; }
	if (s < e && *s == '.') { s++; while (s < e && *s >= '0' && *s <= '9') { v += (float)(*s++ - '0') * (f *= .1f); any = true; } }
	if (!any) { *p = a; return false; }
	if (s + 1 < e && (*s == 'e' || *s == 'E') && ((s[1] >= '0' && s[1] <= '9') || ((s[1] == '-' || s[1] == '+') && s + 2 < e && s[2] >= '0' && s[2] <= '9'))) {
		int x = 0; bool xn = false; s++;
		if (*s == '-' || *s == '+') xn = *s++ == '-';
		while (s < e && *s >= '0' && *s <= '9') { x = ZMIN(60, x * 10 + *s - '0'); s++; }
		while (x--) v = xn ? v * .1f : v * 10;
	}
	*o = neg ? -v : v; *p = s;
	return true;
}
static float size_of(str s, float whole, float def)          /* 12, 12px, 3mm, 50% */
{
	const char *p = s.p, *e = s.p + s.n; float v;
	if (!s.n || !num(&p, e, &v)) return def;
	if (p < e && *p == '%') return v * whole / 100;
	if (e - p >= 2) { static const struct { char u[3]; float k; } U[] = { { "mm", 3.7795f }, { "cm", 37.795f }, { "in", 96 }, { "pt", 1.3333f }, { "pc", 16 }, { "em", 16 } }; for (int i = 0; i < 6; i++) if (!memcmp(p, U[i].u, 2)) return v * U[i].k; }
	return v;
}

/* ---- colours */
static const struct { const char *n; uint32_t c; } NAMES[] = {
	{ "black", 0 }, { "white", 0xffffff }, { "red", 0xff0000 }, { "green", 0x008000 }, { "blue", 0x0000ff }, { "yellow", 0xffff00 }, { "gray", 0x808080 }, { "grey", 0x808080 }, { "orange", 0xffa500 },
	{ "silver", 0xc0c0c0 }, { "maroon", 0x800000 }, { "purple", 0x800080 }, { "fuchsia", 0xff00ff }, { "magenta", 0xff00ff }, { "lime", 0x00ff00 }, { "olive", 0x808000 }, { "navy", 0x000080 }, { "teal", 0x008080 },
	{ "aqua", 0x00ffff }, { "cyan", 0x00ffff }, { "pink", 0xffc0cb }, { "brown", 0xa52a2a }, { "gold", 0xffd700 }, { "darkgray", 0xa9a9a9 }, { "darkgrey", 0xa9a9a9 }, { "lightgray", 0xd3d3d3 }, { "lightgrey", 0xd3d3d3 },
	{ "darkgreen", 0x006400 }, { "darkblue", 0x00008b }, { "darkred", 0x8b0000 }, { "lightblue", 0xadd8e6 }, { "lightgreen", 0x90ee90 }, { "skyblue", 0x87ceeb }, { "steelblue", 0x4682b4 }, { "tomato", 0xff6347 },
	{ "coral", 0xff7f50 }, { "salmon", 0xfa8072 }, { "crimson", 0xdc143c }, { "indigo", 0x4b0082 }, { "violet", 0xee82ee }, { "khaki", 0xf0e68c }, { "beige", 0xf5f5dc }, { "ivory", 0xfffff0 }, { "tan", 0xd2b48c },
	{ "chocolate", 0xd2691e }, { "turquoise", 0x40e0d0 }, { "forestgreen", 0x228b22 }, { "seagreen", 0x2e8b57 }, { "royalblue", 0x4169e1 }, { "dodgerblue", 0x1e90ff }, { "slategray", 0x708090 }, { "whitesmoke", 0xf5f5f5 },
	{ "dimgray", 0x696969 }, { "darkorange", 0xff8c00 }, { "orangered", 0xff4500 }, { "hotpink", 0xff69b4 }, { "deeppink", 0xff1493 }, { "limegreen", 0x32cd32 }, { "midnightblue", 0x191970 }, { "firebrick", 0xb22222 },
};
static int hex(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 0; }
/* 0 = none, 1 = a colour in *o, 2 = the name of a gradient in *url, -1 = not known */
static int colour(str s, uint32_t cur, uint32_t *o, str *url)
{
	s = trim(s);
	if (eq(s, "none") || eq(s, "transparent")) return 0;
	if (eq(s, "currentColor") || eq(s, "currentcolor")) { *o = cur; return 1; }
	if (s.n > 5 && !memcmp(s.p, "url(", 4)) { const char *p = memchr(s.p, '#', (size_t)s.n); if (!p) return -1; url->p = ++p; url->n = 0; while (p < s.p + s.n && *p != ')' && *p != '"' && *p != '\'') { p++; url->n++; } return 2; }
	if (s.n && *s.p == '#') {
		uint32_t v = 0;
		if (s.n == 4 || s.n == 5) { for (int i = 1; i < s.n; i++) v = v << 8 | (uint32_t)(hex(s.p[i]) * 17); if (s.n == 5) v = v >> 8 | v << 24; else v |= 0xff000000u; }
		else if (s.n == 7 || s.n == 9) { for (int i = 1; i < s.n; i++) v = v << 4 | (uint32_t)hex(s.p[i]); if (s.n == 9) v = v >> 8 | v << 24; else v |= 0xff000000u; }
		else return -1;
		*o = v; return 1;
	}
	if (s.n > 4 && !memcmp(s.p, "rgb", 3)) {
		const char *p = memchr(s.p, '(', (size_t)s.n), *e = s.p + s.n; float v[4] = { 0, 0, 0, 1 };
		if (!p) return -1;
		p++;
		for (int i = 0; i < 4 && num(&p, e, &v[i]); i++) { if (p < e && *p == '%') { p++; v[i] *= i < 3 ? 2.55f : .01f; } while (p < e && (sp(*p) || *p == '/')) p++; }
		*o = (uint32_t)(ZCLAMP(v[3], 0, 1) * 255 + .5f) << 24 | (uint32_t)ZCLAMP(v[0], 0, 255) << 16 | (uint32_t)ZCLAMP(v[1], 0, 255) << 8 | (uint32_t)ZCLAMP(v[2], 0, 255); return 1;
	}
	for (unsigned i = 0; i < sizeof NAMES / sizeof *NAMES; i++) if (eq(s, NAMES[i].n)) { *o = 0xff000000u | NAMES[i].c; return 1; }
	return -1;
}

/* ---- tags: "<name a="b" .../>" */
typedef struct { str name, at; bool close, empty; const char *next; } tag;
static const char *seek(const char *s, const char *e, const char *w) { size_t n = strlen(w); for (; (size_t)(e - s) >= n && s < e; s++) if (*s == *w && !memcmp(s, w, n)) return s; return e; }
static bool next_tag(const char *s, const char *e, tag *t)
{
	for (;;) {
		while (s < e && *s != '<') s++;
		if (s + 1 >= e) return false;
		if (e - s > 4 && !memcmp(s, "<!--", 4)) { s = seek(s + 4, e, "-->"); continue; }
		if (e - s > 9 && !memcmp(s, "<![CDATA[", 9)) { s = seek(s + 9, e, "]]>"); continue; }
		if (s[1] == '?' || s[1] == '!') { int d = 0; while (s < e) { if (*s == '[') d++; else if (*s == ']') d--; else if (*s == '>' && d <= 0) break; s++; } continue; }
		break;
	}
	s++;
	t->close = *s == '/'; if (t->close) s++;
	t->name.p = s; while (s < e && !sp(*s) && *s != '>' && *s != '/') s++;
	t->name.n = (int)(s - t->name.p);
	const char *c = memchr(t->name.p, ':', (size_t)t->name.n);
	if (c) { t->name.n -= (int)(c + 1 - t->name.p); t->name.p = c + 1; }
	t->at.p = s; char q = 0;
	while (s < e && (q || *s != '>')) { if (q) { if (*s == q) q = 0; } else if (*s == '"' || *s == '\'') q = *s; s++; }
	t->at.n = (int)(s - t->at.p); t->empty = s > t->at.p && s[-1] == '/'; t->next = s < e ? s + 1 : e;
	return true;
}
static str attr(const tag *t, const char *name)
{
	const char *p = t->at.p, *e = p + t->at.n;
	while (p < e) {
		while (p < e && (sp(*p) || *p == '/')) p++;
		str k = { p, 0 };
		while (p < e && *p != '=' && !sp(*p)) p++;
		k.n = (int)(p - k.p);
		while (p < e && sp(*p)) p++;
		if (p >= e || *p != '=') continue;
		p++; while (p < e && sp(*p)) p++;
		if (p >= e || (*p != '"' && *p != '\'')) continue;
		char q = *p++; str v = { p, 0 };
		while (p < e && *p != q) p++;
		v.n = (int)(p - v.p); p++;
		if (name[0] == '*' ? k.n >= 4 && !memcmp(k.p + k.n - 4, "href", 4) && (k.n == 4 || k.p[k.n - 5] == ':') : eq(k, name)) return v;
	}
	return (str){ NULL, 0 };
}
/* "a: b; c: d" */
static str rule(str s, const char *name)
{
	const char *p = s.p, *e = s.p + s.n;
	str r = { NULL, 0 };
	while (p < e) {
		const char *c = p; while (c < e && *c != ':' && *c != ';') c++;
		str k = trim((str){ p, (int)(c - p) });
		const char *f = c; int d = 0; while (f < e && (*f != ';' || d)) { if (*f == '(') d++; else if (*f == ')') d--; f++; }
		if (c < e && *c == ':' && eq(k, name)) r = trim((str){ c + 1, (int)(f - c - 1) });
		p = f + 1;
	}
	return r;
}
/* a setting of a tag: its style, then the style sheet (.name, #id, tag), then the attribute */
static str prop(const doc *d, const tag *t, const char *name)
{
	str st = attr(t, "style"), r = { NULL, 0 };
	if (st.n && (r = rule(st, name)).p) return r;
	if (d->css) {
		str cls = attr(t, "class"), id = attr(t, "id");
		const char *p = d->css;
		while (p < d->css_e) {
			const char *b = p; while (b < d->css_e && *b != '{') b++;
			const char *f = b; while (f < d->css_e && *f != '}') f++;
			for (const char *a = p; a < b;) {
				const char *c = a; while (c < b && *c != ',') c++;
				str k = trim((str){ a, (int)(c - a) }); bool hit = false;
				const char *z = seek(k.p, k.p + k.n, "*/"); if (z < k.p + k.n) k = trim((str){ z + 2, (int)(k.p + k.n - z - 2) });
				if (k.n > 1 && *k.p == '#') hit = id.n == k.n - 1 && !memcmp(id.p, k.p + 1, (size_t)id.n);
				else if (k.n > 1 && *k.p == '.') { const char *w = cls.p, *we = w + cls.n; while (w < we) { while (w < we && sp(*w)) w++; const char *x = w; while (x < we && !sp(*x)) x++; if (x - w == k.n - 1 && !memcmp(w, k.p + 1, (size_t)(x - w))) hit = true; w = x; } }
				else hit = k.n == t->name.n && !memcmp(k.p, t->name.p, (size_t)k.n);
				if (hit) { str v = rule((str){ b + 1, (int)(f - b - 1) }, name); if (v.p) r = v; }
				a = c + 1;
			}
			p = f + 1;
		}
		if (r.p) return r;
	}
	return attr(t, name);
}

static vmat transform(str s)
{
	vmat m = VM_ONE;
	const char *p = s.p, *e = s.p + s.n;
	while (p < e) {
		while (p < e && (sp(*p) || *p == ',')) p++;
		const char *n = p; while (p < e && *p != '(') p++;
		if (p >= e) break;
		str k = trim((str){ n, (int)(p - n) }); p++;
		float v[6] = { 0, 0, 0, 0, 0, 0 }; int c = 0;
		while (c < 6 && num(&p, e, &v[c])) c++;
		while (p < e && *p != ')') p++;
		p++;
		vmat q = VM_ONE; const float R = 0.01745329252f;
		if (eq(k, "matrix") && c == 6) q = (vmat){ v[0], v[1], v[2], v[3], v[4], v[5] };
		else if (eq(k, "translate")) { q.e = v[0]; q.f = v[1]; }
		else if (eq(k, "scale")) { q.a = v[0]; q.d = c > 1 ? v[1] : v[0]; }
		else if (eq(k, "rotate")) { float co = cosf(v[0] * R), si = sinf(v[0] * R); q = (vmat){ co, si, -si, co, v[1] - co * v[1] + si * v[2], v[2] - si * v[1] - co * v[2] }; }
		else if (eq(k, "skewX")) q.c = tanf(v[0] * R);
		else if (eq(k, "skewY")) q.b = tanf(v[0] * R);
		m = vm_mul(m, q);
	}
	return m;
}

/* ---- the d of a path */
static void path_of(vpath *o, str s)
{
	const char *p = s.p, *e = s.p + s.n;
	char c = 0, was = 0; float v[7], qx = 0, qy = 0;
	while (p < e) {
		while (p < e && (sp(*p) || *p == ',')) p++;
		if (p >= e) break;
		if ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) c = *p++;
		else if (!c || c == 'z' || c == 'Z') break;
		char C = c >= 'a' ? (char)(c - 32) : c;
		int n = C == 'M' || C == 'L' || C == 'T' ? 2 : C == 'H' || C == 'V' ? 1 : C == 'C' ? 6 : C == 'S' || C == 'Q' ? 4 : C == 'A' ? 7 : 0;
		for (int i = 0; i < n; i++) {
			if (C == 'A' && (i == 3 || i == 4)) { while (p < e && (sp(*p) || *p == ',')) p++; if (p >= e) return; v[i] = (float)(*p++ != '0'); }      /* flags may stand without a space */
			else if (!num(&p, e, &v[i])) return;
		}
		float x = o->cx, y = o->cy, rx = c >= 'a' ? x : 0, ry = c >= 'a' ? y : 0;
		switch (C) {
		case 'M': vp_move(o, v[0] + rx, v[1] + ry); c = c == 'm' ? 'l' : 'L'; break;
		case 'L': vp_to(o, v[0] + rx, v[1] + ry); break;
		case 'H': vp_to(o, v[0] + rx, y); break;
		case 'V': vp_to(o, x, v[0] + ry); break;
		case 'C': vp_curve(o, v[0] + rx, v[1] + ry, v[2] + rx, v[3] + ry, v[4] + rx, v[5] + ry); qx = v[2] + rx; qy = v[3] + ry; break;
		case 'S': { bool k = was == 'C' || was == 'S'; float ax = k ? 2 * x - qx : x, ay = k ? 2 * y - qy : y; vp_curve(o, ax, ay, v[0] + rx, v[1] + ry, v[2] + rx, v[3] + ry); qx = v[0] + rx; qy = v[1] + ry; break; }
		case 'Q': case 'T': {
			bool k = was == 'Q' || was == 'T'; float tx, ty;
			if (C == 'Q') { qx = v[0] + rx; qy = v[1] + ry; tx = v[2] + rx; ty = v[3] + ry; } else { qx = k ? 2 * x - qx : x; qy = k ? 2 * y - qy : y; tx = v[0] + rx; ty = v[1] + ry; }
			vp_curve(o, x + (qx - x) * 2 / 3, y + (qy - y) * 2 / 3, tx + (qx - tx) * 2 / 3, ty + (qy - ty) * 2 / 3, tx, ty); break; }
		case 'A': vp_arc(o, v[0], v[1], v[2], v[3] != 0, v[4] != 0, v[5] + rx, v[6] + ry); break;
		case 'Z': vp_close(o); break;
		default: return;
		}
		was = C;
	}
}

/* ---- gradients */
static const char *by_id(const doc *d, str id, tag *t)       /* the tag; what is after it */
{
	const char *s = d->s;
	while (next_tag(s, d->e, t)) { s = t->next; if (t->close) continue; str i = attr(t, "id"); if (i.n == id.n && i.n && !memcmp(i.p, id.p, (size_t)i.n)) return s; }
	return NULL;
}
static str href(const tag *t) { str h = attr(t, "*:href"); if (h.n && *h.p == '#') { h.p++; h.n--; } else h.n = 0; return h; }
static bool gradient(const doc *d, str id, const look *k, const float *box, vpaint *o)
{
	tag chain[4]; const char *in[4]; int n = 0;
	for (str w = id; n < 4 && w.n; n++) { if (!(in[n] = by_id(d, w, &chain[n]))) break; w = href(&chain[n]); }      /* a gradient may take over from another */
	if (!n) return false;
	#define GA(name) ga(chain, n, name)
	memset(o, 0, sizeof *o);
	o->kind = eq(chain[0].name, "radialGradient") ? 2 : 1;
	if (o->kind == 1 && !eq(chain[0].name, "linearGradient")) return false;
	str at[9]; static const char *const N[9] = { "x1", "y1", "x2", "y2", "cx", "cy", "r", "fx", "fy" };
	str units = { NULL, 0 }, tr = { NULL, 0 }, sm = { NULL, 0 };
	for (int i = 0; i < 9; i++) { at[i] = (str){ NULL, 0 }; for (int q = 0; q < n && !at[i].p; q++) at[i] = attr(&chain[q], N[i]); }
	for (int q = 0; q < n; q++) { if (!units.p) units = attr(&chain[q], "gradientUnits"); if (!tr.p) tr = attr(&chain[q], "gradientTransform"); if (!sm.p) sm = attr(&chain[q], "spreadMethod"); }
	bool user = eq(units, "userSpaceOnUse");
	float W = user ? d->vw : 1, H = user ? d->vh : 1, D = user ? sqrtf((W * W + H * H) / 2) : 1;
	o->x0 = size_of(at[0], W, 0); o->y0 = size_of(at[1], H, 0); o->x1 = size_of(at[2], W, W); o->y1 = size_of(at[3], H, 0);
	if (o->kind == 2) { o->x0 = size_of(at[4], W, W / 2); o->y0 = size_of(at[5], H, H / 2); o->r = size_of(at[6], D, D / 2); o->fx = size_of(at[7], W, o->x0); o->fy = size_of(at[8], H, o->y0); }
	o->spread = eq(sm, "reflect") ? 1 : eq(sm, "repeat") ? 2 : 0;
	o->m = k->m;
	if (!user) o->m = vm_mul(o->m, (vmat){ ZMAX(1e-6f, box[2] - box[0]), 0, 0, ZMAX(1e-6f, box[3] - box[1]), box[0], box[1] });
	if (tr.n) o->m = vm_mul(o->m, transform(tr));
	for (int q = 0; q < n && !o->n; q++) {
		const char *s = in[q]; tag t;
		if (chain[q].empty) continue;
		while (o->n < V_STOPS && next_tag(s, d->e, &t) && !(t.close && t.name.n == chain[q].name.n && !memcmp(t.name.p, chain[q].name.p, (size_t)t.name.n))) {
			s = t.next; if (t.close || !eq(t.name, "stop")) continue;
			uint32_t c = 0xff000000u; str u; str v = prop(d, &t, "stop-color"); if (v.p) colour(v, k->color, &c, &u);
			float op = size_of(prop(d, &t, "stop-opacity"), 1, 1), a = size_of(attr(&t, "offset"), 1, 0);
			o->c[o->n] = (c & 0xffffff) | (uint32_t)((float)(c >> 24) * ZCLAMP(op, 0, 1) + .5f) << 24;
			a = ZCLAMP(a, 0, 1); if (o->n && a < o->at[o->n - 1]) a = o->at[o->n - 1];
			o->at[o->n++] = a;
		}
	}
	if (o->n == 1) o->kind = 0;
	return o->n > 0;
}

static void look_of(const doc *d, const tag *t, look *k)
{
	str v; const char *p;
	if ((v = attr(t, "transform")).p) k->m = vm_mul(k->m, transform(v));
	if ((v = prop(d, t, "color")).p) { str u; colour(v, k->color, &k->color, &u); }
	if ((v = prop(d, t, "fill")).p) { int r = colour(v, k->color, &k->fill, &k->fill_url); if (r >= 0) { k->no_fill = !r; if (r != 2) k->fill_url.n = 0; } }
	if ((v = prop(d, t, "stroke")).p) { int r = colour(v, k->color, &k->line, &k->line_url); if (r >= 0) { k->no_line = !r; if (r != 2) k->line_url.n = 0; } }
	if ((v = prop(d, t, "opacity")).p) k->opa *= ZCLAMP(size_of(v, 1, 1), 0, 1);
	if ((v = prop(d, t, "fill-opacity")).p) k->fill_opa = ZCLAMP(size_of(v, 1, 1), 0, 1);
	if ((v = prop(d, t, "stroke-opacity")).p) k->line_opa = ZCLAMP(size_of(v, 1, 1), 0, 1);
	if ((v = prop(d, t, "fill-rule")).p) k->evenodd = eq(v, "evenodd");
	if ((v = prop(d, t, "stroke-width")).p) k->l.width = size_of(v, d->vw, 1);
	if ((v = prop(d, t, "stroke-linecap")).p) k->l.cap = eq(v, "round") ? 1 : eq(v, "square") ? 2 : 0;
	if ((v = prop(d, t, "stroke-linejoin")).p) k->l.join = eq(v, "round") ? 1 : eq(v, "bevel") ? 2 : 0;
	if ((v = prop(d, t, "stroke-miterlimit")).p) k->l.miter = size_of(v, 1, 4);
	if ((v = prop(d, t, "stroke-dashoffset")).p) k->l.dash_at = size_of(v, d->vw, 0);
	if ((v = prop(d, t, "stroke-dasharray")).p) { k->l.ndash = 0; p = v.p; while (k->l.ndash < 12 && num(&p, v.p + v.n, &k->dash[k->l.ndash])) { k->dash[k->l.ndash] = ZMAX(0, k->dash[k->l.ndash]); k->l.ndash++; while (p < v.p + v.n && ((*p >= 'a' && *p <= 'z') || *p == '%')) p++; } }
	if ((v = prop(d, t, "display")).p && eq(v, "none")) k->hidden = true;
	if ((v = prop(d, t, "visibility")).p) k->hidden = k->hidden || eq(v, "hidden");
}

/* what is half see-through as a whole is drawn on its own sheet first. Without memory for one: each part for itself */
static uint32_t *sheet(doc *d, look *k)
{
	if (k->opa >= .998f) return NULL;
	size_t n = (size_t)d->pic.w * (size_t)d->pic.h;
	uint32_t *was = d->pic.px, *p = zl_ui_big_get(n * 4);
	if (!p) return NULL;
	memset(p, 0, n * 4); d->pic.px = p;
	return was;
}
static void sheet_down(doc *d, uint32_t *was, float opa)
{
	if (!was) return;
	uint32_t *s = d->pic.px, *o = was; unsigned a = (unsigned)(opa * 256 + .5f);
	for (size_t n = (size_t)d->pic.w * (size_t)d->pic.h; n; n--, s++, o++) {
		if (!*s) continue;
		unsigned u = 255 - ((*s >> 24) * a >> 8); uint32_t r = 0;
		for (int k = 0; k < 32; k += 8) r |= ZMIN(255u, ((*s >> k & 255) * a >> 8) + ((*o >> k & 255) * u + 127) / 255) << k;
		*o = r;
	}
	zl_ui_big_put(d->pic.px); d->pic.px = was;
}

static void paint(doc *d, look *k)
{
	vpath *p = &d->path;
	if (k->hidden || !p->n) return;
	float box[4] = { 1e9f, 1e9f, -1e9f, -1e9f }; vpaint c;
	k->l.dash = k->dash;
	float opa = k->opa;
	uint32_t *was = !k->no_fill && !k->no_line ? sheet(d, k) : NULL;
	if (was) k->opa = 1;
	for (int i = 0; i < p->n; i++) { box[0] = ZMIN(box[0], p->p[i].x); box[1] = ZMIN(box[1], p->p[i].y); box[2] = ZMAX(box[2], p->p[i].x); box[3] = ZMAX(box[3], p->p[i].y); }
	if (!k->no_fill && (k->fill_url.n ? gradient(d, k->fill_url, k, box, &c) : (memset(&c, 0, sizeof c), c.c[0] = k->fill, true))) vec_fill(&d->pic, p, k->m, &c, k->opa * k->fill_opa, k->evenodd);
	if (!k->no_line && k->l.width > 0 && (k->line_url.n ? gradient(d, k->line_url, k, box, &c) : (memset(&c, 0, sizeof c), c.c[0] = k->line, true))) vec_line(&d->pic, p, k->m, &k->l, &c, k->opa * k->line_opa);
	sheet_down(d, was, opa);
}

static const char *walk(doc *d, const char *s, look k);
static void shape(doc *d, const tag *t, look *k)
{
	float a[6]; vpath *p = &d->path;
	#define N(i, name, whole) a[i] = size_of(attr(t, name), whole, 0)
	vp_clear(p); p->tol = ZCLAMP(.12f / ZMAX(1e-4f, vm_scale(k->m)), 1e-5f, 1e5f);
	if (eq(t->name, "path")) path_of(p, attr(t, "d"));
	else if (eq(t->name, "rect")) {
		N(0, "x", d->vw); N(1, "y", d->vh); N(2, "width", d->vw); N(3, "height", d->vh); str rx = attr(t, "rx"), ry = attr(t, "ry");
		a[4] = size_of(rx.p ? rx : ry, d->vw, 0); a[5] = size_of(ry.p ? ry : rx, d->vh, 0);
		if (a[2] > 0 && a[3] > 0) vp_rect(p, a[0], a[1], a[2], a[3], a[4], a[5]);
	} else if (eq(t->name, "circle")) { N(0, "cx", d->vw); N(1, "cy", d->vh); N(2, "r", d->vw); if (a[2] > 0) vp_ellipse(p, a[0], a[1], a[2], a[2]); }
	else if (eq(t->name, "ellipse")) { N(0, "cx", d->vw); N(1, "cy", d->vh); N(2, "rx", d->vw); N(3, "ry", d->vh); if (a[2] > 0 && a[3] > 0) vp_ellipse(p, a[0], a[1], a[2], a[3]); }
	else if (eq(t->name, "line")) { N(0, "x1", d->vw); N(1, "y1", d->vh); N(2, "x2", d->vw); N(3, "y2", d->vh); vp_move(p, a[0], a[1]); vp_to(p, a[2], a[3]); k->no_fill = true; }
	else if (eq(t->name, "polyline") || eq(t->name, "polygon")) {
		str v = attr(t, "points"); const char *q = v.p, *e = q + v.n; bool first = true;
		while (q < e && num(&q, e, &a[0]) && num(&q, e, &a[1])) { if (first) vp_move(p, a[0], a[1]); else vp_to(p, a[0], a[1]); first = false; }
		if (t->name.n == 7) vp_close(p);
	} else if (eq(t->name, "use")) {
		tag u; const char *in = by_id(d, href(t), &u);
		if (!in || d->deep > 8) return;
		N(0, "x", d->vw); N(1, "y", d->vh); k->m = vm_mul(k->m, (vmat){ 1, 0, 0, 1, a[0], a[1] });
		look_of(d, &u, k); if (k->hidden) return;
		d->deep++;
		if (eq(u.name, "g") || eq(u.name, "symbol") || eq(u.name, "svg")) { if (!u.empty) walk(d, in, *k); } else shape(d, &u, k);
		d->deep--;
		return;
	} else return;
	paint(d, k);
}
/* the parts of a group, up to its end */
static const char *walk(doc *d, const char *s, look k)
{
	tag t;
	while (next_tag(s, d->e, &t)) {
		s = t.next;
		if (t.close) return s;
		bool group = eq(t.name, "g") || eq(t.name, "svg") || eq(t.name, "a") || eq(t.name, "switch");
		look n = k;
		if (group) { look_of(d, &t, &n); if (!t.empty) { if (d->deep > 24) return d->e; d->deep++; float opa = n.opa; uint32_t *was = sheet(d, &n); if (was) n.opa = 1; s = walk(d, s, n); sheet_down(d, was, opa); d->deep--; } continue; }
		if (eq(t.name, "path") || eq(t.name, "rect") || eq(t.name, "circle") || eq(t.name, "ellipse") || eq(t.name, "line") || eq(t.name, "polyline") || eq(t.name, "polygon") || eq(t.name, "use")) { look_of(d, &t, &n); if (!n.hidden) shape(d, &t, &n); }
		if (!t.empty) {                                     /* over all that is in it: defs, text, title... */
			int deep = 1; tag u;
			while (deep && next_tag(s, d->e, &u)) { s = u.next; if (u.close) deep--; else if (!u.empty) deep++; }
		}
	}
	return d->e;
}

static bool head(doc *d, tag *t, float *box)
{
	const char *s = d->s;
	do { if (!next_tag(s, d->e, t)) return false; s = t->next; } while (t->close || !eq(t->name, "svg"));
	str v = attr(t, "viewBox"); const char *p = v.p; int n = 0;
	while (n < 4 && p && num(&p, v.p + v.n, &box[n])) n++;
	float w = size_of(attr(t, "width"), n == 4 ? box[2] : 100, 0), h = size_of(attr(t, "height"), n == 4 ? box[3] : 100, 0);
	if (n < 4 || box[2] <= 0 || box[3] <= 0) { box[0] = box[1] = 0; box[2] = w > 0 ? w : 100; box[3] = h > 0 ? h : 100; }
	d->vw = box[2]; d->vh = box[3];
	return true;
}
bool zl_ui_svg_size(const char *svg, size_t n, int *w, int *h)
{
	doc d; tag t; float b[4];
	memset(&d, 0, sizeof d); d.s = svg; d.e = svg + n;
	if (!svg || !head(&d, &t, b)) return false;
	float x = size_of(attr(&t, "width"), b[2], b[2]), y = size_of(attr(&t, "height"), b[3], b[3]);
	*w = ZMAX(1, (int)(x + .5f)); *h = ZMAX(1, (int)(y + .5f));
	return true;
}
bool zl_ui_svg_draw(const char *svg, size_t n, int w, int h, zl_color color, zl_ui_image_dsc *out)
{
	doc d; tag t; float b[4];
	memset(out, 0, sizeof *out); memset(&d, 0, sizeof d); d.s = svg; d.e = svg + n;
	if (!svg || w < 1 || h < 1 || w > 4096 || h > 4096 || !head(&d, &t, b)) return false;
	size_t px = (size_t)w * (size_t)h;
	if (!(d.pic.px = zl_ui_big_get(px * 4))) return false;
	memset(d.pic.px, 0, px * 4); d.pic.w = w; d.pic.h = h;
	d.css = seek(d.s, d.e, "<style"); if (d.css < d.e) { while (d.css < d.e && *d.css != '>') d.css++; d.css++; d.css_e = seek(d.css, d.e, "</style"); if (d.css >= d.e) d.css = NULL; } else d.css = NULL;
	float k = ZMIN((float)w / b[2], (float)h / b[3]);
	look l; memset(&l, 0, sizeof l);
	l.m = (vmat){ k, 0, 0, k, ((float)w - b[2] * k) / 2 - b[0] * k, ((float)h - b[3] * k) / 2 - b[1] * k };
	l.color = 0xff000000u | color; l.fill = 0xff000000u; l.no_line = true; l.opa = l.fill_opa = l.line_opa = 1; l.l.width = 1; l.l.miter = 4;
	look_of(&d, &t, &l); l.hidden = false;
	if (!t.empty) walk(&d, t.next, l);
	vp_free(&d.path);
	if (d.pic.bad) { zl_ui_big_put(d.pic.px); return false; }
	vec_straight(d.pic.px, px);
	out->w = (uint16_t)w; out->h = (uint16_t)h; out->fmt = ZL_UI_IMG_ARGB8888; out->data = d.pic.px;
	return true;
}

/* ---- the widget: drawn again when its size or colour changes */
typedef struct { zl_ui_obj o; char *own; const char *s; size_t n; zl_ui_image_dsc pic; zl_color color, made; bool colored, bad; } svg_t;
static zl_color color_of(const svg_t *g) { return g->colored ? g->color : g->o.st.text; }
static void svg_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	svg_t *g = (svg_t *)o;
	int w = zl_ui_aw(&o->a), h = zl_ui_ah(&o->a);
	if (!g->s || w < 1 || h < 1) return;
	if (g->pic.w != w || g->pic.h != h || g->made != color_of(g)) {
		if (g->bad && g->pic.w == w && g->pic.h == h) return;
		zl_ui_pic_free(&g->pic);
		g->made = color_of(g); g->bad = !zl_ui_svg_draw(g->s, g->n, w, h, g->made, &g->pic);
		if (g->bad) { g->pic.w = (uint16_t)w; g->pic.h = (uint16_t)h; return; }
	}
	if (g->pic.data) zl_ui_draw_image(d, o->a.x0, o->a.y0, &g->pic, 0, 255);
}
static void svg_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { svg_t *g = (svg_t *)o; int a = 48, b = 48; if (g->s) zl_ui_svg_size(g->s, g->n, &a, &b); *w = (zl_coord)a; *h = (zl_coord)b; }
static void svg_gone(zl_ui_obj *o) { svg_t *g = (svg_t *)o; if (g->pic.data) zl_ui_pic_free(&g->pic); zl_ui_big_put(g->own); }
static void svg_init(zl_ui_obj *o) { o->flags &= ~(ZL_UI_CLICKABLE | ZL_UI_SCROLLABLE); }
static void svg_style(zl_ui_obj *o) { zl_ui_base_style(o); o->st.bg_opa = 0; o->st.border_w = 0; o->st.pad = 0; }
static const zl_ui_class svg_class = { .name = "svg", .size = sizeof(svg_t), .init = svg_init, .style = svg_style, .draw = svg_draw, .content = svg_content, .destroy = svg_gone };

zl_ui_obj *zl_ui_svg_create_data(zl_ui_obj *parent, const char *svg, size_t bytes)
{
	zl_ui_obj *o = zl_ui_obj_make(&svg_class, zl_ui_or_screen(parent));
	if (o) { ((svg_t *)o)->s = svg; ((svg_t *)o)->n = bytes ? bytes : svg ? strlen(svg) : 0; zl_ui_invalidate(o); }
	return o;
}
zl_ui_obj *zl_ui_svg_create(zl_ui_obj *parent, const char *path)
{
	zl_ui_obj *o = zl_ui_svg_create_data(parent, NULL, 0);
	if (o) { svg_t *g = (svg_t *)o; g->own = (char *)zl_ui_file_all(path, &g->n); g->s = g->own; }
	return o;
}
bool zl_ui_svg_ok(const zl_ui_obj *o) { int w, h; const svg_t *g = (const svg_t *)o; return g->s && zl_ui_svg_size(g->s, g->n, &w, &h); }
void zl_ui_svg_set_color(zl_ui_obj *o, zl_color c) { svg_t *g = (svg_t *)o; g->color = c; g->colored = true; zl_ui_invalidate(o); }
