# zerolag-ui-lite: for Arduino Uno, Nano, Mega and other small RAM boards

> **Short answer: the full zerolag-ui does not fit an Arduino Uno. zerolag-ui-lite does, with 51 widgets and 259 icons.**
>
> An Uno (ATmega328P) has **2 KB RAM and 32 KB flash**. The full toolkit needs a color screen buffer, a memory pool of several KB and about 77 KB of code plus fonts, so it is made for 32-bit boards. zerolag-ui-lite is a separate, much smaller toolkit for 1-bit OLED screens: **51 widgets and 259 own icons; each widget is only 22 bytes of RAM, and each widget's code and each icon is linked only if your sketch uses it.**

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

## The 51 widgets and what each costs

Marquee, big number, scroll bar, alert banner, tile, PIN entry, tank and log are also in the full edition, for color screens: [widgets.md](widgets.md).

Flash = how much the program grows when you add that widget to a sketch that has only a label (ATmega328P, avr-gcc -Os -flto, unused code dropped). The base (core, page buffer, OLED driver, font, one label) is **3.6 KB flash and about 200 B RAM**. Round widgets (gauge, knob, compass, analog clock) share about 1 KB of circle code, so the second one costs less than the table shows. RAM for every widget is its 22-byte `zll_obj` (plus your own arrays for charts and text input).

| Widget | Maker | What it shows | Flash |
|---|---|---|---|
| **Text and basics** | | | |
| label | `zll_label` | text, left / center / right, inverted bar | in the base |
| marquee | `zll_marquee` | text that scrolls sideways when too long | 540 B |
| button | `zll_button` | framed text, OK clicks it | 546 B |
| frame | `zll_frame` | box with a title | 408 B |
| separator | `zll_separator` | dotted line | 164 B |
| icon | `zll_icon` | a ready icon (`ZLL_ICON16(home)`) or your own bitmap | 246 B + 8 or 32 B per icon |
| big icon | `zll_icon_big` | an icon 2, 3 or 4 times bigger (16x16 at 2 = 32x32) | 0.8 KB + the icon |
| symbol | `zll_symbol` | the first 20 8x8 icons by number (`ZLL_SYM_*`), in one 160-byte table | 358 B |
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
| tank | `zll_tank` | tank with level, small waves and percent | 1.3 KB |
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
| log | `zll_log + zll_log_add` | the last lines of text, in your buffer (rows x columns bytes) | 512 B |
| scrollbar | `zll_scrollbar` | for your own long content | 754 B |
| **Navigation and status** | | | |
| icon bar | `zll_iconbar` | bottom bar of 8x8 icons, LEFT / RIGHT choose | 848 B |
| tile | `zll_tile` | 16x16 icon and text, inverted when on, OK flips it | 886 B |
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
| pin | `zll_pin` | PIN in your buffer: UP / DOWN turn the digit, OK takes it, BACK goes back | 826 B |
| keypad | `zll_keypad` | key grid like `123 / 456 / 789 / *0#` | 1.3 KB |

Input is by keys: `ZLL_KEY_UP`, `DOWN` (move the focus or a list cursor), `LEFT`, `RIGHT` (change a value, switch tabs), `OK` (click, toggle, start or end editing), `BACK`. Buttons or a rotary encoder (turn = UP / DOWN, press = OK) work.

**Edit mode.** Widgets that need the arrows for themselves (spin box, roller, calendar, text input, key pad, PIN entry) start editing on OK and end on OK (or BACK). While editing they get every arrow; otherwise the arrows move the focus as usual. `zll_editing(o)` tells you which one is being edited.

**Popups.** `zll_popup(&box)` puts a message box on top of the current screen and gives it all keys until the user picks a button; then the focus goes back where it was. `zll_toast()` shows a note for some milliseconds and removes itself.

## Icons: 67 small (8x8) and 192 big (16x16)

