/* zl_ui_shape.c: complex text for zerolag-ui, all in our own code (no HarfBuzz, no FriBidi).
 *
 *  1. every character finds a font (the widget's font, then the fonts from zl_ui_font_add);
 *  2. Unicode bidi gives each character a level (right-to-left for Urdu, Arabic, Hebrew);
 *  3. each run of one font and one level is shaped with the font's own rules (OpenType
 *     GSUB/GPOS/GDEF, turned into a compact table by tools/make-script-font.py):
 *       - Indic scripts (Hindi, Bangla, ...): syllables, base consonant, reph, pre-base
 *         matra reordering, half / below / post forms, conjuncts;
 *       - Arabic script (Urdu, Arabic, Persian): joining forms (initial, medial, final);
 *       - others: the font's ligatures and mark positions;
 *  4. runs are put in visual order and the glyph positions are returned.
 * The steps follow the OpenType script specifications; the result is checked against
 * HarfBuzz in tests (tools/shape-check.py), HarfBuzz is not used by this code. */
#include "zl_ui_int.h"

#include <stdlib.h>

/* ================================================================== the glyph buffer */

enum { GF_LIGATED = 1, GF_MULTI = 2, GF_ZWJ = 4, GF_ZWNJ = 8, GF_SUBST = 16 };
typedef struct {
	uint32_t cp, mask;
	uint16_t g, cl;
	uint8_t syl, cat, pos, flags, lig_id, lig_comp, att_t;
	int16_t att;
	int32_t xa, xo, yo, ax, ay;     /* font units */
} gi;

#define NMAX ZL_UI_SHAPE_MAX
static gi B[NMAX + 32];
static int N;
static bool RUN_RTL;      /* direction of the run being shaped (for cursive attachment) */

/* Only for tools/shape-trace.c: report every glyph the buffer ever holds, so a font can
 * be cut down to what an app's text needs. Not built into the library. */
#ifdef ZL_UI_SHAPE_TRACE
void zl_ui_shape_trace(uint16_t g);
#define TRACE_BUF() do { for (int t_ = 0; t_ < N; t_++) zl_ui_shape_trace(B[t_].g); } while (0)
#else
#define TRACE_BUF() do { } while (0)
#endif
static const zl_ui_otl *O;
static uint8_t next_lig;

static void buf_insert(int at, int n)
{
	if (N + n > NMAX + 32) return;
	memmove(&B[at + n], &B[at], (size_t)(N - at) * sizeof B[0]);
	N += n;
}
static void buf_delete(int at, int n)
{
	memmove(&B[at], &B[at + n], (size_t)(N - at - n) * sizeof B[0]);
	N -= n;
}

/* ================================================================== tables */

#define D (O->d)
static inline const uint16_t *SUBT(uint32_t i) { return D + O->sub[i]; }
static inline uint16_t gclass(uint16_t g) { return g < O->nglyph ? D[O->cls + g] : 0; }
static inline bool is_mark_g(uint16_t g) { return (gclass(g) & 15) == 3; }

/* sorted list [n, g...]: index or -1 */
static int cov_find(const uint16_t *c, uint16_t g)
{
	int lo = 0, hi = (int)c[0] - 1;
	while (lo <= hi) {
		int m = (lo + hi) >> 1;
		if (c[1 + m] == g) return m;
		if (c[1 + m] < g) lo = m + 1; else hi = m - 1;
	}
	return -1;
}
/* sorted records of `stride` u16, first field the glyph: pointer or NULL */
static const uint16_t *rec_find(const uint16_t *t, int stride, uint16_t g)
{
	int lo = 0, hi = (int)t[0] - 1;
	while (lo <= hi) {
		int m = (lo + hi) >> 1;
		const uint16_t *r = t + 1 + m * stride;
		if (r[0] == g) return r;
		if (r[0] < g) lo = m + 1; else hi = m - 1;
	}
	return NULL;
}
static int class_of(const uint16_t *cd, uint16_t g) { const uint16_t *r = rec_find(cd, 2, g); return r ? r[1] : 0; }
static inline int16_t S(uint16_t v) { return (int16_t)v; }

/* ================================================================== matching */

typedef struct {
	uint32_t mask;
	uint16_t lflag, mset;
	bool per_syl, auto_zwj, auto_zwnj, gpos;
} lctx;

static bool in_markset(uint16_t set, uint16_t g)
{
	if (set >= O->nmarksets) return false;
	return cov_find(SUBT(O->ms_first + set), g) >= 0;
}

/* 0 = no, 1 = maybe (joiner), 2 = yes, skip it */
static int may_skip(const lctx *c, int j, bool context)
{
	uint16_t k = gclass(B[j].g), gc = k & 15;
	if (gc == 1 && (c->lflag & 2)) return 2;
	if (gc == 2 && (c->lflag & 4)) return 2;
	if (gc == 3) {
		if (c->lflag & 8) return 2;
		if ((c->lflag & 0x10) && !in_markset(c->mset, B[j].g)) return 2;
		if ((c->lflag >> 8) && (k >> 8) != (c->lflag >> 8)) return 2;
	}
	if (B[j].flags & GF_ZWJ) return (c->gpos || context || c->auto_zwj) ? 1 : 0;
	if (B[j].flags & GF_ZWNJ) return (c->gpos || (context && c->auto_zwnj)) ? 1 : 0;
	return 0;
}

typedef bool (*match_fn)(uint16_t g, const void *data, int k);
static bool m_glyph(uint16_t g, const void *data, int k) { return ((const uint16_t *)data)[k] == g; }
typedef struct { const uint16_t *cd; const uint16_t *cls; } mclass;
static bool m_class(uint16_t g, const void *data, int k) { const mclass *m = data; return class_of(m->cd, g) == m->cls[k]; }
typedef struct { const uint16_t *base; const uint16_t *offs; } mcov;
static bool m_cov(uint16_t g, const void *data, int k) { const mcov *m = data; return cov_find(m->base + m->offs[k], g) >= 0; }

/* find the next (dir 1) or previous (dir -1) glyph from j that is not skipped and matches
 * item k; returns its index or -1 */
static int step(const lctx *c, int j, int dir, match_fn f, const void *data, int k, bool context, uint8_t syl)
{
	for (j += dir; j >= 0 && j < N; j += dir) {
		int sk = may_skip(c, j, context);
		if (sk == 2) continue;
		bool ok_mask = context || (B[j].mask & c->mask);
		bool ok_syl = !syl || B[j].syl == syl;
		bool match = ok_mask && ok_syl && f(B[j].g, data, k);
		if (match) return j;
		if (sk == 1) continue;
		return -1;
	}
	return -1;
}

/* ================================================================== GSUB / GPOS application */

static void apply_lookup_at(int li, int i, const lctx *outer, int *delta);

static bool apply_one(const lctx *c, int type, const uint16_t *t, int i, int *next, int *delta);

static void apply_lookup(int li, uint32_t mask, bool per_syl, bool auto_zwj, bool auto_zwnj)
{
	const uint16_t *L = D + O->look[li];
	lctx c = { mask, L[1], L[2], per_syl, auto_zwj, auto_zwnj, false };
	int type = L[0];
	if (type == 8) {                      /* reverse chaining: from the end of the text to its start */
		for (int i = N - 1; i >= 0; i--) {
			int nx, dl = 0;
			if (!(B[i].mask & mask) || may_skip(&c, i, false) == 2) continue;
			for (int s = 0; s < L[3]; s++)
				if (apply_one(&c, 8, SUBT(((uint32_t)L[4] << 16 | L[5]) + (uint32_t)s), i, &nx, &dl)) break;
		}
		TRACE_BUF();
		return;
	}
	for (int i = 0; i < N;) {
		if (!(B[i].mask & mask) || may_skip(&c, i, false) == 2) { i++; continue; }
		int nx = i + 1, dl = 0;
		bool done = false;
		for (int s = 0; s < L[3] && !done; s++) done = apply_one(&c, type, SUBT(((uint32_t)L[4] << 16 | L[5]) + (uint32_t)s), i, &nx, &dl);
		if (done) TRACE_BUF();
		i = done ? nx : i + 1;
	}
	TRACE_BUF();
}

static void apply_lookup_at(int li, int i, const lctx *outer, int *delta)
{
	const uint16_t *L = D + O->look[li];
	lctx c = *outer;
	c.lflag = L[1]; c.mset = L[2];
	int nx, dl = 0;
	for (int s = 0; s < L[3]; s++)
		if (apply_one(&c, L[0], SUBT(((uint32_t)L[4] << 16 | L[5]) + (uint32_t)s), i, &nx, &dl)) break;
	*delta += dl;
	TRACE_BUF();
}

/* Run the actions of a matched context rule. pos[0..cnt) are the matched glyphs. An action may
 * join or split glyphs; the next actions then count in the changed sequence, so pos follows.
 * Returns how many glyphs the text grew. */
static int run_actions(const lctx *c, const uint16_t *rec, int *pos, int cnt)
{
	int dl = 0;
	for (int r = 0; r < rec[0]; r++) {
		int sq = rec[1 + 2 * r], d = 0;
		if (sq >= cnt) continue;
		apply_lookup_at(rec[2 + 2 * r], pos[sq], c, &d);
		if (d < 0) {                                   /* joined: these glyphs are gone */
			int gone = -d < cnt - sq - 1 ? -d : cnt - sq - 1;
			cnt -= gone;
			for (int k = sq + 1; k < cnt; k++) pos[k] = pos[k + gone] + d;
		} else if (d > 0) {                            /* split: new glyphs after this one */
			int room = d < 64 - cnt ? d : 64 - cnt;
			for (int k = cnt - 1; k > sq; k--) pos[k + room] = pos[k] + d;
			for (int k = 1; k <= room; k++) pos[sq + k] = pos[sq] + k;
			cnt += room;
		}
		dl += d;
	}
	return dl;
}

