/* zl_ui.h: zerolag-ui, a small portable UI toolkit in plain C99.
 * © 2026 Araham Abeddin. Licensed under the Apache License 2.0, see LICENSE and NOTICE.
 *
 * Runs on ZeroLag OS (zl-display), Linux framebuffer, a host simulator, and on
 * microcontrollers like ESP32. No malloc needed, no other library needed.
 *
 *   static uint8_t pool[48 * 1024];
 *   zl_ui_display disp = { .w = 240, .h = 320, .fmt = ZL_UI_FMT_RGB565,
 *                          .buf = line_buf, .buf_px = 240 * 32, .flush = my_flush };
 *   zl_ui_init(&disp, pool, sizeof pool);
 *   zl_ui_obj *b = zl_ui_button_create(NULL, "Hello");
 *   for (;;) { zl_ui_pointer(x, y, down); zl_ui_tick(now_ms()); }
 */
#ifndef ZL_UI_H
#define ZL_UI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "zl_ui_conf.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ZL_UI_VERSION "0.1.0"

/* ------------------------------------------------------------------ basics */

typedef int16_t zl_coord;
typedef uint32_t zl_color;                     /* 0xRRGGBB */
/* A color that follows the theme: the theme's primary color, also after a theme switch. */
#define ZL_UI_COLOR_PRIMARY 0x01000000u
#define ZL_UI_RGB(r, g, b) ((zl_color)(((r) & 255) << 16 | ((g) & 255) << 8 | ((b) & 255)))

typedef struct { zl_coord x0, y0, x1, y1; } zl_ui_area;   /* x1, y1 exclusive */

/* Size values: plain pixels, a percent of the parent's inner size, or "fit the content". */
#define ZL_UI_CONTENT   ((zl_coord)-1)
#define ZL_UI_PCT(p)    ((zl_coord)(-(p) - 2))
#define ZL_UI_FILL      ZL_UI_PCT(100)

#define ZL_UI_OPA_COVER 255
#define ZL_UI_RADIUS_FULL 255

/* ------------------------------------------------------------------ fonts */

typedef struct { uint32_t ofs; uint8_t adv, w, h; int8_t x, y; } zl_ui_glyph;  /* y = top from line top */

/* Shaping rules of a script font (made by tools/make-script-font.py from the font's
 * OpenType tables, in zerolag-ui's own format). NULL for simple fonts. */
typedef struct zl_ui_otl {
	const uint16_t *d;                         /* all tables */
	const uint32_t *sub, *look;                /* where each subtable / lookup starts in d */
	uint32_t cls, adv, feat, marksets, canon;  /* where these tables start in d */
	uint16_t nglyph, upem, nlookup, nfeat, nmarksets, ncanon, ms_first;
	uint8_t script, px;                        /* ZL_UI_SCRIPT_* (| 0x40: first generation Indic rules), pixel size */
} zl_ui_otl;

/* bpp: 4 = 4-bit pixels, two in a byte, rows of (w + 1) / 2 bytes.
 * 4 | ZL_UI_FONT_RLE = the same pixels packed (script fonts): per glyph, from bmp + ofs, codes
 * 0x00-0x3F = 1-64 empty pixels, 0x40-0x7F = 1-64 full pixels, 0x80-0xFF = 1-128 pixels
 * given next, two in a byte. Read a glyph with zl_ui_glyph_alpha(). */
#define ZL_UI_FONT_RLE 0x10
typedef struct zl_ui_font {
	uint8_t line_h, base, bpp;                 /* base = baseline from line top; bpp 4 (| ZL_UI_FONT_RLE) */
	uint16_t count;                            /* glyphs with a code point */
	const uint32_t *cp;                        /* sorted code points */
	const zl_ui_glyph *gl;                     /* count glyphs, then (script fonts) shaped forms */
	const uint8_t *bmp;
	const struct zl_ui_font *fallback;         /* asked when a code point is missing */
	const zl_ui_otl *otl;                      /* shaping rules (script fonts), else NULL */
	uint8_t px;                                /* size in pixels (to pick the closest added font) */
} zl_ui_font;

/* ---------------------------------------------------------------- languages and scripts
 *
 * The built-in fonts hold Latin. For other languages add script fonts once at start:
 *   zl_ui_font_add(&zl_ui_font_deva_16);    // Hindi, Marathi, Nepali, Sanskrit
 *   zl_ui_font_add(&zl_ui_font_beng_16);    // Bangla, Assamese
 *   zl_ui_font_add(&zl_ui_font_arab_16);    // Urdu, Arabic, Persian (right to left)
 * Any text then may mix languages: each character takes the added font that has it, with
 * the size closest to the widget's font. Complex scripts are shaped (conjuncts, matras,
 * reph, Arabic joining) and right-to-left text is put in order (Unicode bidi), by
 * zerolag-ui's own code. Nothing of this is linked until the first zl_ui_font_add(). */
enum { ZL_UI_SCRIPT_LATN, ZL_UI_SCRIPT_DEVA, ZL_UI_SCRIPT_BENG, ZL_UI_SCRIPT_GURU, ZL_UI_SCRIPT_GUJR,
       ZL_UI_SCRIPT_ORYA, ZL_UI_SCRIPT_TAML, ZL_UI_SCRIPT_TELU, ZL_UI_SCRIPT_KNDA, ZL_UI_SCRIPT_MLYM,
       ZL_UI_SCRIPT_ARAB = 20, ZL_UI_SCRIPT_HEBR, ZL_UI_SCRIPT_THAI, ZL_UI_SCRIPT_ETHI,
       ZL_UI_SCRIPT_SINH, ZL_UI_SCRIPT_MYMR, ZL_UI_SCRIPT_KHMR, ZL_UI_SCRIPT_TIBT, ZL_UI_SCRIPT_LAO };
void zl_ui_glyph_alpha(const zl_ui_font *f, const zl_ui_glyph *g, uint8_t *out);  /* w*h bytes 0..255, for GPU code */
int  zl_ui_font_add(const zl_ui_font *f);          /* 0 ok, -1 list full (ZL_UI_MAX_FONTS) */
int  zl_ui_icons_add(const zl_ui_font *f);         /* the same for icon fonts: does not link the shaper (32 KB) */
void zl_ui_font_clear(void);                       /* forget all added fonts */
void zl_ui_use_thai_words(void);                  /* Thai lines break between words (word list, 135 KB) */
void zl_ui_font_add_world(void);                   /* every script font below (big: about 2.5 MB flash) */

/* Script fonts that come with zerolag-ui (src/fonts/script_*.c, made by tools/make-script-font.py;
 * any other size or font: run the tool). Each one is linked only when you use it. */
extern const zl_ui_font zl_ui_font_deva_14, zl_ui_font_deva_16, zl_ui_font_deva_20, zl_ui_font_deva_28;  /* Hindi... */
extern const zl_ui_font zl_ui_font_beng_14, zl_ui_font_beng_16, zl_ui_font_beng_20, zl_ui_font_beng_28;  /* Bangla */
extern const zl_ui_font zl_ui_font_arab_14, zl_ui_font_arab_16, zl_ui_font_arab_20, zl_ui_font_arab_28;  /* Urdu, Arabic */
extern const zl_ui_font zl_ui_font_nast_20;  /* Urdu in Nastaliq style (add it instead of arab for Urdu) */
extern const zl_ui_font zl_ui_font_latn_14, zl_ui_font_latn_16, zl_ui_font_latn_20;  /* Cyrillic, Greek, more Latin */
extern const zl_ui_font zl_ui_font_guru_16, zl_ui_font_gujr_16, zl_ui_font_orya_16, zl_ui_font_taml_16,
                        zl_ui_font_telu_16, zl_ui_font_knda_16, zl_ui_font_mlym_16, zl_ui_font_hebr_16,
                        zl_ui_font_thai_16, zl_ui_font_thai_20, zl_ui_font_thai_28, zl_ui_font_ethi_16,
                        zl_ui_font_sinh_16, zl_ui_font_mymr_16, zl_ui_font_khmr_16, zl_ui_font_lao_16, zl_ui_font_tibt_16;
/* Chinese (simplified), Japanese, Korean: the common sets of GB 2312, JIS X 0208 and KS X 1001
 * (270 to 500 KB of flash each; add the one your language needs), or make a small font from
 * your app's text with --text. The *_demo fonts hold only demos/languages.c's text. */
extern const zl_ui_font zl_ui_font_hans_16, zl_ui_font_jpan_16, zl_ui_font_kore_16;
extern const zl_ui_font zl_ui_font_hans_demo_16, zl_ui_font_hans_demo_20, zl_ui_font_jpan_demo_16,
                        zl_ui_font_jpan_demo_20, zl_ui_font_kore_demo_16, zl_ui_font_kore_demo_20;

extern const zl_ui_font zl_ui_font_12, zl_ui_font_14, zl_ui_font_16, zl_ui_font_20, zl_ui_font_28, zl_ui_font_40;
/* Only digits and + - . , : % and the degree sign, 64 px (16 KB): for zl_ui_bignum on big screens. */
extern const zl_ui_font zl_ui_font_num_64;
/* Letters of one width (ASCII, DejaVu Sans Mono), for the log view and tables of numbers. */
extern const zl_ui_font zl_ui_font_mono_12, zl_ui_font_mono_14;

/* Symbols that the built-in fonts carry (UTF-8). Use them as icons in any text. */
#define ZL_UI_SYM_OK       "\xE2\x9C\x93"   /* check mark */
#define ZL_UI_SYM_CLOSE    "\xE2\x9C\x95"
#define ZL_UI_SYM_LEFT     "\xE2\x97\x80"
#define ZL_UI_SYM_RIGHT    "\xE2\x96\xB6"
#define ZL_UI_SYM_UP       "\xE2\x96\xB2"
#define ZL_UI_SYM_DOWN     "\xE2\x96\xBC"
#define ZL_UI_SYM_ARROW_L  "\xE2\x86\x90"
#define ZL_UI_SYM_ARROW_U  "\xE2\x86\x91"
#define ZL_UI_SYM_ARROW_R  "\xE2\x86\x92"
#define ZL_UI_SYM_ARROW_D  "\xE2\x86\x93"
#define ZL_UI_SYM_STAR     "\xE2\x98\x85"
#define ZL_UI_SYM_STAR_O   "\xE2\x98\x86"
#define ZL_UI_SYM_DOT      "\xE2\x97\x8F"
#define ZL_UI_SYM_CIRCLE   "\xE2\x97\x8B"
#define ZL_UI_SYM_MENU     "\xE2\x98\xB0"
#define ZL_UI_SYM_SETTINGS "\xE2\x9A\x99"
#define ZL_UI_SYM_HOME     "\xE2\x8C\x82"
#define ZL_UI_SYM_MUSIC    "\xE2\x99\xAA"
#define ZL_UI_SYM_BOLT     "\xE2\x9A\xA1"
#define ZL_UI_SYM_SUN      "\xE2\x98\x80"
#define ZL_UI_SYM_CLOUD    "\xE2\x98\x81"
#define ZL_UI_SYM_EDIT     "\xE2\x9C\x8E"
#define ZL_UI_SYM_BACKSPACE "\xE2\x8C\xAB"
#define ZL_UI_SYM_ENTER    "\xE2\x86\xB5"
#define ZL_UI_SYM_PLUS     "+"
#define ZL_UI_SYM_MINUS    "\xE2\x88\x92"
#define ZL_UI_SYM_DEGREE   "\xC2\xB0"
#define ZL_UI_SYM_BULLET   "\xE2\x80\xA2"
#define ZL_UI_SYM_HEART    "\xE2\x99\xA5"
#define ZL_UI_SYM_WARNING  "\xE2\x9A\xA0"
#define ZL_UI_SYM_PLAY     "\xE2\x96\xB6"
#define ZL_UI_SYM_SHIFT    "\xE2\x87\xA7"

/* The zerolag-ui icon set: ZL_UI_ICON_HOME, ZL_UI_ICON_WIFI... (docs/icons.md, own drawings). Add one
 * or both sizes at start, then use the names in any text and in every widget that takes an icon:
 *   zl_ui_icons_add(&zl_ui_icons_16); */
#include "zl_ui_icons.h"
extern const zl_ui_font zl_ui_icons_16, zl_ui_icons_24;   /* 24 and 39 KB of flash, linked only when used */

/* ------------------------------------------------------------------ display port */

enum { ZL_UI_FMT_RGB565, ZL_UI_FMT_RGB565_SWAP, ZL_UI_FMT_XRGB8888 };

