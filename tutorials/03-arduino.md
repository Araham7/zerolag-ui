# 03: Arduino IDE (and PlatformIO) on 32-bit boards

zerolag-ui is an Arduino library. All 80 widgets work on 32-bit boards: ESP32, ESP32-S2/S3/C3, RP2040 (Pico), SAMD21/SAMD51 (Zero, MKR, Feather M4), Arduino Due, Giga, Teensy 3/4, STM32duino. For **Uno, Nano and Mega** use the lite edition: [08-uno-nano-mega-lite.md](08-uno-nano-mega-lite.md).

**Status:** both examples were compiled and run on a PC against stand-in Arduino headers (`tests/check-arduino.sh`); **not yet run on a real board.**

## Step 1: install the library

Arduino IDE 2:

1. Download the repository as ZIP from GitHub (**Code > Download ZIP**).
2. **Sketch > Include Library > Add .ZIP Library...** and pick the ZIP.
3. Restart the IDE. **File > Examples > zerolag-ui** now has `TFT_eSPI_Settings` and `OwnDrivers_ILI9341_XPT2046`.

Or clone it into your libraries folder: `git clone https://github.com/Araham7/zerolag-ui ~/Arduino/libraries/zerolag-ui`.

PlatformIO: add to `platformio.ini`:

```ini
lib_deps = https://github.com/Araham7/zerolag-ui
```

## Step 2: pick a way to drive the screen

| Way | Use when | Example |
|---|---|---|
| **TFT_eSPI** library | ESP32 / RP2040, you already use TFT_eSPI, many panel types | `TFT_eSPI_Settings` |
| **zerolag-ui's own drivers** | any board with the Arduino SPI library, ILI9341 or ST7789, no other library | `OwnDrivers_ILI9341_XPT2046` |
| **own drivers, round screen** | 1.28" GC9A01 240x240 with CST816 touch (also ST7796S 320x480) | `OwnDrivers_GC9A01_CST816` |

## Way A: with TFT_eSPI

1. Install **TFT_eSPI** (Library Manager).
2. Set your panel and pins in TFT_eSPI's `User_Setup.h` (for the ESP32 + ILI9341 wiring of [02](02-esp32-esp-idf.md): `ILI9341_DRIVER`, `TFT_MOSI 23`, `TFT_SCLK 18`, `TFT_CS 5`, `TFT_DC 2`, `TFT_RST 4`, `TFT_MISO 19`, `TOUCH_CS 15`).
3. Run TFT_eSPI's `Touch_calibrate` example once and put its `setTouch(...)` line into `setup()` after `tft.init()`.
4. Open **File > Examples > zerolag-ui > TFT_eSPI_Settings**, pick your board, upload.

```cpp
/* TFT_eSPI_Settings: zerolag-ui with the TFT_eSPI library (display + resistive touch).
 * Boards: ESP32, ESP32-S3, RP2040 (Pico). Set your pins in TFT_eSPI's User_Setup.h.
 * Status: compiled on a PC against stand-in headers; not yet run on a real board. */
#include <TFT_eSPI.h>
#include <zerolag_ui.h>

#define SCREEN_W 240
#define SCREEN_H 320
#define BUF_ROWS 20

TFT_eSPI tft;
static uint16_t buf[SCREEN_W * BUF_ROWS];      /* 9.6 KB draw buffer (a strip of the screen) */
static uint8_t pool[24 * 1024];                /* widgets and text live here */
static zl_ui_display disp;
static zl_ui_obj *label;

static void flush(zl_ui_display *d, const zl_ui_area *a, const void *px)
{
	(void)d;
	tft.startWrite();
	tft.setAddrWindow(a->x0, a->y0, a->x1 - a->x0, a->y1 - a->y0);
	tft.pushColors((uint16_t *)px, (a->x1 - a->x0) * (a->y1 - a->y0), false);   /* already byte-swapped */
	tft.endWrite();
}

static void on_slider(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_VALUE_CHANGED) zl_ui_label_set_textf(label, "Brightness %d%%", (int)zl_ui_get_value(o));
}

void setup()
{
	tft.init();
	tft.setRotation(0);
	disp.w = SCREEN_W; disp.h = SCREEN_H;
	disp.fmt = ZL_UI_FMT_RGB565_SWAP;            /* SPI panels want big-endian pixels */
	disp.buf = buf; disp.buf_px = SCREEN_W * BUF_ROWS;
	disp.flush = flush;
	zl_ui_init(&disp, pool, sizeof pool);

	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 8, 8);
	zl_ui_set_font(zl_ui_label_create(s, "Settings"), zl_ui_theme_get()->title);
	label = zl_ui_label_create(s, "Brightness 50%");
	zl_ui_obj *sl = zl_ui_slider_create(s, 0, 100, 50);
	zl_ui_set_cb(sl, on_slider, NULL);
	zl_ui_checkbox_create(s, "Wi-Fi");
	zl_ui_button_create(s, "Save");
}

void loop()
{
	uint16_t x, y;
	bool down = tft.getTouch(&x, &y);            /* calibrate once with TFT_eSPI's Touch_calibrate example */
	static bool was_down;
	if (down || was_down) zl_ui_pointer((zl_coord)x, (zl_coord)y, down);   /* drawn at once */
	was_down = down;
	zl_ui_tick(millis());                        /* timers and animations */
	delay(5);
}
```