/* context / chain context, encoded as chain rules (see make-script-font.py) */
static bool ctx_apply(const lctx *c, const uint16_t *t, int i, int *next, int *delta)
{
	uint8_t syl = c->per_syl ? B[i].syl : 0;
	int pos[64];
	int fmt = t[0];
	if (fmt == 3) {
		int nb = t[1];
		const uint16_t *bo = t + 2;
		int ni = bo[nb];
		const uint16_t *io = bo + nb + 1;
		int nl = io[ni];
		const uint16_t *lo = io + ni + 1;
		const uint16_t *rec = lo + nl;
		if (ni > 64 || cov_find(t + io[0], B[i].g) < 0) return false;
		mcov mi = { t, io }, mb = { t, bo }, ml = { t, lo };
		pos[0] = i;
		for (int k = 1; k < ni; k++) { pos[k] = step(c, pos[k - 1], 1, m_cov, &mi, k, false, syl); if (pos[k] < 0) return false; }
		for (int k = 0, j = i; k < nb; k++) { j = step(c, j, -1, m_cov, &mb, k, true, syl); if (j < 0) return false; }
		for (int k = 0, j = pos[ni - 1]; k < nl; k++) { j = step(c, j, 1, m_cov, &ml, k, true, syl); if (j < 0) return false; }
		int end = pos[ni - 1] + 1, dl = run_actions(c, rec, pos, ni);
		*next = end + dl; *delta += dl;
		return true;
	}
	const uint16_t *rs = NULL;
	mclass bcl, icl, lcl;
	bool by_class = fmt == 2;
	if (fmt == 1) {
		const uint16_t *r = rec_find(t + 1, 2, B[i].g);
		if (!r) return false;
		rs = t + r[1];
	} else {
		if (cov_find(t + t[1], B[i].g) < 0) return false;
		const uint16_t *bcd = t + t[2], *icd = t + t[3], *lcd = t + t[4];
		int ncls = t[5], k = class_of(icd, B[i].g);
		if (k >= ncls) return false;
		rs = t + t[6 + k];
		bcl.cd = bcd; icl.cd = icd; lcl.cd = lcd;
	}
	int nr = rs[0];
	for (int ri = 0; ri < nr; ri++) {
		const uint16_t *r = rs + rs[1 + ri];
		int nb = r[0];
		const uint16_t *bb = r + 1;
		int ni = bb[nb];                      /* inputs after the first */
		const uint16_t *ii = bb + nb + 1;
		int nl = ii[ni];
		const uint16_t *ll = ii + ni + 1;
		const uint16_t *rec = ll + nl;
		if (ni + 1 > 64) continue;
		match_fn f = by_class ? m_class : m_glyph;
		/* inputs: item k (1-based) is ii[k-1] */
		uint16_t tmp[64];
		for (int k = 0; k < ni; k++) tmp[k + 1] = ii[k];
		const void *idata; const void *bdata; const void *ldata;
		if (by_class) { icl.cls = tmp; bcl.cls = bb; lcl.cls = ll; idata = &icl; bdata = &bcl; ldata = &lcl; }
		else { idata = tmp; bdata = bb; ldata = ll; }
		pos[0] = i;
		bool ok = true;
		for (int k = 1; k <= ni && ok; k++) { pos[k] = step(c, pos[k - 1], 1, f, idata, k, false, syl); ok = pos[k] >= 0; }
		for (int k = 0, j = i; k < nb && ok; k++) { j = step(c, j, -1, f, bdata, k, true, syl); ok = j >= 0; }
		for (int k = 0, j = pos[ni]; k < nl && ok; k++) { j = step(c, j, 1, f, ldata, k, true, syl); ok = j >= 0; }
		if (!ok) continue;
		int end = pos[ni] + 1, dl = run_actions(c, rec, pos, ni + 1);
		*next = end + dl; *delta += dl;
		return true;
	}
	return false;
}

static bool gsub_apply(const lctx *c, int type, const uint16_t *t, int i, int *next, int *delta)
{
	switch (type) {
	case 1: case 3: {
		const uint16_t *r = rec_find(t, 2, B[i].g);
		if (!r) return false;
		B[i].g = r[1]; B[i].flags |= GF_SUBST;
		*next = i + 1;
		return true;
	}
	case 2: {
		const uint16_t *r = rec_find(t, 2, B[i].g);
		if (!r) return false;
		const uint16_t *sq = t + r[1];
		int n = sq[0];
		if (n == 0) { buf_delete(i, 1); *next = i; *delta -= 1; return true; }
		if (N + n - 1 > NMAX + 32) return false;
		buf_insert(i + 1, n - 1);
		for (int k = 0; k < n; k++) {
			B[i + k] = B[i];
			B[i + k].g = sq[1 + k];
			B[i + k].flags |= GF_MULTI | GF_SUBST;
			B[i + k].lig_comp = (uint8_t)k;
		}
		*next = i + n; *delta += n - 1;
		return true;
	}
	case 4: {
		const uint16_t *r = rec_find(t, 2, B[i].g);
		if (!r) return false;
		const uint16_t *set = t + r[1];
		uint8_t syl = c->per_syl ? B[i].syl : 0;
		for (int k = 0; k < set[0]; k++) {
			const uint16_t *lg = set + set[1 + k];
			int nc = lg[1], pos[32];
			if (nc > 32) continue;
			pos[0] = i;
			bool ok = true;
			for (int q = 1; q < nc && ok; q++) {
				pos[q] = step(c, pos[q - 1], 1, m_glyph, lg + 1, q, false, syl);
				ok = pos[q] >= 0;
			}
			if (!ok) continue;
			uint8_t id = ++next_lig ? next_lig : ++next_lig;
			B[i].g = lg[0];
			B[i].flags |= GF_LIGATED | GF_SUBST;
			B[i].lig_id = id; B[i].lig_comp = 0;
			/* marks between the components belong to a component of the ligature */
			for (int q = 1, j = i + 1; q < nc; q++) {
				for (; j < pos[q]; j++) { B[j].lig_id = id; B[j].lig_comp = (uint8_t)q; }
				j = pos[q] + 1;
			}
			for (int q = nc - 1; q >= 1; q--) buf_delete(pos[q] - 0, 1);
			*next = i + 1; *delta -= nc - 1;
			return true;
		}
		return false;
	}
	case 5: case 6:
		return ctx_apply(c, t, i, next, delta);
	case 8: {                             /* [n before, tables, n after, tables, glyph pairs] */
		int nb = t[0], nl = t[1 + nb];
		const uint16_t *r = rec_find(t + 2 + nb + nl, 2, B[i].g);
		if (!r) return false;
		mcov mb = { t, t + 1 }, ml = { t, t + 2 + nb };
		for (int k = 0, j = i; k < nb; k++) { j = step(c, j, -1, m_cov, &mb, k, true, 0); if (j < 0) return false; }
		for (int k = 0, j = i; k < nl; k++) { j = step(c, j, 1, m_cov, &ml, k, true, 0); if (j < 0) return false; }
		B[i].g = r[1]; B[i].flags |= GF_SUBST;
		*next = i + 1;
		return true;
	}
	}
	return false;
}

/* ---------------------------------------------------------------- GPOS */

static int prev_base(int i, const lctx *c, int want)   /* want: 1 base/lig (skip marks), 3 mark */
{
	for (int j = i - 1; j >= 0; j--) {
		if (B[j].flags & (GF_ZWJ | GF_ZWNJ)) continue;
		bool mark = is_mark_g(B[j].g);
		if (want == 3) {
			if (may_skip(c, j, false) == 2) continue;
			return mark ? j : -1;
		}
		if (!mark) return j;
	}
	return -1;
}

/* A glyph that gets a new cursive parent: turn its old chain around so the whole old
 * tree now hangs on the new parent (as the OpenType cursive rules need). */
static void cursive_unlink(int i, int new_parent)
{
	if (B[i].att_t != 2 || !B[i].att) return;
	int j = i + B[i].att;
	int chain = B[i].att;
	B[i].att = 0; B[i].att_t = 0;
	if (j == new_parent || j < 0 || j >= N) return;
	cursive_unlink(j, new_parent);
	B[j].yo = -B[i].yo;
	B[j].att = (int16_t)-chain; B[j].att_t = 2;
}

static bool gpos_apply(const lctx *c, int type, const uint16_t *t, int i, int *next, int *delta)
{
	*next = i + 1;
	switch (type) {
	case 1: {
		const uint16_t *r = rec_find(t, 4, B[i].g);
		if (!r) return false;
		B[i].xo += S(r[1]); B[i].yo += S(r[2]); B[i].xa += S(r[3]);
		return true;
	}
	case 2: {
		/* the second glyph: next one that is not skipped */
		int k = i + 1;
		while (k < N && may_skip(c, k, false)) k++;
		if (k >= N) return false;
		const uint16_t *v = NULL;
		if (t[0] == 1) {
			const uint16_t *r = rec_find(t + 1, 2, B[i].g);
			if (!r) return false;
			const uint16_t *ps = t + 1 + 0;
			ps = t + r[1];
			v = rec_find(ps, 7, B[k].g);
			if (!v) return false;
			v++;
		} else {
			if (cov_find(t + t[1], B[i].g) < 0) return false;
			int c1 = class_of(t + t[2], B[i].g), c2 = class_of(t + t[3], B[k].g), n1 = t[4], n2 = t[5];
			if (c1 >= n1 || c2 >= n2) return false;
			v = t + 6 + (c1 * n2 + c2) * 6;
		}
		B[i].xo += S(v[0]); B[i].yo += S(v[1]); B[i].xa += S(v[2]);
		B[k].xo += S(v[3]); B[k].yo += S(v[4]); B[k].xa += S(v[5]);
		if (v[3] || v[4] || v[5]) *next = k + 1; else *next = k;
		return true;
	}
	case 3: {
		/* cursive: join this glyph's entry to the exit of the glyph before (logical order) */
		const uint16_t *me = rec_find(t, 7, B[i].g);
		if (!me || !me[3]) return false;
		int p = i - 1;
		while (p >= 0 && may_skip(c, p, false)) p--;
		if (p < 0) return false;
		const uint16_t *pr = rec_find(t, 7, B[p].g);
		if (!pr || !pr[6]) return false;
		int32_t ex = S(pr[4]), ey = S(pr[5]), nx = S(me[1]), ny = S(me[2]);
		if (!RUN_RTL) {
			B[p].xa = ex + B[p].xo;
			int32_t d = nx + B[i].xo; B[i].xa -= d; B[i].xo -= d;
		} else {
			int32_t d = ex + B[p].xo; B[p].xa -= d; B[p].xo -= d;
			B[i].xa = nx + B[i].xo;
		}
		int child = p, parent = i;
		int32_t yoff = ny - ey;
		if (!(c->lflag & 1)) { child = i; parent = p; yoff = -yoff; }
		cursive_unlink(child, parent);
		B[child].att_t = 2; B[child].att = (int16_t)(parent - child);
		B[child].yo = yoff;
		if (B[parent].att_t == 2 && B[parent].att == -B[child].att) { B[parent].att_t = 0; B[parent].att = 0; B[parent].yo = 0; }
		return true;
	}
	case 4: case 6: {
		int nc = t[0], nm = t[1];
		const uint16_t *mk = rec_find(t + 1, 4, B[i].g);
		if (!mk) return false;
		int j = prev_base(i, c, type == 6 ? 3 : 1);
		if (j < 0) return false;
		const uint16_t *bl = t + 2 + nm * 4;
		const uint16_t *b = rec_find(bl, 1 + 3 * nc, B[j].g);
		if (!b) return false;
		const uint16_t *a = b + 1 + 3 * mk[1];
		if (!a[2]) return false;
		B[i].att = (int16_t)(j - i); B[i].att_t = 1;
		B[i].ax = S(a[0]) - S(mk[2]); B[i].ay = S(a[1]) - S(mk[3]);
		B[i].xo = B[i].yo = 0;
		return true;
	}
	case 5: {
		int nc = t[0], nm = t[1];
		const uint16_t *mk = rec_find(t + 1, 4, B[i].g);
		if (!mk) return false;
		int j = prev_base(i, c, 1);
		if (j < 0) return false;
		const uint16_t *ll = t + 2 + nm * 4;
		const uint16_t *r = rec_find(ll, 2, B[j].g);
		if (!r) return false;
		const uint16_t *cb = t + r[1];
		int ncomp = cb[0];
		if (!ncomp) return false;
		int comp = (B[i].lig_id && B[i].lig_id == B[j].lig_id && B[i].lig_comp) ? B[i].lig_comp : ncomp;
		if (comp > ncomp) comp = ncomp;
		const uint16_t *a = cb + 1 + ((comp - 1) * nc + mk[1]) * 3;
		if (!a[2]) return false;
		B[i].att = (int16_t)(j - i); B[i].att_t = 1;
		B[i].ax = S(a[0]) - S(mk[2]); B[i].ay = S(a[1]) - S(mk[3]);
		B[i].xo = B[i].yo = 0;
		return true;
	}
	case 7: case 8:
		return ctx_apply(c, t, i, next, delta);
	}
	return false;
}

