# zerolag-ui-lite: for Arduino Uno, Nano, Mega and other small RAM boards

> **Short answer: the full zerolag-ui does not fit an Arduino Uno. zerolag-ui-lite does, with 45 widgets.**
>
> An Uno (ATmega328P) has **2 KB RAM and 32 KB flash**. The full toolkit needs a color screen buffer, a memory pool of several KB and about 49 KB of code plus fonts, so it is made for 32-bit boards. zerolag-ui-lite is a separate, much smaller toolkit for 1-bit OLED screens: **45 widgets, each only 22 bytes of RAM, and each widget's code is linked only if your sketch uses it.**

![Menu](../screenshots/lite-1-menu.png) ![Navigation](../screenshots/lite-05-navigation.png)

![Time](../screenshots/lite-06-time.png) ![Dials](../screenshots/lite-08-dials.png)

*Pictures from the PC simulator of a 128x64 OLED, drawn 4 times bigger. All 16 screens are in the [gallery](gallery.md#lite-edition-arduino-uno--nano--mega-128x64-oled). `make screens` makes them again.*

## Which edition for which board

| Board | Chip | RAM / flash | Edition | Checked how |
|---|---|---|---|---|
| Arduino Uno, Nano, Pro Mini | ATmega328P | 2 KB / 32 KB | **lite** | Built with avr-gcc: 4-screen demo 12.7 KB flash (39%), 756 B RAM (37%) |
| Arduino Leonardo, Micro | ATmega32U4 | 2.5 KB / 32 KB | **lite** | Built with avr-gcc: 4-screen demo 12.8 KB flash, 756 B RAM |
| Arduino Mega 2560 | ATmega2560 | 8 KB / 256 KB | **lite** | Built with avr-gcc: 4-screen demo 12.9 KB, 756 B; **all 45 widgets on 14 screens in one program: 30.3 KB flash, 2.1 KB RAM** |
| Arduino Nano Every | ATmega4809 | 6 KB / 48 KB | **lite** | Should work (plain C, Wire); not built here (no compiler support for this chip on this PC) |
| ESP32, RP2040, SAMD, Due, Teensy, STM32, Giga | 32-bit | 32 KB+ RAM | **full** (lite also works for OLEDs) | See [the tutorials](../tutorials/README.md) |

An Arduino IDE sketch also links the Arduino core and the Wire library, which adds some KB of flash and about 200 B of RAM for Wire's buffers; that build was not measured here. **No real board has been run yet.**

How many widgets fit on an Uno: RAM is the limit, not flash. With 22 B per widget, 30 to 40 widgets spread over several screens leave plenty of room; all 45 kinds at once fit in flash (30 KB) but the 14-screen demo with 82 objects needs 2.1 KB RAM, which is why that one is measured on the Mega.

## Why it is so small

```mermaid
flowchart LR
    A["Your widgets<br/>static zll_obj, 22 bytes each"] --> B["Render one page<br/>8 rows x 128 columns"]
    B --> C["128-byte buffer<br/>(the only pixel memory)"]
    C --> D["Send only the columns<br/>that changed"]
    D --> E["SSD1306 / SH1106<br/>over I2C or SPI"]
    E --> B
```

1. **No framebuffer.** A 128x64 screen as a full bitmap would take 1 KB, half the Uno's RAM. Lite draws one 8-pixel tall page at a time into a single **128-byte** buffer and sends it, then the next page.
2. **Only what changed.** Each widget that changes marks the pages and columns it covers. A slider step or a number change sends 1 to 2 pages.
3. **Only what you use.** Every widget has its own function, reached only through its maker (`zll_knob()`, `zll_calendar()`...). If your sketch never calls a maker, the linker drops that widget's code. The Arduino IDE does this by default.
4. **No malloc, no hidden memory.** Every widget is a `static zll_obj` that you declare: **22 bytes on AVR**.
5. **Everything constant stays in flash** (PROGMEM): the 5x7 font (520 bytes, drawn by hand for this project), the 20 symbols (160 bytes, also hand drawn), month names, and your texts if you write them with `PSTR("...")` and the `ZLL_PGM` flag.
6. **Integer math only.** Round widgets use a 7-entry sine table and straight lines; no floats, so the float library is never linked.

## The 45 widgets and what each costs

Flash = how much the program grows when you add that widget to a sketch that has only a label (ATmega328P, avr-gcc -Os -flto, unused code dropped). The base (core, page buffer, OLED driver, font, one label) is **3.6 KB flash and about 200 B RAM**. Round widgets (gauge, knob, compass, analog clock) share about 1 KB of circle code, so the second one costs less than the table shows. RAM for every widget is its 22-byte `zll_obj` (plus your own arrays for charts and text input).

| Widget | Maker | What it shows | Flash |
|---|---|---|---|
| **Text and basics** | | | |
| label | `zll_label` | text, left / center / right, inverted bar | in the base |
| marquee | `zll_marquee` | text that scrolls sideways when too long | 540 B |
| button | `zll_button` | framed text, OK clicks it | 546 B |
| frame | `zll_frame` | box with a title | 408 B |
| separator | `zll_separator` | dotted line | 164 B |
| icon | `zll_icon` | your own bitmap from flash | 244 B |
| symbol | `zll_symbol` | 20 built-in 8x8 symbols (Wi-Fi, bell, home, lock, heart, drop, bolt, mail, play...) | 358 B |
| **Choices** | | | |
| check | `zll_check` | check box | 1.2 KB |
| toggle | `zll_toggle` | on / off switch | 1.2 KB |
| radio | `zll_radio` | one of a group | 1.2 KB |
| list | `zll_list` | menu with cursor and scroll bar | 1.2 KB |
| roller | `zll_roller` | wheel of items, edit with OK | 1.1 KB |
| tabs | `zll_tabs` | tab row, LEFT / RIGHT switch | 868 B |
| spinbox | `zll_spinbox` | `< 12 >` number with steps | 852 B |
| **Values and meters** | | | |
| bar | `zll_bar` | progress bar, vertical when h > w | 694 B |
| slider | `zll_slider` | LEFT / RIGHT change it | 898 B |
| number | `zll_number` | `Temp ...... 23.5 C` | 710 B |
| bignum | `zll_bignum` | large digits (scaled font) | 696 B |
| seg7 | `zll_seg7` | 7-segment digits, 10 to 64 px tall | 1.0 KB |
| progress text | `zll_progress_text` | `[=====   ] 63%` | 862 B |
| level | `zll_level` | VU meter with falling peak | 870 B |
| gauge | `zll_gauge` | half dial with needle | 2.1 KB |
| knob | `zll_knob` | 270 degree knob, LEFT / RIGHT | 2.2 KB |
| thermo | `zll_thermo` | thermometer with scale | 1.2 KB |
| compass | `zll_compass` | compass rose with heading | 2.1 KB |
| **Time** | | | |
| clock | `zll_clock` | digital clock, seconds optional, scale 1 to 4 | 668 B |
| aclock | `zll_aclock` | analog clock face | 2.0 KB |
| calendar | `zll_calendar` | month view, pick a day | 1.6 KB |
| **Data** | | | |
| spark | `zll_spark` | tiny line graph | 504 B |
| chart | `zll_chart` | line chart with frame, grid, last value | 1.5 KB |
| barchart | `zll_barchart` | bar chart | 770 B |
| table | `zll_table` | grid of cells, header row | 936 B |
| scrollbar | `zll_scrollbar` | for your own long content | 754 B |
| **Navigation and status** | | | |
| dots | `zll_dots` | page dots | 406 B |
| stepper | `zll_stepper` | steps of a process (done / now / later) | 1.0 KB |
| statusbar | `zll_statusbar` | top bar: title, time, signal, battery | 818 B |
| battery | `zll_battery` | battery level | 452 B |
| signal | `zll_signal` | 0 to 4 bars | 380 B |
| spinner | `zll_spinner` | busy animation | 412 B |
| led | `zll_led` | LED on / off / blinking, with text | 848 B |
| **Popups** | | | |
| msgbox | `zll_msgbox + zll_popup` | message box with buttons, takes all keys | 1.5 KB |
| toast | `zll_toast` | short note that goes away by itself | 462 B |
| alert | `zll_alert` | blinking banner for alarms | 560 B |
| **Text entry** | | | |
| textinput | `zll_textinput` | type with UP / DOWN / LEFT / RIGHT, BACK deletes | 1.3 KB |
| keypad | `zll_keypad` | key grid like `123 / 456 / 789 / *0#` | 1.3 KB |

Input is by keys: `ZLL_KEY_UP`, `DOWN` (move the focus or a list cursor), `LEFT`, `RIGHT` (change a value, switch tabs), `OK` (click, toggle, start or end editing), `BACK`. Buttons or a rotary encoder (turn = UP / DOWN, press = OK) work.

**Edit mode.** Widgets that need the arrows for themselves (spin box, roller, calendar, text input, key pad) start editing on OK and end on OK (or BACK). While editing they get every arrow; otherwise the arrows move the focus as usual. `zll_editing(o)` tells you which one is being edited.

**Popups.** `zll_popup(&box)` puts a message box on top of the current screen and gives it all keys until the user picks a button; then the focus goes back where it was. `zll_toast()` shows a note for some milliseconds and removes itself.

## Styles

A 1-bit screen has only two colors, so instead of color themes the lite edition has:

| Call | Effect |
|---|---|
| `zll_set_inverted(true)` | whole screen white, content black (done in the page buffer, works on any display) |
| `zll_oled_contrast(&oled, 0..255)` | brightness of the OLED (dim at night, saves power) |
| `zll_oled_flip(&oled, true)` | turn the picture 180 degrees, for a module mounted upside down |
| `ZLL_INVERT` flag | one label, table header or marquee white with black text |

![Inverted](../screenshots/lite-16-inverted.png)

The full edition has 20 color themes: [themes.md](themes.md).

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

This sketch is `lite/examples/Greenhouse_Minimal`. Bigger examples: `Uno_OLED_Menu` (list menu, two screens) and **`Uno_Thermostat`** (tabs, status bar with clock, 7-segment temperature, LED, spin box, roller, toggle, line chart and a message box before saving, 6 buttons). Step by step with wiring: [tutorials/08-uno-nano-mega-lite.md](../tutorials/08-uno-nano-mega-lite.md).

## Rules for staying small

- Write texts as `PSTR("...")` with `ZLL_PGM`: they stay in flash. A text in RAM costs its length + 1 bytes of the 2 KB.
- Use `static` for every `zll_obj` and `zll_screen`. Never make them local variables in a function that returns.
- Charts and sparklines keep their values in your array (one byte per point), and the text input in your char buffer.
- `zll_set_value` and `zll_set_text` only redraw when the value really changed, so calling them every loop is fine.
- Keep `Serial` out if you are short of RAM: on an Uno its buffers take more than 150 bytes.

## Files

```
lite/
  src/zl_lite.h                 the API (one header)
  src/zl_lite.c                 core: page drawing, render, focus, keys, ticks, OLED driver
  src/zll_w_basic.c             label, button, check, toggle, radio, list, bar, slider, numbers...
  src/zll_w_dial.c              gauge, knob, compass, thermometer, level, clocks, 7-segment, LED
  src/zll_w_nav.c               spin box, roller, tabs, dots, stepper, scroll bar, popups, status bar
  src/zll_w_data.c              charts, table, calendar, text input, key pad
  src/zll_font.c, zll_icons.c   hand drawn 5x7 font and 8x8 symbols
  library.properties            Arduino library "zerolag-ui-lite"
  examples/                     Greenhouse_Minimal, Uno_OLED_Menu, Uno_Thermostat, avr-uno-baremetal
  sim/                          PC simulator, the test, and the demo screens
  tools/font5x7.py, icons8.py   the font and symbols as text, and their generators
```

## Changes in 0.2

- 26 new widgets (19 to 45).
- Each widget's code is linked only when used (a function per widget instead of one big switch). The cost: `zll_obj` is 22 bytes instead of 20, and the 4-screen demo grew from 10.4 to 12.7 KB flash because it now draws the radio buttons with a circle and has the edit, popup and style code.
- `zll_set_inverted`, `zll_oled_flip`, `zll_remove`, `zll_current`, `zll_focused`, `zll_editing`; bars can be vertical.
