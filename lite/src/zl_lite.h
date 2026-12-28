/* zl_lite.h: zerolag-ui-lite, the small edition of zerolag-ui for boards with very little
 * RAM, like Arduino Uno / Nano (ATmega328P: 2 KB RAM, 32 KB flash), Leonardo and Mega.
 * © 2026 Araham Abeddin. Licensed under the Apache License 2.0, see LICENSE and NOTICE.
 *
 * - 1-bit (monochrome) screens: SSD1306 and SH1106 OLEDs, 128x64 or 128x32.
 * - No framebuffer: the screen is drawn one 8-pixel page at a time into a 128-byte buffer,
 *   and only pages that changed are sent.
 * - No malloc: you declare the widgets as static variables; each is 22 bytes on AVR.
 * - Every widget has its own code that is linked only when you use it, so a sketch with
 *   3 widgets does not pay for the others.
 * - Font and icons stay in flash (PROGMEM). Texts can be in flash too (ZLL_PGM).
 * - Input from buttons or a rotary encoder: up / down / left / right / ok / back.
 *
 *   static zll_screen screen;
 *   static zll_obj title, menu;
 *   zll_label(&title, 0, 0, PSTR("Settings"), ZLL_PGM);
 *   zll_list(&menu, 0, 12, 128, 52, PSTR("Wi-Fi\nDisplay\nAbout"), ZLL_PGM, NULL);
 *   zll_add(&screen, &title); zll_add(&screen, &menu); zll_show(&screen);
 *   loop: zll_key(KEY); zll_tick(millis());
 */
#ifndef ZL_LITE_H
#define ZL_LITE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __AVR__
#include <avr/pgmspace.h>
#define ZLL_PROGMEM PROGMEM
#define zll_rd(p) pgm_read_byte(p)
#else
#define ZLL_PROGMEM
#define zll_rd(p) (*(const uint8_t *)(p))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define ZLL_VERSION "0.5.0"

/* ------------------------------------------------------------ display */

typedef struct zll_display zll_display;
struct zll_display {
	uint8_t w, h;                    /* 128x64 or 128x32 */
	/* Send columns x0..x1-1 of page (8 rows) to the screen. */
	void (*send)(zll_display *d, uint8_t page, uint8_t x0, uint8_t x1, const uint8_t *px);
	void *user;
};

/* ------------------------------------------------------------ widgets */

/* Widget kinds (o->type), so your code can tell them apart. */
enum {
	ZLL_LABEL, ZLL_BUTTON, ZLL_CHECK, ZLL_TOGGLE, ZLL_RADIO, ZLL_BAR, ZLL_SLIDER, ZLL_NUMBER,
	ZLL_BIGNUM, ZLL_LIST, ZLL_ICON, ZLL_GAUGE, ZLL_SPARK, ZLL_FRAME, ZLL_SEPARATOR,
	ZLL_BATTERY, ZLL_SIGNAL, ZLL_SPINNER, ZLL_PROGRESS_TEXT,
	/* 0.2 */
	ZLL_SPINBOX, ZLL_ROLLER, ZLL_TABS, ZLL_DOTS, ZLL_MSGBOX, ZLL_TOAST, ZLL_CLOCK, ZLL_SEG7,
	ZLL_LED, ZLL_LEVEL, ZLL_KNOB, ZLL_BARCHART, ZLL_CHART, ZLL_TABLE, ZLL_CALENDAR,
	ZLL_TEXTINPUT, ZLL_KEYPAD, ZLL_MARQUEE, ZLL_SCROLLBAR, ZLL_STEPPER, ZLL_SYMBOL,
	ZLL_COMPASS, ZLL_THERMO, ZLL_ACLOCK, ZLL_STATUSBAR, ZLL_ALERT,
	/* 0.3 */
	ZLL_BIGICON,
	/* 0.4 */
	ZLL_ICONBAR, ZLL_TILE,
	/* 0.5 */
	ZLL_PIN, ZLL_TANK, ZLL_LOG,
	ZLL_TYPE_COUNT
};

/* flags */
enum {
	ZLL_PGM = 1,                     /* text is in flash (PSTR / PROGMEM) */
	ZLL_FOCUSABLE = 2, ZLL_FOCUSED = 4, ZLL_CHECKED = 8, ZLL_HIDDEN = 16,
	ZLL_INVERT = 32,                 /* white box, black text */
	ZLL_CENTER = 64, ZLL_RIGHT = 128 /* text alignment */
};