Notes:

- `disp.fmt = ZL_UI_FMT_RGB565_SWAP` makes the buffer already in the byte order the panel wants, so `pushColors(..., false)` sends it without swapping.
- The draw buffer is 20 rows (9.6 KB) and the pool 24 KB: fine for ESP32 and RP2040 (264 KB RAM). On a SAMD21 (32 KB RAM) use 10 rows and a 12 KB pool.

## Way B: zerolag-ui's own drivers (no other library)

The pins at the top of the sketch (LCD CS 10, DC 9, RST 8, touch CS 7) are only an example: change them to yours. The sketch uses `SPI.begin()` with the board's default SPI pins (ESP32: SCK 18, MOSI 23, MISO 19; Pico: SCK 18, MOSI 19, MISO 16; Due / Zero: the ICSP or SPI header).

```cpp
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
```

Speed tip: the byte loop in `lcd_pixels` is simple but slow. On ESP32 use `SPI.writeBytes(p, bytes)`, on RP2040 `SPI.transfer(buf, nullptr, bytes)` (arduino-pico), on Teensy `SPI.transfer(buf, nullptr, bytes)`: one call for the whole strip.

## Step 3: your own screen

Change the widgets in `setup()`. Everything from [docs/widgets.md](../docs/widgets.md) works. A small dashboard:

```cpp
zl_ui_obj *s = zl_ui_screen();
zl_ui_set_layout(s, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_EVENLY, ZL_UI_PLACE_CENTER, true);   /* wrap */
zl_ui_obj *g = zl_ui_gauge_create(s, 0, 100, 40, "%");
zl_ui_obj *t = zl_ui_thermometer_create(s, -10, 50, 24);
zl_ui_obj *chart = zl_ui_chart_create(s, ZL_UI_CHART_AREA, 30);
zl_ui_set_size(chart, ZL_UI_FILL, 90);
int temp_series = zl_ui_chart_series(chart, ZL_UI_RGB(240, 90, 60));
/* in loop(), once a second: */
zl_ui_chart_push(chart, temp_series, readTemperature());
zl_ui_set_value(t, readTemperature(), true);
```

## Memory on Arduino boards

| Board | RAM | Draw buffer | Pool | Fonts |
|---|---|---|---|---|
| ESP32 / S3 | 320 KB+ | 20 to 40 rows | 32 to 64 KB | all |
| RP2040 | 264 KB | 20 rows | 32 KB | all |
| SAMD51, Teensy 4 | 192 KB+ | 20 rows | 32 KB | all |
| Due | 96 KB | 16 rows | 24 KB | all |
| SAMD21 (Zero, MKR) | 32 KB | 8 to 10 rows | 10 to 12 KB | turn off 28 and 40 px (`ZL_UI_FONT_28 0`, `ZL_UI_FONT_40 0`) |

Arduino builds do not take `-D` flags easily: to turn fonts off, edit `src/zl_ui_conf.h` in the installed library.
