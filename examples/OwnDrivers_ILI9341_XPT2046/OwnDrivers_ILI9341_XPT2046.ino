/* OwnDrivers_ILI9341_XPT2046: zerolag-ui with its own ILI9341 + XPT2046 drivers on the
 * Arduino SPI library, no other library. Any 32-bit board with SPI (ESP32, RP2040, SAMD,
 * Due, STM32duino, Teensy).
 * Wiring (change the pins below): LCD CS, DC, RST; touch CS; SPI SCK/MOSI/MISO shared.
 * Status: compiled on a PC against stand-in headers; not yet run on a real board. */
#include <SPI.h>
#include <zerolag_ui.h>

#define PIN_LCD_CS   10
#define PIN_LCD_DC   9
#define PIN_LCD_RST  8
#define PIN_TOUCH_CS 7
#define SCREEN_W 240
#define SCREEN_H 320

static uint16_t buf[SCREEN_W * 16];
static uint8_t pool[24 * 1024];
static zl_ui_display disp;
static zl_ui_lcd lcd;
static zl_ui_xpt2046 touch;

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
static uint16_t touch_xfer(void *u, uint8_t ctrl)
{
	(void)u;
	SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
	digitalWrite(PIN_TOUCH_CS, LOW);
	SPI.transfer(ctrl);
	uint16_t v = (uint16_t)(SPI.transfer(0) << 8);
	v |= SPI.transfer(0);
	digitalWrite(PIN_TOUCH_CS, HIGH);
	SPI.endTransaction();
	return v >> 3;                               /* 12-bit result */
}

void setup()
{
	pinMode(PIN_LCD_CS, OUTPUT); pinMode(PIN_LCD_DC, OUTPUT); pinMode(PIN_LCD_RST, OUTPUT); pinMode(PIN_TOUCH_CS, OUTPUT);
	digitalWrite(PIN_LCD_CS, HIGH); digitalWrite(PIN_TOUCH_CS, HIGH);
	digitalWrite(PIN_LCD_RST, LOW); delay(10); digitalWrite(PIN_LCD_RST, HIGH); delay(120);
	SPI.begin();

	lcd.bus.cmd = lcd_cmd; lcd.bus.pixels = lcd_pixels; lcd.bus.delay_ms = wait_ms;
	lcd.type = ZL_UI_LCD_ILI9341; lcd.rotation = 0; lcd.bgr = 1; lcd.w = SCREEN_W; lcd.h = SCREEN_H;
	zl_ui_lcd_init(&lcd);

	touch.xfer = touch_xfer; touch.z_min = 300;
	touch.cal.raw_x0 = 200; touch.cal.raw_x1 = 3900;     /* measure yours: print raw values at the corners */
	touch.cal.raw_y0 = 240; touch.cal.raw_y1 = 3800;
	touch.cal.w = SCREEN_W; touch.cal.h = SCREEN_H;

	disp.w = SCREEN_W; disp.h = SCREEN_H; disp.fmt = ZL_UI_FMT_RGB565_SWAP;
	disp.buf = buf; disp.buf_px = SCREEN_W * 16;
	disp.flush = zl_ui_lcd_flush; disp.user = &lcd;
	zl_ui_init(&disp, pool, sizeof pool);

	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 8, 8);
	zl_ui_label_create(s, "Temperature");
	zl_ui_gauge_create(s, 0, 50, 27, "C");
	zl_ui_switch_create(s);
}

void loop()
{
	zl_coord x, y;
	static bool was;
	bool down = zl_ui_xpt2046_read(&touch, &x, &y);
	if (down || was) zl_ui_pointer(x, y, down);
	was = down;
	zl_ui_tick(millis());
	delay(5);
}
