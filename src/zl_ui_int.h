/* zl_ui_int.h: shared inside zerolag-ui only (not for apps). */
#ifndef ZL_UI_INT_H
#define ZL_UI_INT_H

#include "zl_ui.h"

#include <string.h>

#define ZMIN(a, b) ((a) < (b) ? (a) : (b))
#define ZMAX(a, b) ((a) > (b) ? (a) : (b))
#define ZCLAMP(v, lo, hi) ((v) < (lo) ? (lo) : (v) > (hi) ? (hi) : (v))

/* Global state (one display). */
typedef struct {
	zl_ui_display *disp;
	zl_ui_obj *scr, *top;
	zl_ui_theme theme;
	zl_ui_area dirty[ZL_UI_MAX_DIRTY];
	int ndirty;
	bool layout_dirty, render_on_input, key_nav, in_refresh;
	uint32_t now;
	/* pointer */
	zl_ui_obj *press, *scroll;
	zl_coord px, py, sx, sy;
	int vx, vy;
	uint32_t press_t, move_t;
	bool down, scrolling, long_sent, press_inside;
	zl_ui_obj *focus;
	zl_ui_obj *hit, *click;                    /* pressed place (for swipes); last clicked widget */
	uint32_t click_t, repeat_t;
	uint8_t clicks;
	zl_ui_obj *old;                            /* a screen that is leaving */
	uint8_t sc_anim; bool sc_del;
	uint32_t sc_t0, sc_ms;
	uint8_t buf_idx;
	zl_ui_stats stats;
	uint32_t (*clock_us)(void);
	void (*obj_gone)(zl_ui_obj *o);            /* set while scroll bars follow objects */
	zl_color knob;                             /* knobs of sliders, switches... (0xffffff) */
	/* colors of single widgets, set by the first zl_ui_set_color (zl_ui_theme.c) */
	struct zl_ui_ownc *ownc;
	void (*ownc_fn)(zl_ui_obj *o, int what);   /* ZL_UI_OWNC_* */
	bool ownc_dirty;
	struct zl_ui_ext *ext;                     /* margins, grids... of single objects (w_grid.c) */
	void (*grid_fn)(zl_ui_obj *o, const zl_ui_area *in, int aw, int ah, bool place, int *w, int *h);
	bool any_rtl;
	zl_ui_obj *hover, *group;
	uint8_t touches; float pinch_d, pinch_a; zl_ui_obj *pinch;
	struct zl_ui_bind *binds;                  /* widgets that follow a variable (w_bind.c) */
	void (*bind_fn)(zl_ui_obj *o, bool gone);
	int32_t (*curve_fn)(uint8_t e, int32_t x);   /* zl_ui_ease_curve */
	struct sbar *followers;                         /* scroll bars that follow an object (w_notice.c) */
	char *clip;                                /* what the text areas copied */
	/* looks of single widgets (w_look.c) */
	struct zl_ui_looks *looks;
	int (*look_fn)(zl_ui_obj *o, int what, zl_ui_draw *d, zl_color *text);   /* ZL_UI_LOOK_* */
	/* effects on widgets (w_fx.c) */
	struct zl_ui_fxs *fx;
	int (*fx_fn)(zl_ui_obj *o, int what, zl_ui_draw *d, zl_ui_area *a);      /* ZL_UI_FX_* */
	zl_ui_obj *fx_stop, *fx_map;               /* draw only what is behind this one; the finger is on this one */
	bool fx_stopped; uint8_t fx_deep;
	zl_coord rx, ry;                           /* the finger on the glass (px, py: on the straight widget) */
} zl_ui_state;

enum { ZL_UI_LOOK_GONE, ZL_UI_LOOK_DRAW, ZL_UI_LOOK_EXT, ZL_UI_LOOK_TICK, ZL_UI_LOOK_RADIUS };
enum { ZL_UI_FX_GONE, ZL_UI_FX_CHANGED, ZL_UI_FX_AREA, ZL_UI_FX_POINT, ZL_UI_FX_DRAW, ZL_UI_FX_DIRTY };
enum { ZL_UI_OWNC_GONE, ZL_UI_OWNC_PATCH, ZL_UI_OWNC_AGAIN, ZL_UI_OWNC_THEME };

extern zl_ui_state zl_ui_g;
#define G zl_ui_g

/* Class of plain objects. */
extern const zl_ui_class zl_ui_obj_class;