typedef struct zl_ui_display zl_ui_display;
struct zl_ui_display {
	zl_coord w, h;
	uint8_t fmt;                               /* ZL_UI_FMT_* */
	void *buf, *buf2;                          /* draw buffer(s); buf2 optional (DMA double buffer) */
	uint32_t buf_px;                           /* pixels in each buffer, at least w (one line) */
	/* Send pixels of area a (rows packed, width a->x1 - a->x0) to the screen. */
	void (*flush)(zl_ui_display *d, const zl_ui_area *a, const void *px);
	/* Optional: block until the DMA from the previous flush of this buffer is done. */
	void (*wait)(zl_ui_display *d, const void *px);
	/* Optional: called once after the last flush of a refresh (ports that show whole frames). */
	void (*frame)(zl_ui_display *d);
	void *user;
	/* Optional GPU / 2D engine (see "GPU" below). NULL = everything is drawn by the CPU. */
	const struct zl_ui_gpu *gpu;
	/* Optional: the part of the screen the glass shows, for round or other shaped screens.
	 * Two numbers per row, h rows: x0 and x1 (x1 not included), in screen coordinates (after
	 * rotation); x0 >= x1 = nothing visible in that row. NULL = the whole rectangle.
	 * Nothing outside is drawn or sent, so a round 240x240 screen does about 22% less work.
	 * The table is yours (a const array in flash is fine) and must stay while it is set.
	 * zerolag-ui Studio exports it as ui_visible_rows for the display shape you pick. */
	const uint16_t *visible;
};

/* ------------------------------------------------------------------ objects */

typedef struct zl_ui_obj zl_ui_obj;
typedef struct zl_ui_draw zl_ui_draw;
typedef struct zl_ui_event zl_ui_event;

enum {
	ZL_UI_EV_PRESSED = 1, ZL_UI_EV_PRESSING, ZL_UI_EV_RELEASED, ZL_UI_EV_CLICKED,
	ZL_UI_EV_LONG_PRESSED, ZL_UI_EV_PRESS_LOST, ZL_UI_EV_VALUE_CHANGED, ZL_UI_EV_SCROLL,
	ZL_UI_EV_FOCUSED, ZL_UI_EV_DEFOCUSED, ZL_UI_EV_KEY, ZL_UI_EV_READY, ZL_UI_EV_CANCEL,
	ZL_UI_EV_DELETE, ZL_UI_EV_LAYOUT, ZL_UI_EV_THEME,
	ZL_UI_EV_DOUBLE_CLICKED,                   /* after the second CLICKED at the same place */
	ZL_UI_EV_TRIPLE_CLICKED,
	ZL_UI_EV_LONG_REPEAT,                      /* again and again while held, after LONG_PRESSED */
	ZL_UI_EV_SWIPE,                            /* param = ZL_UI_SWIPE_*; goes to the widget and all around it, up to the screen */
	ZL_UI_EV_HOVER_IN, ZL_UI_EV_HOVER_OUT,     /* a mouse came over the widget, or left it (zl_ui_hover) */
	ZL_UI_EV_PINCH,                            /* two fingers: param = zoom since they came down, 256 = 100 % */
	ZL_UI_EV_ROTATE,                           /* two fingers: param = turned since then, tenths of a degree */
	ZL_UI_EV_SCREEN_LOADED                     /* to a new screen when it is completely there */
};
enum { ZL_UI_SWIPE_LEFT = 1, ZL_UI_SWIPE_RIGHT, ZL_UI_SWIPE_UP, ZL_UI_SWIPE_DOWN };

/* Keys for keypads, encoders and keyboards (printable keys use their Unicode value). */
enum {
	ZL_UI_KEY_UP = 0x11, ZL_UI_KEY_DOWN = 0x12, ZL_UI_KEY_RIGHT = 0x13, ZL_UI_KEY_LEFT = 0x14,
	ZL_UI_KEY_ESC = 0x1B, ZL_UI_KEY_DEL = 0x7F, ZL_UI_KEY_BACKSPACE = 0x08, ZL_UI_KEY_ENTER = 0x0A,
	ZL_UI_KEY_NEXT = 0x09, ZL_UI_KEY_PREV = 0x0B, ZL_UI_KEY_HOME = 0x02, ZL_UI_KEY_END = 0x03
};

struct zl_ui_event {
	uint8_t code;
	zl_ui_obj *target;                         /* object the event happened on */
	zl_coord x, y;                             /* pointer point (screen) */
	uint32_t key;
	int32_t param;                             /* widget specific (index of a cell, item...) */
};

typedef void (*zl_ui_cb)(zl_ui_obj *o, zl_ui_event *e);

typedef struct {
	zl_color bg, bg2, border, text, accent;   /* bg2: gradient end; accent: indicators */
	const zl_ui_font *font;
	uint8_t bg_opa, border_w, radius, pad, gap, opa, shadow, grad;   /* grad 1 = top->bottom */
	uint8_t text_align;                        /* ZL_UI_ALIGN_LEFT/CENTER/RIGHT */
	uint8_t pad_v;                             /* vertical pad; 255 = same as pad */
} zl_ui_style;

typedef struct zl_ui_class {
	const char *name;
	uint16_t size;                             /* bytes of the object struct */
	void (*init)(zl_ui_obj *o);                /* after the base object is made */
	void (*style)(zl_ui_obj *o);               /* (re)apply theme */
	void (*draw)(zl_ui_obj *o, zl_ui_draw *d); /* after the box is drawn */
	void (*draw_post)(zl_ui_obj *o, zl_ui_draw *d);   /* after children */
	void (*event)(zl_ui_obj *o, zl_ui_event *e);
	void (*content)(zl_ui_obj *o, zl_coord *w, zl_coord *h);   /* inner size it wants */
	void (*destroy)(zl_ui_obj *o);
	void (*layout)(zl_ui_obj *o);              /* after its area is known (place parts) */
	uint8_t value;                             /* 1 = struct starts with zl_ui_valobj fields */
	uint8_t keep_size;                         /* 1 = not stretched by ZL_UI_PLACE_STRETCH */
	uint8_t own_press;                         /* 1 = redraws itself on PRESSED / RELEASED, only the part it needs */
	uint8_t touch_only;                        /* 1 = keys and encoder don't stop on it */
	uint8_t ghost;                             /* touches go through it */
	void (*set)(zl_ui_obj *o, int32_t v, bool anim);   /* zl_ui_set_value: it moves by itself, not value by value */
	void (*changed)(zl_ui_obj *o);             /* value set by code: redraw only what changed (NULL = all) */
} zl_ui_class;

/* Object flags */
enum {
	ZL_UI_HIDDEN = 1 << 0, ZL_UI_CLICKABLE = 1 << 1, ZL_UI_SCROLLABLE = 1 << 2,
	ZL_UI_CHECKABLE = 1 << 3, ZL_UI_CHECKED = 1 << 4, ZL_UI_PRESSED = 1 << 5,
	ZL_UI_FOCUSED = 1 << 6, ZL_UI_DISABLED = 1 << 7, ZL_UI_FLOATING = 1 << 8,
	ZL_UI_NO_CLIP = 1 << 9, ZL_UI_BUBBLE = 1 << 10, ZL_UI_SCROLL_X = 1 << 11,
	ZL_UI_SNAP = 1 << 12, ZL_UI_FOCUSABLE = 1 << 13, ZL_UI_PRESS_LOCK = 1 << 14,
	ZL_UI_NO_PRESS_STYLE = 1 << 15
};

enum { ZL_UI_ALIGN_LEFT, ZL_UI_ALIGN_CENTER, ZL_UI_ALIGN_RIGHT };

/* Where an absolutely placed child sits in its parent (then x, y move it from there). */
enum {
	ZL_UI_AT_TOP_LEFT, ZL_UI_AT_TOP_MID, ZL_UI_AT_TOP_RIGHT,
	ZL_UI_AT_LEFT_MID, ZL_UI_AT_CENTER, ZL_UI_AT_RIGHT_MID,
	ZL_UI_AT_BOTTOM_LEFT, ZL_UI_AT_BOTTOM_MID, ZL_UI_AT_BOTTOM_RIGHT
};

/* Layout of the children */
enum { ZL_UI_LAYOUT_NONE, ZL_UI_LAYOUT_ROW, ZL_UI_LAYOUT_COLUMN, ZL_UI_LAYOUT_GRID };
enum { ZL_UI_PLACE_START, ZL_UI_PLACE_CENTER, ZL_UI_PLACE_END, ZL_UI_PLACE_BETWEEN,
       ZL_UI_PLACE_EVENLY, ZL_UI_PLACE_STRETCH };

struct zl_ui_obj {
	const zl_ui_class *cls;
	zl_ui_obj *parent, *child, *next;          /* first child, next sibling (drawn in order) */
	zl_ui_area a;                              /* on screen, after layout */
	zl_coord x, y, w, h;                       /* asked position / size (px, PCT, CONTENT) */
	zl_coord min_w, max_w;
	zl_coord scroll_x, scroll_y;
	zl_coord content_w, content_h;           /* size of the children (for scrolling) */
	uint16_t flags;
	uint8_t at, layout, place, cross;
	uint8_t wrap : 1;                          /* layout wraps to more lines */
	uint8_t own_bar : 1;                       /* internal: a scroll bar widget follows it */
	uint8_t dying : 1;                         /* internal: deleted, waiting to be freed */
	uint8_t colored : 1;                       /* internal: has colors of its own (zl_ui_set_color) */
	uint8_t extra : 1;                         /* internal: has margins, a grid or a cell */
	uint8_t rtl : 1;                           /* zl_ui_set_rtl */
	uint8_t bound : 1;                         /* internal: follows a variable (zl_ui_bind_...) */
	uint8_t looked : 1;                        /* internal: has a look of its own (zl_ui_look_...) */
	uint8_t grow;
	uint8_t fxed : 1;                          /* internal: turned, blurred... (zl_ui_fx_...) */
	zl_ui_style st;
	zl_ui_cb cb;
	void *user;
};

/* ------------------------------------------------------------------ theme */

typedef struct {
	zl_color bg, surface, surface2, primary, on_primary, text, muted, border,
	         success, warning, danger, shadow;
	uint8_t radius, pad, gap, border_w, shadow_size, dark;
	const zl_ui_font *small, *normal, *large, *title, *huge;
	zl_coord touch;                            /* smallest touch target (px) */
} zl_ui_theme;

/* Pick sizes from the screen (small MCU screen ... big phone) and light or dark colors. */
void zl_ui_theme_auto(zl_ui_theme *t, zl_coord screen_w, zl_coord screen_h, bool dark);
void zl_ui_set_theme(const zl_ui_theme *t);    /* re-styles every object */
const zl_ui_theme *zl_ui_theme_get(void);

/* Ready themes. zl_ui_use_theme(id) switches the running app at once; zl_ui_theme_preset fills
 * a theme you can change further (then zl_ui_set_theme). zl_ui_theme_names() is "Light\nDark\n..."
 * for a dropdown or roller, in id order, so a theme picker is one line. */
enum {
	ZL_UI_THEME_LIGHT, ZL_UI_THEME_DARK, ZL_UI_THEME_AMOLED, ZL_UI_THEME_HIGH_CONTRAST, ZL_UI_THEME_ZEROLAG,
	ZL_UI_THEME_OCEAN, ZL_UI_THEME_DEEP_SEA, ZL_UI_THEME_FOREST, ZL_UI_THEME_NIGHT_FOREST, ZL_UI_THEME_SUNSET,
	ZL_UI_THEME_EMBER, ZL_UI_THEME_ARCTIC, ZL_UI_THEME_PAPER, ZL_UI_THEME_RETRO, ZL_UI_THEME_MONO,
	ZL_UI_THEME_ROSE, ZL_UI_THEME_LAVENDER, ZL_UI_THEME_GRAPE_NIGHT, ZL_UI_THEME_COFFEE, ZL_UI_THEME_MINT,
	ZL_UI_THEME_COUNT
};
void zl_ui_theme_preset(zl_ui_theme *t, zl_coord screen_w, zl_coord screen_h, uint8_t id);
void zl_ui_use_theme(uint8_t id);
const char *zl_ui_theme_name(uint8_t id);
const char *zl_ui_theme_names(void);

/* ------------------------------------------------------------------ core */

/* pool = your memory for objects and text (NULL + 0 = malloc if ZL_UI_USE_MALLOC). 0 = ok. */
int  zl_ui_init(zl_ui_display *disp, void *pool, size_t pool_size);
/* Change zl_ui_display.visible at run time (another shape, a new rotation); NULL = all.
 * The whole screen is drawn again. */