static bool apply_one(const lctx *c, int type, const uint16_t *t, int i, int *next, int *delta)
{
	return c->gpos ? gpos_apply(c, type, t, i, next, delta) : gsub_apply(c, type, t, i, next, delta);
}

/* ================================================================== features and stages */

#define TAG(a, b, c, d) ((uint32_t)(a) << 24 | (uint32_t)(b) << 16 | (uint32_t)(c) << 8 | (uint32_t)(d))

/* Feature bits on glyphs (GSUB features that are not on every glyph). */
enum { M_RPHF = 1u << 0, M_HALF = 1u << 1, M_BLWF = 1u << 2, M_ABVF = 1u << 3, M_PSTF = 1u << 4, M_PREF = 1u << 5,
       M_INIT = 1u << 6, M_ISOL = 1u << 7, M_FINA = 1u << 8, M_MEDI = 1u << 9, M_GLOBAL = 1u << 31 };

typedef struct { uint32_t tag; uint32_t mask; uint8_t flags; } fspec;   /* flags: 1 per syllable, 2 manual joiners */

static const uint16_t *find_feature(uint32_t tag, int table)
{
	const uint16_t *f = D + O->feat;
	for (int k = 0; k < O->nfeat; k++) {
		uint32_t t = (uint32_t)f[0] << 16 | f[1];
		if (t == tag && f[2] == table) return f;
		f += 4 + f[3];
	}
	return NULL;
}

/* Apply the lookups of these features together, in lookup order (one "stage"). */
static void stage(const fspec *fs, int n, int table)
{
	typedef struct { uint16_t lk; uint32_t mask; uint8_t flags; } stl;
	stl L[160];
	int nl = 0;
	for (int k = 0; k < n; k++) {
		const uint16_t *f = find_feature(fs[k].tag, table);
		if (!f) continue;
		for (int q = 0; q < f[3]; q++) {
			int x;
			for (x = 0; x < nl && L[x].lk != f[4 + q]; x++) {}
			if (x == nl) { if (nl == 160) continue; L[nl].lk = f[4 + q]; L[nl].mask = 0; L[nl].flags = fs[k].flags; nl++; }
			L[x].mask |= fs[k].mask;
		}
	}
	for (int a = 1; a < nl; a++)                              /* sort by lookup index */
		for (int b = a; b > 0 && L[b - 1].lk > L[b].lk; b--) { stl t = L[b]; L[b] = L[b - 1]; L[b - 1] = t; }
	for (int k = 0; k < nl; k++) {
		if (table == 0) apply_lookup(L[k].lk, L[k].mask, L[k].flags & 1, !(L[k].flags & 2), !(L[k].flags & 2));
		else {
			const uint16_t *Lh = D + O->look[L[k].lk];
			lctx c = { 0xffffffffu, Lh[1], Lh[2], false, true, true, true };
			for (int i = 0; i < N;) {
				if (may_skip(&c, i, false) == 2) { i++; continue; }
				int nx = i + 1, dl = 0;
				bool done = false;
				for (int s = 0; s < Lh[3] && !done; s++) done = gpos_apply(&c, Lh[0], SUBT(((uint32_t)Lh[4] << 16 | Lh[5]) + (uint32_t)s), i, &nx, &dl);
				i = done ? nx : i + 1;
			}
			TRACE_BUF();
		}
	}
}

/* Does a context rule take exactly the glyphs a, b? any_ctx: also when it asks for neighbours. */
static bool ctx_would(const uint16_t *t, uint16_t a, uint16_t b, bool any_ctx)
{
	if (t[0] == 3) {
		int nb = t[1];
		const uint16_t *in = t + 2 + nb;
		return in[0] == 2 && (any_ctx || (!nb && !in[3])) && cov_find(t + in[1], a) >= 0 && cov_find(t + in[2], b) >= 0;
	}
	const uint16_t *rs;
	int want = b;
	if (t[0] == 1) {
		const uint16_t *r = rec_find(t + 1, 2, a);
		if (!r) return false;
		rs = t + r[1];
	} else {
		int k = class_of(t + t[3], a);
		if (cov_find(t + t[1], a) < 0 || k >= t[5]) return false;
		rs = t + t[6 + k];
		want = class_of(t + t[3], b);
	}
	for (int i = 0; i < rs[0]; i++) {
		const uint16_t *r = rs + rs[1 + i], *in = r + 1 + r[0];
		if (in[0] == 1 && in[1] == want && (any_ctx || (!r[0] && !in[2]))) return true;
	}
	return false;
}

static bool OLD_SPEC;     /* the font has only the first generation of Indic rules (tag deva, not dev2) */
static int SCR;

/* Would this feature turn glyphs a, b into something else? (for consonant classes) */
static bool would_sub(uint32_t tag, uint16_t a, uint16_t b)
{
	const uint16_t *f = find_feature(tag, 0);
	if (!f) return false;
	for (int q = 0; q < f[3]; q++) {
		const uint16_t *L = D + O->look[f[4 + q]];
		if (L[0] < 4 || L[0] > 6) continue;
		for (int s = 0; s < L[3]; s++) {
			const uint16_t *t = SUBT(((uint32_t)L[4] << 16 | L[5]) + (uint32_t)s);
			if (L[0] != 4) { if (ctx_would(t, a, b, OLD_SPEC || SCR == ZL_UI_SCRIPT_MLYM)) return true; continue; }
			const uint16_t *r = rec_find(t, 2, a);
			if (!r) continue;
			const uint16_t *set = t + r[1];
			for (int k = 0; k < set[0]; k++) {
				const uint16_t *lg = set + set[1 + k];
				if (lg[1] == 2 && lg[2] == b) return true;
			}
		}
	}
	return false;
}

/* ================================================================== code points to glyphs */

static int glyph_of(const zl_ui_font *f, uint32_t cp)
{
	int lo = 0, hi = f->count - 1;
	while (lo <= hi) {
		int m = (lo + hi) >> 1;
		if (f->cp[m] == cp) {
			const uint16_t *cn = D + O->canon;
			for (int k = 0; k < O->ncanon; k++) if (cn[2 * k] == m) return cn[2 * k + 1];
			return m;
		}
		if (f->cp[m] < cp) lo = m + 1; else hi = m - 1;
	}
	return -1;
}

/* ================================================================== Indic */

enum { X, C, V, NK, H, ZWNJ, ZWJ, M, SM, A, PH, DC, RA };
enum { P_START, P_RA_REPH, P_PRE_M, P_PRE_C, P_BASE_C, P_AFTER_MAIN, P_ABOVE_C, P_BEFORE_SUB, P_BELOW_C, P_AFTER_SUB,
       P_BEFORE_POST, P_POST_C, P_AFTER_POST, P_SMVD, P_END };
enum { R_AFTER_MAIN, R_BEFORE_SUB, R_AFTER_SUB, R_BEFORE_POST, R_AFTER_POST };

typedef struct { uint16_t base; uint8_t reph_pos, reph_explicit, blwf_pre; } indic_cfg;
static const indic_cfg ICFG[10] = {
	{ 0, 0, 0, 0 },
	{ 0x0900, R_BEFORE_POST, 0, 1 }, { 0x0980, R_AFTER_SUB, 0, 1 }, { 0x0A00, R_BEFORE_SUB, 0, 1 },
	{ 0x0A80, R_BEFORE_POST, 0, 1 }, { 0x0B00, R_AFTER_MAIN, 0, 1 }, { 0x0B80, R_AFTER_POST, 0, 1 },
	{ 0x0C00, R_AFTER_POST, 1, 0 }, { 0x0C80, R_AFTER_POST, 0, 0 }, { 0x0D00, R_AFTER_MAIN, 0, 1 },
};
static const zl_ui_font *cur_font;

/* Category and matra side (1 left, 2 top, 3 bottom, 4 right, 5 overstruck, 6 visual left)
 * from the Unicode Indic tables (zl_ui_unidata.c). */
extern const uint8_t zl_ui_indic_tab[];
static void indic_class(uint32_t cp, uint8_t *cat, uint8_t *side)
{
	*side = 0;
	if (cp == 0x200C) { *cat = ZWNJ; return; }
	if (cp == 0x200D) { *cat = ZWJ; return; }
	if (cp == 0x25CC) { *cat = DC; return; }
	if (cp == 0x00A0 || (cp >= 0x2010 && cp <= 0x2014) || cp == 0x00D7 || cp == 0x2015 || cp == 0x2022) { *cat = PH; return; }
	if (cp >= 0x0900 && cp < 0x0D80) {
		uint8_t v = zl_ui_indic_tab[cp - 0x0900];
		*cat = v & 15; *side = v >> 4;
		return;
	}
	if ((cp >= 0x1CD0 && cp <= 0x1CFF) || (cp >= 0xA8E0 && cp <= 0xA8F1)) { *cat = A; return; }
	*cat = X;
}

static uint8_t matra_pos(uint8_t side, uint32_t u)
{
	switch (side) {
	case 1: case 6: return P_PRE_M;
	case 5: return P_AFTER_MAIN;
	case 4:
		switch (SCR) {
		case ZL_UI_SCRIPT_DEVA: return P_AFTER_SUB;
		case ZL_UI_SCRIPT_TELU: return u <= 0x0C42 ? P_BEFORE_SUB : P_AFTER_SUB;
		case ZL_UI_SCRIPT_KNDA: return (u < 0x0CC3 || u > 0x0CD6) ? P_BEFORE_SUB : P_AFTER_SUB;
		default: return P_AFTER_POST;
		}
	case 2:
		switch (SCR) {
		case ZL_UI_SCRIPT_GURU: return P_AFTER_POST;
		case ZL_UI_SCRIPT_ORYA: return P_AFTER_MAIN;
		case ZL_UI_SCRIPT_TELU: case ZL_UI_SCRIPT_KNDA: return P_BEFORE_SUB;
		default: return P_AFTER_SUB;
		}
	case 3:
		switch (SCR) {
		case ZL_UI_SCRIPT_GURU: case ZL_UI_SCRIPT_GUJR: case ZL_UI_SCRIPT_TAML: case ZL_UI_SCRIPT_MLYM: return P_AFTER_POST;
		case ZL_UI_SCRIPT_TELU: case ZL_UI_SCRIPT_KNDA: return P_BEFORE_SUB;
		default: return P_AFTER_SUB;
		}
	}
	return P_END;
}

static bool is_cons(const gi *g) { return g->cat == C || g->cat == RA || g->cat == V || g->cat == PH || g->cat == DC; }
static bool is_halant(const gi *g) { return g->cat == H && !(g->flags & GF_LIGATED); }
static bool is_joiner(const gi *g) { return g->cat == ZWJ || g->cat == ZWNJ; }

static uint16_t virama_g;
static uint8_t cons_pos_cache[0x80];   /* 0 unknown, else position + 1 */

static uint8_t consonant_pos(const gi *g)
{
	unsigned o = g->cp - ICFG[SCR].base;
	if (o < 0x80 && cons_pos_cache[o]) return cons_pos_cache[o] - 1;
	uint8_t p = P_BASE_C;
	if (would_sub(TAG('b', 'l', 'w', 'f'), virama_g, g->g) || would_sub(TAG('b', 'l', 'w', 'f'), g->g, virama_g) ||
	    would_sub(TAG('v', 'a', 't', 'u'), virama_g, g->g) || would_sub(TAG('v', 'a', 't', 'u'), g->g, virama_g)) p = P_BELOW_C;
	else if (would_sub(TAG('p', 's', 't', 'f'), virama_g, g->g) || would_sub(TAG('p', 's', 't', 'f'), g->g, virama_g)) p = P_POST_C;
	else if (would_sub(TAG('p', 'r', 'e', 'f'), virama_g, g->g) || would_sub(TAG('p', 'r', 'e', 'f'), g->g, virama_g)) p = P_POST_C;
	if (o < 0x80) cons_pos_cache[o] = (uint8_t)(p + 1);
	return p;
}