Every icon is drawn by hand for zerolag-ui-lite (`lite/tools/icons.py`, as rows of pixels or small drawing steps); none is copied from another icon set. **Each icon is its own array in flash, so a sketch only pays for the icons it uses: 8 bytes for an 8x8 icon, 32 bytes for a 16x16 icon.** They need no RAM. Adding the first 143 icons to the library did not change the size of the 4-screen demo by one byte (12,686 B before and after), because it uses none of them.

```cpp
static zll_obj a, b, c;
zll_icon(&a, 0, 0, ZLL_ICON16(home));           /* 16x16 */
zll_icon(&b, 20, 4, ZLL_ICON8(wifi));           /* 8x8 */
zll_icon_big(&c, 40, 0, ZLL_ICON16(smile), 2);  /* 32x32 (scale 2); 3 = 48x48, 4 = 64x64 */
c.data = zll_i16_sad; zll_invalidate(&c);      /* change the picture */
```

An icon that is not in the set: `tools/svg-icons.py my 16 LuHouse logo.svg --lite` makes it from a [React icon or an SVG file](react-icons.md), for `zll_icon(&a, 0, 0, MY_LU_HOUSE_16)`. Filled icons read better in 1 bit than thin outlines.

Icons are drawn with XOR, so they also show on an inverted label or status bar.

### 8x8 icons (67)

![8x8 icons](../screenshots/lite-icons-8.png)

`wifi`, `bt`, `bell`, `home`, `gear`, `lock`, `heart`, `sun`, `drop`, `temp`, `bolt`, `alarm`, `mail`, `ok`, `no`, `warn`, `play`, `pause`, `music`, `fan`, `up`, `down`, `left`, `right`, `back`, `menu`, `search`, `plus`, `minus`, `power`, `batt_full`, `batt_low`, `plug`, `cloud`, `rain`, `snow`, `moon`, `wind`, `bulb`, `motor`, `key`, `unlock`, `user`, `camera`, `mic`, `speaker`, `mute`, `phone`, `star`, `flag`, `folder`, `file`, `trash`, `edit`, `save`, `refresh`, `download`, `upload`, `calendar`, `smile`, `sad`, `game`, `car`, `leaf`, `fire`, `pin`, `hourglass`

### 16x16 icons (192)

![16x16 icons](../screenshots/lite-icons-16.png)

`home`, `menu`, `gear`, `back`, `forward`, `search`, `user`, `users`, `wifi`, `bt`, `signal`, `battery_full`, `battery_half`, `battery_low`, `charging`, `plug`, `power`, `bulb`, `bulb_on`, `fan`, `motor`, `lock`, `unlock`, `key`, `bell`, `mail`, `chat`, `phone`, `camera`, `music`, `play`, `pause`, `stop`, `next`, `volume`, `sun`, `cloud`, `rain`, `snow`, `storm`, `moon`, `thermometer`, `humidity`, `plant`, `fire`, `clock`, `alarm`, `calendar`, `heart`, `star`, `smile`, `laugh`, `sad`, `wink`, `love`, `angry`, `robot`, `car`, `rocket`, `game`, `trophy`, `gift`, `folder`, `file`, `trash`, `check`, `cross`, `warning`, `info`, `question`, `location`, `settings`, `refresh`, `download`, `upload`, `cpu`

The other 116 are line icons from the [icon set of the full edition](icons.md), drawn at one bit per pixel. They have the same names there:

