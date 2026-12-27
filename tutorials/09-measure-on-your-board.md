# 09: Measure zerolag-ui on your own board

Everything in this repo was checked on a PC, and on simulated boards in `sim-boards/` (the Uno on simavr: [docs/lite.md](../docs/lite.md#measured-on-a-simulated-uno-simavr); an ESP32 and a Cortex-M4 on QEMU, next to LVGL: [docs/benchmark.md](../docs/benchmark.md#on-a-simulated-esp32-espressifs-qemu)). A simulator gives exact flash, RAM and instruction counts, but not the real speed of the chip, its bus or its screen. These two sketches measure the real speed on an **ESP32** (with an ILI9341 screen) and on an **Arduino Uno** (with an SSD1306 OLED). They print one line of numbers that can go straight into [docs/benchmark.md](../docs/benchmark.md) and [docs/lite.md](../docs/lite.md).

```mermaid
flowchart LR
    A["Install the library"] --> B["Open the Bench sketch"] --> C["Upload"] --> D["Serial monitor<br/>115200 baud"] --> E["Copy the ZLBENCH lines<br/>and the flash / RAM lines"]
```

## ESP32 + ILI9341 (240x320)

1. Wire the screen as in [02](02-esp32-esp-idf.md): CS GPIO 5, DC GPIO 2, RESET GPIO 4, MOSI 23, SCK 18, MISO 19, touch CS 15 (the touch is not used, the sketch plays the touches itself).
2. Install the library as in [03, step 1](03-arduino.md) and the ESP32 board package (**Tools > Board > Boards Manager > esp32**).
3. Open **File > Examples > zerolag-ui > Board_Bench**, pick your ESP32 board, click **Upload**.
4. Write down the two lines the IDE prints at the end of the upload: **"Sketch uses ... bytes"** and **"Global variables use ... bytes"**.
5. Open **Tools > Serial Monitor** at **115200 baud**. After a few seconds you see:

```
ZLBENCH board_screen 240x320 full_redraw_us=... slider_us=... touch_to_screen_us=... ui_memory_bytes=...
ZLBENCH hindi_full_redraw_us=...
```

6. Look at the screen too: it shows the benchmark screen, then a Hindi screen (conjuncts like क्ष, त्र, श्री must look joined). A photo of it helps.
7. Send the two `ZLBENCH` lines and the two IDE lines.

The numbers repeat every 5 seconds; any one block is fine. `full_redraw_us` is the whole screen drawn and sent over SPI, `slider_us` one slider value, `touch_to_screen_us` a touch until its pixels are sent. They include the SPI time, so they are much bigger than the PC numbers. On a board with less than 512 KB of flash, set `#define BENCH_HINDI 0` at the top of the sketch.

## Arduino Uno / Nano + SSD1306 OLED (128x64, I2C)

1. Wire the OLED as in [08, step 2](08-uno-nano-mega-lite.md): SDA A4, SCL A5, 5V, GND.
2. Install zerolag-ui-lite as in [08, step 3](08-uno-nano-mega-lite.md).
3. Open **File > Examples > zerolag-ui-lite > Uno_Bench**, pick **Arduino Uno**, click **Upload**.
4. Write down **"Sketch uses ... bytes"** and **"Global variables use ... bytes"**.
5. Open the Serial Monitor at **115200 baud**:

```
ZLBENCH uno full_screen_us=... value_change_us=... key_to_screen_us=... free_ram_bytes=...
```

6. Send that line and the two IDE lines.

## If something does not work

- Nothing on the serial monitor: check the baud rate (115200) and that the right port is picked.
- Screen stays white or black: see the checklist at the end of [docs/porting.md](../docs/porting.md); on the ESP32 try `lcd.bgr = 0` or another rotation.
- Upload fails on the Uno with "not enough memory": close other sketches' tabs; Uno_Bench needs about 10 KB of flash and 1 KB of RAM (with Serial).

Status: both sketches were compiled and run on a PC against stand-in Arduino headers (`tests/check-arduino.sh`); they have not been run on a real board yet. That is what this page is for.