/* Split a syllable off at i: returns its end. Inserts a dotted circle for a broken cluster. */
static int indic_syllable(int i, const zl_ui_font *f, bool *broken)
{
	*broken = false;
	int c = B[i].cat;
	if (c == X || c == A) return i + 1;
	if (c == M || c == H || c == NK || c == SM || c == ZWJ || c == ZWNJ) {
		if (c == ZWJ || c == ZWNJ) return i + 1;
		int g = glyph_of(f, 0x25CC);
		if (g >= 0 && N < NMAX + 31) {
			buf_insert(i, 1);
			B[i] = B[i + 1];
			B[i].cp = 0x25CC; B[i].g = (uint16_t)g; B[i].cat = DC; B[i].flags = 0;
			*broken = true;
		}
		c = B[i].cat;
		if (c != DC) return i + 1;
	}
	int j = i + 1;
	if (c == C || c == RA || c == PH || c == DC) {
		if (j < N && B[j].cat == NK) j++;
		for (;;) {
			int k = j;
			if (k < N && B[k].cat == H) {
				k++;
				if (k < N && is_joiner(&B[k])) k++;
				if (k < N && (B[k].cat == C || B[k].cat == RA)) { k++; if (k < N && B[k].cat == NK) k++; j = k; continue; }
				j = k;           /* ends with halant (+joiner) */
				break;
			}
			if (k < N && is_joiner(&B[k]) && k + 1 < N && B[k + 1].cat == H) {
				k += 2;
				if (k < N && (B[k].cat == C || B[k].cat == RA)) { k++; if (k < N && B[k].cat == NK) k++; j = k; continue; }
				j = k; break;
			}
			break;
		}
	} else if (c == V) {
		if (j < N && B[j].cat == NK) j++;
		for (;;) {                           /* a vowel may take half forms after it too */
			int k = j;
			if (k < N && is_joiner(&B[k])) k++;
			if (k < N && B[k].cat == H) {
				k++;
				if (k < N && is_joiner(&B[k])) k++;
				if (k < N && (B[k].cat == C || B[k].cat == RA)) { k++; if (k < N && B[k].cat == NK) k++; j = k; continue; }
				if (k > j + 1 || B[j].cat == H) { j = k; }
			}
			break;
		}
	}
	/* matras, modifiers, vedic signs */
	for (;;) {
		if (j < N && is_joiner(&B[j]) && j + 1 < N && B[j + 1].cat == M) { j++; continue; }
		if (j < N && B[j].cat == M) { j++; if (j < N && B[j].cat == NK) j++; if (j < N && B[j].cat == H) j++; continue; }
		if (j < N && (B[j].cat == SM || B[j].cat == A)) { j++; continue; }
		if (j < N && B[j].cat == H && j > i && B[j - 1].cat == M) { j++; continue; }
		break;
	}
	return j;
}

static void indic_initial(int start, int end)
{
	int base = end, limit = start;
	bool has_reph = false;
	/* reph: Ra + halant at the start, then more */
	if (find_feature(TAG('r', 'p', 'h', 'f'), 0) && start + 3 <= end && B[start].cat == RA && B[start + 1].cat == H &&
	    (ICFG[SCR].reph_explicit ? B[start + 2].cat == ZWJ : !is_joiner(&B[start + 2])) &&
	    would_sub(TAG('r', 'p', 'h', 'f'), B[start].g, B[start + 1].g)) {
		limit += 2;
		while (limit < end && is_joiner(&B[limit])) limit++;
		base = start;
		has_reph = true;
	}
	{
		int i = end;
		bool seen_below = false;
		do {
			i--;
			if (is_cons(&B[i])) {
				if (B[i].pos != P_BELOW_C && (B[i].pos != P_POST_C || seen_below)) { base = i; break; }
				if (B[i].pos == P_BELOW_C) seen_below = true;
				base = i;
			} else if (start < i && B[i].cat == ZWJ && B[i - 1].cat == H) break;
		} while (i > limit);
	}
	if (has_reph && base == start && limit - base <= 2) has_reph = false;
	/* positions */
	for (int i = start; i < base; i++) if (B[i].pos > P_PRE_C) B[i].pos = P_PRE_C;
	if (base < end) B[base].pos = P_BASE_C;
	if (has_reph) B[start].pos = P_RA_REPH;
	/* marks go with the previous character */
	uint8_t last = P_START;
	for (int i = start; i < end; i++) {
		if (B[i].cat == ZWJ || B[i].cat == ZWNJ || B[i].cat == NK || B[i].cat == H) {
			B[i].pos = last;
			if (B[i].cat == H && B[i].pos == P_PRE_M)
				for (int j = i; j > start; j--) if (B[j - 1].pos != P_PRE_M) { B[i].pos = B[j - 1].pos; break; }
		} else if (B[i].pos != P_SMVD) last = B[i].pos;
	}
	{
		int lst = base;
		for (int i = base + 1; i < end; i++)
			if (is_cons(&B[i])) {
				for (int j = lst + 1; j < i; j++) if (B[j].pos < P_SMVD) B[j].pos = B[i].pos;
				lst = i;
			} else if (B[i].cat == M) lst = i;
	}
	/* stable sort by position */
	for (int a = start + 1; a < end; a++)
		for (int b = a; b > start && B[b - 1].pos > B[b].pos; b--) { gi t = B[b]; B[b] = B[b - 1]; B[b - 1] = t; }
	base = end;
	for (int i = start; i < end; i++) if (B[i].pos == P_BASE_C) { base = i; break; }
	/* First generation rules are written as consonant + halant, not halant + consonant: the first
	 * halant after the base goes behind the last consonant (Kannada: not past another halant). */
	if (OLD_SPEC)
		for (int i = base + 1; i < end; i++) {
			if (B[i].cat != H) continue;
			int j = end - 1;
			while (j > i && !is_cons(&B[j]) && !(SCR == ZL_UI_SCRIPT_KNDA && B[j].cat == H)) j--;
			if (j > i && B[j].cat != H) {
				gi t = B[i];
				memmove(&B[i], &B[i + 1], (size_t)(j - i) * sizeof B[0]);
				B[j] = t;
			}
			break;
		}
	/* feature masks */
	for (int i = start; i < end && B[i].pos == P_RA_REPH; i++) B[i].mask |= M_RPHF;
	uint32_t pre = M_HALF | (ICFG[SCR].blwf_pre && !OLD_SPEC ? M_BLWF : 0);
	for (int i = start; i < base; i++) B[i].mask |= pre;
	if (OLD_SPEC && SCR == ZL_UI_SCRIPT_DEVA)              /* ra + halant inside a cluster is a below form too */
		for (int i = start; i + 1 < base; i++)
			if (B[i].cat == RA && B[i + 1].cat == H && (i + 2 == base || B[i + 2].cat != ZWJ)) {
				B[i].mask |= M_BLWF; B[i + 1].mask |= M_BLWF;
			}
	for (int i = base + 1; i < end; i++) B[i].mask |= M_BLWF | M_ABVF | M_PSTF;
	/* pre-base reordering consonant (Malayalam ra): halant + consonant after the base */
	if (find_feature(TAG('p', 'r', 'e', 'f'), 0) && base + 2 < end)
		for (int i = base + 1; i + 1 < end; i++)
			if (would_sub(TAG('p', 'r', 'e', 'f'), B[i].g, B[i + 1].g)) { B[i].mask |= M_PREF; B[i + 1].mask |= M_PREF; break; }
	/* a ZWNJ stops half forms before it */
	for (int i = start + 1; i < end; i++)
		if (B[i].cat == ZWNJ) {
			int j = i;
			do { j--; B[j].mask &= ~M_HALF; } while (j > start && !is_cons(&B[j]));
		}
}

static void indic_final(int start, int end)
{
	int base;
	for (base = start; base < end; base++)
		if (B[base].pos >= P_BASE_C) { if (start < base && B[base].pos > P_BASE_C) base--; break; }
	if (base == end && start < base && B[base - 1].cat == ZWJ) base--;
	if (base < end) while (start < base && (B[base].cat == NK || B[base].cat == H)) base--;

	/* pre-base matra: move it closer to the main consonant when half forms did not form */
	if (start + 1 < end && start < base) {
		int np = base == end ? base - 2 : base - 1;
		if (SCR != 9 && SCR != 6) {
		search:
			while (np > start && ((B[np].flags & GF_LIGATED) || !(B[np].cat == M || B[np].cat == H))) np--;
			if (is_halant(&B[np]) && B[np].pos != P_PRE_M) {
				if (np + 1 < end && B[np + 1].cat == ZWJ && np > start) { np--; goto search; }
			} else np = start;                    /* no halant: no move */
		}                                         /* Tamil, Malayalam: right before the base */
		if (start < np && B[np].pos != P_PRE_M) {
			for (int i = np; i > start; i--)
				if (B[i - 1].pos == P_PRE_M) {
					int old = i - 1;
					if (old < base && base <= np) base--;
					gi t = B[old];
					memmove(&B[old], &B[old + 1], (size_t)(np - old) * sizeof B[0]);
					B[np] = t;
					np--;
				}
		}
	}
	/* reph */
	if (start + 1 < end && B[start].pos == P_RA_REPH && ((B[start].flags & (GF_LIGATED | GF_MULTI)) == GF_LIGATED)) {
		int rp = ICFG[SCR].reph_pos, nr;
		if (rp == R_AFTER_POST) goto step5;
		nr = start + 1;
		while (nr < base && !is_halant(&B[nr])) nr++;
		if (nr < base && is_halant(&B[nr])) { if (nr + 1 < base && is_joiner(&B[nr + 1])) nr++; goto move; }
		if (rp == R_AFTER_MAIN) {
			nr = base;
			while (nr + 1 < end && B[nr + 1].pos <= P_AFTER_MAIN) nr++;
			if (nr < end) goto move;
		}
		if (rp == R_AFTER_SUB) {
			nr = base;
			while (nr + 1 < end && !(B[nr + 1].pos == P_POST_C || B[nr + 1].pos == P_AFTER_POST || B[nr + 1].pos == P_SMVD)) nr++;
			if (nr < end) goto move;
		}
	step5:
		nr = start + 1;
		while (nr < base && !is_halant(&B[nr])) nr++;
		if (nr < base && is_halant(&B[nr])) { if (nr + 1 < base && is_joiner(&B[nr + 1])) nr++; goto move; }
		nr = end - 1;
		while (nr > start && B[nr].pos == P_SMVD) nr--;
		if (is_halant(&B[nr]))
			for (int i = base + 1; i < nr; i++) if (B[i].cat == M) { nr--; break; }
	move: {
			gi r = B[start];
			memmove(&B[start], &B[start + 1], (size_t)(nr - start) * sizeof B[0]);
			B[nr] = r;
			if (start < base && base <= nr) base--;
		}
	}
	/* pre-base reordering consonant that ligated: move it before the base */
	if (base + 1 < end)
		for (int i = base + 1; i < end; i++)
			if (B[i].mask & M_PREF) {
				if ((B[i].flags & (GF_LIGATED | GF_MULTI)) == GF_LIGATED) {
					int np = base;
					if (SCR != ZL_UI_SCRIPT_MLYM && SCR != ZL_UI_SCRIPT_TAML)
						while (np > start && ((B[np - 1].flags & GF_LIGATED) || !(B[np - 1].cat == M || B[np - 1].cat == H))) np--;
					if (np > start && is_halant(&B[np - 1]) && np < end && is_joiner(&B[np])) np++;
					gi t = B[i];
					memmove(&B[np + 1], &B[np], (size_t)(i - np) * sizeof B[0]);
					B[np] = t;
					if (np <= base && base < i) base++;
				}
				break;
			}
	/* 'init' on a pre-base matra at the start of a word */
	if (B[start].pos == P_PRE_M && (start == 0 || B[start - 1].cat == X || B[start - 1].cp == ' '))
		B[start].mask |= M_INIT;
}

