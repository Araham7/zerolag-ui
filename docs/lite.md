# zerolag-ui-lite: for Arduino Uno, Nano, Mega and other small RAM boards

> **Short answer: the full zerolag-ui does not fit an Arduino Uno. zerolag-ui-lite does, with room to spare.**
>
> An Uno (ATmega328P) has **2 KB RAM and 32 KB flash**. The full toolkit needs a color screen buffer, a memory pool of several KB and about 49 KB of code plus fonts, so it is made for 32-bit boards. zerolag-ui-lite is a separate, much smaller toolkit for 1-bit OLED screens that keeps **under 0.75 KB of RAM** for a whole 4-screen app.

![Menu](../screenshots/lite-1-menu.png) ![Controls](../screenshots/lite-2-controls.png)

![Dashboard](../screenshots/lite-3-dashboard.png) ![Gauge](../screenshots/lite-4-gauge.png)

*These are the 4 demo screens on a simulated 128x64 OLED (drawn 4 times bigger). `make screens` makes them again.*

## Which edition for which board

| Board | Chip | RAM / flash | Edition | Checked how |
|---|---|---|---|---|
| Arduino Uno, Nano, Pro Mini | ATmega328P | 2 KB / 32 KB | **lite** | Built with avr-gcc: 10.4 KB flash (32%), 705 B RAM (34%) |
| Arduino Leonardo, Micro | ATmega32U4 | 2.5 KB / 32 KB | **lite** | Built with avr-gcc: 10.5 KB flash, 705 B RAM |
| Arduino Mega 2560 | ATmega2560 | 8 KB / 256 KB | **lite** | Built with avr-gcc: 10.6 KB flash (4%), 705 B RAM (9%) |
| Arduino Nano Every | ATmega4809 | 6 KB / 48 KB | **lite** | Should work (plain C, Wire); not built here (no compiler support for this chip on this PC) |
| ESP32, ESP32-S3, RP2040, SAMD21/51, Due, Teensy, STM32, Giga | 32-bit | 32 KB+ RAM | **full** (lite also works for OLEDs) | See [the tutorials](../tutorials/README.md) |

The numbers are for the bare-metal demo in `lite/examples/avr-uno-baremetal` (4 screens, 4 buttons, all widgets in use, own I2C code). An Arduino IDE sketch also links the Arduino core and the Wire library, which adds some KB of flash and about 200 B of RAM for Wire's buffers; that build was not measured here. **No real board has been run yet.**

## Why it is so small

```mermaid
flowchart LR
    A["Your widgets<br/>static zll_obj, 20 bytes each"] --> B["Render one page<br/>8 rows x 128 columns"]
    B --> C["128-byte buffer<br/>(the only pixel memory)"]
    C --> D["Send only the columns<br/>that changed"]
    D --> E["SSD1306 / SH1106<br/>over I2C or SPI"]
    E --> B
```

1. **No framebuffer.** A 128x64 screen as a full bitmap would take 1 KB, half the Uno's RAM. Lite draws one 8-pixel tall page at a time into a single **128-byte** buffer and sends it, then the next page.
2. **Only what changed.** Each widget that changes marks the pages and columns it covers. A slider step or a number change sends 1 to 2 pages (in the test, 7 key presses sent 21 page writes; a full screen is 8).
3. **No malloc, no hidden memory.** Every widget is a `static zll_obj` that you declare: **20 bytes on AVR**. Screens are linked lists of them.
4. **Everything constant stays in flash** (PROGMEM): the 5x7 font (520 bytes, drawn by hand for this project, codes 32 to 135 with symbols), icons, and your texts if you write them with `PSTR("...")` and the `ZLL_PGM` flag.
5. **Plain integer math.** No floats anywhere, so the float library is never linked.

## The 19 widgets

| Widget | Function | What it shows |
|---|---|---|
| Label | `zll_label` | text, left / center / right, inverted |
| Button | `zll_button` | framed text, OK clicks it |
| Check box | `zll_check` | box with a mark |
| Toggle | `zll_toggle` | small on / off switch at the right |
| Radio | `zll_radio` | one of a group (same screen) |
| Bar | `zll_bar` | filled progress bar |
| Slider | `zll_slider` | LEFT / RIGHT change it |
| Number | `zll_number` | "Temp ...... 23.5 C" with fixed decimals |
| Big number | `zll_bignum` | large digits (scaled font) |
| List | `zll_list` | menu with a cursor and a scroll bar |
| Icon | `zll_icon` | your bitmap from flash |
| Gauge | `zll_gauge` | half-circle dial with needle |
| Sparkline | `zll_spark` | small graph of the last values |
| Frame | `zll_frame` | box with a title |
| Separator | `zll_separator` | dotted line |
| Battery | `zll_battery` | battery with level |
| Signal | `zll_signal` | 0 to 4 bars |
| Spinner | `zll_spinner` | busy animation (from `zll_tick`) |
| Progress text | `zll_progress_text` | `[=====   ] 63%` |