/* Events to your callback. ZLL_EV_BACK: BACK pressed on a focused widget. */
enum { ZLL_EV_BACK = 0, ZLL_EV_CLICK = 1, ZLL_EV_CHANGE };
enum { ZLL_KEY_UP = 1, ZLL_KEY_DOWN, ZLL_KEY_LEFT, ZLL_KEY_RIGHT, ZLL_KEY_OK, ZLL_KEY_BACK };

typedef struct zll_obj zll_obj;
typedef void (*zll_cb)(zll_obj *o, uint8_t ev);

struct zll_obj {
	const char *text;                /* label, button text, list items ("a\nb\nc"), suffix... */
	const void *data;                /* icon bitmap, chart values, unit, text buffer... */
	zll_obj *next;
	zll_cb cb;
	uint8_t (*fn)(zll_obj *o, uint8_t op, uint8_t arg);   /* the widget's own code */
	int16_t val, min, max;
	uint8_t x, y, w, h;
	uint8_t type, flags;
};

typedef struct { zll_obj *first; } zll_screen;

/* Set up a widget (no memory is taken; the zll_obj is yours). w or h 0 = automatic. */

/* --- basic */
void zll_label(zll_obj *o, uint8_t x, uint8_t y, const char *text, uint8_t flags);
void zll_button(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *text, uint8_t flags, zll_cb cb);
void zll_check(zll_obj *o, uint8_t x, uint8_t y, const char *text, uint8_t flags, bool on, zll_cb cb);
void zll_toggle(zll_obj *o, uint8_t x, uint8_t y, const char *text, uint8_t flags, bool on, zll_cb cb);
void zll_radio(zll_obj *o, uint8_t x, uint8_t y, const char *text, uint8_t flags, bool on, zll_cb cb);
void zll_icon(zll_obj *o, uint8_t x, uint8_t y, const uint8_t *bitmap_pgm, uint8_t w, uint8_t h);
/* The same picture drawn scale times bigger (2, 3, 4...): a 16x16 icon at 2 is 32x32.
 * Ready icons: zll_icons.h, e.g. zll_icon_big(&o, 0, 0, ZLL_ICON16(smile), 2). */
void zll_icon_big(zll_obj *o, uint8_t x, uint8_t y, const uint8_t *bitmap_pgm, uint8_t w, uint8_t h, uint8_t scale);
void zll_frame(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *title, uint8_t flags);
void zll_separator(zll_obj *o, uint8_t y);
/* Text that scrolls sideways when it is wider than w (moves in zll_tick). */
void zll_marquee(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *text, uint8_t flags);
/* Built-in 8x8 symbols (ZLL_SYM_*), drawn by hand for zerolag-ui-lite. */
enum {
	ZLL_SYM_WIFI, ZLL_SYM_BT, ZLL_SYM_BELL, ZLL_SYM_HOME, ZLL_SYM_GEAR, ZLL_SYM_LOCK, ZLL_SYM_HEART,
	ZLL_SYM_SUN, ZLL_SYM_DROP, ZLL_SYM_TEMP, ZLL_SYM_BOLT, ZLL_SYM_ALARM, ZLL_SYM_MAIL, ZLL_SYM_OK,
	ZLL_SYM_NO, ZLL_SYM_WARN, ZLL_SYM_PLAY, ZLL_SYM_PAUSE, ZLL_SYM_MUSIC, ZLL_SYM_FAN, ZLL_SYM_COUNT
};
void zll_symbol(zll_obj *o, uint8_t x, uint8_t y, uint8_t sym);   /* zll_set_value(o, sym) to change */

/* --- values */
void zll_bar(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, int16_t min, int16_t max, int16_t val);   /* h > w: vertical */
void zll_slider(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, int16_t min, int16_t max, int16_t val, zll_cb cb);
/* "Temp" ... "23.5 C": dec = digits after the point (val 235, dec 1). unit in RAM. */
void zll_number(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *text, uint8_t flags, int16_t val, uint8_t dec, const char *unit);
void zll_bignum(zll_obj *o, uint8_t x, uint8_t y, uint8_t scale, int16_t val, uint8_t dec);
void zll_gauge(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, int16_t min, int16_t max, int16_t val);
void zll_progress_text(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, int16_t percent);   /* [=====   ] 63% */
/* "Volume   < 12 >": OK starts editing, LEFT / RIGHT (or UP / DOWN) change by step, OK ends. */
void zll_spinbox(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *text, uint8_t flags, int16_t min, int16_t max, int16_t val, int16_t step, zll_cb cb);
/* Round knob (270 degree arc) with the value inside; LEFT / RIGHT change it. size = width. */
void zll_knob(zll_obj *o, uint8_t x, uint8_t y, uint8_t size, int16_t min, int16_t max, int16_t val, zll_cb cb);
/* Segment level meter 0..100 (VU meter) with a falling peak mark. */
void zll_level(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, int16_t percent);
void zll_thermo(zll_obj *o, uint8_t x, uint8_t y, uint8_t h, int16_t min, int16_t max, int16_t val);
/* Tank with its level and the percent in it; the surface has small waves. */
void zll_tank(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, int16_t min, int16_t max, int16_t val);
void zll_compass(zll_obj *o, uint8_t x, uint8_t y, uint8_t size, int16_t heading_deg);