`more`, `grid`, `arrow_up`, `arrow_down`, `chev_left`, `chev_right`, `chev_up`, `chev_down`, `expand`, `shrink`, `swap`, `exit`, `external`, `plus`, `minus`, `zoom_in`, `zoom_out`, `edit`, `save`, `copy`, `paste`, `undo`, `redo`, `share`, `filter`, `sort`, `link`, `print`, `error`, `eye`, `thumbs_up`, `flag`, `bookmark`, `shield`, `target`, `image`, `id_card`, `timer`, `hourglass`, `book`, `globe`, `calculator`, `record`, `prev`, `fast`, `rewind`, `mute`, `mic`, `mic_off`, `headphones`, `video`, `usb`, `ethernet`, `sd_card`, `display`, `keyboard`, `terminal`, `code`, `database`, `cursor`, `qr`, `lamp`, `door`, `window`, `blinds`, `bed`, `sofa`, `tv`, `fridge`, `washer`, `oven`, `tap`, `garage`, `fog`, `wind`, `snowflake`, `sunrise`, `umbrella`, `leaf`, `tree`, `sliders`, `toggle`, `knob`, `gauge`, `pump`, `valve`, `pipe`, `tank`, `conveyor`, `robot_arm`, `sensor`, `contact`, `estop`, `factory`, `wrench`, `flask`, `sine`, `square_wave`, `pulse`, `chart_line`, `chart_bar`, `chart_pie`, `truck`, `bus`, `bike`, `train`, `plane`, `ship`, `map`, `compass`, `cart`, `card`, `rupee`, `cup`, `pill`, `first_aid`

### On the OLED

| | |
|---|---|
| ![8x8 on the OLED](../screenshots/lite-17-icons-8x8.png) | ![16x16 on the OLED](../screenshots/lite-18-icons-16x16-1.png) |
| All 67 small icons on one screen | 21 big icons on one screen |
| ![Big icons](../screenshots/lite-19-big-icons.png) | ![Icon menu](../screenshots/lite-20-icon-menu.png) |
| 16x16 icons drawn at 2x (32 px) and 3x (48 px) | A room menu with icons (`Icon_Room_Menu` example) |

Ideas for projects: a room or toy control menu (`Icon_Room_Menu`), a weather station (sun, cloud, rain, storm, snow, thermometer, humidity), a plant waterer (plant, drop, sun), a music box (play, pause, next, volume), a game score screen (game, trophy, star, smile / sad), a robot face (robot, love, angry, wink).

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

This sketch is `lite/examples/Greenhouse_Minimal`. Bigger examples: `Uno_OLED_Menu` (list menu, two screens), **`Icon_Room_Menu`** (big icons, switch 4 outputs) and **`Uno_Thermostat`** (tabs, status bar with clock, 7-segment temperature, LED, spin box, roller, toggle, line chart and a message box before saving, 6 buttons). Step by step with wiring: [tutorials/08-uno-nano-mega-lite.md](../tutorials/08-uno-nano-mega-lite.md).

## Measured on a simulated Uno (simavr)

`sim-boards/uno` builds the 4 demo screens with the real **avr-gcc 7.3** for the ATmega328P and runs them on **simavr 1.6**, which simulates the AVR CPU cycle by cycle, with simavr's SSD1306 OLED model on the real TWI (I2C) hardware. `make -C sim-boards/uno && sim-boards/uno/uno-sim` prints this (2026-12-27):

| Step (16 MHz, I2C 400 kHz) | Total | CPU (cycle exact) | I2C transfer |
|---|---|---|---|
| Whole screen: menu | 32.8 ms | 7.6 ms | 25.2 ms (1112 bytes) |
| Whole screen: controls | 31.2 ms | 5.9 ms | 25.2 ms |
| Whole screen: dashboard | 37.0 ms | 11.7 ms | 25.2 ms |
| Whole screen: gauge | 93.4 ms | 68.2 ms | 25.2 ms |
| One slider value | 7.5 ms | 1.2 ms | 6.3 ms (278 bytes, 2 of 8 pages) |
| Key press in the list | 28.7 ms | 6.7 ms | 22.1 ms (973 bytes) |

Flash and RAM of this program from `avr-size`: **12,564 bytes flash, 751 bytes RAM** (of 32 KB and 2 KB).

