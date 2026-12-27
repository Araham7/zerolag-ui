# 07: Wiring displays and touch chips

The pin tables for the screens and touch chips that zerolag-ui has drivers for, on the common boards. All of these panels use **3.3 V logic**. Many modules have a regulator so VCC can be 5 V, but their signal pins are not 5 V safe: on a 5 V board (Uno, Mega) use a level shifter, or better a 3.3 V board.

## SPI display + XPT2046 touch (red 2.4" / 2.8" / 3.2" ILI9341 modules)

These are example pins. SCK, MOSI and MISO must be the chip's SPI pins; CS, DC, RESET and T_CS can be any free GPIO (change them in the code).

| Module pin | What it is | ESP32 | ESP32-S3 | Raspberry Pi Pico (RP2040) | STM32F411 Black Pill |
|---|---|---|---|---|---|
| VCC | power | 3V3 | 3V3 | 3V3 (pin 36) | 3V3 |
| GND | ground | GND | GND | GND | GND |
| CS | LCD select | 5 | 10 | GP17 | PA4 |
| RESET | LCD reset | 4 | 9 | GP20 | PB1 |
| DC (or RS) | data / command | 2 | 8 | GP21 | PB0 |
| SDI (MOSI) | data to LCD | 23 | 11 | GP19 | PA7 |
| SCK | clock | 18 | 12 | GP18 | PA5 |
| LED | backlight | 3V3 or a PWM pin | 3V3 | 3V3 | 3V3 |
| SDO (MISO) | data from LCD / touch | 19 | 13 | GP16 | PA6 |
| T_CLK | touch clock | 18 | 12 | GP18 | PA5 |
| T_CS | touch select | 15 | 7 | GP22 | PB2 |
| T_DIN | touch data in | 23 | 11 | GP19 | PA7 |
| T_DO | touch data out | 19 | 13 | GP16 | PA6 |
| T_IRQ | touch pressed (optional) | not used | not used | not used | not used |

The touch chip shares the SPI bus with the LCD (same SCK, MOSI, MISO) and has its own CS. Run the LCD at up to 40 MHz and the touch at 2 MHz or less.

In code: `lcd.type = ZL_UI_LCD_ILI9341`, `lcd.bgr = 1`, `disp.fmt = ZL_UI_FMT_RGB565_SWAP`.

## ST7789 SPI displays (1.3" 240x240, 1.54", 1.69" 240x280, 2.0" / 2.4" 240x320, 1.14" 135x240)

| Module pin | What it is | Connect to |
|---|---|---|
| VCC, GND | power | 3V3, GND |
| SCL (or SCK) | clock | SPI SCK |
| SDA (or MOSI) | data | SPI MOSI (these modules have no MISO) |
| RES | reset | any GPIO |
| DC | data / command | any GPIO |
| CS | select | any GPIO (some 240x240 modules have no CS: they need SPI mode 3) |
| BLK | backlight | 3V3 or a PWM pin |

In code: `lcd.type = ZL_UI_LCD_ST7789`, `lcd.invert = 1`, and the offsets of the visible part of the chip's memory:

