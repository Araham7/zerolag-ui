# 08: Arduino Uno, Nano and Mega with zerolag-ui-lite

The Uno has 2 KB of RAM, so the full zerolag-ui does not fit. **zerolag-ui-lite** is made for it: 51 widgets and 143 icons (menus, tabs, buttons, sliders, clocks, calendar, gauges, charts, tables, popups, text entry...) on a 0.96" or 1.3" OLED; a 4-screen app takes about 13 KB of flash and 0.75 KB of RAM. Why and how it stays so small: [docs/lite.md](../docs/lite.md).

**Status:** the three sketches compile and run on a PC against stand-in Arduino headers; the same library code was built with avr-gcc for the ATmega328P (12.7 KB flash, 756 B RAM for the 4-screen demo). **Not yet run on a real Uno.**

![Menu](../screenshots/lite-1-menu.png)

## Step 1: parts

- Arduino Uno, Nano, Pro Mini (5 V 16 MHz), Leonardo, Micro or Mega 2560
- 0.96" SSD1306 128x64 I2C OLED (4 pins: GND, VCC, SCL, SDA), or a 1.3" SH1106
- 4 push buttons (or a rotary encoder)
- Optional: an LM35 temperature sensor or a 10 kΩ potentiometer on A0

## Step 2: wiring (Uno / Nano)

```mermaid
flowchart LR
    subgraph UNO["Arduino Uno / Nano"]
        A4["A4 (SDA)"]
        A5["A5 (SCL)"]
        V5["5V"]
        G["GND"]
        D2["D2"]
        D3["D3"]
        D4["D4"]
        D5["D5"]
        A0["A0"]
    end
    subgraph OLED["SSD1306 OLED"]
        SDA
        SCL
        VCC
        OG["GND"]
    end
    A4 --- SDA
    A5 --- SCL
    V5 --- VCC
    G --- OG
    D2 --- BU["button UP to GND"]
    D3 --- BD["button DOWN to GND"]
    D4 --- BO["button OK to GND"]
    D5 --- BB["button BACK to GND"]
    A0 --- S["LM35 out / potentiometer middle"]
```

Mega: SDA is pin 20, SCL pin 21. Leonardo / Micro: SDA 2, SCL 3 (then move the buttons to D4 to D7 and change the pin numbers in the sketch).

## Step 3: install the library

1. Download the zerolag-ui repository as ZIP and unpack it.
2. Copy the folder `lite` into your Arduino `libraries` folder and rename it to `zerolag-ui-lite` (Windows: `Documents\Arduino\libraries`, Linux / macOS: `~/Arduino/libraries`).
3. Restart the Arduino IDE. **File > Examples > zerolag-ui-lite** has `Greenhouse_Minimal`, `Uno_OLED_Menu`, `Icon_Room_Menu` and `Uno_Thermostat`.