void zl_ui_display_set_visible(const uint16_t *rows);
zl_ui_display *zl_ui_display_get(void);
zl_ui_obj *zl_ui_screen(void);                 /* the active screen */
zl_ui_obj *zl_ui_top_layer(void);              /* above the screen: popups, toasts */
zl_ui_obj *zl_ui_screen_create(void);          /* a new screen (not shown yet) */
void zl_ui_screen_load(zl_ui_obj *scr);
/* The same with a movement. MOVE: both screens move; OVER: the new one comes over the old one;
 * AWAY: the old one leaves and shows the new one; FADE. The name says where they move to.
 * del_old: free the old screen when it is gone. No touch until it is over (ms, 0 = at once). */
enum { ZL_UI_SCR_NONE, ZL_UI_SCR_FADE, ZL_UI_SCR_MOVE_LEFT, ZL_UI_SCR_MOVE_RIGHT, ZL_UI_SCR_MOVE_UP, ZL_UI_SCR_MOVE_DOWN,
       ZL_UI_SCR_OVER_LEFT, ZL_UI_SCR_OVER_RIGHT, ZL_UI_SCR_OVER_UP, ZL_UI_SCR_OVER_DOWN,
       ZL_UI_SCR_AWAY_LEFT, ZL_UI_SCR_AWAY_RIGHT, ZL_UI_SCR_AWAY_UP, ZL_UI_SCR_AWAY_DOWN };
void zl_ui_screen_load_anim(zl_ui_obj *scr, uint8_t anim, uint32_t ms, bool del_old);
bool zl_ui_screen_moving(void);

/* Port calls: input as it comes, and tick from the main loop. */
void zl_ui_pointer(zl_coord x, zl_coord y, bool down);
void zl_ui_key(uint32_t key);
/* A touch panel with two fingers: call this instead of zl_ui_pointer. n = fingers down (0, 1, 2);
 * x[0], y[0] is the first one. Two fingers send PINCH and ROTATE to the widget between them and
 * to all around it. */
void zl_ui_touch(const zl_coord *x, const zl_coord *y, int n);
/* A mouse: where it is while no button is down (then zl_ui_pointer). x < 0 = it left the screen.
 * Sends HOVER_IN and HOVER_OUT, and shows ZL_UI_STATE_HOVER of zl_ui_look_... */
void zl_ui_hover(zl_coord x, zl_coord y);
/* Keys NEXT and PREV stay inside this object (a dialog, one page of an encoder menu); NULL = all */
void zl_ui_focus_group(zl_ui_obj *o);
/* Several tasks (FreeRTOS...): give a function that takes and gives back a RECURSIVE mutex. zl_ui_tick
 * holds it while it works; every other task calls zl_ui_lock() before and zl_ui_unlock() after it uses
 * zerolag-ui. Or it only leaves a job: zl_ui_async(fn, user) runs fn in the next zl_ui_tick. */
void zl_ui_set_lock(void (*lock)(bool take));
void zl_ui_lock(void);
void zl_ui_unlock(void);
bool zl_ui_async(void (*fn)(void *user), void *user);   /* false = 16 jobs are waiting already */
void zl_ui_tick(uint32_t now_ms);              /* timers, animations, long press, then refresh */
void zl_ui_refresh(void);                      /* draw what changed now */
uint32_t zl_ui_now(void);
void zl_ui_set_render_on_input(bool on);       /* default on: draw right after each input */

typedef struct { uint32_t frames, flushes, px_drawn, last_render_us; } zl_ui_stats;
const zl_ui_stats *zl_ui_stats_get(void);
/* Pictures a second, pixels, time of the last one (with zl_ui_set_clock_us) and memory in the
 * corner of the screen, over everything; touches go through it. */
void zl_ui_monitor(bool on);
/* A picture of an object as it looks now, with everything inside. px: width x height pixels in
 * RGB565 or XRGB8888. false = not laid out yet, or px is too small. */
bool zl_ui_snapshot(zl_ui_obj *o, uint8_t fmt, void *px, size_t bytes);
/* More than one display: zerolag-ui works for one at a time. Keep zl_ui_context_size() bytes for
 * each, then: zl_ui_context(a, NULL) keeps the first and starts empty (zl_ui_init with another
 * display and another pool), zl_ui_context(b, a) keeps the second and goes back to the first. */
size_t zl_ui_context_size(void);
void zl_ui_context(void *save, const void *load);
void zl_ui_set_clock_us(uint32_t (*us)(void)); /* optional, for render time in stats */

/* Memory */
void *zl_ui_alloc(size_t n);
void  zl_ui_free(void *p);
typedef struct { size_t total, used, max_used, free_big; } zl_ui_mem_info;
void  zl_ui_mem_get(zl_ui_mem_info *m);
char *zl_ui_strdup(const char *s);

/* Objects */
zl_ui_obj *zl_ui_obj_create(zl_ui_obj *parent);            /* plain container */
zl_ui_obj *zl_ui_obj_make(const zl_ui_class *c, zl_ui_obj *parent);   /* for widget makers */
void zl_ui_obj_del(zl_ui_obj *o);
void zl_ui_obj_clean(zl_ui_obj *o);                        /* delete all children */
void zl_ui_set_pos(zl_ui_obj *o, zl_coord x, zl_coord y);
void zl_ui_set_size(zl_ui_obj *o, zl_coord w, zl_coord h);
void zl_ui_set_at(zl_ui_obj *o, uint8_t at, zl_coord dx, zl_coord dy);
/* Grid: sizes of the columns and rows in px, ZL_UI_PCT, ZL_UI_CONTENT or ZL_UI_FR(n) (n parts of
 * what is left); the arrays are copied. Rows that are not given are as high as their content. The
 * space between is the gap of zl_ui_set_pad. Children fill the cells one after another, or say
 * where they are: zl_ui_set_cell. place: ZL_UI_PLACE_STRETCH (default), START, CENTER, END. */
#define ZL_UI_FR(n)     ((zl_coord)(-20000 - (n)))
bool zl_ui_set_grid(zl_ui_obj *o, const zl_coord *cols, int n_cols, const zl_coord *rows, int n_rows);
void zl_ui_set_cell(zl_ui_obj *child, int col, int row, int cols, int rows);
void zl_ui_set_cell_place(zl_ui_obj *child, uint8_t across, uint8_t down);
void zl_ui_set_margin(zl_ui_obj *o, int left, int top, int right, int bottom);
void zl_ui_set_min_size(zl_ui_obj *o, zl_coord w, zl_coord h);      /* 0 = no limit */
void zl_ui_set_max_size(zl_ui_obj *o, zl_coord w, zl_coord h);
/* Right to left for Urdu, Arabic, Hebrew: the places of everything inside are mirrored. What a
 * widget draws itself (a slider, a chart) stays. */
void zl_ui_set_rtl(zl_ui_obj *o, bool on);
void zl_ui_set_layout(zl_ui_obj *o, uint8_t layout, uint8_t place, uint8_t cross, bool wrap);
void zl_ui_set_grow(zl_ui_obj *o, uint8_t grow);
void zl_ui_set_flag(zl_ui_obj *o, uint16_t f, bool on);
bool zl_ui_has_flag(const zl_ui_obj *o, uint16_t f);
void zl_ui_set_hidden(zl_ui_obj *o, bool hidden);
void zl_ui_set_cb(zl_ui_obj *o, zl_ui_cb cb, void *user);
void zl_ui_invalidate(zl_ui_obj *o);
void zl_ui_invalidate_area(const zl_ui_area *a);
void zl_ui_relayout(void);                                 /* mark layout to be redone */
void zl_ui_send(zl_ui_obj *o, uint8_t code, int32_t param);
zl_coord zl_ui_width(const zl_ui_obj *o);
zl_coord zl_ui_height(const zl_ui_obj *o);
zl_ui_obj *zl_ui_child(const zl_ui_obj *o, int idx);
int  zl_ui_child_count(const zl_ui_obj *o);
void zl_ui_scroll_to(zl_ui_obj *o, zl_coord x, zl_coord y, bool anim);
void zl_ui_scroll_into_view(zl_ui_obj *child, bool anim);
void zl_ui_focus(zl_ui_obj *o);
zl_ui_obj *zl_ui_focused(void);
void zl_ui_move_to_front(zl_ui_obj *o);

/* Style setters (each invalidates) */
void zl_ui_set_bg(zl_ui_obj *o, zl_color c, uint8_t opa);
void zl_ui_set_gradient(zl_ui_obj *o, zl_color c2);
void zl_ui_set_border(zl_ui_obj *o, zl_color c, uint8_t width);
void zl_ui_set_radius(zl_ui_obj *o, uint8_t r);
void zl_ui_set_pad(zl_ui_obj *o, uint8_t pad, uint8_t gap);
void zl_ui_set_pad_v(zl_ui_obj *o, uint8_t pad_v);
void zl_ui_set_text_color(zl_ui_obj *o, zl_color c);       /* also for the texts inside it, unless they have their own */
void zl_ui_set_font(zl_ui_obj *o, const zl_ui_font *f);
void zl_ui_set_text_align(zl_ui_obj *o, uint8_t align);
void zl_ui_set_accent(zl_ui_obj *o, zl_color c);
void zl_ui_set_opa(zl_ui_obj *o, uint8_t opa);
void zl_ui_set_shadow(zl_ui_obj *o, uint8_t size);

/* A color of one part of one widget (docs/widgets.md, "Colors of the parts"). The widget and
 * everything inside it use c in place of that theme color; the rest of the app keeps the theme.
 * It costs 16 bytes of the pool per color you set (32-bit chips) and nothing for other widgets, stays
 * after a theme switch, and goes away with the widget.
 *   zl_ui_set_color(slider, ZL_UI_C_PRIMARY, 0xff8800);     the filled part
 *   zl_ui_set_color(slider, ZL_UI_C_TRACK, 0x333333);       the empty part
 *   zl_ui_set_color(slider, ZL_UI_C_KNOB, 0xffe0b0);        the knob */
enum {
	ZL_UI_C_BACK,          /* the widget's own box (a button's face, a card, behind a slider) */
	ZL_UI_C_EDGE,          /* its frame */
	ZL_UI_C_TEXT,          /* its text, like zl_ui_set_text_color */
	ZL_UI_C_PRIMARY,       /* filled, chosen and switched-on parts */
	ZL_UI_C_ON_PRIMARY,    /* text and signs on those */
	ZL_UI_C_TRACK,         /* the empty part of a slider, switch, gauge... */
	ZL_UI_C_KNOB,          /* knob of a slider or switch, star of a rating */
	ZL_UI_C_SURFACE, ZL_UI_C_SURFACE2, ZL_UI_C_BORDER, ZL_UI_C_MUTED,      /* the theme colors of these names */
	ZL_UI_C_SUCCESS, ZL_UI_C_WARNING, ZL_UI_C_DANGER,
	ZL_UI_C_COUNT
};
bool zl_ui_set_color(zl_ui_obj *o, uint8_t part, zl_color c);   /* false = no memory */
void zl_ui_clear_colors(zl_ui_obj *o);                     /* back to the theme (all parts of o) */

/* Timers and animations (static arrays) */
typedef void (*zl_ui_timer_cb)(void *user);
int  zl_ui_timer_add(uint32_t period_ms, zl_ui_timer_cb cb, void *user);   /* id or -1 */
void zl_ui_timer_del(int id);
enum { ZL_UI_EASE_LINEAR, ZL_UI_EASE_OUT, ZL_UI_EASE_IN_OUT, ZL_UI_EASE_BOUNCE,
       ZL_UI_EASE_IN, ZL_UI_EASE_BACK,         /* slowly off; a little too far and back */
       ZL_UI_EASE_CURVE = 16 };                /* and after it: zl_ui_ease_curve */
/* A curve of your own, as cubic-bezier(x1, y1, x2, y2) in CSS. slot 0 to 3; returns the ease. */
#define ZL_UI_CURVES 4
uint8_t zl_ui_ease_curve(int slot, float x1, float y1, float x2, float y2);
typedef void (*zl_ui_anim_cb)(zl_ui_obj *o, int32_t v);
int  zl_ui_anim(zl_ui_obj *o, zl_ui_anim_cb cb, int32_t from, int32_t to, uint32_t ms,
                uint8_t ease, bool repeat);
void zl_ui_anim_stop(zl_ui_obj *o, zl_ui_anim_cb cb);       /* cb NULL = all of o */

/* ------------------------------------------------------------------ drawing (for custom widgets) */

