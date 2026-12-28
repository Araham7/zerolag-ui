/* zl_ui_theme.c: light and dark themes that size themselves to the screen. */
#include "zl_ui_int.h"

static int abs_diff(int a, int b) { return a > b ? a - b : b - a; }

/* Fonts that were left out in zl_ui_conf.h fall back to the nearest one. */
static const zl_ui_font *pick(int px)
{
	const zl_ui_font *list[] = {
#if ZL_UI_FONT_12
		&zl_ui_font_12,
#endif
#if ZL_UI_FONT_14
		&zl_ui_font_14,
#endif
#if ZL_UI_FONT_16
		&zl_ui_font_16,
#endif
#if ZL_UI_FONT_20
		&zl_ui_font_20,
#endif
#if ZL_UI_FONT_28
		&zl_ui_font_28,
#endif
#if ZL_UI_FONT_40
		&zl_ui_font_40,
#endif
	};
	static const int sz[] = {
#if ZL_UI_FONT_12
		12,
#endif
#if ZL_UI_FONT_14
		14,
#endif
#if ZL_UI_FONT_16
		16,
#endif
#if ZL_UI_FONT_20
		20,
#endif
#if ZL_UI_FONT_28
		28,
#endif
#if ZL_UI_FONT_40
		40,
#endif
	};
	int n = (int)(sizeof sz / sizeof sz[0]), best = 0;
	for (int i = 0; i < n; i++)
		if (abs_diff(sz[i], px) < abs_diff(sz[best], px)) best = i;
	return list[best];
}

void zl_ui_theme_auto(zl_ui_theme *t, zl_coord sw, zl_coord sh, bool dark)
{
	int m = ZMIN(sw, sh);
	/* 3 size classes: small MCU screens (<= 240), medium (<= 480), big (phones, tablets) */
	int k = m <= 240 ? 0 : m <= 480 ? 1 : 2;
	static const uint8_t pad[] = { 6, 12, 16 }, gap[] = { 6, 10, 14 }, rad[] = { 6, 10, 14 };
	static const int fs[3][5] = { { 12, 14, 16, 20, 28 }, { 14, 16, 20, 28, 40 }, { 16, 20, 28, 28, 40 } };
	t->pad = pad[k]; t->gap = gap[k]; t->radius = rad[k];
	t->border_w = k ? 2 : 1;
	t->shadow_size = (uint8_t)(k ? 12 : 6);
	t->touch = (zl_coord)(k == 0 ? 28 : k == 1 ? 40 : 48);
	t->small = pick(fs[k][0]); t->normal = pick(fs[k][1]); t->large = pick(fs[k][2]);
	t->title = pick(fs[k][3]); t->huge = pick(fs[k][4]);
	t->dark = dark;
	if (!dark) {
		t->bg = 0xf2f4f8; t->surface = 0xffffff; t->surface2 = 0xe6eaf0;
		t->primary = 0x2f6fe4; t->on_primary = 0xffffff; t->text = 0x1b2230; t->muted = 0x6b7588;
		t->border = 0xd3d9e2; t->success = 0x22a35a; t->warning = 0xe8a317; t->danger = 0xdd3b3b;
		t->shadow = 0x1b2a44;
	} else {
		t->bg = 0x10141c; t->surface = 0x1b2130; t->surface2 = 0x283043;
		t->primary = 0x5b93ff; t->on_primary = 0x0b1220; t->text = 0xe8ecf3; t->muted = 0x8f9ab0;
		t->border = 0x333c50; t->success = 0x3ccb7f; t->warning = 0xf5bf42; t->danger = 0xff6363;
		t->shadow = 0x000000;
	}
}

/* ================================================================== ready themes
 * Each one: sizes from zl_ui_theme_auto, then its own colors (and for a few, corners).
 * Colors: bg, surface, surface2, primary, on_primary, text, muted, border, success, warning,
 * danger, shadow, dark (0/1), radius (0 = keep the size class value, 255 = square corners). */
