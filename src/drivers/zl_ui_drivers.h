/* zl_ui_drivers.h: small drivers for common SPI displays and touch chips, written from
 * the chips' datasheets. They only need a few bus functions from your board, so the same
 * driver runs on ESP32, STM32, RP2040, Arduino or anything else.
 *
 * Displays: ILI9341, ST7789 (also ST7735 style panels with offsets), ST7796S (320x480),
 *           GC9A01 (240x240 round), all 16-bit RGB565.
 * Touch:    XPT2046 (resistive, SPI), FT6206/FT6336 (I2C), GT911 (I2C), CST816 (I2C). */
#ifndef ZL_UI_DRIVERS_H
#define ZL_UI_DRIVERS_H

#include "../zl_ui.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------ display */

typedef struct {
	/* Send a command byte (DC low) and then its parameter bytes (DC high). */
	void (*cmd)(void *user, uint8_t cmd, const uint8_t *data, size_t n);
	/* Send pixel bytes (DC high), right after a RAMWR command. May start a DMA. */
	void (*pixels)(void *user, const void *px, size_t bytes);
	void (*delay_ms)(uint32_t ms);
	void *user;
} zl_ui_lcd_bus;

enum { ZL_UI_LCD_ILI9341, ZL_UI_LCD_ST7789, ZL_UI_LCD_ST7796, ZL_UI_LCD_GC9A01 };

typedef struct {
	zl_ui_lcd_bus bus;
	uint8_t type, rotation;          /* rotation 0..3 (90 degree steps) */
	uint8_t bgr, invert;             /* panel colour order and inversion (ST7789 panels usually invert = 1) */
	int16_t x_off, y_off;            /* RAM offset of the visible area (some ST7789 240x240 / 135x240 panels) */
	uint16_t w, h;                   /* size after rotation */
	uint8_t mirror;                  /* 1 if the picture shows mirrored (left and right swapped) */
	/* Optional panel table from your module's own datasheet, sent after the driver's init
	 * and before sleep out: { cmd, n, data[n] }, ... ending with { 0x00, 0xFF }.
	 * Some GC9A01 and ST7796 modules need their maker's power and gamma values. */
	const uint8_t *init_seq;
} zl_ui_lcd;

void zl_ui_lcd_init(zl_ui_lcd *lcd);
/* Use as zl_ui_display.flush with display.user = &lcd and display.fmt = ZL_UI_FMT_RGB565_SWAP
 * (these chips want big-endian pixels; the swap is free because zerolag-ui draws it that way). */
void zl_ui_lcd_flush(zl_ui_display *d, const zl_ui_area *a, const void *px);

/* ------------------------------------------------------------ touch */

typedef struct {
	int16_t raw_x0, raw_x1, raw_y0, raw_y1;   /* raw readings at the screen edges (calibration) */
	uint16_t w, h;                            /* screen size */
	uint8_t swap_xy, flip_x, flip_y;
} zl_ui_touch_cal;

/* XPT2046: xfer sends one control byte and returns the 12-bit result (two bytes read). */
typedef struct {
	uint16_t (*xfer)(void *user, uint8_t ctrl);
	void *user;
	zl_ui_touch_cal cal;
	uint16_t z_min;                  /* pressure needed for a touch, e.g. 300 */
} zl_ui_xpt2046;
bool zl_ui_xpt2046_read(zl_ui_xpt2046 *t, zl_coord *x, zl_coord *y);

/* I2C touch chips: read n bytes from register reg (8-bit or 16-bit register address). */
typedef struct {
	int (*read)(void *user, uint8_t addr, uint16_t reg, uint8_t reg_len, uint8_t *buf, size_t n);
	int (*write)(void *user, uint8_t addr, uint16_t reg, uint8_t reg_len, const uint8_t *buf, size_t n);
	void *user;
	zl_ui_touch_cal cal;             /* for these chips raw = pixels: set raw_x1 = w - 1 etc. */
} zl_ui_i2c_touch;
bool zl_ui_ft6x06_read(zl_ui_i2c_touch *t, zl_coord *x, zl_coord *y);   /* addr 0x38 */
bool zl_ui_gt911_read(zl_ui_i2c_touch *t, zl_coord *x, zl_coord *y);    /* addr 0x5D (or 0x14) */
bool zl_ui_cst816_read(zl_ui_i2c_touch *t, zl_coord *x, zl_coord *y);   /* addr 0x15 */

/* Raw reading to screen pixels with the calibration. */
void zl_ui_touch_map(const zl_ui_touch_cal *c, int rx, int ry, zl_coord *x, zl_coord *y);

#ifdef __cplusplus
}
#endif
#endif