| Panel | `w` x `h` | `x_off`, `y_off` (rotation 0) |
|---|---|---|
| 240x320 | 240 x 320 | 0, 0 |
| 240x240 (1.3", 1.54") | 240 x 240 | 0, 0 (rotation 2: 0, 80) |
| 240x280 (1.69") | 240 x 280 | 0, 20 |
| 135x240 (1.14") | 135 x 240 | 52, 40 |

Offsets differ between makers. If the picture is moved or has a border of noise, try these and adjust.

## ST7796S SPI displays (3.5" / 4.0" 320x480)

Same pins as the ILI9341 modules above (VCC, GND, SCK, MOSI, MISO, CS, DC, RST, LED; touch CS if the module has XPT2046 resistive touch, or SDA / SCL for a capacitive one).

In code: `lcd.type = ZL_UI_LCD_ST7796`, `lcd.bgr = 1`, `lcd.w = 320`, `lcd.h = 480` (rotation 1 or 3: 480 x 320). The driver sets 16-bit pixels and keeps the chip's own reset values for power and gamma. Most modules are not inverted (`lcd.invert = 0`); IPS ones may need 1.

![ST7796S 320x480 through the driver (panel model)](../screenshots/driver-st7796.png)

## GC9A01 round displays (1.28", 240x240)

| Module pin | What it is | Connect to |
|---|---|---|
| VCC, GND | power | 3V3, GND |
| SCL | clock | SPI SCK |
| SDA | data | SPI MOSI (no MISO) |
| DC | data / command | any GPIO |
| CS | select | any GPIO |
| RST | reset | any GPIO |
| BL | backlight | 3V3 or a PWM pin |

Many of these modules also have a CST816S touch chip on I2C (address 0x15): SDA, SCL, INT, RST.

In code: `lcd.type = ZL_UI_LCD_GC9A01`, `lcd.invert = 1`, `lcd.bgr = 1`, `lcd.w = lcd.h = 240`. The sketch `examples/OwnDrivers_GC9A01_CST816` has it all, touch included.

The glass is round: the corners of the 240x240 memory are not visible. Keep widgets inside the circle (the gauge in the example is 200x200, centered). zerolag-ui Studio shows the round outline when you pick the GC9A01 board. Set `disp.visible` to the round table (the example makes it, Studio exports it) and zerolag-ui skips the corners: about a fifth less to draw and send. See [porting.md](../docs/porting.md#round-and-shaped-screens).

![GC9A01 240x240 round, drawn through the driver (panel model)](../screenshots/driver-gc9a01-round.png)

**If the screen stays dark or looks pale.** The GC9A01 datasheet describes the standard commands, and the driver sends only those. Some modules also need power and gamma values that their maker gives with the module. zerolag-ui does not ship copies of other libraries' tables; put the values from your module's datasheet into `lcd.init_seq`, and the driver sends them after its own setup and before sleep out:

```c
static const uint8_t my_panel[] = {
	0xC3, 1, 0x13,          /* command, number of bytes, bytes: values from your module's sheet */
	0xC4, 1, 0x13,
	0x00, 0xFF              /* end */
};
lcd.init_seq = my_panel;
```

If the picture is mirrored, set `lcd.mirror = 1`.

**Tested:** on a PC, against a model of the panel chip written from the datasheets (`tests/test_lcd.c`): the command order, 16-bit mode, the module table, and that all 4 rotations show the picture turned and never mirrored. Not yet on a real module.

## I2C capacitive touch chips

| Chip | Found on | I2C address | Pins |
|---|---|---|---|
| FT6206 / FT6236 / FT6336 | Adafruit 2.8" capacitive, many 2.8" / 3.5" modules | 0x38 | SDA, SCL, INT (optional), RST (optional) |
| GT911 | 4.3" / 5" / 7" panels, ESP32-S3 boards with RGB screens | 0x5D, or 0x14 (set by INT level at reset) | SDA, SCL, INT, RST |
| CST816S | round 1.28" watch screens, 1.69" modules | 0x15 | SDA, SCL, INT, RST |

| Board | SDA | SCL |
|---|---|---|
| ESP32 | 21 | 22 |
| ESP32-S3 | any (often 8 / 9) | any (often 9 / 10) |
| Raspberry Pi Pico | GP4 | GP5 |
| STM32F411 (I2C1) | PB7 | PB6 |
| Arduino Uno / Nano | A4 | A5 |
| Arduino Mega | 20 | 21 |
| Arduino Leonardo / Micro | 2 | 3 |

Most modules have pull-up resistors on SDA and SCL. If yours has none, add 4.7 kΩ from each to 3.3 V.

For these chips the reading is already in pixels: set `cal.raw_x0 = 0, raw_x1 = W - 1, raw_y0 = 0, raw_y1 = H - 1`, and use `flip_x`, `flip_y`, `swap_xy` if the axes do not match the display rotation.

## 0.96" / 1.3" OLED (zerolag-ui-lite)

| OLED pin | Uno / Nano | Mega | Leonardo / Micro | ESP32 |
|---|---|---|---|---|
| VCC | 5V or 3V3 (most modules have a regulator) | 5V | 5V | 3V3 |
| GND | GND | GND | GND | GND |
| SDA | A4 | 20 | 2 | 21 |
| SCL | A5 | 21 | 3 | 22 |

I2C address 0x3C (some modules 0x3D). 0.96" modules are usually SSD1306; 1.3" modules are usually SH1106 (`oled.sh1106 = 1`).

Buttons for the lite edition: one side of each button to the pin, the other side to GND, and `pinMode(pin, INPUT_PULLUP)`.

## Rotary encoder (both editions)

| Encoder pin | Connect to |
|---|---|
| A (CLK) | GPIO with pull-up |
| B (DT) | GPIO with pull-up |
| SW | GPIO with pull-up (press) |
| + | 3V3 (or 5V on Uno) |
| GND | GND |

Turn one way: `zl_ui_key(ZL_UI_KEY_NEXT)` (lite: `zll_key(ZLL_KEY_DOWN)`), the other way `ZL_UI_KEY_PREV` (lite: `ZLL_KEY_UP`), press `ZL_UI_KEY_ENTER` (lite: `ZLL_KEY_OK`).