/* --- choices and navigation */
void zll_list(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *items, uint8_t flags, zll_cb cb);
/* Wheel of items, 3 rows shown; OK starts editing, UP / DOWN turn it, OK ends. */
void zll_roller(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *items, uint8_t flags, int16_t selected, zll_cb cb);
/* Tab row "Home\nStats\nSetup"; LEFT / RIGHT switch tabs (ZLL_EV_CHANGE, o->val = tab). */
void zll_tabs(zll_obj *o, uint8_t y, const char *names, uint8_t flags, zll_cb cb);
void zll_dots(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t count, uint8_t current);   /* page dots */
void zll_stepper(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t steps, uint8_t current);
/* Scroll bar for your own long content: pos 0..total-visible. */
void zll_scrollbar(zll_obj *o, uint8_t x, uint8_t y, uint8_t h, int16_t total, int16_t visible, int16_t pos);

/* Bottom bar with n 8x8 icons (your array of icon pointers: { zll_i8_home, zll_i8_gear });
 * LEFT / RIGHT choose (ZLL_EV_CHANGE, o->val), the chosen one is inverted. */
void zll_iconbar(zll_obj *o, uint8_t y, const uint8_t *const *icons, uint8_t n, zll_cb cb);
/* On / off tile: 16x16 icon over a short text, inverted when on (ZLL_CHECKED). OK flips it. */
void zll_tile(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const uint8_t *icon16, const char *text, uint8_t flags, bool on, zll_cb cb);

/* --- popups */
/* Message box over the screen: text "Line 1\nLine 2", buttons "OK" or "No\nYes".
 * zll_popup() shows it and takes all keys; LEFT / RIGHT pick, OK closes it and calls cb with
 * ZLL_EV_CLICK (o->val = button), BACK closes with ZLL_EV_BACK. */
void zll_msgbox(zll_obj *o, const char *text, const char *buttons, uint8_t flags, zll_cb cb);
void zll_popup(zll_obj *msgbox);
/* Small note at the bottom that goes away by itself after ms. */
void zll_toast(zll_obj *o, const char *text, uint8_t flags, uint16_t ms);
/* Blinking banner (inverted), for alarms. zll_set_hidden() to stop it. */
void zll_alert(zll_obj *o, uint8_t y, const char *text, uint8_t flags);

/* --- time */
/* Digital clock "12:45" or "12:45:07" (seconds = true), font scale 1..4. */
void zll_clock(zll_obj *o, uint8_t x, uint8_t y, uint8_t scale, bool seconds);
/* Analog clock face; size = width. */
void zll_aclock(zll_obj *o, uint8_t x, uint8_t y, uint8_t size);
void zll_clock_set(zll_obj *clock, uint8_t h, uint8_t m, uint8_t s);   /* both clocks, status bar */
/* Month calendar (128x64 fits): OK starts editing, LEFT / RIGHT = day, UP / DOWN = week. */
void zll_calendar(zll_obj *o, uint8_t x, uint8_t y, int16_t year, uint8_t month, uint8_t day, zll_cb cb);
void zll_calendar_get(const zll_obj *cal, int16_t *year, uint8_t *month, uint8_t *day);

/* --- data */
void zll_spark(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t *values);   /* w values 0..h-1 */
/* Line chart with frame, grid and the last value: values 0..100, n of them (your array). */
void zll_chart(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t *values, uint8_t n);
/* Bar chart: values 0..100, n bars (your array). */
void zll_barchart(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t *values, uint8_t n);
void zll_chart_push(zll_obj *o, uint8_t v);   /* shift a new value in (chart, barchart) */
/* Table "Name|Temp\nRoom|24\nOut|12": '|' = next cell, '\n' = next row; ZLL_INVERT = header row. */
void zll_table(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *cells, uint8_t flags);
/* Log: the last lines of text. buf (rows * cols bytes) is yours: 21 columns fill 128 pixels. */
void zll_log(zll_obj *o, uint8_t x, uint8_t y, char *buf, uint8_t rows, uint8_t cols);
void zll_log_add(zll_obj *o, const char *text, uint8_t pgm);
/* Big 7-segment digits: digit_h 10..64 px, digits = how many places (right aligned). */
void zll_seg7(zll_obj *o, uint8_t x, uint8_t y, uint8_t digit_h, uint8_t digits, int16_t val, uint8_t dec);