/* Images, row after row from the top left.
 *   ARGB8888  uint32_t per pixel, alpha used        RGB565  uint16_t per pixel
 *   A8        one byte alpha per pixel, one color (the tint, else the text color)
 * and to save flash (bytes; a row always starts on a new byte):
 *   RGB888    3 bytes R, G, B                       RGB332  1 byte, 256 fixed colors
 *   L8        1 byte gray
 *   I1 I2 I4 I8  palette: 2, 4, 16 or 256 colors of 4 bytes (B, G, R, A) first, then
 *             1, 2, 4 or 8 bits per pixel, the left pixel in the highest bits
 *   A1        1 bit per pixel, one color like A8, the left pixel in the highest bit
 * and packed (exact, drawn straight from flash, no memory): RLE565, RLE_I8 (256 colors), RLE8888.
 *   RLE_I8: the palette first. Then for each row where it starts (4 bytes, low byte first), then the
 *   rows: a byte n below 128: n + 1 pixels follow; from 128: the next pixel n - 126 times. */
enum { ZL_UI_IMG_ARGB8888, ZL_UI_IMG_RGB565, ZL_UI_IMG_A8, ZL_UI_IMG_RGB888, ZL_UI_IMG_RGB332, ZL_UI_IMG_L8,
	ZL_UI_IMG_I1, ZL_UI_IMG_I2, ZL_UI_IMG_I4, ZL_UI_IMG_I8, ZL_UI_IMG_A1,
	ZL_UI_IMG_RLE565, ZL_UI_IMG_RLE_I8, ZL_UI_IMG_RLE8888 };
typedef struct { uint16_t w, h; uint8_t fmt; const void *data; } zl_ui_image_dsc;

struct zl_ui_draw {
	void *buf; uint8_t fmt;
	zl_ui_area buf_a;                          /* screen area the buffer holds */
	zl_ui_area clip;
	uint8_t opa;
	const struct zl_ui_gpu *gpu;               /* from the display, NULL = CPU only */
	const uint16_t *vis;                       /* display's visible rows (x0, x1 per row) or NULL */
};

/* ------------------------------------------------------------------ GPU (optional)
 *
 * A GPU or 2D engine plugs in here. Every function is optional and returns true when
 * it drew, false to let the CPU draw the same thing (so the CPU path always works).
 * opa is already multiplied with d->opa, and the GPU must keep to d->clip.
 *
 * Two kinds:
 *  - 2D engines that work on the CPU draw buffer (STM32 DMA2D, ESP32-P4 PPA): give
 *    fill (and image). The CPU keeps drawing rounded corners, text and the rest.
 *  - full renderers (OpenGL ES 2): set full = true and give every function. They draw
 *    into their own target (an FBO), so d->buf is never touched. */
typedef struct zl_ui_gpu zl_ui_gpu;
struct zl_ui_gpu {
	const char *name;
	bool full;                                 /* draws everything, not in d->buf */
	uint32_t min_px;                           /* smaller fills stay on the CPU (setup cost) */
	void (*begin)(const zl_ui_gpu *g, zl_ui_draw *d);   /* before a buffer is drawn */
	void (*end)(const zl_ui_gpu *g, zl_ui_draw *d);     /* after, before flush: finish the GPU work */
	bool (*fill)(const zl_ui_gpu *g, zl_ui_draw *d, const zl_ui_area *a, zl_color c, uint8_t opa);
	bool (*rect)(const zl_ui_gpu *g, zl_ui_draw *d, const zl_ui_area *a, zl_color top, zl_color bottom,
	             bool grad, uint8_t opa, int radius);
	bool (*border)(const zl_ui_gpu *g, zl_ui_draw *d, const zl_ui_area *a, zl_color c, uint8_t opa, int radius, int width);
	bool (*shadow)(const zl_ui_gpu *g, zl_ui_draw *d, const zl_ui_area *a, zl_color c, uint8_t opa, int radius, int size);
	bool (*arc)(const zl_ui_gpu *g, zl_ui_draw *d, int cx, int cy, int r, int width, int start_deg, int sweep_deg,
	            zl_color c, uint8_t opa, bool round);
	bool (*line)(const zl_ui_gpu *g, zl_ui_draw *d, int x0, int y0, int x1, int y1, int width, zl_color c, uint8_t opa);
	/* One glyph of font f (4 bits per pixel) with its top left at x, y. */
	bool (*glyph)(const zl_ui_gpu *g, zl_ui_draw *d, int x, int y, const struct zl_ui_font *f,
	              const zl_ui_glyph *gl, zl_color c, uint8_t opa);
	bool (*image)(const zl_ui_gpu *g, zl_ui_draw *d, int x, int y, const zl_ui_image_dsc *img, zl_color tint, uint8_t opa);
	void *user;
};

bool zl_ui_area_clip(zl_ui_area *out, const zl_ui_area *a, const zl_ui_area *b);
void zl_ui_draw_rect(zl_ui_draw *d, const zl_ui_area *a, zl_color c, uint8_t opa, int radius);
void zl_ui_draw_rect_grad(zl_ui_draw *d, const zl_ui_area *a, zl_color top, zl_color bottom, uint8_t opa, int radius);
void zl_ui_draw_border(zl_ui_draw *d, const zl_ui_area *a, zl_color c, uint8_t opa, int radius, int width);
void zl_ui_draw_shadow(zl_ui_draw *d, const zl_ui_area *a, zl_color c, uint8_t opa, int radius, int size);
void zl_ui_draw_shadow_at(zl_ui_draw *d, const zl_ui_area *a, zl_color c, uint8_t opa, int radius, int size, int dx, int dy);
/* A gradient with 2 to 4 colors. at: where each color is, 0 (start) to 255 (end), rising.
 * LINEAR: angle in degrees, 0 = to the right, 90 = down. RADIAL: from the middle to the
 * corners. CONIC: around the middle, starting at angle. */
enum { ZL_UI_GRAD_LINEAR, ZL_UI_GRAD_RADIAL, ZL_UI_GRAD_CONIC };
#define ZL_UI_STOPS 4
typedef struct { uint8_t kind, stops; int16_t angle; zl_color color[ZL_UI_STOPS]; uint8_t at[ZL_UI_STOPS]; } zl_ui_gradient;
void zl_ui_draw_gradient(zl_ui_draw *d, const zl_ui_area *a, const zl_ui_gradient *g, uint8_t opa, int radius);
void zl_ui_draw_circle(zl_ui_draw *d, int cx, int cy, int r, zl_color c, uint8_t opa);
void zl_ui_draw_arc(zl_ui_draw *d, int cx, int cy, int r, int width, int start_deg, int end_deg,
                    zl_color c, uint8_t opa, bool round_ends);
void zl_ui_draw_line(zl_ui_draw *d, int x0, int y0, int x1, int y1, int width, zl_color c, uint8_t opa);
void zl_ui_draw_px(zl_ui_draw *d, int x, int y, zl_color c, uint8_t opa);
/* Text in box a. flags: ZL_UI_TEXT_WRAP / ZL_UI_TEXT_DOTS / ZL_UI_TEXT_VCENTER */
enum { ZL_UI_TEXT_WRAP = 1, ZL_UI_TEXT_DOTS = 2, ZL_UI_TEXT_VCENTER = 4 };
void zl_ui_draw_text(zl_ui_draw *d, const zl_ui_area *a, const char *s, const zl_ui_font *f,
                     zl_color c, uint8_t opa, uint8_t align, uint8_t flags);
void zl_ui_text_size(const char *s, const zl_ui_font *f, zl_coord max_w, bool wrap, zl_coord *w, zl_coord *h);
int  zl_ui_text_width(const char *s, const zl_ui_font *f, int n_bytes);

/* one pixel as 0xAARRGGBB; for A8 and A1 only the alpha is set */
uint32_t zl_ui_image_pixel(const zl_ui_image_dsc *img, int x, int y);
void zl_ui_draw_image(zl_ui_draw *d, int x, int y, const zl_ui_image_dsc *img, zl_color tint, uint8_t opa);
/* turned (tenths of a degree, clockwise) and zoomed (256 = 100 %) around its middle cx, cy; smooth */
void zl_ui_draw_image_turned(zl_ui_draw *d, int cx, int cy, const zl_ui_image_dsc *img, int angle, int zoom, zl_color tint, uint8_t opa);
/* Text on a circle. mid: where the middle of the text is, degrees, 0 = right, 90 = below.
 * inward: the feet of the letters point away from the middle of the circle (for text at the bottom). */
void zl_ui_draw_text_arc(zl_ui_draw *d, int cx, int cy, int r, int mid, bool inward, const char *s, const zl_ui_font *f, zl_color c, uint8_t opa);

zl_color zl_ui_mix(zl_color a, zl_color b, uint8_t t);     /* t 0 = a, 255 = b */
zl_color zl_ui_lighten(zl_color c, uint8_t t);
zl_color zl_ui_darken(zl_color c, uint8_t t);
zl_color zl_ui_hsv(uint16_t h, uint8_t s, uint8_t v);       /* h 0..359, s v 0..100 */

/* ------------------------------------------------------------------ widgets: basic */

zl_ui_obj *zl_ui_label_create(zl_ui_obj *parent, const char *text);
void zl_ui_label_set_text(zl_ui_obj *l, const char *text);
void zl_ui_label_set_textf(zl_ui_obj *l, const char *fmt, ...);
/* Px between letters and between lines (also negative); lines under or through the text. */
enum { ZL_UI_UNDERLINE = 1, ZL_UI_STRIKE = 2 };
void zl_ui_label_set_spacing(zl_ui_obj *l, int8_t letter, int8_t line);
void zl_ui_label_set_decor(zl_ui_obj *l, uint8_t decor);
/* Pieces of the text in their own color: "Speed [#ff8800]1450[/] rpm" ([[ = a real [). Also for
 * later zl_ui_label_set_text. Letters that join (Hindi, Urdu) keep one color and no spacing. */
void zl_ui_label_set_markup(zl_ui_obj *l, bool on);
const char *zl_ui_label_get_text(const zl_ui_obj *l);
enum { ZL_UI_LABEL_WRAP, ZL_UI_LABEL_CLIP, ZL_UI_LABEL_DOTS, ZL_UI_LABEL_SCROLL };
void zl_ui_label_set_mode(zl_ui_obj *l, uint8_t mode);

zl_ui_obj *zl_ui_button_create(zl_ui_obj *parent, const char *text);   /* text NULL = empty */
zl_ui_obj *zl_ui_button_label(zl_ui_obj *b);
enum { ZL_UI_BTN_FILLED, ZL_UI_BTN_OUTLINE, ZL_UI_BTN_TEXT, ZL_UI_BTN_DANGER, ZL_UI_BTN_ROUND };
void zl_ui_button_set_kind(zl_ui_obj *b, uint8_t kind);

zl_ui_obj *zl_ui_checkbox_create(zl_ui_obj *parent, const char *text);
zl_ui_obj *zl_ui_radio_create(zl_ui_obj *parent, const char *text);    /* one per parent is on */
zl_ui_obj *zl_ui_switch_create(zl_ui_obj *parent);
bool zl_ui_is_checked(const zl_ui_obj *o);
void zl_ui_set_checked(zl_ui_obj *o, bool on);

zl_ui_obj *zl_ui_led_create(zl_ui_obj *parent, zl_color c);
void zl_ui_led_set(zl_ui_obj *led, uint8_t brightness);    /* 0 off .. 255 full */

zl_ui_obj *zl_ui_divider_create(zl_ui_obj *parent, bool vertical);
zl_ui_obj *zl_ui_badge_create(zl_ui_obj *parent, int count);   /* small number bubble */
void zl_ui_badge_set(zl_ui_obj *b, int count);
zl_ui_obj *zl_ui_chip_create(zl_ui_obj *parent, const char *text, bool closable);
zl_ui_obj *zl_ui_card_create(zl_ui_obj *parent);
zl_ui_obj *zl_ui_image_create(zl_ui_obj *parent, const zl_ui_image_dsc *img);
void zl_ui_image_set_tint(zl_ui_obj *im, zl_color c);
void zl_ui_image_set_src(zl_ui_obj *im, const zl_ui_image_dsc *img);   /* another picture; stops an animation */
/* Animation (a GIF, for example): n pictures of the same size, each shown ms[i] milliseconds
 * (ms NULL: 100 each). frames and ms stay yours and must stay there. */
void zl_ui_image_set_frames(zl_ui_obj *im, const zl_ui_image_dsc *frames, const uint16_t *ms, int n, bool repeat);
zl_ui_obj *zl_ui_icon_create(zl_ui_obj *parent, const char *symbol, const zl_ui_font *f);
/* Turn and zoom: angle in tenths of a degree, zoom 256 = 100 %, 0 = as big as the widget allows.
 * Both can be given to zl_ui_anim() as they are. The widget keeps its size and cuts what is outside. */
void zl_ui_image_set_angle(zl_ui_obj *im, int32_t angle);
void zl_ui_image_set_zoom(zl_ui_obj *im, int32_t zoom);
void zl_ui_image_set_pinch(zl_ui_obj *im, bool on);      /* two fingers zoom and turn it (zl_ui_touch) */
/* A picture that is a button: CLICKED. pressed, checked: other pictures, or NULL. With a checked
 * picture it stays on when it is clicked (zl_ui_is_checked, VALUE_CHANGED). */