typedef struct { const char *name; uint32_t c[12]; uint8_t dark, radius; } preset_t;
static const preset_t presets[ZL_UI_THEME_COUNT] = {
	{ "Light",         { 0xf2f4f8, 0xffffff, 0xe6eaf0, 0x2f6fe4, 0xffffff, 0x1b2230, 0x6b7588, 0xd3d9e2, 0x22a35a, 0xe8a317, 0xdd3b3b, 0x1b2a44 }, 0, 0 },
	{ "Dark",          { 0x10141c, 0x1b2130, 0x283043, 0x5b93ff, 0x0b1220, 0xe8ecf3, 0x8f9ab0, 0x333c50, 0x3ccb7f, 0xf5bf42, 0xff6363, 0x000000 }, 1, 0 },
	{ "AMOLED black",  { 0x000000, 0x0c0c0e, 0x1c1c21, 0x4f8dff, 0x000000, 0xf2f2f5, 0x8a8a96, 0x26262c, 0x2fd37a, 0xffc23d, 0xff5a5a, 0x000000 }, 1, 0 },
	{ "High contrast", { 0x000000, 0x000000, 0x202020, 0xffff00, 0x000000, 0xffffff, 0xd0d0d0, 0xffffff, 0x00ff66, 0xffaa00, 0xff3030, 0x000000 }, 1, 255 },
	{ "ZeroLag",       { 0x07121a, 0x0d1f2b, 0x15303f, 0x00d0e0, 0x002a30, 0xdff8fb, 0x7fa7b3, 0x1e4152, 0x2ee59d, 0xffcc4d, 0xff5c7a, 0x000000 }, 1, 0 },
	{ "Ocean",         { 0xeaf4fb, 0xffffff, 0xd5e8f5, 0x0077b6, 0xffffff, 0x0b2a3d, 0x557a90, 0xbcd8ea, 0x1a9e6e, 0xe09f1f, 0xd64545, 0x0b2a3d }, 0, 0 },
	{ "Deep sea",      { 0x061a2b, 0x0b2740, 0x123756, 0x3fb8ff, 0x04121f, 0xe3f2fc, 0x86a8c0, 0x1b4566, 0x38d39f, 0xf2c14e, 0xff6b6b, 0x000000 }, 1, 0 },
	{ "Forest",        { 0xeef4ec, 0xffffff, 0xdbe8d6, 0x2e7d32, 0xffffff, 0x1c2a1d, 0x5f7560, 0xc4d7be, 0x2e9d4a, 0xd99a1e, 0xc94040, 0x1c2a1d }, 0, 0 },
	{ "Night forest",  { 0x0e1a12, 0x16261b, 0x213628, 0x6fcf73, 0x0b1a0e, 0xe4f2e5, 0x8fa894, 0x2b4532, 0x6fcf73, 0xe9c46a, 0xff7070, 0x000000 }, 1, 0 },
	{ "Sunset",        { 0xfff3ec, 0xffffff, 0xfde1d3, 0xe8590c, 0xffffff, 0x3a1d12, 0x8a6253, 0xf4cdbb, 0x2f9e5b, 0xe8a317, 0xc92a3a, 0x3a1d12 }, 0, 0 },
	{ "Ember",         { 0x1a0f0c, 0x2a1913, 0x3a241b, 0xff7a3d, 0x1a0a04, 0xfbe9e1, 0xb08f82, 0x4a3026, 0x4ccf86, 0xffc94d, 0xff5e5e, 0x000000 }, 1, 0 },
	{ "Arctic",        { 0x2e3440, 0x3b4252, 0x434c5e, 0x88c0d0, 0x1f2530, 0xeceff4, 0xa3adbf, 0x4c566a, 0xa3be8c, 0xebcb8b, 0xbf616a, 0x1b1f27 }, 1, 0 },
	{ "Paper",         { 0xfdf6e3, 0xfffbef, 0xeee8d5, 0x268bd2, 0xffffff, 0x3b4a50, 0x7c8b8f, 0xe0d9c3, 0x859900, 0xb58900, 0xdc322f, 0x586e75 }, 0, 0 },
	{ "Retro terminal",{ 0x000a00, 0x001400, 0x002400, 0x33ff66, 0x001400, 0x33ff66, 0x1fa83f, 0x0f5c20, 0x33ff66, 0xd9ff33, 0xff5533, 0x000000 }, 1, 255 },
	{ "Mono",          { 0xf4f4f4, 0xffffff, 0xe4e4e4, 0x222222, 0xffffff, 0x111111, 0x6e6e6e, 0xcfcfcf, 0x3a3a3a, 0x5a5a5a, 0x000000, 0x000000 }, 0, 0 },
	{ "Rose",          { 0xfdf0f4, 0xffffff, 0xf8dde6, 0xd6336c, 0xffffff, 0x3b1626, 0x8c5a6c, 0xefc6d4, 0x2f9e6b, 0xe5a01c, 0xc92a2a, 0x3b1626 }, 0, 0 },
	{ "Lavender",      { 0xf4f1fb, 0xffffff, 0xe6dff6, 0x7048e8, 0xffffff, 0x241b3d, 0x6f6690, 0xd5cbee, 0x2b9a66, 0xe0a21b, 0xd6336c, 0x241b3d }, 0, 0 },
	{ "Grape night",   { 0x161226, 0x211b38, 0x2d254b, 0xb197fc, 0x150f2a, 0xefeafc, 0x9c93bd, 0x3a3060, 0x63e6be, 0xffd43b, 0xff6b9a, 0x000000 }, 1, 0 },
	{ "Coffee",        { 0xf5efe8, 0xfffaf4, 0xe8ddd1, 0x8b5a2b, 0xffffff, 0x2f2118, 0x7d6656, 0xd9cab9, 0x4f8a3c, 0xc98a14, 0xb3392f, 0x2f2118 }, 0, 0 },
	{ "Mint",          { 0xecfaf5, 0xffffff, 0xd3f2e7, 0x0ca678, 0xffffff, 0x0f2e25, 0x55806f, 0xb8e5d5, 0x0ca678, 0xe0a21b, 0xe03131, 0x0f2e25 }, 0, 0 },
};