How to read it: the **CPU** column is exact (simavr counts every cycle of the same machine code a real Uno runs). simavr's TWI does not wait for the bus, so the **I2C** column is added from the bytes actually sent: 9 bit times per byte and about 2 per start and stop, at 400 kHz. A real Uno also loses a little time to bus timing details that no simulator here models, so treat the total as close, not exact. Most of a screen's time is the I2C bus: a faster bus (SPI OLED) would cut it. The gauge is the slowest screen because its needle and arc are drawn with many small math steps on an 8-bit CPU.

![Simulated Uno OLED: the dashboard screen, as simavr's SSD1306 model shows it](../screenshots/sim-uno-dashboard.png)

The widgets of 0.4 and 0.5 (tile, icon bar, PIN entry, tank, log) have their own test program, `sim-boards/uno/panel.c`: **8,632 bytes flash, 584 bytes RAM**, and at most 126 bytes of stack. It presses keys as a user would. The tile and PIN pictures are the same as on the PC simulator, pixel for pixel; the tank and log picture differs only in where the small waves stand. `sim-boards/uno/uno-sim --panel build` prints:

| Step (16 MHz, I2C 400 kHz) | Total | CPU (cycle exact) | I2C transfer |
|---|---|---|---|
| Whole screen: tiles and icon bar | 32.6 ms | 7.4 ms | 25.2 ms (1112 bytes) |
| Whole screen: PIN entry | 28.9 ms | 3.7 ms | 25.2 ms |
| Whole screen: two tanks and log | 40.1 ms | 14.9 ms | 25.2 ms |
| PIN: turn a digit | 6.0 ms | 1.3 ms | 4.7 ms (207 bytes) |
| Tank: new level | 9.3 ms | 3.1 ms | 6.2 ms (272 bytes) |
| Log: new line | 20.9 ms | 9.6 ms | 11.3 ms (498 bytes) |

![Simulated Uno OLED: tanks and log](../screenshots/sim-uno-plant.png)

LVGL cannot be compared here: it does not fit the Uno's 2 KB of RAM.

## Measure it on your Uno

`lite/examples/Uno_Bench` prints the time for a whole screen, one value change and a key press (all including the I2C transfer), and the free RAM: [tutorials/09](../tutorials/09-measure-on-your-board.md).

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
  src/zll_w_panel.c             icon bar, tile, PIN entry, tank, log
  src/zll_font.c                hand drawn 5x7 font
  src/zll_icons.h, zll_icons_8.c, zll_icons_16.c, zll_icons.c   hand drawn icons (8x8, 16x16, zll_symbol table)
  library.properties            Arduino library "zerolag-ui-lite"
  examples/                     Greenhouse_Minimal, Uno_OLED_Menu, Icon_Room_Menu, Uno_Thermostat, avr-uno-baremetal
  sim/                          PC simulator, the test, and the demo screens
  tools/font5x7.py, icons.py    the font and the icons as text / drawing steps, and their generators
```

## Changes in 0.5

- `zll_pin` (PIN entry), `zll_tank` (level with waves), `zll_log` (last lines of text).

## Changes in 0.4

- `zll_tile` (on / off tile) and `zll_iconbar` (bottom bar of icons).

## Changes in 0.3

- 67 icons of 8x8 and 192 icons of 16x16, each linked only when used (`zll_icons.h`, `ZLL_ICON8()`, `ZLL_ICON16()`).
- `zll_icon_big()` draws any icon 2, 3 or 4 times bigger.
- `Icon_Room_Menu` example.

## Changes in 0.2

- 26 new widgets (19 to 45).
- Each widget's code is linked only when used (a function per widget instead of one big switch). The cost: `zll_obj` is 22 bytes instead of 20, and the 4-screen demo grew from 10.4 to 12.7 KB flash because it now draws the radio buttons with a circle and has the edit, popup and style code.
- `zll_set_inverted`, `zll_oled_flip`, `zll_remove`, `zll_current`, `zll_focused`, `zll_editing`; bars can be vertical.