void zl_ui_base_style(zl_ui_obj *o);           /* theme defaults on st */
void zl_ui_apply_style(zl_ui_obj *o);          /* class style or base */
int  zl_ui_size_eval(zl_coord v, int parent);  /* px / pct; CONTENT returns -1 */
void zl_ui_inner(const zl_ui_obj *o, zl_ui_area *in);
int  zl_ui_pad_v(const zl_ui_obj *o);
void zl_ui_invalidate_part(const zl_ui_obj *o, const zl_ui_area *part);   /* only part of o changed */
bool zl_ui_on_show(const zl_ui_obj *o);
void zl_ui_mem_init(void *pool, size_t n);
void zl_ui_anim_tick(uint32_t now);
void zl_ui_timer_tick(uint32_t now);
void zl_ui_layout_all(void);
bool zl_ui_area_in(const zl_ui_area *a, int x, int y);
void zl_ui_draw_tree(zl_ui_obj *o, zl_ui_draw *d, const zl_ui_area *clip);
zl_ui_area zl_ui_draw_area(const zl_ui_obj *o);        /* with its shadow, outline and focus ring */
void zl_ui_draw_obj_box(zl_ui_obj *o, zl_ui_draw *d);
void zl_ui_blend_px(zl_ui_draw *d, int x, int y, zl_color c, unsigned a);   /* already clipped */

typedef struct zl_ui_ext {
	struct zl_ui_ext *next;
	zl_ui_obj *o;
	zl_coord ml, mt, mr, mb, min_h, max_h;
	zl_coord *track;                               /* of a grid: nc columns, then nr rows */
	uint8_t nc, nr, cs, rs, ax, ay;
	int8_t col, row;                               /* of a child: its cell, col -1 = the next free one */
} zl_ui_ext;
static inline zl_ui_ext *zl_ui_ext_of(const zl_ui_obj *o) { if (!o->extra) return NULL; zl_ui_ext *e = G.ext; while (e && e->o != o) e = e->next; return e; }
void zl_ui_outer_size(zl_ui_obj *o, int pw, int ph, int *w, int *h);     /* with its margins */
void zl_ui_place_outer(zl_ui_obj *o, int x, int y, int w, int h);

extern bool (*zl_ui_webp_fn)(const uint8_t *p, size_t n, uint8_t fmt, zl_ui_image_dsc *d);   /* zl_ui_use_webp */
void *zl_ui_big_get(size_t n);                 /* memory for pictures and fonts (zl_ui_pic_memory) */
void zl_ui_big_put(void *p);
void *zl_ui_file_open(const char *path); size_t zl_ui_file_read(void *f, void *b, size_t n); void zl_ui_file_close(void *f);
uint8_t *zl_ui_file_all(const char *path, size_t *n);
int32_t zl_ui_ease(uint8_t e, int32_t t);      /* 0..1024 -> about 0..1024 */
size_t zl_ui_mem_state(void *save, const void *load);

/* Text helpers. fx: spacing, lines and coloured pieces of the text that is measured or drawn now
 * (set by the label for a moment). */
typedef struct { uint16_t from, to; zl_color c; } zl_ui_run;
typedef struct { int8_t letter, line; uint8_t deco; bool markup; uint8_t n; zl_ui_run *run; char *raw; const char *base; } zl_ui_text_fx;
extern const zl_ui_text_fx *zl_ui_fx;
uint32_t zl_ui_utf8_next(const char **s);
int  zl_ui_utf8_len(uint32_t cp);
extern void (*zl_ui_thai_seg_fn)(const uint32_t *cp, int n, uint8_t *brk);   /* set by zl_ui_use_thai_words() */
const zl_ui_glyph *zl_ui_glyph_get(const zl_ui_font *f, uint32_t cp, const zl_ui_font **owner);
void zl_ui_draw_glyph(zl_ui_draw *d, int x, int y, const zl_ui_font *f, uint32_t cp, zl_color c, uint8_t opa);
void zl_ui_text_metrics(const char *s, const zl_ui_font *f, int *asc, int *lh);   /* baseline and height of a line */
bool zl_ui_text_rtl(const char *s);            /* first strong letter is right to left */
int  zl_ui_text_line_end(const char *s, const zl_ui_font *f, int max_w, bool wrap, int *width);