zl_ui_obj *zl_ui_imgbutton_create(zl_ui_obj *parent, const zl_ui_image_dsc *img, const zl_ui_image_dsc *pressed, const zl_ui_image_dsc *checked);
/* Text on a circle as big as the widget (see zl_ui_draw_text_arc). */
zl_ui_obj *zl_ui_arctext_create(zl_ui_obj *parent, const char *text, int mid, bool inward);
void zl_ui_arctext_set_text(zl_ui_obj *at, const char *text);
void zl_ui_arctext_set_angle(zl_ui_obj *at, int32_t mid);
zl_ui_obj *zl_ui_line_create(zl_ui_obj *parent, const zl_coord *xy, int n_points, int width);   /* xy pairs, local */
void zl_ui_line_set_dash(zl_ui_obj *line, uint8_t dash, uint8_t gap);     /* px; 0, 0 = solid */
zl_ui_obj *zl_ui_avatar_create(zl_ui_obj *parent, const char *initials, zl_color c);

/* ------------------------------------------------------------------ widgets: values */

zl_ui_obj *zl_ui_slider_create(zl_ui_obj *parent, int32_t min, int32_t max, int32_t val);
zl_ui_obj *zl_ui_range_create(zl_ui_obj *parent, int32_t min, int32_t max, int32_t lo, int32_t hi);
void zl_ui_range_get(const zl_ui_obj *r, int32_t *lo, int32_t *hi);
zl_ui_obj *zl_ui_bar_create(zl_ui_obj *parent, int32_t min, int32_t max, int32_t val);
zl_ui_obj *zl_ui_arc_create(zl_ui_obj *parent, int32_t min, int32_t max, int32_t val);   /* draggable */
zl_ui_obj *zl_ui_knob_create(zl_ui_obj *parent, int32_t min, int32_t max, int32_t val);
zl_ui_obj *zl_ui_progress_ring_create(zl_ui_obj *parent, int32_t percent);
zl_ui_obj *zl_ui_spinbox_create(zl_ui_obj *parent, int32_t min, int32_t max, int32_t val, int32_t step);
zl_ui_obj *zl_ui_rating_create(zl_ui_obj *parent, int stars, int val);
zl_ui_obj *zl_ui_segmented_create(zl_ui_obj *parent, const char *items);   /* "A\nB\nC" */
zl_ui_obj *zl_ui_stepper_create(zl_ui_obj *parent, int steps, int current);
zl_ui_obj *zl_ui_colorpicker_create(zl_ui_obj *parent, uint16_t hue);
zl_color zl_ui_colorpicker_get(const zl_ui_obj *cp);
zl_ui_obj *zl_ui_joystick_create(zl_ui_obj *parent);       /* value: x,y -100..100 */
void zl_ui_joystick_get(const zl_ui_obj *j, int *x, int *y);          /* event VALUE_CHANGED; 0, 0 when it is let go */
zl_ui_obj *zl_ui_spinner_create(zl_ui_obj *parent);
zl_ui_obj *zl_ui_level_create(zl_ui_obj *parent, int segments, int32_t val);  /* VU meter, 0..100 */
/* Common for value widgets */
int32_t zl_ui_get_value(const zl_ui_obj *o);
void zl_ui_set_value(zl_ui_obj *o, int32_t v, bool anim);
void zl_ui_set_range(zl_ui_obj *o, int32_t min, int32_t max);

/* ------------------------------------------------------------------ widgets: text */

zl_ui_obj *zl_ui_textarea_create(zl_ui_obj *parent, const char *placeholder, bool one_line);
void zl_ui_textarea_set_text(zl_ui_obj *ta, const char *text);
const char *zl_ui_textarea_get_text(const zl_ui_obj *ta);
void zl_ui_textarea_add(zl_ui_obj *ta, const char *utf8);
void zl_ui_textarea_backspace(zl_ui_obj *ta);
void zl_ui_textarea_set_password(zl_ui_obj *ta, bool on);
void zl_ui_textarea_set_max(zl_ui_obj *ta, uint16_t max_bytes);
/* Selection, in bytes of the text. The user: hold a word, then drag; a double click takes a word.
 * What is typed takes the place of the selected text. */
void zl_ui_textarea_select(zl_ui_obj *ta, int from, int to);
bool zl_ui_textarea_selection(const zl_ui_obj *ta, int *from, int *to);      /* false = nothing selected */
void zl_ui_textarea_set_cursor(zl_ui_obj *ta, int at);
/* The clipboard is one text inside zerolag-ui. */
void zl_ui_textarea_copy(zl_ui_obj *ta, bool cut);
void zl_ui_textarea_paste(zl_ui_obj *ta);
enum { ZL_UI_KB_LOWER, ZL_UI_KB_UPPER, ZL_UI_KB_SYMBOLS, ZL_UI_KB_NUMBER };
zl_ui_obj *zl_ui_keyboard_create(zl_ui_obj *parent, zl_ui_obj *textarea);
void zl_ui_keyboard_set_target(zl_ui_obj *kb, zl_ui_obj *textarea);
void zl_ui_keyboard_set_mode(zl_ui_obj *kb, uint8_t mode);
/* Keyboards of 77 languages (src/w_kb_langs.c; only those you name are linked). With several, a key
 * goes to the next one. Add the language's font once at start: zl_ui_font_add(&zl_ui_font_deva_16).
 *   static const zl_ui_kb_lang *const langs[] = { &zl_ui_kb_en, &zl_ui_kb_hi, &zl_ui_kb_bn, &zl_ui_kb_ur };
 *   zl_ui_keyboard_set_langs(kb, langs, 4);
 * Korean joins its letters, Vietnamese and Amharic change the letter before, Japanese is kana only
 * (no kanji), Chinese is Pinyin: tap a word in the row on top. langs is not copied. */
typedef struct zl_ui_kb_lang {
	const char *id, *name, *key;               /* "hi", its own name, what the key that goes to it shows */
	const char *low, *up;                      /* rows of keys, a space between two; up NULL = no shift */
	const char *digits, *punct;                /* its own digits or NULL; the keys beside the space bar */
	bool (*compose)(zl_ui_obj *kb, zl_ui_obj *textarea, const char *key);
	bool lock;                                 /* shift stays */
} zl_ui_kb_lang;
extern const zl_ui_kb_lang zl_ui_kb_en, zl_ui_kb_es, zl_ui_kb_pt, zl_ui_kb_fr, zl_ui_kb_de, zl_ui_kb_it, zl_ui_kb_nl, zl_ui_kb_tr,
	zl_ui_kb_az, zl_ui_kb_pl, zl_ui_kb_cs, zl_ui_kb_sk, zl_ui_kb_hu, zl_ui_kb_ro, zl_ui_kb_hr, zl_ui_kb_sl, zl_ui_kb_sq, zl_ui_kb_sv,
	zl_ui_kb_fi, zl_ui_kb_no, zl_ui_kb_da, zl_ui_kb_is, zl_ui_kb_et, zl_ui_kb_lv, zl_ui_kb_lt, zl_ui_kb_id, zl_ui_kb_ms, zl_ui_kb_sw,
	zl_ui_kb_fil, zl_ui_kb_ha, zl_ui_kb_yo, zl_ui_kb_vi, zl_ui_kb_ru, zl_ui_kb_uk, zl_ui_kb_be, zl_ui_kb_bg, zl_ui_kb_sr, zl_ui_kb_mk,
	zl_ui_kb_kk, zl_ui_kb_ky, zl_ui_kb_tg, zl_ui_kb_mn, zl_ui_kb_el, zl_ui_kb_hy, zl_ui_kb_ka, zl_ui_kb_hi, zl_ui_kb_mr, zl_ui_kb_ne,
	zl_ui_kb_sa, zl_ui_kb_bn, zl_ui_kb_as, zl_ui_kb_pa, zl_ui_kb_gu, zl_ui_kb_or, zl_ui_kb_ta, zl_ui_kb_te, zl_ui_kb_kn, zl_ui_kb_ml,
	zl_ui_kb_ur, zl_ui_kb_ar, zl_ui_kb_fa, zl_ui_kb_ps, zl_ui_kb_sd, zl_ui_kb_ku, zl_ui_kb_he, zl_ui_kb_th, zl_ui_kb_am, zl_ui_kb_ko,
	zl_ui_kb_ja, zl_ui_kb_ja_kanji, zl_ui_kb_zh, zl_ui_kb_lo, zl_ui_kb_km, zl_ui_kb_my, zl_ui_kb_si, zl_ui_kb_bo, zl_ui_kb_dz;
void zl_ui_keyboard_set_langs(zl_ui_obj *kb, const zl_ui_kb_lang *const *langs, int n);
void zl_ui_keyboard_set_lang(zl_ui_obj *kb, int which);          /* 0 = the first of them */
int  zl_ui_keyboard_get_lang(const zl_ui_obj *kb);
/* Button matrix: "1\n2\n3\n\n4\n5" ("\n\n" = new row). Event param = pressed index. */
zl_ui_obj *zl_ui_buttons_create(zl_ui_obj *parent, const char *map);
void zl_ui_buttons_set_map(zl_ui_obj *bm, const char *map);
int  zl_ui_buttons_selected(const zl_ui_obj *bm);
const char *zl_ui_buttons_text(const zl_ui_obj *bm, int idx);
void zl_ui_buttons_set_checkable(zl_ui_obj *bm, bool one_checked);

/* ------------------------------------------------------------------ widgets: lists and navigation */

/* A tap on a row: CLICKED for the row, and VALUE_CHANGED for the list with param = its number (0, 1...). A menu too. */
zl_ui_obj *zl_ui_list_create(zl_ui_obj *parent);
zl_ui_obj *zl_ui_list_add(zl_ui_obj *list, const char *icon, const char *text, const char *detail);
zl_ui_obj *zl_ui_list_section(zl_ui_obj *list, const char *title);
zl_ui_obj *zl_ui_dropdown_create(zl_ui_obj *parent, const char *options, int selected);
zl_ui_obj *zl_ui_roller_create(zl_ui_obj *parent, const char *options, int selected, int rows);
int  zl_ui_get_selected(const zl_ui_obj *o);              /* dropdown, roller, segmented, tabview */
void zl_ui_set_selected(zl_ui_obj *o, int idx, bool anim);
const char *zl_ui_get_selected_text(const zl_ui_obj *o, char *buf, size_t n);
zl_ui_obj *zl_ui_tabview_create(zl_ui_obj *parent);
zl_ui_obj *zl_ui_tabview_add(zl_ui_obj *tv, const char *name);   /* returns the page */
zl_ui_obj *zl_ui_tileview_create(zl_ui_obj *parent);
zl_ui_obj *zl_ui_tileview_add(zl_ui_obj *tv);                    /* returns the tile */
zl_ui_obj *zl_ui_dots_create(zl_ui_obj *parent, int count, int current);   /* page dots */
zl_ui_obj *zl_ui_window_create(zl_ui_obj *parent, const char *title, bool back_button);
zl_ui_obj *zl_ui_window_content(zl_ui_obj *win);
zl_ui_obj *zl_ui_msgbox_create(const char *title, const char *text, const char *buttons);   /* modal */
void zl_ui_msgbox_close(zl_ui_obj *mb);
zl_ui_obj *zl_ui_toast_show(const char *text, uint32_t ms);
zl_ui_obj *zl_ui_statusbar_create(zl_ui_obj *parent);
void zl_ui_statusbar_set(zl_ui_obj *sb, const char *time, int wifi_bars, int battery_pct);
zl_ui_obj *zl_ui_menu_create(zl_ui_obj *parent, const char *title);
zl_ui_obj *zl_ui_menu_page(zl_ui_obj *menu, const char *title);   /* sub page (hidden) */
zl_ui_obj *zl_ui_menu_link(zl_ui_obj *page, const char *icon, const char *text, zl_ui_obj *to_page);
zl_ui_obj *zl_ui_menu_root(zl_ui_obj *menu);
zl_ui_obj *zl_ui_tooltip_create(zl_ui_obj *anchor, const char *text);
zl_ui_obj *zl_ui_accordion_create(zl_ui_obj *parent, const char *title, bool open);
zl_ui_obj *zl_ui_accordion_content(zl_ui_obj *acc);

/* ------------------------------------------------------------------ widgets: data and gauges */