static void shape_indic(const zl_ui_font *f)
{
	SCR = O->script & 0x3F;
	OLD_SPEC = O->script & 0x40;
	virama_g = 0;
	{ int v = glyph_of(f, ICFG[SCR].base + 0x4D); if (v >= 0) virama_g = (uint16_t)v; }
	static int cache_scr = -1;
	static const zl_ui_otl *cache_otl;
	if (cache_scr != SCR || cache_otl != O) { memset(cons_pos_cache, 0, sizeof cons_pos_cache); cache_scr = SCR; cache_otl = O; }
	/* Unicode decomposition: two-part vowels split (Bangla o / au, Tamil, Kannada...),
	 * nukta letters split unless the font has them and Unicode keeps them composed */
	extern const uint16_t zl_ui_indic_dec[];
	extern const uint8_t zl_ui_indic_dec_n;
	for (int i = 0; i < N; i++) {
		uint32_t cp = B[i].cp;
		if (cp < 0x0900 || cp >= 0x0D80) continue;
		for (int k = 0; k < zl_ui_indic_dec_n; k++) {
			const uint16_t *e = zl_ui_indic_dec + 4 * k;
			if (e[0] != cp) continue;
			if (e[3] && glyph_of(f, cp) >= 0) break;
			int ga = glyph_of(f, e[1]), gb = glyph_of(f, e[2]);
			bool a_dec = false;
			for (int q = 0; q < zl_ui_indic_dec_n; q++) if (zl_ui_indic_dec[4 * q] == e[1]) a_dec = true;
			if ((ga < 0 && !a_dec) || gb < 0 || N >= NMAX + 31) break;
			buf_insert(i + 1, 1);
			B[i + 1] = B[i];
			B[i].cp = e[1]; B[i].g = (uint16_t)(ga < 0 ? 0 : ga); B[i + 1].cp = e[2]; B[i + 1].g = (uint16_t)gb;
			i--;                                       /* the first part may split again */
			break;
		}
	}
	/* Bangla ya + nukta: the font's yya */
	for (int i = 0; i + 1 < N; i++)
		if (B[i].cp == 0x09AF && B[i + 1].cp == 0x09BC) {
			int g = glyph_of(f, 0x09DF);
			if (g >= 0) { B[i].cp = 0x09DF; B[i].g = (uint16_t)g; buf_delete(i + 1, 1); }
		}
	for (int i = 0; i < N; i++) {
		uint8_t side;
		indic_class(B[i].cp, &B[i].cat, &side);
		B[i].pos = B[i].cat == M ? matra_pos(side, B[i].cp) : (B[i].cat == SM || B[i].cat == A) ? P_SMVD : P_END;
		if (B[i].cat == C || B[i].cat == RA) B[i].pos = consonant_pos(&B[i]);
		else if (B[i].cat == V || B[i].cat == PH || B[i].cat == DC) B[i].pos = P_BASE_C;
		B[i].mask = M_GLOBAL;
	}
	/* syllables */
	uint8_t syl = 0;
	for (int i = 0; i < N;) {
		bool broken;
		int e = indic_syllable(i, f, &broken);
		syl = (uint8_t)(syl % 250 + 1);
		for (int k = i; k < e; k++) B[k].syl = syl;
		int c = B[i].cat;
		if (c == C || c == RA || c == V || c == PH || c == DC) indic_initial(i, e);
		i = e;
	}
	static const fspec pre[] = { { TAG('l', 'o', 'c', 'l'), M_GLOBAL, 1 }, { TAG('c', 'c', 'm', 'p'), M_GLOBAL, 1 } };
	stage(pre, 2, 0);
	static const fspec basic[] = {
		{ TAG('n', 'u', 'k', 't'), M_GLOBAL, 3 }, { TAG('a', 'k', 'h', 'n'), M_GLOBAL, 3 }, { TAG('r', 'p', 'h', 'f'), M_RPHF, 3 },
		{ TAG('r', 'k', 'r', 'f'), M_GLOBAL, 3 }, { TAG('p', 'r', 'e', 'f'), M_PREF, 3 }, { TAG('b', 'l', 'w', 'f'), M_BLWF, 3 },
		{ TAG('a', 'b', 'v', 'f'), M_ABVF, 3 }, { TAG('h', 'a', 'l', 'f'), M_HALF, 3 }, { TAG('p', 's', 't', 'f'), M_PSTF, 3 },
		{ TAG('v', 'a', 't', 'u'), M_GLOBAL, 3 }, { TAG('c', 'j', 'c', 't'), M_GLOBAL, 3 } };
	for (int k = 0; k < (int)(sizeof basic / sizeof basic[0]); k++) stage(&basic[k], 1, 0);
	for (int i = 0; i < N;) {
		int e = i + 1;
		while (e < N && B[e].syl == B[i].syl) e++;
		int c = B[i].cat;
		if (c == C || c == RA || c == V || c == PH || c == DC || B[i].pos == P_RA_REPH || B[i].pos == P_PRE_M) indic_final(i, e);
		i = e;
	}
	static const fspec pres[] = {
		{ TAG('i', 'n', 'i', 't'), M_INIT, 3 }, { TAG('p', 'r', 'e', 's'), M_GLOBAL, 3 }, { TAG('a', 'b', 'v', 's'), M_GLOBAL, 3 },
		{ TAG('b', 'l', 'w', 's'), M_GLOBAL, 3 }, { TAG('p', 's', 't', 's'), M_GLOBAL, 3 }, { TAG('h', 'a', 'l', 'n'), M_GLOBAL, 3 },
		{ TAG('c', 'a', 'l', 't'), M_GLOBAL, 0 }, { TAG('c', 'l', 'i', 'g'), M_GLOBAL, 0 }, { TAG('l', 'i', 'g', 'a'), M_GLOBAL, 0 },
		{ TAG('r', 'c', 'l', 't'), M_GLOBAL, 0 } };
	stage(pres, (int)(sizeof pres / sizeof pres[0]), 0);
}

/* ================================================================== Arabic */

extern const uint32_t zl_ui_join_tab[];
extern const uint16_t zl_ui_join_n;
static int join_type(uint32_t cp)
{
	int lo = 0, hi = zl_ui_join_n - 1, r = 0;
	while (lo <= hi) { int m = (lo + hi) >> 1; if ((zl_ui_join_tab[m] >> 3) <= cp) { r = m; lo = m + 1; } else hi = m - 1; }
	return (int)(zl_ui_join_tab[r] & 7);
}
enum { JU, JR, JD, JC, JL, JT };

static void shape_arabic(void)
{
	/* joining forms: a letter joins the one before it if both sides can join */
	int prev = -1;
	for (int i = 0; i < N; i++) {
		int t = join_type(B[i].cp);
		B[i].mask = M_GLOBAL;
		if (t == JT) continue;
		bool joins = false;
		if (prev >= 0) {
			int tp = join_type(B[prev].cp);
			joins = (tp == JD || tp == JL || tp == JC) && (t == JD || t == JR || t == JC);
			if (joins) {
				if (B[prev].mask & M_ISOL) B[prev].mask = (B[prev].mask & ~M_ISOL) | M_INIT;
				else if (B[prev].mask & M_FINA) B[prev].mask = (B[prev].mask & ~M_FINA) | M_MEDI;
			}
		}
		if (t == JD || t == JR || t == JL) B[i].mask |= joins ? M_FINA : M_ISOL;
		prev = t == JU ? -1 : i;
	}
	for (int i = 0; i < N; i++) if (B[i].cp == 0x200D || B[i].cp == 0x0640) B[i].mask &= ~(M_ISOL | M_INIT | M_MEDI | M_FINA);
	static const fspec s1[] = { { TAG('c', 'c', 'm', 'p'), M_GLOBAL, 2 }, { TAG('l', 'o', 'c', 'l'), M_GLOBAL, 2 } };
	stage(s1, 2, 0);
	static const fspec forms[] = { { TAG('i', 's', 'o', 'l'), M_ISOL, 0 }, { TAG('f', 'i', 'n', 'a'), M_FINA, 0 },
		{ TAG('m', 'e', 'd', 'i'), M_MEDI, 0 }, { TAG('i', 'n', 'i', 't'), M_INIT, 0 } };
	for (int k = 0; k < 4; k++) stage(&forms[k], 1, 0);
	static const fspec rl[] = { { TAG('r', 'l', 'i', 'g'), M_GLOBAL, 2 } };
	stage(rl, 1, 0);
	static const fspec ca[] = { { TAG('r', 'c', 'l', 't'), M_GLOBAL, 2 }, { TAG('c', 'a', 'l', 't'), M_GLOBAL, 2 } };
	stage(ca, 2, 0);
	static const fspec last[] = { { TAG('m', 's', 'e', 't'), M_GLOBAL, 0 }, { TAG('l', 'i', 'g', 'a'), M_GLOBAL, 0 }, { TAG('c', 'l', 'i', 'g'), M_GLOBAL, 0 } };
	stage(last, 3, 0);
}

/* ================================================================== Sinhala, Tibetan, Burmese, Khmer */

/* the part of a syllable that a character is. K_B: starts a syllable */
enum { K_X, K_B, K_RA, K_H, K_PRE, K_ABV, K_BLW, K_PST, K_MR, K_AS, K_AN, K_VS, K_ROB, K_XG, K_YG, K_SUB, K_J };