/* Fonts added with zl_ui_font_add() and the complex text layout (zl_ui_shape.c). */
extern const zl_ui_font *zl_ui_xfont[ZL_UI_MAX_FONTS];
extern uint8_t zl_ui_nxfont;
/* the font (widget font chain, then added fonts) that has cp, and the glyph index in it */
const zl_ui_font *zl_ui_font_for(const zl_ui_font *f, uint32_t cp, int *idx);
typedef struct { const zl_ui_font *f; uint16_t g, cl; int32_t x, y; } zl_ui_pg;   /* x, y: 1/64 px; y up */
extern int (*zl_ui_layout_fn)(const char *s, int n, const zl_ui_font *f, zl_ui_pg *out, int max, int32_t *width64, bool *rtl);
void zl_ui_draw_glyph_idx(zl_ui_draw *d, int x, int y, const zl_ui_font *line_f, const zl_ui_font *of, int idx, zl_color c, uint8_t opa);

/* Value widgets share this layout of fields after the base object. */
typedef struct { zl_ui_obj o; int32_t min, max, val; } zl_ui_valobj;
bool zl_ui_is_value(const zl_ui_obj *o);
bool zl_ui_is_choice(const zl_ui_obj *o);      /* dropdown, roller, tabs...: a chosen item */

/* A text widget with the theme's default colour takes the one of the widget around it (so text
 * in a button gets the button's colour, and a list's colour reaches the texts of its rows).
 * The default font comes from the parent. */
static inline zl_color zl_ui_own_text(const zl_ui_obj *o)
{
	while (o->parent && o->st.text == G.theme.text) o = o->parent;
	return o->st.text;
}
/* The colour the program gave the widget (or one around it), else def: for parts that
 * normally have another colour than the theme's text. */
static inline zl_color zl_ui_text_or(const zl_ui_obj *o, zl_color def)
{
	zl_color c = zl_ui_own_text(o);
	return c == G.theme.text ? def : c;
}
static inline const zl_ui_font *zl_ui_own_font(const zl_ui_obj *o)
{
	return (o->parent && o->st.font == G.theme.normal) ? o->parent->st.font : o->st.font;
}

/* Small helper for widgets */
static inline zl_ui_obj *zl_ui_or_screen(zl_ui_obj *p) { return p ? p : zl_ui_screen(); }
static inline int zl_ui_aw(const zl_ui_area *a) { return a->x1 - a->x0; }
static inline int zl_ui_ah(const zl_ui_area *a) { return a->y1 - a->y0; }
/* Black or white, whichever reads better on c. */
static inline zl_color zl_ui_on_color(zl_color c)
{
	return ((c >> 16 & 255) * 77 + (c >> 8 & 255) * 151 + (c & 255) * 28) >> 8 > 125 ? 0x101010 : 0xffffff;
}

/* A symbol centered on a point, s = room for it. */
static inline void zl_ui_draw_sym(zl_ui_draw *d, int cx, int cy, int s, const char *sym, const zl_ui_font *f, zl_color c)
{
	zl_ui_area a = { (zl_coord)(cx - s), (zl_coord)(cy - s), (zl_coord)(cx + s), (zl_coord)(cy + s) };
	zl_ui_draw_text(d, &a, sym, f, c, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
}
static inline uint8_t zl_ui_opa_mul(uint8_t a, uint8_t b) { return (uint8_t)((a * b + 127) / 255); }

/* for the language keyboards (w_text.c -> w_kb.c, w_kb_pinyin.c, w_kb_kanji.c) */
uint32_t zl_ui_ta_last(const zl_ui_obj *ta);                      /* the character before the cursor, 0 = none */
void zl_ui_ta_swap(zl_ui_obj *ta, int chars, const char *text);  /* takes that many characters away, then puts text there */
uint32_t *zl_ui_kb_comp(zl_ui_obj *kb);                           /* the character that is still being made */
char *zl_ui_kb_typed(zl_ui_obj *kb);                              /* Pinyin letters or kana, 32 bytes */
void zl_ui_kb_strip(zl_ui_obj *kb, const char *row);              /* the row on top (map form), "" = none */
uint32_t zl_ui_kb_kana_next(uint32_t c);                          /* か -> が -> か, は -> ば -> ぱ */
int  zl_ui_kb_picked(const zl_ui_obj *kb);                        /* a key of that row was tapped: its number, else -1 */

#endif