zl_ui_obj *zl_ui_chart_create(zl_ui_obj *parent, uint8_t kind, int points);   /* line / bar / area */
enum { ZL_UI_CHART_LINE, ZL_UI_CHART_BAR, ZL_UI_CHART_AREA,
       ZL_UI_CHART_CURVE,                      /* a smooth line through the points */
       ZL_UI_CHART_STACKED,                    /* bars on top of each other */
       ZL_UI_CHART_SCATTER };                  /* dots; give each its x with zl_ui_chart_set_xy */
void zl_ui_chart_set_xy(zl_ui_obj *ch, int series, int idx, int16_t x, int16_t y);
void zl_ui_chart_range_x(zl_ui_obj *ch, int16_t min, int16_t max);
int  zl_ui_chart_series(zl_ui_obj *ch, zl_color c);       /* index or -1 (max 4); ZL_UI_COLOR_PRIMARY = theme color */
/* A finger on the chart shows a line there and the values. VALUE_CHANGED: the number of the point. */
void zl_ui_chart_set_cursor(zl_ui_obj *ch, bool on);
void zl_ui_chart_show_cursor(zl_ui_obj *ch, int point);        /* by code, -1 = none */
int  zl_ui_chart_get_cursor(const zl_ui_obj *ch);
void zl_ui_chart_push(zl_ui_obj *ch, int series, int16_t v);   /* shift in a new point */
void zl_ui_chart_set(zl_ui_obj *ch, int series, int idx, int16_t v);
void zl_ui_chart_range(zl_ui_obj *ch, int16_t min, int16_t max);
zl_ui_obj *zl_ui_sparkline_create(zl_ui_obj *parent, int points);
zl_ui_obj *zl_ui_pie_create(zl_ui_obj *parent, bool donut);
void zl_ui_pie_add(zl_ui_obj *pie, int32_t value, zl_color c);
zl_ui_obj *zl_ui_table_create(zl_ui_obj *parent, int rows, int cols);
void zl_ui_table_set(zl_ui_obj *t, int row, int col, const char *text);
void zl_ui_table_merge(zl_ui_obj *t, int row, int col, int cols);            /* one cell over some columns; 1 = back */
void zl_ui_table_cell_color(zl_ui_obj *t, int row, int col, zl_color bg, zl_color text);   /* ZL_UI_COLOR_PRIMARY = the theme's own */
void zl_ui_table_col_width(zl_ui_obj *t, int col, uint8_t share);            /* 1 = the same for all; 2 = twice as wide... */
/* Cells can be tapped: the cell gets a frame, VALUE_CHANGED with param = row * columns + column. */
void zl_ui_table_set_clickable(zl_ui_obj *t, bool on);
int  zl_ui_table_selected(const zl_ui_obj *t);                               /* the same number, -1 = none */
zl_ui_obj *zl_ui_calendar_create(zl_ui_obj *parent, int year, int month, int day);
void zl_ui_calendar_get(const zl_ui_obj *c, int *year, int *month, int *day);
void zl_ui_calendar_mark(zl_ui_obj *c, int year, int month, int day, zl_color color);      /* a dot below the day; year 0 = every year */
void zl_ui_calendar_clear_marks(zl_ui_obj *c);
/* Names in another language: 12 months, then Monday to Sunday (your array, not copied); NULL = English. */
void zl_ui_calendar_set_names(zl_ui_obj *c, const char *const *names);
zl_ui_obj *zl_ui_gauge_create(zl_ui_obj *parent, int32_t min, int32_t max, int32_t val, const char *unit);
zl_ui_obj *zl_ui_scale_create(zl_ui_obj *parent, int32_t min, int32_t max, int major, int minor, bool vertical);
zl_ui_obj *zl_ui_clock_create(zl_ui_obj *parent, int h, int m, int s);
void zl_ui_clock_set(zl_ui_obj *c, int h, int m, int s);
zl_ui_obj *zl_ui_segment_display_create(zl_ui_obj *parent, const char *text, int digit_h);   /* 7-segment */
void zl_ui_segment_display_set(zl_ui_obj *s, const char *text);
zl_ui_obj *zl_ui_battery_create(zl_ui_obj *parent, int percent, bool charging);
zl_ui_obj *zl_ui_signal_create(zl_ui_obj *parent, int bars);   /* 0..4 */
zl_ui_obj *zl_ui_thermometer_create(zl_ui_obj *parent, int32_t min, int32_t max, int32_t val);
zl_ui_obj *zl_ui_compass_create(zl_ui_obj *parent, int heading_deg);
/* A sheet to draw on with the finger. px: w x h RGB565 pixels of yours, they stay when the widget
 * is gone (fill them once: zl_ui_paint_clear); undo: the same size again, or NULL = no undo. The tool
 * bar has the tools, size, undo, clear and ten colors. VALUE_CHANGED after each stroke. To keep the
 * drawing: zl_ui_paint_image (for zl_ui_image_create), or zl_ui_snapshot. */
enum { ZL_UI_PAINT_PEN, ZL_UI_PAINT_SPRAY, ZL_UI_PAINT_ERASER, ZL_UI_PAINT_FILL, ZL_UI_PAINT_LINE, ZL_UI_PAINT_BOX, ZL_UI_PAINT_CIRCLE, ZL_UI_PAINT_TOOLS };
zl_ui_obj *zl_ui_paint_create(zl_ui_obj *parent, int w, int h, uint16_t *px, uint16_t *undo);
void zl_ui_paint_set_bar(zl_ui_obj *o, bool on);
int  zl_ui_paint_bar_height(void);                                                        /* the widget is this much higher than the sheet */
void zl_ui_paint_set_tool(zl_ui_obj *o, uint8_t tool);
void zl_ui_paint_set_color(zl_ui_obj *o, zl_color c);
void zl_ui_paint_set_size(zl_ui_obj *o, int px);
void zl_ui_paint_set_back(zl_ui_obj *o, zl_color c);                                      /* what clear and the eraser leave (white) */
void zl_ui_paint_clear(zl_ui_obj *o);
bool zl_ui_paint_undo(zl_ui_obj *o);                                                      /* again: it is back */
const zl_ui_image_dsc *zl_ui_paint_image(const zl_ui_obj *o);
zl_ui_obj *zl_ui_canvas_create(zl_ui_obj *parent, zl_coord w, zl_coord h, uint32_t *px);   /* XRGB8888 user buffer */
zl_ui_obj *zl_ui_heatmap_create(zl_ui_obj *parent, int cols, int rows, const uint8_t *cells);  /* 0..255 */

/* ------------------------------------------------------------------ widgets: readings and notices */

/* One line of text that scrolls sideways only when it is wider than the widget. Right to
 * left text (Urdu, Arabic) moves the other way. Up to ZL_UI_SHAPE_MAX characters for scripts
 * that need shaping. Speed in pixels per second: -1 = from the theme, 0 = stands still. */
zl_ui_obj *zl_ui_marquee_create(zl_ui_obj *parent, const char *text);
void zl_ui_marquee_set_text(zl_ui_obj *m, const char *text);
void zl_ui_marquee_set_speed(zl_ui_obj *m, int px_per_s);
/* A big reading with a small unit: value 235 with 1 decimal and "\xC2\xB0" "C" = 23.5 °C. Change it with
 * zl_ui_set_value (only the digits that changed are drawn again), its size with zl_ui_set_font. */
zl_ui_obj *zl_ui_bignum_create(zl_ui_obj *parent, int32_t val, int decimals, const char *unit);
void zl_ui_bignum_set_unit(zl_ui_obj *b, const char *unit);
/* Scroll bar that can be dragged. Give it the numbers of your own long content (event
 * VALUE_CHANGED, zl_ui_get_value = position 0..total - visible), or let it follow a scrollable
 * object: list, table, container. Hidden while everything fits. */
zl_ui_obj *zl_ui_scrollbar_create(zl_ui_obj *parent, bool vertical);
void zl_ui_scrollbar_set(zl_ui_obj *sb, int32_t total, int32_t visible, int32_t pos);
void zl_ui_scrollbar_attach(zl_ui_obj *sb, zl_ui_obj *target);   /* NULL = let go */
/* Banner with a sign, wrapped text and an optional close button (event CANCEL, then it
 * deletes itself). Blinking is for alarms: half a second soft, half a second in full color. */
enum { ZL_UI_ALERT_INFO, ZL_UI_ALERT_SUCCESS, ZL_UI_ALERT_WARNING, ZL_UI_ALERT_ERROR };
zl_ui_obj *zl_ui_alert_create(zl_ui_obj *parent, uint8_t kind, const char *text, bool closable);
void zl_ui_alert_set(zl_ui_obj *a, uint8_t kind, const char *text);
void zl_ui_alert_set_blink(zl_ui_obj *a, bool on);

/* ------------------------------------------------------------------ widgets: app shell
 * An icon is any text: a ZL_UI_SYM_* symbol, or NULL for none. */

/* Bar at the top: icon button (event CANCEL on the bar when tapped), title, actions on the right. */
zl_ui_obj *zl_ui_appbar_create(zl_ui_obj *parent, const char *nav_icon, const char *title);
void zl_ui_appbar_set_title(zl_ui_obj *bar, const char *title);
zl_ui_obj *zl_ui_appbar_action(zl_ui_obj *bar, const char *icon);   /* a button: give it your callback */
/* Bar at the bottom with 2 to 5 places. zl_ui_get_value / zl_ui_set_value = the chosen one, event VALUE_CHANGED. */
zl_ui_obj *zl_ui_bottomnav_create(zl_ui_obj *parent);
void zl_ui_bottomnav_add(zl_ui_obj *nav, const char *icon, const char *text);
void zl_ui_bottomnav_badge(zl_ui_obj *nav, int idx, int count);     /* 0 = none, -1 = only a dot */
/* Row of a settings page (in a list or any column): icon, title, small text below (or NULL).
 * Widgets you create in it go to its right end. */
zl_ui_obj *zl_ui_settings_row_create(zl_ui_obj *parent, const char *icon, const char *title, const char *detail);
void zl_ui_settings_row_set_detail(zl_ui_obj *row, const char *detail);
zl_ui_obj *zl_ui_settings_row_switch(zl_ui_obj *row, bool on);       /* the switch; a tap on the row flips it too */
void zl_ui_settings_row_value(zl_ui_obj *row, const char *value);    /* grey text and an arrow: opens a page */
/* On / off tile (Wi-Fi, torch...): zl_ui_is_checked, event VALUE_CHANGED; LONG_PRESSED for its settings. */
zl_ui_obj *zl_ui_tile_create(zl_ui_obj *parent, const char *icon, const char *title, bool on);
void zl_ui_tile_set_detail(zl_ui_obj *tile, const char *detail);
/* Notification shade above everything: pull it down from the top edge, push it up or ESC to
 * close. A note is swiped sideways to remove it (event CANCEL, then it deletes itself). */
zl_ui_obj *zl_ui_shade_create(void);
zl_ui_obj *zl_ui_shade_tiles(zl_ui_obj *shade);                      /* put zl_ui_tile_create() here */
zl_ui_obj *zl_ui_shade_notify(zl_ui_obj *shade, const char *icon, const char *title, const char *text, const char *time);
int  zl_ui_shade_count(const zl_ui_obj *shade);
void zl_ui_shade_clear(zl_ui_obj *shade);
void zl_ui_shade_open(zl_ui_obj *shade, bool open);
bool zl_ui_shade_is_open(const zl_ui_obj *shade);
void zl_ui_shade_set_texts(zl_ui_obj *shade, const char *clear, const char *empty);   /* "Clear all", "No notifications" */

/* ------------------------------------------------------------------ widgets that hold others */

/* Each has pages, plain objects for your widgets: zl_ui_hold_page(o, 0) and on; the page has no
 * layout and no padding: set what you like. zl_ui_get_value: the page that is shown, 1 / 0 = a
 * drawer or popup is open, the place of the divider in percent. Event VALUE_CHANGED when the user
 * changes it. zl_ui_hold_show(o, value, anim) or zl_ui_set_value does it by code. */