static uint8_t use_class(uint32_t c)
{
	if (c == 0x200C || c == 0x200D) return K_J;
	if (c == 0x25CC) return K_B;
	if (c >= 0x0D80 && c <= 0x0DFF) {                         /* Sinhala */
		if (c == 0x0DBB) return K_RA;
		if (c >= 0x0D85 && c <= 0x0DC6) return K_B;
		if (c == 0x0DCA) return K_H;
		if (c == 0x0DD9 || c == 0x0DDB) return K_PRE;
		if (c == 0x0D81 || c == 0x0DD2 || c == 0x0DD3) return K_ABV;
		if (c == 0x0DD4 || c == 0x0DD6) return K_BLW;
		if (c == 0x0D82 || c == 0x0D83 || (c >= 0x0DCF && c <= 0x0DDF) || c == 0x0DF2 || c == 0x0DF3) return K_PST;
		return K_X;
	}
	if (c >= 0x0F00 && c <= 0x0FFF) {                         /* Tibetan */
		if ((c >= 0x0F40 && c <= 0x0F6C) || (c >= 0x0F88 && c <= 0x0F8C) || (c >= 0x0F20 && c <= 0x0F33)) return K_B;
		if ((c >= 0x0F8D && c <= 0x0FBC)) return K_SUB;
		if (c == 0x0F3F) return K_PRE;
		if (c == 0x0F71 || c == 0x0F74 || c == 0x0F75 || c == 0x0F84 || c == 0x0F18 || c == 0x0F19 || c == 0x0F35 || c == 0x0F37 || c == 0x0FC6) return K_BLW;
		if ((c >= 0x0F72 && c <= 0x0F87) || c == 0x0F39 || c == 0x0F3E) return c == 0x0F85 ? K_X : K_ABV;
		return K_X;
	}
	if ((c >= 0x1000 && c <= 0x109F) || (c >= 0xAA60 && c <= 0xAA7F) || (c >= 0xA9E0 && c <= 0xA9FE)) {   /* Burmese and its neighbours */
		switch (c) {
		case 0x1004: case 0x101B: case 0x105A: return K_RA;
		case 0x1039: return K_H;
		case 0x103A: return K_AS;
		case 0x103C: return K_MR;
		case 0x1031: case 0x1084: return K_PRE;
		case 0x1032: case 0x1036: return K_AN;
		case 0x102D: case 0x102E: case 0x1033: case 0x1034: case 0x1035: case 0x1071: case 0x1072: case 0x1073: case 0x1074: case 0x1085: case 0x1086: case 0x109D: case 0xA9E5: return K_ABV;
		case 0x102F: case 0x1030: case 0x1058: case 0x1059: return K_BLW;
		case 0x104A: case 0x104B: case 0x104C: case 0x104D: case 0x104F: case 0x109E: case 0x109F: case 0xAA77: case 0xAA78: case 0xAA79: case 0xA9E6: case 0xAA70: return K_X;
		default: break;
		}
		if ((c >= 0x102B && c <= 0x103E) || (c >= 0x1056 && c <= 0x1059) || (c >= 0x105E && c <= 0x1060) || (c >= 0x1062 && c <= 0x1064) || (c >= 0x1067 && c <= 0x106D) ||
		    (c >= 0x1082 && c <= 0x108D) || c == 0x108F || (c >= 0x109A && c <= 0x109D) || (c >= 0xAA7B && c <= 0xAA7D)) return K_PST;
		return K_B;
	}
	if (c >= 0xFE00 && c <= 0xFE0F) return K_VS;
	if (c >= 0x1780 && c <= 0x17FF) {                         /* Khmer */
		if (c == 0x179A) return K_RA;
		if (c <= 0x17B3) return K_B;
		if (c == 0x17D2) return K_H;
		if (c >= 0x17C1 && c <= 0x17C3) return K_PRE;
		if ((c >= 0x17B7 && c <= 0x17BA) || c == 0x17BE) return K_ABV;
		if (c >= 0x17BB && c <= 0x17BD) return K_BLW;
		if (c == 0x17B6 || c == 0x17BF || c == 0x17C0 || c == 0x17C4 || c == 0x17C5) return K_PST;
		if (c == 0x17C9 || c == 0x17CA || c == 0x17CC) return K_ROB;
		if (c == 0x17C6 || c == 0x17CB || (c >= 0x17CD && c <= 0x17D1)) return K_XG;
		if (c == 0x17C7 || c == 0x17C8 || c == 0x17D3 || c == 0x17DD) return K_YG;
	}
	return K_X;
}

static void move_gi(int from, int to)
{
	gi t = B[from];
	if (from > to) memmove(&B[to + 1], &B[to], (size_t)(from - to) * sizeof B[0]);
	else memmove(&B[from], &B[from + 1], (size_t)(to - from) * sizeof B[0]);
	B[to] = t;
}
static bool is_base(int k) { return k == K_B || k == K_RA; }

/* letters that are two (o = e + aa): both parts, so that the left one can move */
static void split_vowels(const zl_ui_font *f)
{
	static const uint16_t T[][3] = {
		{ 0x0DDA, 0x0DD9, 0x0DCA }, { 0x0DDC, 0x0DD9, 0x0DCF }, { 0x0DDD, 0x0DDC, 0x0DCA }, { 0x0DDE, 0x0DD9, 0x0DDF },
		{ 0x17BE, 0x17C1, 0x17BE }, { 0x17BF, 0x17C1, 0x17BF }, { 0x17C0, 0x17C1, 0x17C0 }, { 0x17C4, 0x17C1, 0x17C4 }, { 0x17C5, 0x17C1, 0x17C5 },
		{ 0x0F43, 0x0F42, 0x0FB7 }, { 0x0F4D, 0x0F4C, 0x0FB7 }, { 0x0F52, 0x0F51, 0x0FB7 }, { 0x0F57, 0x0F56, 0x0FB7 }, { 0x0F5C, 0x0F5B, 0x0FB7 }, { 0x0F69, 0x0F40, 0x0FB5 },
		{ 0x0F73, 0x0F71, 0x0F72 }, { 0x0F75, 0x0F71, 0x0F74 }, { 0x0F76, 0x0FB2, 0x0F80 }, { 0x0F78, 0x0FB3, 0x0F80 }, { 0x0F81, 0x0F71, 0x0F80 },
		{ 0x0F93, 0x0F92, 0x0FB7 }, { 0x0F9D, 0x0F9C, 0x0FB7 }, { 0x0FA2, 0x0FA1, 0x0FB7 }, { 0x0FA7, 0x0FA6, 0x0FB7 }, { 0x0FAC, 0x0FAB, 0x0FB7 }, { 0x0FB9, 0x0F90, 0x0FB5 },
	};
	for (int i = 0; i < N; i++)
		for (unsigned k = 0; k < sizeof T / sizeof T[0]; k++) {
			if (B[i].cp != T[k][0]) continue;
			int a = glyph_of(f, T[k][1]), b = glyph_of(f, T[k][2]);
			if ((a < 0 && T[k][1] != 0x0DDC) || b < 0 || N >= NMAX + 31) break;
			buf_insert(i + 1, 1); B[i + 1] = B[i];
			B[i].cp = T[k][1]; B[i].g = (uint16_t)(a < 0 ? 0 : a); B[i + 1].cp = T[k][2]; B[i + 1].g = (uint16_t)b;
			if (T[k][1] == 0x0DDC) i--; else i++;            /* the first part of 0DDD splits again */
			break;
		}
}

/* where the syllable that starts at i ends; a sign with no letter gets a dotted circle */
static int use_syllable(const zl_ui_font *f, int i)
{
	int k = B[i].cat;
	if (k == K_X || k == K_J) return i + 1;
	if (!is_base(k)) {
		int g = glyph_of(f, 0x25CC);
		if (g < 0 || N >= NMAX + 31) return i + 1;
		buf_insert(i, 1); B[i] = B[i + 1];
		B[i].cp = 0x25CC; B[i].g = (uint16_t)g; B[i].cat = K_B; B[i].flags = 0;
	}
	int j = i + 1;
	if (SCR == ZL_UI_SCRIPT_MYMR && B[i].cat == K_RA && j + 2 < N && B[j].cat == K_AS && B[j + 1].cat == K_H && is_base(B[j + 2].cat)) j += 3;   /* kinzi */
	while (j < N && B[j].cat != K_X) {
		if (is_base(B[j].cat)) {                 /* only after a halant (Sinhala: a joiner may stand between) */
			int p = j - 1;
			while (p > i && B[p].cat == K_J) p--;
			if (B[p].cat != K_H) break;
		}
		j++;
	}
	return j;
}

static void khmer_order(int s, int e)
{
	bool ro = false;
	int n = 0;
	for (int i = s + 1; i < e; i++) B[i].mask |= M_BLWF | M_ABVF | M_PSTF;
	for (int i = s + 1; i < e; i++) {
		if (B[i].cat == K_H && !ro && n <= 2 && i + 1 < e) {      /* a coeng ro stands left of the letter */
			n++;
			if (B[i + 1].cat == K_RA) {
				B[i].mask |= M_PREF; B[i + 1].mask |= M_PREF;
				move_gi(i, s); move_gi(i + 1, s + 1);
				ro = true;
			}
		} else if (B[i].cat == K_PRE) move_gi(i, s);
	}
}

static void myanmar_order(int s, int e)
{
	bool kinzi = s + 3 <= e && B[s].cat == K_RA && B[s + 1].cat == K_AS && B[s + 2].cat == K_H;
	int limit = kinzi ? s + 3 : s, base = limit, i = s, pos = P_AFTER_MAIN;
	for (int q = limit; q < e; q++) if (is_base(B[q].cat)) { base = q; break; }
	for (; i < limit; i++) B[i].pos = P_AFTER_MAIN;
	for (; i < base; i++) B[i].pos = P_PRE_C;
	if (i < e) B[i++].pos = P_BASE_C;
	for (; i < e; i++) {
		int k = B[i].cat;
		if (k == K_MR) { B[i].pos = P_PRE_C; continue; }
		if (k == K_PRE) { B[i].pos = P_PRE_M; continue; }
		if (k == K_VS) { B[i].pos = B[i - 1].pos; continue; }
		if (pos == P_AFTER_MAIN && k == K_BLW) { B[i].pos = (uint8_t)(pos = P_BELOW_C); continue; }
		if (pos == P_BELOW_C && k == K_AN) { B[i].pos = P_BEFORE_SUB; continue; }
		if (pos == P_BELOW_C && k == K_BLW) { B[i].pos = (uint8_t)pos; continue; }
		if (pos == P_BELOW_C) pos = P_AFTER_SUB;
		B[i].pos = (uint8_t)pos;
	}
	for (int a = s + 1; a < e; a++)
		for (int b = a; b > s && B[b - 1].pos > B[b].pos; b--) { gi t = B[b]; B[b] = B[b - 1]; B[b - 1] = t; }
}

/* Sinhala, Tibetan: the ra sign goes behind the letter, left vowels to the front (after a halant that shows) */
static void use_order(int s, int e, bool reph)
{
	if (reph && e - s > 1)
		for (int i = s + 1; i < e; i++) {
			int k = B[i].cat;
			bool post = (k == K_PRE || k == K_ABV || k == K_BLW || k == K_PST || k == K_H) && !(k == K_H && B[i].flags & GF_LIGATED);
			if (post || i == e - 1) { move_gi(s, post ? i - 1 : i); break; }
		}
	int j = s;
	for (int i = s; i < e; i++) {
		if (B[i].cat == K_H && !(B[i].flags & GF_LIGATED)) j = i + 1;
		else if (B[i].cat == K_PRE && !B[i].lig_comp && j < i) move_gi(i, j);
	}
}

