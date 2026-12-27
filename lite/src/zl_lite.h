/* zl_lite.h: zerolag-ui-lite, the small edition of zerolag-ui for boards with very little
 * RAM, like Arduino Uno / Nano (ATmega328P: 2 KB RAM, 32 KB flash) and Mega.
 *
 * - 1-bit (monochrome) screens: SSD1306 and SH1106 OLEDs, 128x64 or 128x32.
 * - No framebuffer: the screen is drawn one 8-pixel page at a time into a 128-byte buffer,
 *   and only pages that changed are sent.
 * - No malloc: you declare the widgets as static variables; each is 20 bytes on AVR.
 * - Font and icons stay in flash (PROGMEM). Texts can be in flash too (ZLL_PGM).
 * - Input from buttons or a rotary encoder: up / down / left / right / ok / back.
 *
 *   static zll_obj title, menu;
 *   zll_label(&title, 0, 0, "Settings", ZLL_PGM);
 *   zll_list(&menu, 0, 12, 128, 52, "Wi-Fi\nDisplay\nAbout", ZLL_PGM);
 *   zll_add(&screen, &title); zll_add(&screen, &menu);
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

#define ZLL_VERSION "0.1.0"

/* ------------------------------------------------------------ display */

typedef struct zll_display zll_display;
struct zll_display {
	uint8_t w, h;                    /* 128x64 or 128x32 */
	/* Send columns x0..x1-1 of page (8 rows) to the screen. */
	void (*send)(zll_display *d, uint8_t page, uint8_t x0, uint8_t x1, const uint8_t *px);
	void *user;
};

/* ------------------------------------------------------------ widgets */

enum {
	ZLL_LABEL, ZLL_BUTTON, ZLL_CHECK, ZLL_TOGGLE, ZLL_RADIO, ZLL_BAR, ZLL_SLIDER, ZLL_NUMBER,
	ZLL_BIGNUM, ZLL_LIST, ZLL_ICON, ZLL_GAUGE, ZLL_SPARK, ZLL_FRAME, ZLL_SEPARATOR,
	ZLL_BATTERY, ZLL_SIGNAL, ZLL_SPINNER, ZLL_PROGRESS_TEXT
};

/* flags */
enum {
	ZLL_PGM = 1,                     /* text is in flash (PSTR / PROGMEM) */
	ZLL_FOCUSABLE = 2, ZLL_FOCUSED = 4, ZLL_CHECKED = 8, ZLL_HIDDEN = 16,
	ZLL_INVERT = 32,                 /* white box, black text */
	ZLL_CENTER = 64, ZLL_RIGHT = 128 /* text alignment */
};

enum { ZLL_EV_CLICK = 1, ZLL_EV_CHANGE };
enum { ZLL_KEY_UP = 1, ZLL_KEY_DOWN, ZLL_KEY_LEFT, ZLL_KEY_RIGHT, ZLL_KEY_OK, ZLL_KEY_BACK };

typedef struct zll_obj zll_obj;
typedef void (*zll_cb)(zll_obj *o, uint8_t ev);

struct zll_obj {
	const char *text;                /* label, button text, list items ("a\nb\nc"), suffix... */
	const void *data;                /* icon bitmap, spark values, number unit */
	zll_obj *next;
	zll_cb cb;
	int16_t val, min, max;
	uint8_t x, y, w, h;
	uint8_t type, flags;
};

typedef struct { zll_obj *first; } zll_screen;

/* Set up a widget (no memory is taken; the zll_obj is yours). w or h 0 = automatic. */
void zll_label(zll_obj *o, uint8_t x, uint8_t y, const char *text, uint8_t flags);
void zll_button(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *text, uint8_t flags, zll_cb cb);
void zll_check(zll_obj *o, uint8_t x, uint8_t y, const char *text, uint8_t flags, bool on, zll_cb cb);
void zll_toggle(zll_obj *o, uint8_t x, uint8_t y, const char *text, uint8_t flags, bool on, zll_cb cb);
void zll_radio(zll_obj *o, uint8_t x, uint8_t y, const char *text, uint8_t flags, bool on, zll_cb cb);
void zll_bar(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, int16_t min, int16_t max, int16_t val);
void zll_slider(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, int16_t min, int16_t max, int16_t val, zll_cb cb);
/* "Temp" ... "23.5 C": dec = digits after the point (val 235, dec 1). unit in RAM. */
void zll_number(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, const char *text, uint8_t flags, int16_t val, uint8_t dec, const char *unit);
void zll_bignum(zll_obj *o, uint8_t x, uint8_t y, uint8_t scale, int16_t val, uint8_t dec);
void zll_list(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *items, uint8_t flags, zll_cb cb);
void zll_icon(zll_obj *o, uint8_t x, uint8_t y, const uint8_t *bitmap_pgm, uint8_t w, uint8_t h);
void zll_gauge(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, int16_t min, int16_t max, int16_t val);
/* values: your array of w bytes (0..h-1); zll_spark_push() shifts a new one in. */
void zll_spark(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t *values);
void zll_frame(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *title, uint8_t flags);
void zll_separator(zll_obj *o, uint8_t y);
void zll_battery(zll_obj *o, uint8_t x, uint8_t y, int16_t percent);
void zll_signal(zll_obj *o, uint8_t x, uint8_t y, int16_t bars);    /* 0..4 */
void zll_spinner(zll_obj *o, uint8_t x, uint8_t y);
void zll_progress_text(zll_obj *o, uint8_t x, uint8_t y, uint8_t w, int16_t percent);   /* [=====   ] 63% */

void zll_add(zll_screen *s, zll_obj *o);
void zll_show(zll_screen *s);
void zll_set_value(zll_obj *o, int16_t v);
void zll_set_text(zll_obj *o, const char *text, uint8_t pgm);
void zll_set_checked(zll_obj *o, bool on);
void zll_set_hidden(zll_obj *o, bool hidden);
void zll_spark_push(zll_obj *o, uint8_t v);
void zll_invalidate(zll_obj *o);
void zll_focus(zll_obj *o);

/* ------------------------------------------------------------ main loop */

void zll_init(zll_display *d);
void zll_key(uint8_t key);           /* render happens right away */
void zll_tick(uint32_t now_ms);      /* spinner animation, then render what changed */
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
void zll_oled_contrast(zll_oled *o, uint8_t c);

#ifdef __cplusplus
}
#endif
#endif