enum { ZL_UI_EDGE_LEFT, ZL_UI_EDGE_RIGHT, ZL_UI_EDGE_TOP, ZL_UI_EDGE_BOTTOM };
zl_ui_obj *zl_ui_groupbox_create(zl_ui_obj *parent, const char *title);                 /* a frame with a title */
zl_ui_obj *zl_ui_gridbox_create(zl_ui_obj *parent, int cols, int gap);                  /* add the widgets to it itself: they fill the columns */
zl_ui_obj *zl_ui_split_create(zl_ui_obj *parent, bool on_top, int percent);             /* two pages and a divider to drag; on_top: one above the other */
zl_ui_obj *zl_ui_drawer_create(zl_ui_obj *parent, uint8_t edge, bool open);             /* slides in from an edge over the screen; give it place and size as when open */
zl_ui_obj *zl_ui_popup_create(zl_ui_obj *parent, const char *title, bool open);
zl_ui_obj *zl_ui_carousel_create(zl_ui_obj *parent, uint32_t auto_ms);                  /* auto_ms 0 = only by hand */
zl_ui_obj *zl_ui_wizard_create(zl_ui_obj *parent, const char *back, const char *next, const char *done);   /* step by step; READY at the end */
zl_ui_obj *zl_ui_sidetabs_create(zl_ui_obj *parent);                                    /* tabs at the left side */
zl_ui_obj *zl_ui_hold_add(zl_ui_obj *o, const char *icon, const char *name);            /* one more page (up to 8) of a carousel, wizard, side tabs */
zl_ui_obj *zl_ui_hold_page(const zl_ui_obj *o, int page);
void zl_ui_hold_show(zl_ui_obj *o, int value, bool anim);
void zl_ui_hold_room(const zl_ui_obj *o, int page, zl_ui_area *room);                   /* where a page is, from the corner of o */

/* ------------------------------------------------------------------ widgets: panels */

/* PIN entry: dots and a number pad with a check mark button. Event READY when that button (or
 * Enter) is pressed, so the user can correct the PIN first; it can come with fewer digits. Read
 * them with zl_ui_pin_get, then tell the user with zl_ui_pin_result (false = red shake; both empty it). */
zl_ui_obj *zl_ui_pin_create(zl_ui_obj *parent, int digits);          /* 1..12 */
/* false: no check mark button, READY comes by itself after the last digit. */
void zl_ui_pin_set_ok(zl_ui_obj *pin, bool on);
const char *zl_ui_pin_get(const zl_ui_obj *pin);
void zl_ui_pin_result(zl_ui_obj *pin, bool ok);
void zl_ui_pin_clear(zl_ui_obj *pin);
/* Slide the knob to the right end: event READY (and on to the start again after zl_ui_swipe_reset). */
zl_ui_obj *zl_ui_swipe_create(zl_ui_obj *parent, const char *text);
void zl_ui_swipe_reset(zl_ui_obj *sw);
/* Tank with a level, marks and limits. zl_ui_set_value redraws only the band that changed. */
zl_ui_obj *zl_ui_tank_create(zl_ui_obj *parent, int32_t min, int32_t max, int32_t val, const char *unit);
void zl_ui_tank_set_limits(zl_ui_obj *tank, int32_t low, int32_t high);   /* warning color outside */
/* Alarm list of a machine. An alarm stays until it is gone AND somebody has seen it:
 * tap = seen (event VALUE_CHANGED, param = id). Not seen: its mark blinks. */
enum { ZL_UI_ALARM_INFO, ZL_UI_ALARM_WARNING, ZL_UI_ALARM_ERROR };
zl_ui_obj *zl_ui_alarms_create(zl_ui_obj *parent);
void zl_ui_alarms_raise(zl_ui_obj *al, int id, uint8_t level, const char *text, const char *time);
void zl_ui_alarms_gone(zl_ui_obj *al, int id);
void zl_ui_alarms_ack(zl_ui_obj *al, int id);                        /* seen; id -1 = all */
int  zl_ui_alarms_count(const zl_ui_obj *al, bool not_seen);         /* all, or only those not seen yet */
/* Log / terminal: the last lines of text (up to cols bytes each) in one block of the pool.
 * Follows the newest line; drag to look back. ASCII, or any language after zl_ui_font_add. */
enum { ZL_UI_LOG_NORMAL, ZL_UI_LOG_DIM, ZL_UI_LOG_OK, ZL_UI_LOG_WARN, ZL_UI_LOG_ERROR };
zl_ui_obj *zl_ui_log_create(zl_ui_obj *parent, int lines, int cols);
void zl_ui_log_add(zl_ui_obj *log, uint8_t kind, const char *text);
void zl_ui_log_addf(zl_ui_obj *log, uint8_t kind, const char *fmt, ...);
void zl_ui_log_clear(zl_ui_obj *log);

/* Strip chart / scope for live signals, up to 4 traces. ROLL: like paper, the newest sample at
 * the right end. SWEEP: like an oscilloscope, a gap runs over the old picture and only the
 * columns around it are drawn, so it is the one for slow displays. Tap = hold (VALUE_CHANGED,
 * param 1 = on hold); samples are dropped meanwhile. points = samples across (2 bytes each per trace). */
enum { ZL_UI_SCOPE_ROLL, ZL_UI_SCOPE_SWEEP };
zl_ui_obj *zl_ui_scope_create(zl_ui_obj *parent, uint8_t mode, int points, int32_t min, int32_t max);
int  zl_ui_scope_add_trace(zl_ui_obj *sc, const char *name);         /* 0..3, -1 = no room */
void zl_ui_scope_trace_color(zl_ui_obj *sc, int trace, zl_color c);
void zl_ui_scope_add(zl_ui_obj *sc, const int16_t *v);               /* one sample: a value for each trace */
/* SWEEP: start each picture where the trace rises (falls) through level. trace -1 = off. */
void zl_ui_scope_trigger(zl_ui_obj *sc, int trace, int16_t level, bool falling);
void zl_ui_scope_hold(zl_ui_obj *sc, bool on);
void zl_ui_scope_note(zl_ui_obj *sc, const char *text);              /* small text below, like "100 ms/div" */
void zl_ui_scope_clear(zl_ui_obj *sc);

/* CiA 402 (IEC 61800-7-201) motor drive: the state in a statusword (object 0x6041) and the
 * controlword (0x6040) for the next step. Plain functions, no widget needed. */
enum { ZL_UI_402_NOT_READY, ZL_UI_402_DISABLED, ZL_UI_402_READY, ZL_UI_402_SWITCHED_ON, ZL_UI_402_ENABLED,
       ZL_UI_402_QUICK_STOP, ZL_UI_402_FAULT_REACTION, ZL_UI_402_FAULT, ZL_UI_402_NO_DATA };
enum { ZL_UI_402_OFF, ZL_UI_402_RUN, ZL_UI_402_QUICK };              /* what the user wants */
uint8_t  zl_ui_402_state(uint16_t statusword);
uint16_t zl_ui_402_control(uint8_t state, uint8_t want);
/* Faceplate of such a drive: state, actual and target value, Start, Stop, Reset, Quick stop.
 * Call zl_ui_drive_update in every cycle with what the drive sends, and send it zl_ui_drive_control
 * and the target (zl_ui_get_value). Event VALUE_CHANGED when one of the two changed.
 * After a fault, a lost connection or a drive that switched itself off, only Start starts again.
 * This is an operating panel, NOT a safety function: an emergency stop needs its own hardware. */
zl_ui_obj *zl_ui_drive_create(zl_ui_obj *parent, const char *name, int32_t min, int32_t max, const char *unit);
void zl_ui_drive_update(zl_ui_obj *dr, uint16_t statusword, int32_t actual);
uint16_t zl_ui_drive_control(zl_ui_obj *dr);
void zl_ui_drive_want(zl_ui_obj *dr, uint8_t want);                  /* like the buttons: ZL_UI_402_RUN... */
void zl_ui_drive_reset(zl_ui_obj *dr);                               /* fault reset */
void zl_ui_drive_set_timeout(zl_ui_obj *dr, uint32_t ms);            /* no update for so long = "No data"; 1000, 0 = never */
/* Texts for other languages, your array (it is not copied): the 9 states in the order above,
 * then Target, Start, Stop, Reset, Quick stop, Remote, Warn(ing), Target (reached), Limit. */
enum { ZL_UI_DRIVE_TEXTS = 18 };
void zl_ui_drive_set_texts(zl_ui_obj *dr, const char *const *texts);

/* ------------------------------------------------------------------ pictures and fonts from files */

/* How files are read. zl_ui_files_stdio (fopen: Linux, ESP-IDF with a mounted SD card or
 * SPIFFS) is used until you give your own functions, for example over the Arduino SD library. */
typedef struct { void *(*open)(const char *path); size_t (*read)(void *file, void *buf, size_t n); void (*close)(void *file); } zl_ui_files;
extern const zl_ui_files zl_ui_files_stdio;
void zl_ui_files_use(const zl_ui_files *f);
/* Memory for the pictures, for example heap_caps_malloc in PSRAM. Without it they go into the pool. */
void zl_ui_pic_memory(void *(*alloc)(size_t n), void (*free)(void *p));
/* PNG (all kinds), JPEG (a progressive one needs about 3 bytes more for each pixel while it is read), BMP,
 * the first picture of a GIF, WebP after zl_ui_use_webp(). fmt: ZL_UI_IMG_RGB565,
 * ZL_UI_IMG_ARGB8888, or ZL_UI_PIC_AUTO (ARGB8888 only when it can be see-through). false = no
 * such file, another format, broken, or not enough memory. */
enum { ZL_UI_PIC_AUTO = 255 };
bool zl_ui_pic_load(const char *path, uint8_t fmt, zl_ui_image_dsc *img);
bool zl_ui_pic_decode(const void *data, size_t n, uint8_t fmt, zl_ui_image_dsc *img);     /* a file that is in flash */
void zl_ui_pic_free(zl_ui_image_dsc *img);
void zl_ui_use_webp(void);                    /* once at start: adds the WebP decoder (30 KB of flash); not in tiny memories */
/* A widget that shows a file; a GIF plays. */
zl_ui_obj *zl_ui_picture_create(zl_ui_obj *parent, const char *path);
zl_ui_obj *zl_ui_picture_create_data(zl_ui_obj *parent, const void *data, size_t n);
bool zl_ui_picture_ok(const zl_ui_obj *pic);
void zl_ui_picture_pause(zl_ui_obj *pic, bool on);

/* SVG: drawn on the board, so it is sharp at every size (w_svg.c). Shapes, curves, lines with dashes, gradients,
 * groups, transforms, <use>, simple style sheets; not text, filters and clip paths. It takes 4 bytes for each
 * pixel of the widget. What is drawn in currentColor gets the widget's text color, or zl_ui_svg_set_color. */
zl_ui_obj *zl_ui_svg_create(zl_ui_obj *parent, const char *path);
zl_ui_obj *zl_ui_svg_create_data(zl_ui_obj *parent, const char *svg, size_t bytes);      /* bytes 0: up to the closing 0; it is not copied */
bool zl_ui_svg_ok(const zl_ui_obj *svg);
void zl_ui_svg_set_color(zl_ui_obj *svg, zl_color c);
bool zl_ui_svg_size(const char *svg, size_t bytes, int *w, int *h);                      /* the size it asks for */
bool zl_ui_svg_draw(const char *svg, size_t bytes, int w, int h, zl_color color, zl_ui_image_dsc *img);     /* as a picture; zl_ui_pic_free */

/* Lottie animations (.json from After Effects or LottieFiles), drawn on the board in every size (w_lottie.c): shapes,
 * groups, compositions, masks, mattes, gradients, trim, repeater, easing, pictures in the file. Not: text, effects, expressions.
 * 4 bytes for each pixel of the widget, 24 for each value of the file. It plays again and again until you say
 * otherwise; without loop it sends ZL_UI_EV_READY at the end. */
zl_ui_obj *zl_ui_lottie_create(zl_ui_obj *parent, const char *path);
zl_ui_obj *zl_ui_lottie_create_data(zl_ui_obj *parent, const char *json, size_t bytes);     /* bytes 0: up to the closing 0; it is not copied */
bool zl_ui_lottie_ok(const zl_ui_obj *lt);
void zl_ui_lottie_play(zl_ui_obj *lt, bool on);
void zl_ui_lottie_loop(zl_ui_obj *lt, bool on);
void zl_ui_lottie_speed(zl_ui_obj *lt, int percent);        /* 100; below 0 = backwards */
int  zl_ui_lottie_frames(const zl_ui_obj *lt);
void zl_ui_lottie_set_frame(zl_ui_obj *lt, int32_t frame);
int  zl_ui_lottie_get_frame(const zl_ui_obj *lt);

/* Video from an SD card or flash (w_video.c): Motion JPEG in an .avi file, or .mjpeg; Studio makes one from any video.
 * Each picture is a JPEG, so a board does about as many a second as it can read JPEGs; it leaves some out to stay in
 * time. It plays again and again; without loop it sends ZL_UI_EV_READY at the end. */
