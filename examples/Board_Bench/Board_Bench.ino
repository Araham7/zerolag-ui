/* Board_Bench: measures zerolag-ui on your board and prints the numbers on the serial
 * monitor (115200 baud), so they can go into docs/benchmark.md. Same screen as the PC
 * benchmark in bench/ (label, slider, switch, checkbox, button, bar, arc, a list of text).
 * Board: any 32-bit Arduino board with SPI, tested first on ESP32 with an ILI9341 240x320
 * screen (the XPT2046 touch chip is not needed: touches are played by the sketch).
 * The times include sending the pixels over SPI, like a real app.
 * Status: compiled on a PC against stand-in headers; not yet run on a real board. */
#include <SPI.h>
#include <zerolag_ui.h>

#ifndef BENCH_HINDI
#define BENCH_HINDI 1      /* 1: also time a Hindi screen (needs about 130 KB more flash) */
#endif

#if defined(ESP32)              /* the ESP32 wiring of tutorials/02 (SCK 18, MOSI 23, MISO 19) */
#define PIN_LCD_CS   5
#define PIN_LCD_DC   2
#define PIN_LCD_RST  4
#define PIN_TOUCH_CS 15
#else
#define PIN_LCD_CS   10
#define PIN_LCD_DC   9
#define PIN_LCD_RST  8
#define PIN_TOUCH_CS 7
#endif                          /* the touch CS is kept high so a touch chip on the bus stays quiet */
#define SCREEN_W 240
#define SCREEN_H 320

static uint16_t buf[SCREEN_W * 16];
static uint8_t pool[32 * 1024];
static zl_ui_display disp;
static zl_ui_lcd lcd;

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

static uint32_t median(uint32_t *t, int n)
{
	for (int i = 1; i < n; i++) for (int j = i; j > 0 && t[j - 1] > t[j]; j--) { uint32_t x = t[j]; t[j] = t[j - 1]; t[j - 1] = x; }
	return t[n / 2];
}

static void bench_screen(zl_ui_obj **slider)
{
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj_clean(s);
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 10, 10);
	zl_ui_label_create(s, "Settings");
	*slider = zl_ui_slider_create(s, 0, 100, 40);
	zl_ui_switch_create(s);
	zl_ui_checkbox_create(s, "Auto update");
	zl_ui_button_create(s, "Apply");
	zl_ui_bar_create(s, 0, 100, 60);
	zl_ui_arc_create(s, 0, 100, 70);
	for (int i = 0; i < SCREEN_H / 12; i++) zl_ui_label_create(s, "Row of text in the list");
	zl_ui_set_flag(s, ZL_UI_SCROLLABLE, true);
}

static void run(void)
{
	static uint32_t t[50];
	zl_ui_obj *sl;
	bench_screen(&sl);
	zl_ui_tick(millis()); zl_ui_refresh();
	zl_ui_area all = { 0, 0, SCREEN_W, SCREEN_H };
	for (int i = 0; i < 20; i++) { zl_ui_invalidate_area(&all); uint32_t a = micros(); zl_ui_refresh(); t[i] = micros() - a; }
	uint32_t full = median(t, 20);
	for (int i = 0; i < 50; i++) { uint32_t a = micros(); zl_ui_set_value(sl, i * 2, false); zl_ui_refresh(); t[i] = micros() - a; }
	uint32_t slider = median(t, 50);
	int sx = sl->a.x0, sy = (sl->a.y0 + sl->a.y1) / 2, sw = sl->a.x1 - sl->a.x0;
	for (int i = 0; i < 50; i++) {                   /* a touch is drawn and sent inside zl_ui_pointer() */
		uint32_t a = micros();
		zl_ui_pointer((zl_coord)(sx + 10 + (i * 37) % (sw - 20)), (zl_coord)sy, true);
		t[i] = micros() - a;
		zl_ui_pointer((zl_coord)(sx + 10), (zl_coord)sy, false);
		delay(20); zl_ui_tick(millis());
	}
	uint32_t touch_us = median(t, 50);
	zl_ui_mem_info m; zl_ui_mem_get(&m);
	Serial.print("ZLBENCH board_screen "); Serial.print(SCREEN_W); Serial.print("x"); Serial.print(SCREEN_H);
	Serial.print(" full_redraw_us="); Serial.print(full);
	Serial.print(" slider_us="); Serial.print(slider);
	Serial.print(" touch_to_screen_us="); Serial.print(touch_us);
	Serial.print(" ui_memory_bytes="); Serial.println((unsigned long)m.max_used);
#if BENCH_HINDI
	zl_ui_font_add(&zl_ui_font_deva_16);
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj_clean(s);
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 10, 10);
	zl_ui_label_create(s, "नमस्ते! ज़ीरोलैग यूआई में आपका स्वागत है।");
	zl_ui_label_create(s, "संयुक्ताक्षर: क्षत्रिय, ज्ञान, श्री, द्वार, स्थिति, राष्ट्र, प्रधानमंत्री");
	zl_ui_label_create(s, "मात्राएँ: कि की कु कू कृ के कै को कौ कं कँ");
	zl_ui_button_create(s, "ठीक है");
	zl_ui_tick(millis()); zl_ui_refresh();
	for (int i = 0; i < 10; i++) { zl_ui_invalidate_area(&all); uint32_t a = micros(); zl_ui_refresh(); t[i] = micros() - a; }
	Serial.print("ZLBENCH hindi_full_redraw_us="); Serial.println(median(t, 10));
	zl_ui_font_clear();
#endif
}

void setup()
{
	Serial.begin(115200);
	delay(500);
	pinMode(PIN_LCD_CS, OUTPUT); pinMode(PIN_LCD_DC, OUTPUT); pinMode(PIN_LCD_RST, OUTPUT); pinMode(PIN_TOUCH_CS, OUTPUT);
	digitalWrite(PIN_LCD_CS, HIGH); digitalWrite(PIN_TOUCH_CS, HIGH);
	digitalWrite(PIN_LCD_RST, LOW); delay(10); digitalWrite(PIN_LCD_RST, HIGH); delay(120);
	SPI.begin();
	lcd.bus.cmd = lcd_cmd; lcd.bus.pixels = lcd_pixels; lcd.bus.delay_ms = wait_ms;
	lcd.type = ZL_UI_LCD_ILI9341; lcd.rotation = 0; lcd.bgr = 1; lcd.w = SCREEN_W; lcd.h = SCREEN_H;
	zl_ui_lcd_init(&lcd);
	disp.w = SCREEN_W; disp.h = SCREEN_H; disp.fmt = ZL_UI_FMT_RGB565_SWAP;
	disp.buf = buf; disp.buf_px = SCREEN_W * 16;
	disp.flush = zl_ui_lcd_flush; disp.user = &lcd;
	zl_ui_init(&disp, pool, sizeof pool);
	Serial.println("ZLBENCH start");
}

void loop()
{
	run();
	delay(5000);        /* the numbers again every 5 s; copy the ZLBENCH lines */
}
