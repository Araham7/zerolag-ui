# 08: Arduino Uno, Nano and Mega with zerolag-ui-lite

The Uno has 2 KB of RAM, so the full zerolag-ui does not fit. **zerolag-ui-lite** is made for it: menus, buttons, check boxes, sliders, numbers, gauges and graphs on a 0.96" or 1.3" OLED, in about 10 KB of flash and 0.7 KB of RAM. Why and how it stays so small: [docs/lite.md](../docs/lite.md).

**Status:** both sketches compile and run on a PC against stand-in Arduino headers; the same library code was built with avr-gcc for the ATmega328P (10.4 KB flash, 705 B RAM for the 4-screen demo). **Not yet run on a real Uno.**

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
3. Restart the Arduino IDE. **File > Examples > zerolag-ui-lite** has `Greenhouse_Minimal` and `Uno_OLED_Menu`.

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

## Step 6: upload and check

1. **Tools > Board**: Arduino Uno (or Nano; for old Nanos **Processor: ATmega328P (Old Bootloader)**).
2. Upload. The IDE prints the size: it should be far below 32 KB flash and leave more than 1 KB of RAM free.
3. If the screen stays dark: check SDA / SCL, try address `0x3D` in `oled_write`, and for a 1.3" module set `oled.sh1106 = 1` before `zll_oled_init`.
4. If the picture is shifted by 2 pixels on a 1.3" screen: it is an SH1106, set `oled.sh1106 = 1`.

## Step 7: without the Arduino IDE (avr-gcc only)

`lite/examples/avr-uno-baremetal` is the same kind of app without the Arduino core (own I2C, Timer0 clock, buttons on D2 to D5):

```sh
sudo apt install gcc-avr avr-libc avrdude
make -C lite/examples/avr-uno-baremetal
avrdude -c arduino -p m328p -P /dev/ttyUSB0 -b 115200 -U flash:w:lite/examples/avr-uno-baremetal/zll-uno.hex
```

It also builds with `make MCU=atmega2560` (Mega) and `make MCU=atmega32u4` (Leonardo), but `main.c` reads the buttons from the Uno's port D (D2 to D5), so change the button pins for those boards first. For Mega and Leonardo the Arduino IDE sketches are the easier way.

## Widgets you can use

Label, button, check box, toggle, radio, bar, slider, number, big number, list, icon, gauge, sparkline, frame, separator, battery, signal, spinner, progress text. The functions are in `lite/src/zl_lite.h` and on [docs/lite.md](../docs/lite.md).

## Need color and touch on a cheap board?

An ESP32 or a Raspberry Pi Pico costs about the same as an Uno and runs the full zerolag-ui with all 60 widgets on a color touch screen: [03-arduino.md](03-arduino.md).