/* --- indicators */
void zll_battery(zll_obj *o, uint8_t x, uint8_t y, int16_t percent);
void zll_signal(zll_obj *o, uint8_t x, uint8_t y, int16_t bars);    /* 0..4 */
void zll_spinner(zll_obj *o, uint8_t x, uint8_t y);
/* Round LED with optional text: val 0 off, 1 on, 2 blinking. */
void zll_led(zll_obj *o, uint8_t x, uint8_t y, const char *text, uint8_t flags, int16_t state);
/* Inverted top bar: title, time (zll_clock_set), signal bars and battery. */
void zll_statusbar(zll_obj *o, const char *title, uint8_t flags, int16_t battery, int16_t bars);

/* --- text entry */
/* One line of text in your buffer (size = max + 1). OK starts editing; UP / DOWN change the
 * letter at the cursor, RIGHT = next place, LEFT = back, BACK deletes, OK ends (ZLL_EV_CHANGE). */
void zll_textinput(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, char *buf, uint8_t max, zll_cb cb);
/* Key grid "123\n456\n789\n<0>": OK starts, arrows move, OK presses (ZLL_EV_CLICK,
 * zll_keypad_key() = the key), BACK ends. */
void zll_keypad(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *keys, uint8_t flags, zll_cb cb);
char zll_keypad_key(const zll_obj *kp);
/* PIN entry in your buffer (size = digits + 1). OK starts, UP / DOWN turn the digit, OK takes it,
 * BACK or LEFT goes back. After the last one ZLL_EV_CLICK; zll_set_value(o, 0) empties it. */
void zll_pin(zll_obj *o, uint8_t x, uint8_t y, char *buf, uint8_t digits, zll_cb cb);

/* ------------------------------------------------------------ screens and changes */

void zll_add(zll_screen *s, zll_obj *o);
void zll_remove(zll_screen *s, zll_obj *o);
void zll_show(zll_screen *s);
zll_screen *zll_current(void);
void zll_set_value(zll_obj *o, int16_t v);
void zll_set_text(zll_obj *o, const char *text, uint8_t pgm);
void zll_set_checked(zll_obj *o, bool on);
void zll_set_hidden(zll_obj *o, bool hidden);
void zll_spark_push(zll_obj *o, uint8_t v);
void zll_invalidate(zll_obj *o);
void zll_focus(zll_obj *o);
zll_obj *zll_focused(void);
bool zll_editing(const zll_obj *o);   /* true while a spinbox, roller... is being changed */

/* Style for 1-bit screens: the whole screen white with black content. */
void zll_set_inverted(bool on);

/* ------------------------------------------------------------ main loop */

void zll_init(zll_display *d);
void zll_key(uint8_t key);           /* render happens right away */
void zll_tick(uint32_t now_ms);      /* animations (every 100 ms), then render what changed */
void zll_render(void);
uint16_t zll_pages_sent(void);       /* for tests: how many page writes so far */

/* ------------------------------------------------------------ OLED drivers */

/* write: send ctrl byte (0x00 command / 0x40 data) and n bytes, as one I2C (or SPI) write.
 * For I2C, n is at most `chunk` (Arduino Wire on AVR: 30). */
typedef struct {
	void (*write)(void *user, uint8_t ctrl, const uint8_t *d, uint8_t n);
	void *user;
	uint8_t sh1106;                  /* 1 = SH1106 (132-column RAM, page mode) */
	uint8_t chunk;
	zll_display disp;
} zll_oled;

void zll_oled_init(zll_oled *o, uint8_t w, uint8_t h);   /* also fills o->disp */
void zll_oled_contrast(zll_oled *o, uint8_t c);          /* 0..255 brightness */
void zll_oled_flip(zll_oled *o, bool upside_down);       /* turn the picture by 180 degrees */

#ifdef __cplusplus
}
#endif
#include "zll_icons.h"   /* 67 icons of 8x8 and 192 of 16x16, each linked only when used */
#endif
