# zerolag-ui-lite

**The small edition of zerolag-ui for boards with very little RAM: Arduino Uno, Nano, Pro Mini, Leonardo, Micro, Mega.**

- 1-bit OLED screens: SSD1306 and SH1106, 128x64 or 128x32, I2C or SPI
- 51 widgets: label, marquee, button, check box, toggle, radio, list, roller, tabs, spin box, bar, slider, number, big number, 7-segment, level meter, gauge, knob, thermometer, compass, digital and analog clock, calendar, sparkline, line chart, bar chart, table, scroll bar, page dots, stepper, status bar, battery, signal, spinner, LED, message box, icon bar, on / off tile, toast, alert, text input, key pad, icon, 20 symbols, frame, separator, progress text
- 259 own icons: 67 of 8x8 and 192 of 16x16 (home, Wi-Fi, battery, weather, smileys, robot, rocket, game...), any of them 2x to 4x bigger
- Each widget's code and each icon is linked only when your sketch uses it
- Styles for 1-bit screens: inverted screen, contrast, 180 degree flip
- No framebuffer: one 128-byte page buffer; only changed pages are sent
- No malloc: every widget is a 22-byte `static zll_obj` (AVR)
- Font, icons and texts in flash (PROGMEM)
- A whole 4-screen app: **12.7 KB flash and 756 B RAM** on an ATmega328P (built with avr-gcc; not yet run on a real board)

![Menu](../screenshots/lite-1-menu.png)

Install: copy this `lite` folder into your Arduino `libraries` folder (name it `zerolag-ui-lite`), restart the IDE, open **File > Examples > zerolag-ui-lite > Greenhouse_Minimal** (or **Icon_Room_Menu** for big icons, **Uno_Thermostat** for tabs, clock, chart and popups).

Full guide: [docs/lite.md](../docs/lite.md). Step by step with wiring: [tutorials/08-uno-nano-mega-lite.md](../tutorials/08-uno-nano-mega-lite.md).

License: Apache 2.0, © 2026 Araham Abeddin. Keep [LICENSE](LICENSE) and [NOTICE](NOTICE) with every copy you pass on.

For 32-bit boards with color screens (ESP32, RP2040, STM32...) use the full zerolag-ui in the folder above.
