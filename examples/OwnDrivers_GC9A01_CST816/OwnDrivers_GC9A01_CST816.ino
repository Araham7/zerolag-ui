/* OwnDrivers_GC9A01_CST816: a round 240x240 watch face on a GC9A01 display with CST816
 * touch (the common 1.28" round modules), using zerolag-ui's own drivers and the Arduino
 * SPI and Wire libraries only. Any 32-bit board with SPI and I2C (ESP32, RP2040, STM32duino).
 * Wiring (change the pins below): LCD CS, DC, RST on SPI SCK/MOSI; touch SDA/SCL on I2C.
 * The same sketch drives an ST7796S 320x480: set LCD_TYPE, SCREEN_W/H and invert = 0.
 * Status: compiled and run on a PC against stand-in headers and a model of the panel
 * (tests/test_lcd.c); not yet run on a real module. */
#include <SPI.h>
#include <Wire.h>
#include <zerolag_ui.h>

#define PIN_LCD_CS   10
#define PIN_LCD_DC   9
#define PIN_LCD_RST  8
#define LCD_TYPE     ZL_UI_LCD_GC9A01
#define SCREEN_W     240
#define SCREEN_H     240

static uint16_t buf[SCREEN_W * 20];
static uint8_t pool[24 * 1024];
static zl_ui_display disp;
static zl_ui_lcd lcd;
static zl_ui_i2c_touch touch;
/* The round glass: visible x0, x1 per row. zerolag-ui then skips the hidden corners
 * (about 20% less to draw and send). zerolag-ui Studio exports this as a const table. */
static uint16_t round_rows[2 * SCREEN_H];
static void make_round_rows(void)
{
	long r2 = (long)SCREEN_W * SCREEN_W;               /* in half pixels: (2r)^2 */
	for (int y = 0; y < SCREEN_H; y++) {
		long dy = 2 * y + 1 - SCREEN_H, h = 0;
		while ((h + 1) * (h + 1) + dy * dy <= r2) h++;    /* h = sqrt(r2 - dy^2), in half pixels */
		round_rows[2 * y] = (uint16_t)((SCREEN_W - h) / 2);
		round_rows[2 * y + 1] = (uint16_t)((SCREEN_W + h + 1) / 2);
	}
}

/* ---- bus functions for the drivers ---- */
static void lcd_cmd(void *u, uint8_t c, const uint8_t *d, size_t n)
{
	(void)u;
	SPI.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
	digitalWrite(PIN_LCD_CS, LOW);
	digitalWrite(PIN_LCD_DC, LOW); SPI.transfer(c);
	digitalWrite(PIN_LCD_DC, HIGH);
	for (size_t i = 0; i < n; i++) SPI.transfer(d[i]);
	digitalWrite(PIN_LCD_CS, HIGH);
	SPI.endTransaction();
}
static void lcd_pixels(void *u, const void *px, size_t bytes)
{
	(void)u;
	SPI.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
	digitalWrite(PIN_LCD_CS, LOW);
	digitalWrite(PIN_LCD_DC, HIGH);
	const uint8_t *p = (const uint8_t *)px;
	for (size_t i = 0; i < bytes; i++) SPI.transfer(p[i]);    /* use SPI.transfer(buf, n) / DMA if your core has it */
	digitalWrite(PIN_LCD_CS, HIGH);
	SPI.endTransaction();
}
static void wait_ms(uint32_t ms) { delay(ms); }
static int i2c_read(void *u, uint8_t addr, uint16_t reg, uint8_t reg_len, uint8_t *b, size_t n)
{
	(void)u;
	Wire.beginTransmission(addr);
	if (reg_len == 2) Wire.write((uint8_t)(reg >> 8));
	Wire.write((uint8_t)reg);
	if (Wire.endTransmission(false)) return -1;
	Wire.requestFrom(addr, (uint8_t)n);
	for (size_t i = 0; i < n; i++) { int v = Wire.read(); if (v < 0) return -1; b[i] = (uint8_t)v; }
	return 0;
}
static int i2c_write(void *u, uint8_t addr, uint16_t reg, uint8_t reg_len, const uint8_t *b, size_t n)
{
	(void)u;
	Wire.beginTransmission(addr);
	if (reg_len == 2) Wire.write((uint8_t)(reg >> 8));
	Wire.write((uint8_t)reg);
	Wire.write(b, n);
	return Wire.endTransmission() ? -1 : 0;
}

void setup()
{
	pinMode(PIN_LCD_CS, OUTPUT); pinMode(PIN_LCD_DC, OUTPUT); pinMode(PIN_LCD_RST, OUTPUT);
	digitalWrite(PIN_LCD_CS, HIGH);
	digitalWrite(PIN_LCD_RST, LOW); delay(10); digitalWrite(PIN_LCD_RST, HIGH); delay(120);
	SPI.begin();
	Wire.begin(); Wire.setClock(400000);

	lcd.bus.cmd = lcd_cmd; lcd.bus.pixels = lcd_pixels; lcd.bus.delay_ms = wait_ms;
	lcd.type = LCD_TYPE; lcd.rotation = 0; lcd.bgr = 1;
	lcd.invert = 1;                                /* GC9A01 IPS panels show the right colours inverted */
	lcd.w = SCREEN_W; lcd.h = SCREEN_H;
	/* Picture mirrored? lcd.mirror = 1. Dark or washed out? put your module's init table in lcd.init_seq. */
	zl_ui_lcd_init(&lcd);

	touch.read = i2c_read; touch.write = i2c_write;
	touch.cal.raw_x1 = SCREEN_W - 1; touch.cal.raw_y1 = SCREEN_H - 1;   /* CST816 reports pixels */
	touch.cal.w = SCREEN_W; touch.cal.h = SCREEN_H;

	disp.w = SCREEN_W; disp.h = SCREEN_H; disp.fmt = ZL_UI_FMT_RGB565_SWAP;
	disp.buf = buf; disp.buf_px = SCREEN_W * 20;
	disp.flush = zl_ui_lcd_flush; disp.user = &lcd;
	make_round_rows();
	disp.visible = round_rows;                     /* the ST7796S is square: leave this out there */
	zl_ui_init(&disp, pool, sizeof pool);

	zl_ui_use_theme(ZL_UI_THEME_DARK);
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj *g = zl_ui_gauge_create(s, 0, 100, 72, "%");
	zl_ui_set_size(g, SCREEN_W - 40, SCREEN_H - 40);   /* keep inside the round glass */
	zl_ui_set_at(g, ZL_UI_AT_CENTER, 0, 0);
	zl_ui_obj *l = zl_ui_label_create(s, "Battery");
	zl_ui_set_at(l, ZL_UI_AT_BOTTOM_MID, 0, -14);
}

void loop()
{
	zl_coord x, y;
	static bool was;
	bool down = zl_ui_cst816_read(&touch, &x, &y);
	if (down || was) zl_ui_pointer(x, y, down);
	was = down;
	zl_ui_tick(millis());
	delay(5);
}