zl_ui_obj *zl_ui_video_create(zl_ui_obj *parent, const char *path);
zl_ui_obj *zl_ui_video_create_data(zl_ui_obj *parent, const void *data, size_t bytes);      /* not copied */
bool zl_ui_video_ok(const zl_ui_obj *v);
void zl_ui_video_play(zl_ui_obj *v, bool on);
void zl_ui_video_loop(zl_ui_obj *v, bool on);
void zl_ui_video_restart(zl_ui_obj *v);
int  zl_ui_video_frames(const zl_ui_obj *v);                /* how many the file says it has */
int  zl_ui_video_frame(const zl_ui_obj *v);                 /* the one that is shown */
/* The sound of the .avi (PCM), a piece before the picture it belongs to: give it to your I2S driver. */
void zl_ui_video_on_sound(zl_ui_obj *v, void (*fn)(const void *pcm, size_t n, uint32_t rate, int channels, int bits, void *user), void *user);

/* A solid thing in 3D (w_3d.c) that the finger turns. A mesh: nv points (x, y, z from -32767 to 32767, y up) and nf
 * triangles (3 points each, against the clock when seen from outside), one RGB565 colour for each or NULL. solid:
 * closed, so what one sees from behind is left out. Studio makes one from .obj and .stl. About 10 bytes for a point
 * and 4 for a pixel; sends VALUE_CHANGED when it is turned. */
typedef struct { uint16_t nv, nf; const int16_t *v; const uint16_t *f, *c; bool solid; } zl_ui_mesh;
enum { ZL_UI_3D_BOX, ZL_UI_3D_SPHERE, ZL_UI_3D_CYLINDER, ZL_UI_3D_CONE, ZL_UI_3D_PYRAMID, ZL_UI_3D_RING };
zl_ui_obj *zl_ui_3d_create(zl_ui_obj *parent, const zl_ui_mesh *mesh);                      /* mesh may be NULL */
void zl_ui_3d_set_mesh(zl_ui_obj *o, const zl_ui_mesh *mesh);
void zl_ui_3d_shape(zl_ui_obj *o, uint8_t kind);            /* ZL_UI_3D_* */
bool zl_ui_3d_load(zl_ui_obj *o, const char *path);         /* .obj or .stl, up to 65535 points */
bool zl_ui_3d_load_data(zl_ui_obj *o, const void *data, size_t bytes);
void zl_ui_3d_turn(zl_ui_obj *o, int yaw, int pitch, int roll);    /* tenths of a degree */
void zl_ui_3d_yaw(zl_ui_obj *o, int32_t yaw);               /* for zl_ui_anim */
void zl_ui_3d_get(const zl_ui_obj *o, int *yaw, int *pitch);
void zl_ui_3d_spin(zl_ui_obj *o, int speed);                /* turns by itself: tenths of a degree in a second, 0 = no */
void zl_ui_3d_zoom(zl_ui_obj *o, int percent);
void zl_ui_3d_color(zl_ui_obj *o, zl_color c);              /* without colours of its own; the theme's until then */
void zl_ui_3d_smooth(zl_ui_obj *o, bool on);                /* round instead of flat sides */
void zl_ui_3d_touch(zl_ui_obj *o, bool on);                 /* the finger turns it (yes) */

/* Fonts: TrueType (.ttf) and OpenType (.otf). The letters in chars (UTF-8; NULL = English and Western Europe) are drawn
 * once in this size: about 3 KB for 95 letters at 16 px. The result is a normal font for
 * zl_ui_set_font or the theme. While it is made the whole file is in memory (zl_ui_pic_memory);
 * from flash: zl_ui_ttf_make. NULL = not possible (not a font, a variable .otf, too little memory). */
const zl_ui_font *zl_ui_ttf_load(const char *path, int px, const char *chars);
const zl_ui_font *zl_ui_ttf_make(const void *data, size_t n, int px, const char *chars);
void zl_ui_ttf_free(const zl_ui_font *f);

/* ------------------------------------------------------------------ several animations as one */

/* A film: each step starts at its time. The steps are yours (a const array). */
typedef struct { zl_ui_obj *o; zl_ui_anim_cb cb; int32_t from, to; int32_t at, ms; uint8_t ease; } zl_ui_step;
typedef struct { const zl_ui_step *steps; int n; int32_t pos; } zl_ui_timeline;
void zl_ui_timeline_play(zl_ui_timeline *t, bool backwards, bool repeat);   /* on from where it is */
void zl_ui_timeline_stop(zl_ui_timeline *t);         /* also before you delete its widgets */
void zl_ui_timeline_seek(zl_ui_timeline *t, int32_t ms);
int32_t zl_ui_timeline_length(const zl_ui_timeline *t);

/* ------------------------------------------------------------------ variables and languages */

/* A value that widgets follow. Make it static: zl_ui_var speed = { 1450 }; (dec: decimals, 235
 * with 1 is 23.5). Set it with zl_ui_var_set, and every widget that is bound to it changes; when
 * the user moves a bound slider, switch, dropdown... the variable gets the value. changed is
 * called after both. */
typedef struct zl_ui_var {
	int32_t value;
	uint8_t dec;
	const char *text;                          /* not NULL: it holds a text */
	void (*changed)(struct zl_ui_var *v);
	char *own;                                 /* internal */
} zl_ui_var;
void zl_ui_var_set(zl_ui_var *v, int32_t value);
void zl_ui_var_set_text(zl_ui_var *v, const char *text);                     /* copied */
int  zl_ui_var_print(const zl_ui_var *v, char *buf, size_t n);
/* value, on / off or chosen item, whatever the widget has */
void zl_ui_bind_value(zl_ui_obj *o, zl_ui_var *v);
/* "Speed {0} of {1}" with the variables in the list; set: zl_ui_label_set_text or another
 * function with (widget, text). fmt is not copied. */
void zl_ui_bind_text(zl_ui_obj *o, void (*set)(zl_ui_obj *o, const char *text), const char *fmt, zl_ui_var *const *vars, int n);
/* shown (or enabled) only while the variable is ... ref */
enum { ZL_UI_IS, ZL_UI_IS_NOT, ZL_UI_LESS, ZL_UI_MORE, ZL_UI_AT_MOST, ZL_UI_AT_LEAST };
void zl_ui_bind_show(zl_ui_obj *o, zl_ui_var *v, uint8_t op, int32_t ref);
void zl_ui_bind_enable(zl_ui_obj *o, zl_ui_var *v, uint8_t op, int32_t ref);

/* Texts in several languages. key: the text as it is in your code (language 0); text: language 1,
 * 2... in order, NULL = not translated yet. Write zl_ui_label_create(p, zl_ui_tr("Speed")), and
 * after zl_ui_tr_use(1) build the screen again. The fonts of a language: zl_ui_font_add. */
typedef struct { const char *key; const char *const *text; } zl_ui_translation;
void zl_ui_tr_table(const zl_ui_translation *table, int n);
void zl_ui_tr_use(int language);
int  zl_ui_tr_lang(void);
const char *zl_ui_tr(const char *text);

/* ------------------------------------------------------------------ the look of one widget */

/* Every widget can have its own background, shadow, border... and another one while it is
 * pressed, focused, checked or disabled. What a state does not set stays as in NORMAL (or as the
 * theme has it). It costs memory only for the widgets that use it (about 100 bytes a state).
 * With a transition the change between two states takes ms. */
enum { ZL_UI_STATE_NORMAL, ZL_UI_STATE_CHECKED, ZL_UI_STATE_FOCUSED, ZL_UI_STATE_PRESSED, ZL_UI_STATE_DISABLED, ZL_UI_STATE_HOVER, ZL_UI_STATES };
enum { ZL_UI_SIDE_LEFT = 1, ZL_UI_SIDE_TOP = 2, ZL_UI_SIDE_RIGHT = 4, ZL_UI_SIDE_BOTTOM = 8, ZL_UI_SIDE_ALL = 15 };
void zl_ui_look_fill(zl_ui_obj *o, uint8_t state, zl_color c);
void zl_ui_look_gradient(zl_ui_obj *o, uint8_t state, const zl_ui_gradient *g);
void zl_ui_look_image(zl_ui_obj *o, uint8_t state, const zl_ui_image_dsc *img, bool tile);     /* in the middle, or again and again */
void zl_ui_look_shadow(zl_ui_obj *o, uint8_t state, zl_color c, uint8_t opa, uint8_t size, int8_t dx, int8_t dy);
void zl_ui_look_outline(zl_ui_obj *o, uint8_t state, zl_color c, uint8_t width, uint8_t gap);  /* a line around it, gap px away */
void zl_ui_look_border(zl_ui_obj *o, uint8_t state, zl_color c, uint8_t width, uint8_t sides);
void zl_ui_look_radius(zl_ui_obj *o, uint8_t state, uint8_t radius);
void zl_ui_look_text(zl_ui_obj *o, uint8_t state, zl_color c);
void zl_ui_look_opa(zl_ui_obj *o, uint8_t state, uint8_t opa);
void zl_ui_look_transition(zl_ui_obj *o, uint16_t ms);
void zl_ui_look_clear(zl_ui_obj *o);
/* One look for many widgets: make a style, give it a look with the zl_ui_look_... functions above, add
 * it to the widgets. A change of the style shows on all of them. What a widget has of its own goes
 * over the style. style NULL = no style any more. zl_ui_obj_del(style) takes it off everywhere. */
zl_ui_obj *zl_ui_style_create(void);
void zl_ui_add_style(zl_ui_obj *o, zl_ui_obj *style);

/* ------------------------------------------------------------------ effects
 *
 * On any widget, with all that is in it. It is drawn into a picture first, which is kept until something in
 * it changes: 4 bytes for each of its pixels (8 for a moment), from zl_ui_pic_memory. With too little memory
 * it is drawn without effects. Touches find the turned widget; its events have the place as if it were straight.
 * All of them can be moved in time: zl_ui_anim(o, zl_ui_fx_turn, 0, 3600, 1000, ZL_UI_EASE_IN_OUT, false); */
enum { ZL_UI_BLEND_NORMAL, ZL_UI_BLEND_ADD, ZL_UI_BLEND_SUBTRACT, ZL_UI_BLEND_MULTIPLY, ZL_UI_BLEND_SCREEN,
	ZL_UI_BLEND_DARKEN, ZL_UI_BLEND_LIGHTEN, ZL_UI_BLEND_DIFFERENCE };
void zl_ui_fx_turn(zl_ui_obj *o, int32_t angle);          /* tenths of a degree, clockwise */
void zl_ui_fx_zoom(zl_ui_obj *o, int32_t zoom);           /* 256 = 100 % */
void zl_ui_fx_pivot(zl_ui_obj *o, int x, int y);          /* the point that stays, in % of the widget (50, 50) */
void zl_ui_fx_blend(zl_ui_obj *o, uint8_t mode);          /* ZL_UI_BLEND_*: with what is behind it (not on a full GPU) */
void zl_ui_fx_mask(zl_ui_obj *o, const zl_ui_image_dsc *img);   /* only where the picture is solid (or bright, without alpha), stretched over it */
void zl_ui_fx_fade(zl_ui_obj *o, uint8_t sides, int px);  /* ZL_UI_SIDE_*: it fades away at these edges */
void zl_ui_fx_blur(zl_ui_obj *o, int32_t px);             /* the widget is out of focus, 0 to 60 */
void zl_ui_fx_glass(zl_ui_obj *o, int32_t px);            /* what is behind it is out of focus; give it a background that lets it through */
void zl_ui_fx_clear(zl_ui_obj *o);                        /* no effects, memory free */

/* ------------------------------------------------------------------ widgets: codes to scan */

/* QR code of any text (UTF-8). Dark on light in every theme, because scanners want it so
 * (ZL_UI_C_BACK and ZL_UI_C_TEXT change it). The bigger the level, the more of it may be dirty;
 * a higher one is taken by itself when it costs no space. false = the text is too long. */
enum { ZL_UI_QR_LOW, ZL_UI_QR_MEDIUM, ZL_UI_QR_QUARTER, ZL_UI_QR_HIGH };     /* 7, 15, 25, 30 % */
zl_ui_obj *zl_ui_qrcode_create(zl_ui_obj *parent, const char *text);
bool zl_ui_qrcode_set(zl_ui_obj *qr, const char *text);
void zl_ui_qrcode_set_level(zl_ui_obj *qr, uint8_t level);
/* Barcode. 128: ASCII; EAN-13 / EAN-8: digits, the last one (check digit) is added when it is
 * missing; 39: capitals, digits and - . $ / + % space. false = this text is no such code. */
enum { ZL_UI_BARCODE_128, ZL_UI_BARCODE_EAN13, ZL_UI_BARCODE_EAN8, ZL_UI_BARCODE_39 };
zl_ui_obj *zl_ui_barcode_create(zl_ui_obj *parent, uint8_t kind, const char *text);
bool zl_ui_barcode_set(zl_ui_obj *bc, const char *text);
void zl_ui_barcode_show_text(zl_ui_obj *bc, bool on);

#ifdef __cplusplus
}
#endif
#endif