You do not need the Adafruit SSD1306 or U8g2 libraries: the OLED driver is inside zerolag-ui-lite. (Adafruit_SSD1306 keeps a 1 KB framebuffer in RAM, half of the Uno's RAM; lite needs only 128 bytes.)

## Step 4: the smallest sketch

`lite/examples/Greenhouse_Minimal/Greenhouse_Minimal.ino`: a title, a temperature, a toggle and a button. UP / DOWN move the focus, OK toggles or clicks.

```cpp
/* Greenhouse_Minimal: the smallest zerolag-ui-lite sketch. Arduino Uno / Nano / Mega with
 * a 128x64 SSD1306 OLED on I2C (SDA A4, SCL A5 on Uno), buttons to GND on D2 (up), D3 (down),
 * D4 (ok), an LM35 or a potentiometer on A0.
 * Status: compiled on a PC against stand-in Arduino headers; not yet run on a board. */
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

## Step 5: a menu with two screens

`lite/examples/Uno_OLED_Menu/Uno_OLED_Menu.ino`: a list menu; picking "Sensor" opens a second screen with a number and a bar that follow A0; D5 goes back.

```cpp
/* Uno_OLED_Menu: zerolag-ui-lite on an Arduino Uno / Nano with a 0.96" SSD1306 OLED.
 * Wiring: OLED SDA -> A4, SCL -> A5, VCC -> 5V (or 3.3V), GND. Buttons to GND on
 * D2 (up), D3 (down), D4 (ok), D5 (back / next screen).
 * For an SH1106 (1.3" OLEDs) set oled.sh1106 = 1.
 * Status: compiled on a PC against stand-in Arduino headers, and the same code was built
 * with avr-gcc for the ATmega328P (about 10 KB flash, 0.7 KB RAM); not yet run on a board. */
#include <Wire.h>
#include <zl_lite.h>

static zll_oled oled;
static zll_screen menu, info;
static zll_obj title, list, t2, temp, bar, back_hint;
static const uint8_t PIN_UP = 2, PIN_DOWN = 3, PIN_OK = 4, PIN_BACK = 5;

static void oled_write(void *u, uint8_t ctrl, const uint8_t *d, uint8_t n)
{
	(void)u;
	Wire.beginTransmission(0x3C);
	Wire.write(ctrl);
	Wire.write(d, n);
	Wire.endTransmission();
}

static void on_pick(zll_obj *o, uint8_t ev)
{
	if (ev == ZLL_EV_CLICK && o->val == 1) zll_show(&info);   /* "Sensor" opens the info screen */
}

void setup()
{
	pinMode(PIN_UP, INPUT_PULLUP); pinMode(PIN_DOWN, INPUT_PULLUP);
	pinMode(PIN_OK, INPUT_PULLUP); pinMode(PIN_BACK, INPUT_PULLUP);
	Wire.begin();
	Wire.setClock(400000);
	oled.write = oled_write;
	oled.chunk = 30;                     /* Wire's buffer on AVR is 32 bytes */
	zll_oled_init(&oled, 128, 64);
	zll_init(&oled.disp);

	zll_label(&title, 0, 0, PSTR(" MENU"), ZLL_PGM | ZLL_INVERT);
	zll_list(&list, 0, 12, 128, 50, PSTR("Lights\nSensor\nTimer\nAbout"), ZLL_PGM, on_pick);
	zll_add(&menu, &title); zll_add(&menu, &list);

	zll_label(&t2, 0, 0, PSTR("Sensor"), ZLL_PGM);
	zll_number(&temp, 0, 16, 128, PSTR("Temp"), ZLL_PGM, 0, 1, "C");
	zll_bar(&bar, 0, 30, 128, 9, 0, 1023, 0);
	zll_label(&back_hint, 0, 54, PSTR("back: D5"), ZLL_PGM);
	zll_add(&info, &t2); zll_add(&info, &temp); zll_add(&info, &bar); zll_add(&info, &back_hint);
	zll_show(&menu);
}

void loop()
{
	static uint8_t last = 0xFF;
	uint8_t now = (uint8_t)((digitalRead(PIN_UP) << 0) | (digitalRead(PIN_DOWN) << 1) | (digitalRead(PIN_OK) << 2) | (digitalRead(PIN_BACK) << 3));
	uint8_t pressed = (uint8_t)(last & ~now);
	last = now;
	if (pressed & 1) zll_key(ZLL_KEY_UP);
	if (pressed & 2) zll_key(ZLL_KEY_DOWN);
	if (pressed & 4) zll_key(ZLL_KEY_OK);
	if (pressed & 8) zll_show(&menu);
	int a0 = analogRead(A0);                 /* e.g. an LM35 or a potentiometer */
	zll_set_value(&temp, (int16_t)((long)a0 * 500 / 1023));   /* LM35: 10 mV per degree, 0.1 C steps */
	zll_set_value(&bar, (int16_t)a0);
	zll_tick(millis());
	delay(10);
}
```

## Step 6: a bigger app: 3-tab thermostat

`lite/examples/Uno_Thermostat/Uno_Thermostat.ino` uses 6 buttons (D2 up, D3 down, D4 left, D5 right, D6 ok, D7 back). LEFT / RIGHT on the tab row switch screens. On the Set tab, OK on the spin box or the roller starts editing (arrows change it, OK ends). Save asks with a message box.

```cpp
/* Uno_Thermostat: a 3-tab thermostat with zerolag-ui-lite 0.2 on an Arduino Uno / Nano.
 * Tabs (Home / Set / Graph), status bar with clock, 7-segment temperature, LED, spin box,
 * roller, toggle, line chart, and a message box before saving.
 * Wiring: SSD1306 128x64 I2C (SDA A4, SCL A5); buttons to GND on D2 up, D3 down, D4 left,
 * D5 right, D6 ok, D7 back; LM35 (or a potentiometer) on A0.
 * Status: compiled on a PC against stand-in Arduino headers; not yet run on a board. */
#include <Wire.h>
#include <zl_lite.h>

static zll_oled oled;
static zll_screen home, setp, graph;
static zll_obj tabs1, tabs2, tabs3, bar, temp, unit, heat, target_l, target, mode, eco, save, chart, ask;
static uint8_t history[48];
static int16_t target_c = 22;
static const uint8_t pins[6] = { 2, 3, 4, 5, 6, 7 };
static const uint8_t keys[6] = { ZLL_KEY_UP, ZLL_KEY_DOWN, ZLL_KEY_LEFT, ZLL_KEY_RIGHT, ZLL_KEY_OK, ZLL_KEY_BACK };

static void oled_write(void *u, uint8_t ctrl, const uint8_t *d, uint8_t n)
{
	(void)u;
	Wire.beginTransmission(0x3C);
	Wire.write(ctrl);
	Wire.write(d, n);
	Wire.endTransmission();
}

static void on_tab(zll_obj *o, uint8_t ev)
{
	if (ev != ZLL_EV_CHANGE) return;
	zll_screen *to[3] = { &home, &setp, &graph };
	zll_obj *t[3] = { &tabs1, &tabs2, &tabs3 };
	uint8_t v = (uint8_t)o->val;
	zll_set_value(t[v], v);                       /* every screen has its own tab row */
	zll_show(to[v]);
}

static void on_ask(zll_obj *o, uint8_t ev)
{
	if (ev == ZLL_EV_CLICK && o->val == 1) target_c = target.val;   /* "Yes" */
}
static void on_save(zll_obj *o, uint8_t ev) { (void)o; if (ev == ZLL_EV_CLICK) zll_popup(&ask); }

void setup()
{
	for (uint8_t i = 0; i < 6; i++) pinMode(pins[i], INPUT_PULLUP);
	Wire.begin(); Wire.setClock(400000);
	oled.write = oled_write; oled.chunk = 30;
	zll_oled_init(&oled, 128, 64);
	zll_init(&oled.disp);

	zll_tabs(&tabs1, 0, PSTR("Home\nSet\nGraph"), ZLL_PGM, on_tab);
	zll_statusbar(&bar, PSTR("Room"), ZLL_PGM, 90, 3);   /* shown under the tabs */
	bar.y = 11;
	zll_seg7(&temp, 0, 24, 30, 3, 0, 1);
	zll_label(&unit, 80, 46, PSTR("\x86" "C"), ZLL_PGM);
	zll_led(&heat, 96, 26, PSTR("Heat"), ZLL_PGM, 0);
	zll_add(&home, &tabs1); zll_add(&home, &bar); zll_add(&home, &temp); zll_add(&home, &unit); zll_add(&home, &heat);

	zll_tabs(&tabs2, 0, PSTR("Home\nSet\nGraph"), ZLL_PGM, on_tab);
	zll_spinbox(&target, 0, 13, 128, PSTR("Target \x86" "C"), ZLL_PGM, 10, 30, target_c, 1, NULL);
	zll_label(&target_l, 0, 31, PSTR("Mode"), ZLL_PGM);
	zll_roller(&mode, 40, 23, 88, PSTR("Auto\nComfort\nNight\nAway"), ZLL_PGM, 0, NULL);
	zll_button(&save, 0, 52, 36, PSTR("Save"), ZLL_PGM, on_save);
	zll_toggle(&eco, 42, 53, PSTR("Eco"), ZLL_PGM, false, NULL);
	zll_msgbox(&ask, PSTR("Save new target?"), PSTR("No\nYes"), ZLL_PGM, on_ask);
	zll_add(&setp, &tabs2); zll_add(&setp, &target); zll_add(&setp, &target_l); zll_add(&setp, &mode);
	zll_add(&setp, &save); zll_add(&setp, &eco);

	zll_tabs(&tabs3, 0, PSTR("Home\nSet\nGraph"), ZLL_PGM, on_tab);
	zll_chart(&chart, 0, 12, 128, 52, history, sizeof history);
	zll_add(&graph, &tabs3); zll_add(&graph, &chart);
	zll_show(&home);
}

void loop()
{
	static uint8_t last = 0x3F;
	static uint32_t sampled;
	uint8_t now = 0;
	for (uint8_t i = 0; i < 6; i++) if (digitalRead(pins[i])) now |= (uint8_t)(1 << i);
	uint8_t pressed = (uint8_t)(last & ~now);
	last = now;
	for (uint8_t i = 0; i < 6; i++) if (pressed & (1 << i)) zll_key(keys[i]);

	uint32_t ms = millis();
	if (ms - sampled >= 1000) {                   /* once a second */
		sampled = ms;
		int16_t t10 = (int16_t)((long)analogRead(A0) * 500 / 1023);   /* LM35: 0.1 C steps */
		zll_set_value(&temp, t10);
		zll_set_value(&heat, t10 < target_c * 10 ? 1 : 0);
		zll_chart_push(&chart, (uint8_t)(t10 / 5 > 100 ? 100 : t10 / 5));   /* 0..50 C as 0..100 */
		uint32_t s = ms / 1000;
		zll_clock_set(&bar, (uint8_t)(s / 3600 % 24), (uint8_t)(s / 60 % 60), (uint8_t)(s % 60));
	}
	zll_tick(ms);
	delay(10);
}
```

## Step 7: icons (a good first project for kids)

zerolag-ui-lite has 143 icons drawn by hand: 67 small (8x8) and 76 big (16x16), and any of them can be shown 2, 3 or 4 times bigger. A sketch only pays for the icons it uses (8 or 32 bytes each). The names are in `lite/src/zll_icons.h`; all of them with pictures: [docs/lite.md](../docs/lite.md#icons-67-small-8x8-and-76-big-16x16).

```cpp
zll_icon(&a, 0, 0, ZLL_ICON16(rocket));          /* 16x16 */
zll_icon_big(&b, 40, 0, ZLL_ICON16(smile), 2);   /* 32x32 */
```

`lite/examples/Icon_Room_Menu/Icon_Room_Menu.ino`: pick a device with LEFT / RIGHT, switch it with OK. Connect LEDs (with a 220 Ω resistor each) to D8 to D11 to see it work.

![Icon menu](../screenshots/lite-20-icon-menu.png)

```cpp
/* Icon_Room_Menu: a room control menu with big icons, for zerolag-ui-lite 0.3 on an Arduino
 * Uno / Nano. LEFT / RIGHT pick a device, OK switches it on or off (pins D8..D11, e.g. LEDs or
 * relays), the picked icon is shown twice as big, and a short note says what changed.
 * A good first project: change the icons (see zll_icons.h) and the names.
 * Wiring: SSD1306 128x64 I2C (SDA A4, SCL A5); buttons to GND on D2 left, D3 right, D4 ok.
 * Status: compiled on a PC against stand-in Arduino headers; not yet run on a board. */
#include <Wire.h>
#include <zl_lite.h>

static zll_oled oled;
static zll_screen room;
static zll_obj title, icon[4], name, pick, big, state_led, note;
static uint8_t cur = 0, on[4];
static const uint8_t out_pin[4] = { 8, 9, 10, 11 };
static const char n0[] PROGMEM = "Light", n1[] PROGMEM = "Fan", n2[] PROGMEM = "Door", n3[] PROGMEM = "Music";
static const char *const names[4] = { n0, n1, n2, n3 };

static void oled_write(void *u, uint8_t ctrl, const uint8_t *d, uint8_t n)
{
	(void)u;
	Wire.beginTransmission(0x3C);
	Wire.write(ctrl);
	Wire.write(d, n);
	Wire.endTransmission();
}

static const uint8_t *picture(uint8_t i)
{
	switch (i) {
	case 0: return on[0] ? zll_i16_bulb_on : zll_i16_bulb;
	case 1: return zll_i16_fan;
	case 2: return on[2] ? zll_i16_unlock : zll_i16_lock;
	default: return on[3] ? zll_i16_play : zll_i16_pause;
	}
}

static void show_pick(void)
{
	zll_invalidate(&pick);
	pick.x = (uint8_t)(1 + cur * 22);                       /* move the frame */
	zll_invalidate(&pick);
	zll_invalidate(&big);
	big.data = picture(cur);
	zll_set_value(&state_led, on[cur]);
}

void setup()
{
	pinMode(2, INPUT_PULLUP); pinMode(3, INPUT_PULLUP); pinMode(4, INPUT_PULLUP);
	for (uint8_t i = 0; i < 4; i++) pinMode(out_pin[i], OUTPUT);
	Wire.begin(); Wire.setClock(400000);
	oled.write = oled_write; oled.chunk = 30;
	zll_oled_init(&oled, 128, 64);
	zll_init(&oled.disp);

	zll_label(&title, 0, 0, PSTR(" MY ROOM"), ZLL_PGM | ZLL_INVERT);
	zll_add(&room, &title);
	for (uint8_t i = 0; i < 4; i++) {
		zll_icon(&icon[i], (uint8_t)(4 + i * 22), 14, picture(i), 16, 16);
		zll_add(&room, &icon[i]);
	}
	zll_frame(&pick, 1, 11, 22, 22, NULL, 0);
	zll_icon_big(&big, 92, 14, picture(0), 16, 16, 2);    /* 32x32 */
	zll_led(&state_led, 4, 40, PSTR("on"), ZLL_PGM, 0);
	zll_add(&room, &pick); zll_add(&room, &big); zll_add(&room, &state_led);
	zll_label(&name, 30, 40, names[cur], ZLL_PGM);
	name.w = 40;                                            /* room for the longest name */
	zll_add(&room, &name);
	zll_show(&room);
}

void loop()
{
	static uint8_t last = 0x07;
	uint8_t now = (uint8_t)(digitalRead(2) | digitalRead(3) << 1 | digitalRead(4) << 2);
	uint8_t pressed = (uint8_t)(last & ~now);
	last = now;
	if (pressed & 1 && cur > 0) { cur--; show_pick(); zll_set_text(&name, names[cur], 1); }
	if (pressed & 2 && cur < 3) { cur++; show_pick(); zll_set_text(&name, names[cur], 1); }
	if (pressed & 4) {                                      /* OK: switch it */
		on[cur] = !on[cur];
		digitalWrite(out_pin[cur], on[cur] ? HIGH : LOW);
		icon[cur].data = picture(cur);
		zll_invalidate(&icon[cur]);
		show_pick();
		zll_toast(&note, on[cur] ? PSTR("Switched on") : PSTR("Switched off"), ZLL_PGM, 1200);
	}
	zll_tick(millis());
	delay(10);
}
```

## Step 8: upload and check

1. **Tools > Board**: Arduino Uno (or Nano; for old Nanos **Processor: ATmega328P (Old Bootloader)**).
2. Upload. The IDE prints the size: it should be far below 32 KB flash and leave more than 1 KB of RAM free.
3. If the screen stays dark: check SDA / SCL, try address `0x3D` in `oled_write`, and for a 1.3" module set `oled.sh1106 = 1` before `zll_oled_init`.
4. If the picture is shifted by 2 pixels on a 1.3" screen: it is an SH1106, set `oled.sh1106 = 1`.

## Step 9: without the Arduino IDE (avr-gcc only)

`lite/examples/avr-uno-baremetal` is a 4-screen app without the Arduino core (own I2C, Timer0 clock, buttons on D2 to D5):

```sh
sudo apt install gcc-avr avr-libc avrdude
make -C lite/examples/avr-uno-baremetal
avrdude -c arduino -p m328p -P /dev/ttyUSB0 -b 115200 -U flash:w:lite/examples/avr-uno-baremetal/zll-uno.hex
```

It also builds with `make MCU=atmega2560` (Mega) and `make MCU=atmega32u4` (Leonardo), but `main.c` reads the buttons from the Uno's port D (D2 to D5), so change the button pins for those boards first. For Mega and Leonardo the Arduino IDE sketches are the easier way.

## Widgets you can use

All 46, with pictures and the flash each one costs, are on [docs/lite.md](../docs/lite.md); the functions are in `lite/src/zl_lite.h`. A sketch only pays for the widgets it uses.

## Need color and touch on a cheap board?

New in 0.5: `zll_pin` (PIN entry), `zll_tank` (level with waves) and `zll_log` (last lines of text), pictures [lite-22-pin.png](../screenshots/lite-22-pin.png) and [lite-23-plant.png](../screenshots/lite-23-plant.png). New in 0.4: `zll_tile` (on / off tile with a 16x16 icon) and `zll_iconbar` (bottom bar of icons), see [docs/lite.md](../docs/lite.md) and the picture [lite-21-tiles.png](../screenshots/lite-21-tiles.png).

An ESP32 or a Raspberry Pi Pico costs about the same as an Uno and runs the full zerolag-ui with all 74 widgets on a color touch screen: [03-arduino.md](03-arduino.md).