static void shape_cluster(const zl_ui_font *f)
{
	SCR = O->script & 0x3F;
	split_vowels(f);
	for (int i = 0; i < N; i++) { B[i].mask = M_GLOBAL; B[i].cat = use_class(B[i].cp); }
	uint8_t syl = 0;
	for (int i = 0; i < N;) {
		int e = use_syllable(f, i);
		syl = (uint8_t)(syl % 250 + 1);
		for (int k = i; k < e; k++) B[k].syl = syl;
		if (SCR == ZL_UI_SCRIPT_KHMR) khmer_order(i, e);
		else if (SCR == ZL_UI_SCRIPT_SINH) for (int k = i; k < e && k < i + 3; k++) B[k].mask |= M_RPHF;
		i = e;
	}
	static const fspec pre[] = { { TAG('l', 'o', 'c', 'l'), M_GLOBAL, 1 }, { TAG('c', 'c', 'm', 'p'), M_GLOBAL, 1 }, { TAG('a', 'k', 'h', 'n'), M_GLOBAL, 3 } };
	stage(pre, 3, 0);
	if (SCR == ZL_UI_SCRIPT_MYMR) for (int i = 0; i < N;) {
		int e = i + 1;
		while (e < N && B[e].syl == B[i].syl) e++;
		if (is_base(B[i].cat)) myanmar_order(i, e);
		i = e;
	}
	static const fspec basic[] = { { TAG('r', 'p', 'h', 'f'), M_GLOBAL, 3 }, { TAG('p', 'r', 'e', 'f'), M_GLOBAL, 3 }, { TAG('b', 'l', 'w', 'f'), M_GLOBAL, 3 }, { TAG('p', 's', 't', 'f'), M_GLOBAL, 3 } },
	km[] = { { TAG('p', 'r', 'e', 'f'), M_PREF, 3 }, { TAG('b', 'l', 'w', 'f'), M_BLWF, 3 }, { TAG('a', 'b', 'v', 'f'), M_ABVF, 3 }, { TAG('p', 's', 't', 'f'), M_PSTF, 3 } },
	rphf[] = { { TAG('r', 'p', 'h', 'f'), M_RPHF, 3 } },
	form[] = { { TAG('r', 'k', 'r', 'f'), M_GLOBAL, 3 }, { TAG('a', 'b', 'v', 'f'), M_GLOBAL, 3 }, { TAG('b', 'l', 'w', 'f'), M_GLOBAL, 3 }, { TAG('h', 'a', 'l', 'f'), M_GLOBAL, 3 },
		{ TAG('p', 's', 't', 'f'), M_GLOBAL, 3 }, { TAG('v', 'a', 't', 'u'), M_GLOBAL, 3 }, { TAG('c', 'j', 'c', 't'), M_GLOBAL, 3 } };
	if (SCR == ZL_UI_SCRIPT_MYMR) for (int k = 0; k < 4; k++) stage(&basic[k], 1, 0);
	else if (SCR == ZL_UI_SCRIPT_KHMR) stage(km, 4, 0);
	else {
		static bool reph[NMAX + 32];             /* which syllables got the ra sign */
		stage(rphf, 1, 0);
		memset(reph, 0, sizeof reph);
		if (find_feature(TAG('r', 'p', 'h', 'f'), 0)) for (int i = 0; i < N; i++) if ((!i || B[i - 1].syl != B[i].syl) && B[i].cat == K_RA && B[i].flags & GF_LIGATED) reph[B[i].syl] = true;
		stage(form, 7, 0);
		for (int i = 0; i < N;) {
			int e = i + 1;
			while (e < N && B[e].syl == B[i].syl) e++;
			if (B[i].cat != K_X && B[i].cat != K_J) use_order(i, e, reph[B[i].syl]);
			i = e;
		}
	}
	static const fspec pres[] = {
		{ TAG('p', 'r', 'e', 's'), M_GLOBAL, 2 }, { TAG('a', 'b', 'v', 's'), M_GLOBAL, 2 }, { TAG('b', 'l', 'w', 's'), M_GLOBAL, 2 }, { TAG('h', 'a', 'l', 'n'), M_GLOBAL, 2 }, { TAG('p', 's', 't', 's'), M_GLOBAL, 2 },
		{ TAG('c', 'a', 'l', 't'), M_GLOBAL, 0 }, { TAG('c', 'l', 'i', 'g'), M_GLOBAL, 0 }, { TAG('l', 'i', 'g', 'a'), M_GLOBAL, 0 }, { TAG('r', 'l', 'i', 'g'), M_GLOBAL, 0 }, { TAG('r', 'c', 'l', 't'), M_GLOBAL, 0 } };
	stage(pres, (int)(sizeof pres / sizeof pres[0]), 0);
}

/* ================================================================== other scripts */

static void shape_default(void)
{
	for (int i = 0; i < N; i++) B[i].mask = M_GLOBAL;
	if (O->script == ZL_UI_SCRIPT_THAI || O->script == ZL_UI_SCRIPT_LAO)            /* SARA AM = NIKHAHIT + SARA AA; NIKHAHIT goes before the tone marks */
		for (int i = 0; i < N; i++) {
			uint32_t up = B[i].cp & 0x80;                      /* Lao: the same places, 0x80 higher */
			if ((B[i].cp & ~0x80u) != 0x0E33 || N >= NMAX + 31) continue;
			int gn = glyph_of(cur_font, 0x0E4D + up), ga = glyph_of(cur_font, 0x0E32 + up);
			if (gn < 0 || ga < 0) continue;
			buf_insert(i + 1, 1);
			B[i + 1] = B[i];
			B[i].cp = 0x0E4D + up; B[i].g = (uint16_t)gn; B[i + 1].cp = 0x0E32 + up; B[i + 1].g = (uint16_t)ga;
			int j = i;
			for (uint32_t q; j > 0 && (q = B[j - 1].cp - up, q == 0x0E31 || q == 0x0E3B || (q >= 0x0E34 && q <= 0x0E37) || (q >= 0x0E47 && q <= 0x0E4E)); j--) {}
			if (j < i) { gi t = B[i]; memmove(&B[j + 1], &B[j], (size_t)(i - j) * sizeof B[0]); B[j] = t; }
			i++;
		}
	static const fspec s1[] = { { TAG('c', 'c', 'm', 'p'), M_GLOBAL, 0 }, { TAG('l', 'o', 'c', 'l'), M_GLOBAL, 0 } };
	stage(s1, 2, 0);
	static const fspec s2[] = { { TAG('r', 'l', 'i', 'g'), M_GLOBAL, 0 }, { TAG('c', 'a', 'l', 't'), M_GLOBAL, 0 },
		{ TAG('c', 'l', 'i', 'g'), M_GLOBAL, 0 }, { TAG('l', 'i', 'g', 'a'), M_GLOBAL, 0 }, { TAG('r', 'c', 'l', 't'), M_GLOBAL, 0 } };
	stage(s2, 5, 0);
}

/* ================================================================== shaping one run */

/* Canonical order of marks (Unicode), with the changed classes for Hebrew, Arabic and
 * Thai that make the order match what the fonts expect. */
extern const uint32_t zl_ui_ccc_tab[];
extern const uint16_t zl_ui_ccc_n;
static int ccc(uint32_t cp)
{
	int lo = 0, hi = zl_ui_ccc_n - 1, r = 0;
	while (lo <= hi) { int m = (lo + hi) >> 1; if ((zl_ui_ccc_tab[m] >> 8) <= cp) { r = m; lo = m + 1; } else hi = m - 1; }
	int c = (int)(zl_ui_ccc_tab[r] & 255);
	static const uint8_t heb_ar[36 - 10] = { 22, 15, 16, 17, 23, 18, 19, 20, 21, 14, 24, 12, 25, 13, 10, 11, 26,  /* 10..26 */
	                                         28, 29, 30, 31, 32, 33, 27, 34, 35 };                           /* 27..35 */
	if (c >= 10 && c <= 35) return heb_ar[c - 10];
	if (c == 84 || c == 91) return 0;      /* Telugu length marks */
	if (c == 103) return 3;                /* Thai */
	if (c == 130) return 132;
	if (c == 132) return 131;
	return c;
}
static void reorder_marks(uint32_t *cp, uint16_t *cl, int n)
{
	for (int i = 1; i < n; i++) {
		int c = ccc(cp[i]);
		if (!c) continue;
		for (int j = i; j > 0; j--) {
			int p = ccc(cp[j - 1]);
			if (!p || p <= c) break;
			uint32_t t = cp[j]; cp[j] = cp[j - 1]; cp[j - 1] = t;
			uint16_t u = cl[j]; cl[j] = cl[j - 1]; cl[j - 1] = u;
		}
	}
}

/* Shape cps[0..n) in font f (with rules). Output glyphs in logical order with positions in
 * 1/64 px relative to the run start, x growing to the right in visual order. */
typedef struct { uint16_t g; int32_t x, y; uint16_t cl; } sg;

static void cursive_prop(int i, int depth)
{
	if (B[i].att_t != 2 || depth > 64) return;
	int j = i + B[i].att;
	B[i].att_t = 0; B[i].att = 0;
	if (j < 0 || j >= N) return;
	cursive_prop(j, depth + 1);
	B[i].yo += B[j].yo;
}

static int shape_run(const zl_ui_font *f, const uint32_t *cps, const uint16_t *cls, int n, bool rtl, sg *out, int max, int32_t *width)
{
	O = f->otl;
	cur_font = f;
	RUN_RTL = rtl;
	N = 0;
	next_lig = 0;
	static uint32_t c2[NMAX];
	static uint16_t l2[NMAX];
	if (n > NMAX) n = NMAX;
	memcpy(c2, cps, (size_t)n * 4); memcpy(l2, cls, (size_t)n * 2);
	reorder_marks(c2, l2, n);
	cps = c2; cls = l2;
	for (int i = 0; i < n && N < NMAX; i++) {
		int g = glyph_of(f, cps[i]);
		if (g < 0) g = glyph_of(f, 0x25CC);
		gi *b = &B[N++];
		memset(b, 0, sizeof *b);
		b->cp = cps[i]; b->g = (uint16_t)(g < 0 ? 0 : g); b->cl = cls[i];
		if (cps[i] == 0x200D) b->flags |= GF_ZWJ;
		if (cps[i] == 0x200C) b->flags |= GF_ZWNJ;
	}
	TRACE_BUF();
	int s = O->script & 0x3F;
	if (s >= ZL_UI_SCRIPT_DEVA && s <= ZL_UI_SCRIPT_MLYM) shape_indic(f);
	else if (s == ZL_UI_SCRIPT_ARAB) shape_arabic();
	else if (s >= ZL_UI_SCRIPT_SINH && s <= ZL_UI_SCRIPT_TIBT) shape_cluster(f);
	else shape_default();
	/* positions */
	for (int i = 0; i < N; i++) { B[i].xa = B[i].g < O->nglyph ? (int32_t)D[O->adv + B[i].g] : 0; B[i].xo = B[i].yo = B[i].ax = B[i].ay = 0; B[i].att = 0; B[i].att_t = 0; }
	static const fspec gp[] = { { TAG('a', 'b', 'v', 'm'), M_GLOBAL, 0 }, { TAG('b', 'l', 'w', 'm'), M_GLOBAL, 0 },
		{ TAG('d', 'i', 's', 't'), M_GLOBAL, 0 }, { TAG('k', 'e', 'r', 'n'), M_GLOBAL, 0 }, { TAG('m', 'a', 'r', 'k'), M_GLOBAL, 0 },
		{ TAG('m', 'k', 'm', 'k'), M_GLOBAL, 0 }, { TAG('c', 'u', 'r', 's'), M_GLOBAL, 0 } };
	bool indic = s >= ZL_UI_SCRIPT_DEVA && s <= ZL_UI_SCRIPT_MLYM;
	bool early = s == ZL_UI_SCRIPT_SINH || s == ZL_UI_SCRIPT_MYMR || s == ZL_UI_SCRIPT_TIBT;
	if (early) for (int i = 0; i < N; i++) if (is_mark_g(B[i].g)) B[i].xa = 0;
	stage(gp, 7, 1);
	if (!indic && !early && s != ZL_UI_SCRIPT_KHMR) for (int i = 0; i < N; i++) if (is_mark_g(B[i].g)) B[i].xa = 0;     /* marks take no room */
	/* joiners take no room and are not drawn */
	for (int i = 0; i < N; i++) if (B[i].flags & (GF_ZWJ | GF_ZWNJ) && !(B[i].flags & GF_LIGATED)) B[i].xa = 0;
	/* cursive chains: each glyph takes the height of the glyph it hangs on */
	for (int i = 0; i < N; i++) cursive_prop(i, 0);
	int32_t tot = 0;
	for (int i = 0; i < N; i++) tot += B[i].xa;
	/* origin of each glyph, font units, visual x */
	static int32_t X[NMAX + 32], Y[NMAX + 32];
	int32_t pen = 0;
	for (int i = 0; i < N; i++) {
		X[i] = rtl ? tot - pen - B[i].xa : pen;
		Y[i] = 0;
		pen += B[i].xa;
	}
	for (int i = 0; i < N; i++) {
		if (B[i].att_t) {
			int j = i + B[i].att;
			X[i] = X[j] + B[i].ax; Y[i] = Y[j] + B[i].ay;
		}
		X[i] += B[i].xo; Y[i] += B[i].yo;
	}
	int px = O->px, up = O->upem, k = 0;
	for (int i = 0; i < N && k < max; i++) {
		if (B[i].flags & (GF_ZWJ | GF_ZWNJ) && !(B[i].flags & GF_LIGATED)) continue;
		out[k].g = B[i].g; out[k].cl = B[i].cl;
		out[k].x = (int32_t)(((int64_t)X[i] * px * 64 + (X[i] >= 0 ? up / 2 : -up / 2)) / up);
		out[k].y = (int32_t)(((int64_t)Y[i] * px * 64 + (Y[i] >= 0 ? up / 2 : -up / 2)) / up);
		k++;
	}
	*width = (int32_t)(((int64_t)tot * px * 64 + up / 2) / up);
	return k;
}