void zl_ui_theme_preset(zl_ui_theme *t, zl_coord sw, zl_coord sh, uint8_t id)
{
	if (id >= ZL_UI_THEME_COUNT) id = 0;
	const preset_t *p = &presets[id];
	zl_ui_theme_auto(t, sw, sh, p->dark);
	zl_color *c[12] = { &t->bg, &t->surface, &t->surface2, &t->primary, &t->on_primary, &t->text, &t->muted,
	                    &t->border, &t->success, &t->warning, &t->danger, &t->shadow };
	for (int i = 0; i < 12; i++) *c[i] = p->c[i];
	if (p->radius == 255) t->radius = 0;
	else if (p->radius) t->radius = p->radius;
}

const char *zl_ui_theme_name(uint8_t id) { return id < ZL_UI_THEME_COUNT ? presets[id].name : ""; }

const char *zl_ui_theme_names(void)
{
	static char buf[ZL_UI_THEME_COUNT * 16];
	if (!buf[0]) {
		size_t n = 0;
		for (int i = 0; i < ZL_UI_THEME_COUNT; i++) {
			const char *s = presets[i].name;
			if (i) buf[n++] = '\n';
			while (*s && n < sizeof buf - 1) buf[n++] = *s++;
		}
		buf[n] = 0;
	}
	return buf;
}

void zl_ui_use_theme(uint8_t id)
{
	zl_ui_theme t;
	zl_ui_display *d = zl_ui_display_get();
	if (!d) return;
	zl_ui_theme_preset(&t, d->w, d->h, id);
	zl_ui_set_theme(&t);
}

/* ================================================================== colors of single widgets
 *
 * Every color set is a small node in a list. Two things use it:
 *  - while a widget is drawn, G.theme has its colors (core: draw_colored), so everything its draw
 *    code takes from the theme follows, also in the widgets inside it;
 *  - colors that were copied from the theme into a style (st) before are exchanged there. */

typedef struct zl_ui_ownc { struct zl_ui_ownc *next; zl_ui_obj *o; zl_color c; uint8_t part; } ownc_t;

static ownc_t *ownc_find(const zl_ui_obj *o, uint8_t part)
{
	for (ownc_t *n = G.ownc; n; n = n->next) if (n->o == o && n->part == part) return n;
	return NULL;
}

/* the theme fields of a part: 0, 1 or 2 of them */
static int theme_of(zl_ui_theme *t, uint8_t part, zl_color **f)
{
	switch (part) {
	case ZL_UI_C_PRIMARY: f[0] = &t->primary; return 1;
	case ZL_UI_C_ON_PRIMARY: f[0] = &t->on_primary; return 1;
	case ZL_UI_C_TRACK: f[0] = &t->surface2; f[1] = &t->border; return 2;
	case ZL_UI_C_SURFACE: f[0] = &t->surface; return 1;
	case ZL_UI_C_SURFACE2: f[0] = &t->surface2; return 1;
	case ZL_UI_C_BORDER: f[0] = &t->border; return 1;
	case ZL_UI_C_MUTED: f[0] = &t->muted; return 1;
	case ZL_UI_C_SUCCESS: f[0] = &t->success; return 1;
	case ZL_UI_C_WARNING: f[0] = &t->warning; return 1;
	case ZL_UI_C_DANGER: f[0] = &t->danger; return 1;
	default: return 0;
	}
}

