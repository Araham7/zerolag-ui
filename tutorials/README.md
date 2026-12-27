# Tutorials

Step by step guides with **full working code** for every board zerolag-ui supports. Each one starts from nothing and ends with widgets on the screen that react to touch or buttons.

```mermaid
flowchart TD
    Q{"What do you have?"}
    Q -->|"Only a PC"| T0["00: PC simulator"]
    Q -->|"ESP32 + SPI screen"| E{"Which tool?"}
    E -->|"ESP-IDF"| T2["02: ESP32 with ESP-IDF"]
    E -->|"Arduino IDE / PlatformIO"| T3["03: Arduino 32-bit boards"]
    Q -->|"RP2040, SAMD, Teensy, Due"| T3
    Q -->|"STM32"| T4["04: STM32 with HAL"]
    Q -->|"Raspberry Pi, Linux board"| T5["05: Raspberry Pi / Linux framebuffer"]
    Q -->|"ZeroLag OS phone"| T6["06: ZeroLag OS app"]
    Q -->|"Arduino Uno / Nano / Mega + OLED"| T8["08: zerolag-ui-lite"]
    Q -->|"Any other chip"| T1["01: Any microcontroller"]
```

| # | Guide | Board | Code checked how |
|---|---|---|---|
| 00 | [PC simulator: your first app](00-pc-simulator.md) | Linux / macOS PC | **Run**, picture below made by it |
| 01 | [Any microcontroller (generic port)](01-generic-mcu.md) | any 32-bit MCU with SPI | Compiled for Cortex-M4 |
| 02 | [ESP32 with ESP-IDF](02-esp32-esp-idf.md) | ESP32, ESP32-S3 | Written for ESP-IDF 5, **not built** (no ESP-IDF here) |
| 03 | [Arduino IDE, 32-bit boards](03-arduino.md) | ESP32, RP2040, SAMD, Due, Teensy | Compiled and run on PC with stand-in Arduino headers |
| 04 | [STM32 with HAL (CubeIDE)](04-stm32-hal.md) | STM32F4 and others | Compiled with arm-none-eabi-gcc |
| 05 | [Raspberry Pi / Linux framebuffer](05-raspberry-pi-linux.md) | Pi 3/4/5, Zero 2, any Linux | Run on PC with a file as framebuffer |
| 06 | [ZeroLag OS app](06-zerolag-os.md) | ZeroLag OS | Run against a stand-in compositor on PC |
| 07 | [Wiring: displays and touch chips](07-wiring.md) | all | Pin tables from datasheets |
| 08 | [Arduino Uno / Nano / Mega with zerolag-ui-lite](08-uno-nano-mega-lite.md) (51 widgets, 259 icons) | 8-bit AVR + OLED | Compiled on PC; built with avr-gcc for ATmega328P |
| 09 | [Measure zerolag-ui on your own board](09-measure-on-your-board.md) (ESP32 + ILI9341, Uno + OLED) | ESP32, Uno | Compiled and run on PC with stand-in Arduino headers |

**Design the screen visually**: [zerolag-ui Studio](https://github.com/Araham7/zerolag-ui-studio) lets you drag widgets onto a screen in the browser, to plan the screens before you write them with the guides below.

**Hindi, Urdu, Bangla or another language in your app?** Every guide works the same: after `zl_ui_init()` add the script font, for example `zl_ui_font_add(&zl_ui_font_deva_16);`, and write the text in that language. Fonts, sizes and flash needs: [docs/languages.md](../docs/languages.md).

**Another font?** On your PC run `tools/google-font.py Poppins 16 20`, then `#include "fonts/font_poppins.h"` and `zl_ui_set_font(label, &zl_ui_font_poppins_20);`. Any Google Font works like this: [docs/google-fonts.md](../docs/google-fonts.md).

**Icons in your app?** Any React icon by its name, or your own SVG file: [docs/react-icons.md](../docs/react-icons.md).

**Honest status: none of these has been run on a real board yet.** The code is complete and compiles; the first person to run it on hardware may still meet a wrong pin, a wrong calibration number or a panel that needs another init setting. The checklist at the end of [docs/porting.md](../docs/porting.md) helps then.

![First app on the PC simulator](../screenshots/hello.png)