/* ================================================================== bidi (Unicode UBA, the common rules) */

extern const uint32_t zl_ui_bidi_tab[], zl_ui_mirror_tab[];
extern const uint16_t zl_ui_bidi_n, zl_ui_mirror_n;
enum { BL, BR, BAL, BEN, BES, BET, BAN, BCS, BNSM, BBN, BB, BS, BWS, BON, BLRE, BLRO, BRLE, BRLO, BPDF, BLRI, BRLI, BFSI, BPDI };

static int bidi_class(uint32_t cp)
{
	int lo = 0, hi = zl_ui_bidi_n - 1, r = 0;
	while (lo <= hi) { int m = (lo + hi) >> 1; if ((zl_ui_bidi_tab[m] >> 5) <= cp) { r = m; lo = m + 1; } else hi = m - 1; }
	return (int)(zl_ui_bidi_tab[r] & 31);
}
static uint32_t mirror(uint32_t cp)
{
	int lo = 0, hi = zl_ui_mirror_n - 1;
	while (lo <= hi) { int m = (lo + hi) >> 1; uint32_t c = zl_ui_mirror_tab[2 * m]; if (c == cp) return zl_ui_mirror_tab[2 * m + 1]; if (c < cp) lo = m + 1; else hi = m - 1; }
	return cp;
}

/* levels for cps[0..n); returns the paragraph level (0 LTR, 1 RTL) */
static int bidi_levels(const uint32_t *cp, int n, uint8_t *lv)
{
	static uint8_t t[NMAX];
	int para = 0;
	for (int i = 0; i < n; i++) {
		int c = bidi_class(cp[i]);
		if (c >= BLRE && c <= BPDI) c = (c >= BLRI) ? BON : BBN;   /* explicit controls: not supported, ignored */
		t[i] = (uint8_t)c;
	}
	for (int i = 0; i < n; i++) if (t[i] == BL || t[i] == BR || t[i] == BAL) { para = t[i] == BL ? 0 : 1; break; }
	int sos = para ? BR : BL;
	/* W1-W7 */
	int prev = sos;
	for (int i = 0; i < n; i++) { if (t[i] == BNSM) t[i] = (uint8_t)prev; else if (t[i] != BBN) prev = t[i]; }
	int strong = sos;
	for (int i = 0; i < n; i++) {
		if (t[i] == BL || t[i] == BR || t[i] == BAL) strong = t[i];
		else if (t[i] == BEN && strong == BAL) t[i] = BAN;
	}
	for (int i = 0; i < n; i++) if (t[i] == BAL) t[i] = BR;
	for (int i = 1; i + 1 < n; i++) {
		if (t[i] == BES && t[i - 1] == BEN && t[i + 1] == BEN) t[i] = BEN;
		else if (t[i] == BCS && t[i - 1] == BEN && t[i + 1] == BEN) t[i] = BEN;
		else if (t[i] == BCS && t[i - 1] == BAN && t[i + 1] == BAN) t[i] = BAN;
	}
	for (int i = 0; i < n; i++)
		if (t[i] == BET) {
			int j = i;
			while (j < n && t[j] == BET) j++;
			bool en = (i > 0 && t[i - 1] == BEN) || (j < n && t[j] == BEN);
			for (int k = i; k < j; k++) t[k] = en ? BEN : BON;
			i = j - 1;
		}
	for (int i = 0; i < n; i++) if (t[i] == BES || t[i] == BET || t[i] == BCS) t[i] = BON;
	strong = sos;
	for (int i = 0; i < n; i++) {
		if (t[i] == BL || t[i] == BR) strong = t[i];
		else if (t[i] == BEN && strong == BL) t[i] = BL;
	}
	/* N1-N2 */
	for (int i = 0; i < n; i++) {
		if (!(t[i] == BB || t[i] == BS || t[i] == BWS || t[i] == BON || t[i] == BBN)) continue;
		int j = i;
		while (j < n && (t[j] == BB || t[j] == BS || t[j] == BWS || t[j] == BON || t[j] == BBN)) j++;
		int a = i > 0 ? t[i - 1] : sos, b = j < n ? t[j] : sos;
		if (a == BEN || a == BAN) a = BR;
		if (b == BEN || b == BAN) b = BR;
		int r = a == b ? a : (para ? BR : BL);
		for (int k = i; k < j; k++) t[k] = (uint8_t)r;
		i = j - 1;
	}
	/* I1-I2 */
	for (int i = 0; i < n; i++) {
		int l = para;
		if (!(l & 1)) { if (t[i] == BR) l += 1; else if (t[i] == BAN || t[i] == BEN) l += 2; }
		else if (t[i] == BL || t[i] == BEN || t[i] == BAN) l += 1;
		lv[i] = (uint8_t)l;
	}
	/* L1: trailing white space back to the paragraph level */
	for (int i = n - 1; i >= 0; i--) { int c = bidi_class(cp[i]); if (c == BWS || c == BS || c == BBN) lv[i] = (uint8_t)para; else break; }
	return para;
}

/* ================================================================== a whole line */

static const zl_ui_font *pick(const zl_ui_font *f, uint32_t cp, int *idx);

static int layout(const char *s, int nbytes, const zl_ui_font *f, zl_ui_pg *out, int max, int32_t *width64, bool *rtl)
{
	static uint32_t cp[NMAX];
	static uint16_t cl[NMAX];
	static const zl_ui_font *fo[NMAX];
	static uint8_t lv[NMAX];
	int n = 0;
	const char *p = s, *e = s + nbytes;
	while (p < e && *p && n < NMAX) { cl[n] = (uint16_t)(p - s); cp[n] = zl_ui_utf8_next(&p); if (cp[n] == '\n') break; n++; }
	bool any_rtl = false;
	for (int i = 0; i < n; i++) {
		int idx;
		fo[i] = pick(f, cp[i], &idx);
		/* marks, joiners and the dotted circle stay with the font of the character before */
		if (i > 0 && fo[i - 1] && fo[i - 1]->otl && fo[i] != fo[i - 1]) {
			int c = bidi_class(cp[i]);
			if (c == BNSM || c == BBN || cp[i] == 0x200C || cp[i] == 0x200D || cp[i] == 0x25CC || !fo[i]) {
				const zl_ui_font *pf = fo[i - 1];
				int lo = 0, hi = pf->count - 1;
				while (lo <= hi) { int m = (lo + hi) >> 1; if (pf->cp[m] == cp[i]) { fo[i] = pf; break; } if (pf->cp[m] < cp[i]) lo = m + 1; else hi = m - 1; }
			}
		}
		int c = bidi_class(cp[i]);
		if (c == BR || c == BAL) any_rtl = true;
	}
	int para = 0;
	if (any_rtl) para = bidi_levels(cp, n, lv);
	else memset(lv, 0, (size_t)n);
	*rtl = para == 1;
	/* runs in logical order */
	typedef struct { int a, b; uint8_t lv; } run;
	static run R[NMAX];
	int nr = 0;
	for (int i = 0; i < n;) {
		int j = i + 1;
		while (j < n && lv[j] == lv[i] && fo[j] == fo[i] && fo[i] && fo[i]->otl) j++;
		R[nr].a = i; R[nr].b = j; R[nr].lv = lv[i]; nr++;
		i = j;
	}
	/* visual order of runs (L2) */
	static int order[NMAX];
	for (int k = 0; k < nr; k++) order[k] = k;
	int maxl = 0, minodd = 255;
	for (int k = 0; k < nr; k++) { if (R[k].lv > maxl) maxl = R[k].lv; if ((R[k].lv & 1) && R[k].lv < minodd) minodd = R[k].lv; }
	for (int l = maxl; l >= minodd && l > 0; l--)
		for (int k = 0; k < nr;) {
			if (R[order[k]].lv < l) { k++; continue; }
			int j = k;
			while (j < nr && R[order[j]].lv >= l) j++;
			for (int a = k, b = j - 1; a < b; a++, b--) { int t = order[a]; order[a] = order[b]; order[b] = t; }
			k = j;
		}
	int32_t x = 0;
	int k = 0;
	static sg tmp[NMAX + 32];
	for (int q = 0; q < nr; q++) {
		run *r = &R[order[q]];
		bool odd = r->lv & 1;
		const zl_ui_font *rf = fo[r->a];
		if (rf && rf->otl) {
			int32_t w;
			int m = shape_run(rf, cp + r->a, cl + r->a, r->b - r->a, odd, tmp, NMAX + 32, &w);
			for (int i = 0; i < m && k < max; i++) {
				out[k].f = rf; out[k].g = tmp[i].g; out[k].x = x + tmp[i].x; out[k].y = tmp[i].y; out[k].cl = tmp[i].cl; k++;
			}
			x += w;
			continue;
		}
		for (int i0 = 0; i0 < r->b - r->a && k < max; i0++) {
			int i = odd ? r->b - 1 - i0 : r->a + i0;
			uint32_t c = odd ? mirror(cp[i]) : cp[i];
			int idx;
			const zl_ui_font *gf = pick(f, c, &idx);
			if (!gf) gf = pick(f, '?', &idx);
			if (!gf) continue;
			out[k].f = gf; out[k].g = (uint16_t)idx; out[k].x = x; out[k].y = 0; out[k].cl = cl[i];
			x += gf->gl[idx].adv * 64;
			k++;
		}
	}
	*width64 = x;
	return k;
}

/* ================================================================== fonts */

static const zl_ui_font *pick(const zl_ui_font *f, uint32_t cp, int *idx) { return zl_ui_font_for(f, cp, idx); }

int zl_ui_font_add(const zl_ui_font *f)
{
	for (int i = 0; i < zl_ui_nxfont; i++) if (zl_ui_xfont[i] == f) return 0;
	if (zl_ui_nxfont >= ZL_UI_MAX_FONTS) return -1;
	zl_ui_xfont[zl_ui_nxfont++] = f;
	zl_ui_layout_fn = layout;
	if (zl_ui_screen()) zl_ui_invalidate_area(&zl_ui_screen()->a);
	return 0;
}

void zl_ui_font_clear(void) { zl_ui_nxfont = 0; zl_ui_layout_fn = NULL; }
