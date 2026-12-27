# zerolag-ui-lite

**The small edition of zerolag-ui for boards with very little RAM: Arduino Uno, Nano, Pro Mini, Leonardo, Micro, Mega.**

- 1-bit OLED screens: SSD1306 and SH1106, 128x64 or 128x32, I2C or SPI
- 19 widgets: label, button, check box, toggle, radio, bar, slider, number, big number, list menu, icon, gauge, sparkline, frame, separator, battery, signal, spinner, progress text
- No framebuffer: one 128-byte page buffer; only changed pages are sent
- No malloc: every widget is a 20-byte `static zll_obj` (AVR)
- Font, icons and texts in flash (PROGMEM)
- A whole 4-screen app: **10.4 KB flash and 705 B RAM** on an ATmega328P (built with avr-gcc; not yet run on a real board)

![Menu](../screenshots/lite-1-menu.png)

Install: copy this `lite` folder into your Arduino `libraries` folder (name it `zerolag-ui-lite`), restart the IDE, open **File > Examples > zerolag-ui-lite > Greenhouse_Minimal**.

Full guide: [docs/lite.md](../docs/lite.md). Step by step with wiring: [tutorials/08-uno-nano-mega-lite.md](../tutorials/08-uno-nano-mega-lite.md).

For 32-bit boards with color screens (ESP32, RP2040, STM32...) use the full zerolag-ui in the folder above.