Input is by keys: `ZLL_KEY_UP`, `DOWN` (move the focus or the list cursor), `LEFT`, `RIGHT` (change a value), `OK` (click, toggle), `BACK`. Buttons or a rotary encoder (turn = UP / DOWN, press = OK) work.

## A complete sketch

```cpp
#include <Wire.h>
#include <zl_lite.h>

static zll_oled oled;
static zll_screen scr;
static zll_obj title, temp, fan, save;

static void oled_write(void *u, uint8_t ctrl, const uint8_t *d, uint8_t n)
{
	Wire.beginTransmission(0x3C);       /* most 0.96" SSD1306 boards */
	Wire.write(ctrl);
	Wire.write(d, n);
	Wire.endTransmission();
}

static void on_save(zll_obj *o, uint8_t ev) { if (ev == ZLL_EV_CLICK) { /* save settings */ } }

void setup()
{
	pinMode(2, INPUT_PULLUP); pinMode(3, INPUT_PULLUP); pinMode(4, INPUT_PULLUP);
	Wire.begin(); Wire.setClock(400000);
	oled.write = oled_write; oled.chunk = 30;       /* AVR Wire buffer is 32 bytes */
	zll_oled_init(&oled, 128, 64);                  /* oled.sh1106 = 1 for 1.3" SH1106 */
	zll_init(&oled.disp);

	zll_label(&title, 0, 0, PSTR("Greenhouse"), ZLL_PGM | ZLL_INVERT);
	zll_number(&temp, 0, 16, 128, PSTR("Temp"), ZLL_PGM, 241, 1, "C");   /* 24.1 C */
	zll_toggle(&fan, 0, 30, PSTR("Fan"), ZLL_PGM, false, NULL);
	zll_button(&save, 32, 48, 64, PSTR("Save"), ZLL_PGM | ZLL_CENTER, on_save);
	zll_add(&scr, &title); zll_add(&scr, &temp); zll_add(&scr, &fan); zll_add(&scr, &save);
	zll_show(&scr);
}

void loop()
{
	static uint8_t last = 0xFF;
	uint8_t now = digitalRead(2) | digitalRead(3) << 1 | digitalRead(4) << 2;
	uint8_t pressed = last & ~now; last = now;          /* buttons to GND */
	if (pressed & 1) zll_key(ZLL_KEY_UP);
	if (pressed & 2) zll_key(ZLL_KEY_DOWN);
	if (pressed & 4) zll_key(ZLL_KEY_OK);
	zll_set_value(&temp, analogRead(A0) * 500L / 1023);   /* LM35 on A0, 0.1 C steps */
	zll_tick(millis());
	delay(10);
}
```

The step by step guide with wiring is [tutorials/08-uno-nano-mega-lite.md](../tutorials/08-uno-nano-mega-lite.md). This sketch is `lite/examples/Greenhouse_Minimal/Greenhouse_Minimal.ino`. A longer example (two screens, list menu) is `lite/examples/Uno_OLED_Menu/Uno_OLED_Menu.ino`. Buttons, toggles, check boxes, sliders and lists can take the focus by themselves.

## Rules for staying small

- Write texts as `PSTR("...")` with `ZLL_PGM`: they stay in flash. A text in RAM costs its length + 1 bytes of the 2 KB.
- Use `static` for every `zll_obj` and `zll_screen`. Never make them local variables in a function that returns.
- `zll_spark` keeps its values in your array (one byte per column), so a 64-column sparkline costs 64 bytes.
- `zll_set_value` and `zll_set_text` only redraw when the value really changed, so calling them every loop is fine.
- Keep `Serial` out if you are short of RAM: on an Uno its buffers take more than 150 bytes.

## Size of the parts (ATmega328P, avr-gcc -Os)

| Part | Flash | RAM |
|---|---|---|
| zl_lite.c (all 19 widgets, render, OLED driver), before unused parts are dropped | 8.9 KB | 146 B (page buffer + state) |
| 5x7 font | 0.5 KB | 0 |
| Each widget | 0 | 20 B |
| Whole 4-screen demo with own I2C and buttons (`-flto`, unused code dropped) | 10.4 KB | 705 B |

## Files

```
lite/
  src/zl_lite.h, zl_lite.c, zll_font.c   the library (copy these 3 files, or install as Arduino library)
  library.properties                      Arduino library "zerolag-ui-lite"
  examples/Greenhouse_Minimal/            smallest Arduino IDE sketch
  examples/Uno_OLED_Menu/                 Arduino IDE sketch with a menu
  examples/avr-uno-baremetal/             avr-gcc + avrdude build without the Arduino core
  sim/                                    PC simulator and the test that makes the pictures
  tools/font5x7.py                        the hand drawn font, as text, and its generator
```