/* from -> to in the styles of o and what is inside, only where that part can be */
static void exchange(zl_ui_obj *o, uint8_t part, zl_color from, zl_color to, bool top)
{
	if (!top && o->colored && ownc_find(o, part)) return;       /* has its own */
	zl_ui_style *s = &o->st;
	bool face = part != ZL_UI_C_ON_PRIMARY && part != ZL_UI_C_MUTED, sign = part != ZL_UI_C_SURFACE && part != ZL_UI_C_SURFACE2 && part != ZL_UI_C_TRACK && part != ZL_UI_C_BORDER;
	bool line = face && part != ZL_UI_C_SURFACE && part != ZL_UI_C_SURFACE2;
	if (face && s->bg == from && !(top && ownc_find(o, ZL_UI_C_BACK))) s->bg = to;
	if (face && s->bg2 == from) s->bg2 = to;
	if (line && s->border == from && !(top && ownc_find(o, ZL_UI_C_EDGE))) s->border = to;
	if (sign && s->text == from && !(top && ownc_find(o, ZL_UI_C_TEXT))) s->text = to;
	if (sign && face && s->accent == from) s->accent = to;
	for (zl_ui_obj *c = o->child; c; c = c->next) exchange(c, part, from, to, false);
}

/* put one color into the styles; was = the color it had until now (or the same) */
static void ownc_apply(ownc_t *n, zl_color was, bool force)
{
	zl_ui_obj *o = n->o;
	if (n->part <= ZL_UI_C_TEXT) {                              /* the widget's own box, frame, text */
		if (!force && (o->flags & ZL_UI_CHECKED)) return;   /* switched on: it shows another color now */
		if (n->part == ZL_UI_C_BACK) { o->st.bg = n->c; o->st.grad = 0; if (o->st.bg_opa != 255) o->st.bg_opa = 255; }
		else if (n->part == ZL_UI_C_EDGE) { o->st.border = n->c; if (!o->st.border_w) o->st.border_w = (uint8_t)ZMAX(1, G.theme.border_w); }
		else o->st.text = n->c;
		return;
	}
	zl_color *f[2];
	int k = theme_of(&G.theme, n->part, f);
	if (was != n->c) exchange(o, n->part, was, n->c, true);
	for (int i = 0; i < k; i++) {
		exchange(o, n->part, *f[i], n->c, true);
		for (const zl_ui_obj *p = o->parent; p; p = p->parent) {     /* a color of a widget around it came first */
			ownc_t *q = p->colored ? ownc_find(p, n->part) : NULL;
			if (q) { exchange(o, n->part, q->c, n->c, true); break; }
		}
	}
}

static void ownc_hook(zl_ui_obj *o, int what)
{
	if (what == ZL_UI_OWNC_AGAIN || what == ZL_UI_OWNC_THEME) {
		for (ownc_t *n = G.ownc; n; n = n->next) ownc_apply(n, n->c, what == ZL_UI_OWNC_THEME);
		return;
	}
	for (ownc_t **p = &G.ownc; *p; ) {
		ownc_t *n = *p;
		if (n->o != o) { p = &n->next; continue; }
		if (what == ZL_UI_OWNC_GONE) { *p = n->next; zl_ui_free(n); continue; }
		zl_color *f[2];
		for (int i = theme_of(&G.theme, n->part, f); i--; ) *f[i] = n->c;
		if (n->part == ZL_UI_C_KNOB) G.knob = n->c;
		p = &n->next;
	}
}

bool zl_ui_set_color(zl_ui_obj *o, uint8_t part, zl_color c)
{
	if (!o || part >= ZL_UI_C_COUNT) return false;
	ownc_t *n = o->colored ? ownc_find(o, part) : NULL;
	zl_color was = n ? n->c : c;
	if (!n) {
		n = zl_ui_alloc(sizeof *n);
		if (!n) return false;
		n->o = o; n->part = part;
		n->next = G.ownc; G.ownc = n;
		G.ownc_fn = ownc_hook;
		o->colored = 1;
	}
	n->c = c;
	ownc_apply(n, was, true);
	zl_ui_invalidate(o);
	return true;
}

static void style_again(zl_ui_obj *o)
{
	zl_ui_style was = o->st;
	zl_ui_apply_style(o);                                       /* only the colors come from the theme again */
	was.bg = o->st.bg; was.bg2 = o->st.bg2; was.border = o->st.border; was.text = o->st.text; was.accent = o->st.accent;
	was.bg_opa = o->st.bg_opa; was.border_w = o->st.border_w; was.grad = o->st.grad;
	o->st = was;
	for (zl_ui_obj *c = o->child; c; c = c->next) style_again(c);
}

void zl_ui_clear_colors(zl_ui_obj *o)
{
	if (!o || !o->colored) return;
	ownc_hook(o, ZL_UI_OWNC_GONE);
	o->colored = 0;
	style_again(o);
	G.ownc_dirty = true;
	zl_ui_invalidate(o);
}
