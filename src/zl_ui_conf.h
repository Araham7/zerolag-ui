/* zl_ui_conf.h: compile-time settings of zerolag-ui. Override any of them with -D or by
 * putting your own zl_ui_conf.h earlier in the include path. */
#ifndef ZL_UI_CONF_H
#define ZL_UI_CONF_H

/* 1 = zl_ui_init(disp, NULL, 0) may take memory from malloc(). 0 = only the pool you give. */
#ifndef ZL_UI_USE_MALLOC
#define ZL_UI_USE_MALLOC 0
#endif

/* Script fonts that zl_ui_font_add() can hold, and characters shaped per line. */
#ifndef ZL_UI_MAX_FONTS
#define ZL_UI_MAX_FONTS 48
#endif
#ifndef ZL_UI_SHAPE_MAX
#define ZL_UI_SHAPE_MAX 256
#endif

/* Max separate dirty areas collected before they are merged into one. */
#ifndef ZL_UI_MAX_DIRTY
#define ZL_UI_MAX_DIRTY 16
#endif

/* Running animations and timers at the same time (static arrays, no malloc). */
#ifndef ZL_UI_MAX_ANIMS
#define ZL_UI_MAX_ANIMS 24
#endif
#ifndef ZL_UI_MAX_TIMERS
#define ZL_UI_MAX_TIMERS 12
#endif

/* Long press time and drag distance (px) that turns a press into a scroll. */
#ifndef ZL_UI_LONG_PRESS_MS
#define ZL_UI_LONG_PRESS_MS 500
#endif
#ifndef ZL_UI_SCROLL_THRESHOLD
#define ZL_UI_SCROLL_THRESHOLD 8
#endif

/* Two clicks within this time are a double click; a held widget repeats this often; a
 * swipe is at least so long (px). */
#ifndef ZL_UI_DOUBLE_CLICK_MS
#define ZL_UI_DOUBLE_CLICK_MS 350
#endif
#ifndef ZL_UI_REPEAT_MS
#define ZL_UI_REPEAT_MS 100
#endif
#ifndef ZL_UI_SWIPE_MIN
#define ZL_UI_SWIPE_MIN 50
#endif

/* Longest text (bytes) and number of variables of zl_ui_bind_text(). */
#ifndef ZL_UI_BIND_TEXT
#define ZL_UI_BIND_TEXT 160
#endif
#ifndef ZL_UI_TEXT_VARS
#define ZL_UI_TEXT_VARS 4
#endif

/* Biggest QR code (1 to 40). 40 holds 2953 bytes and needs 12 KB of the pool while it is made. */
#ifndef ZL_UI_QR_MAX_VERSION
#define ZL_UI_QR_MAX_VERSION 40
#endif

/* Fonts that are compiled in (each costs flash). Set to 0 to drop one. */
#ifndef ZL_UI_FONT_12
#define ZL_UI_FONT_12 1
#endif
#ifndef ZL_UI_FONT_14
#define ZL_UI_FONT_14 1
#endif
#ifndef ZL_UI_FONT_16
#define ZL_UI_FONT_16 1
#endif
#ifndef ZL_UI_FONT_20
#define ZL_UI_FONT_20 1
#endif
#ifndef ZL_UI_FONT_28
#define ZL_UI_FONT_28 1
#endif
#ifndef ZL_UI_FONT_40
#define ZL_UI_FONT_40 1
#endif

#endif
