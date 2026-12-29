# zerolag-ui

**A fast, small UI toolkit in plain C for any screen: phone, Raspberry Pi, ESP32, STM32, Arduino.**

zerolag-ui is written from scratch for [ZeroLag OS](https://github.com/Araham7/zerolag-os), and it runs the same way on microcontrollers. It is not a fork of any other UI library: no code from LVGL or anything else is inside. Only plain C99, no malloc, no other library.

| | |
|---|---|
| ![Phone: basic widgets](screenshots/phone-01-basic.png) | ![Phone: charts](screenshots/phone-08-charts.png) |
| ![Alerts, big numbers, marquee](screenshots/phone-12-notices.png) | ![The same screen moving, 240x320](screenshots/notices.gif) |
| ![ESP32 screen: gauges](screenshots/esp32-09-gauges.png) | ![Uno OLED: menu](screenshots/lite-1-menu.png) |

| ![194 icons](screenshots/phone-icons.png) | ![Icons in use](screenshots/phone-icons-in-use-dark.png) |
|---|---|

| ![Hindi](screenshots/lang-01-hindi.png) | ![Urdu](screenshots/lang-03-urdu.png) |
|---|---|

| ![Google Fonts](screenshots/google-fonts-1-latin.png) | ![Google Fonts: Hindi, Bangla, Urdu, Telugu, Kannada](screenshots/google-fonts-2-scripts.png) |
|---|---|

All screens: [**gallery**](docs/gallery.md). Languages: [**docs/languages.md**](docs/languages.md).

**Website: [araham7.github.io/zerolag-ui](https://araham7.github.io/zerolag-ui/)**, with a live demo you can touch, guides for every board, search and all functions.

## In short

- **93 widgets**: buttons, sliders, arcs, knobs, switches, lists, menus, tabs, keyboard (77 languages), charts, gauges, calendar, table, clock, 7-segment display, compass, heatmap, scrolling text (marquee), big readings, scroll bar, alert banners, app bar, bottom navigation, settings rows, notification shade, PIN entry, swipe to unlock, tank levels, alarm list, log view, strip chart / scope, motor drive panel (CiA 402), QR code and barcode and more ([full list](docs/widgets.md)).
- **Faster than LVGL 9.6.1** in every test of our benchmark on a PC: touch to screen 2.4 to 4.1 times faster, slider update 2.7 to 4 times faster, full redraw 1.5 to 2 times faster, 1.8 to 3.4 times less UI memory ([numbers and method](docs/benchmark.md)).
- **GPU when there is one, CPU always**: a full **OpenGL ES 2** renderer (Raspberry Pi, phone GPUs, Linux), and the **STM32 DMA2D** and **ESP32-P4 PPA** 2D engines. Whatever a GPU does not draw, the CPU draws, so it works on every chip ([GPU and 2D engines](docs/gpu.md)).
- **Hindi, Urdu, Bangla, English and 25+ languages**, mixed in one line: Hindi conjuncts, matras and reph, Bangla, Urdu (Naskh and **Nastaliq**) and Arabic letters that join and run **right to left**, Tamil, Telugu, Kannada, Malayalam, Gujarati, Punjabi, Odia, Thai, Lao, Khmer, Burmese, Sinhala, Tibetan, Hebrew, Amharic, Russian, Greek, Vietnamese, **Chinese, Japanese, Korean**... Shaped by zerolag-ui's **own code** from the font's own rules (no HarfBuzz, no FreeType), and the same as HarfBuzz on all our test words. Any `.ttf` font can be made into one with the tool ([languages](docs/languages.md)).
- **Any Google Font by its name**: `tools/google-font.py Poppins 16 20` downloads the font and writes the C files, Hindi, Bangla, Urdu and other scripts included ([Google Fonts](docs/google-fonts.md)).
- **No malloc**: you give one memory pool. A 240x320 screen with a few widgets needs about 7 KB of it.
- **Adaptive, 20 themes**: the theme picks sizes for the screen (small MCU screen, tablet, phone), and 20 ready color themes (light, dark, AMOLED black, high contrast, ZeroLag, ocean, forest, sunset, retro terminal...) switch while the app runs with one call ([themes](docs/themes.md)).
- **A color for every part of every widget**: `zl_ui_set_color(slider, ZL_UI_C_KNOB, 0xffe0b0)`. Costs RAM only where you use it and stays after a theme switch.
- **194 own icons** at 16 and 24 px, drawn for zerolag-ui on its own grid: home, media, devices, weather, farm, machines, transport... One name works in every text and widget (`ZL_UI_ICON_PUMP`), and a tool makes a small font with only the icons you use ([icons](docs/icons.md)).
- **Round and shaped screens**: give a table of the visible part of each row (`zl_ui_display.visible`, made by zerolag-ui Studio) and nothing outside the glass is drawn or sent ([porting.md](docs/porting.md#round-and-shaped-screens)).
- **A look for every widget**: gradients (straight at any angle, radial, conic), glow and hard shadows, outlines, single border sides, a picture behind it, and another look while pressed, focused, checked or disabled, with a soft change ([how](docs/widgets.md#a-look-of-its-own)).
- **Variables and languages**: bind a slider, a gauge and a text to one variable and they stay the same; show or enable a widget by a value; texts in several languages from one table ([how](docs/layout-and-events.md#variables)).
- **Layout**: rows, columns, wrapping, and a **grid** (px, percent, content, parts of what is left; cells over several columns and rows), margins, right to left for Urdu and Arabic ([how](docs/layout-and-events.md#a-grid)).
- **Two fingers and a mouse**: pinch and turn, hover.
- **SVG, Lottie, video and 3D** drawn by the board itself, and **effects on any widget**: turn, zoom, blend, mask, blur, frosted glass ([how](docs/widgets.md#16-svg-lottie-video-3d-4)).
- **Files on the board**: PNG, JPEG, WebP, BMP and moving GIFs from an SD card or flash, and fonts (.ttf, .otf), read by zerolag-ui's own code ([how](docs/files.md)).
- **More than one display**, a speed monitor, snapshots, timelines of animations and curves of your own.
- **Touch, buttons, rotary encoder and keyboard**, moving screen changes, scrolling with momentum and snap, long press, double click, swipe, animations, timers.
- **Design screens by drag and drop**: [zerolag-ui Studio](https://github.com/Araham7/zerolag-ui-studio) is the visual designer for zerolag-ui: all 93 widgets, 194 icons, 20 themes, 25+ languages, Google Fonts and the lite widgets, drag and drop, move, resize, several screens, undo, saved as JSON. It runs in the browser on phone, tablet and PC ([open it](https://araham7.github.io/zerolag-ui-studio/)).
- **Two editions**:
  - **zerolag-ui** (this folder `src/`): for 32-bit chips and Linux, color screens.
  - **zerolag-ui-lite** (folder [`lite/`](lite/)): for **Arduino Uno, Nano and Mega** (2 KB RAM) on small OLED screens. **51 widgets and 259 own icons** (8x8 and 16x16, also drawn 2x to 4x bigger), 22 bytes of RAM per widget, and each widget's code and each icon is linked only when used. A 4-screen app is 12.7 KB flash and 756 B RAM on an Uno. [Read about it](docs/lite.md).

## How it works

```mermaid
flowchart LR
    subgraph App["Your app"]
        W["Widgets<br/>button, slider, chart..."]
    end
    subgraph Core["zerolag-ui core"]
        L["Layout<br/>row / column / grow"]
        D["Dirty areas<br/>only what changed"]
        R["Draw<br/>antialiased, into a small buffer"]
        SH["Text shaping + bidi<br/>Hindi, Urdu, Bangla... (own code)"]
        GP["GPU / 2D engine (optional)<br/>OpenGL ES 2, DMA2D, PPA"]
        I["Input<br/>touch, keys, encoder"]
        T["Timers and animations"]
    end
    subgraph Port["Port (small, per board)"]
        F["flush(): send pixels to the screen"]
        P["read touch / buttons"]
        C["tick(ms) from a clock"]
    end
    W --> L --> D --> R --> F
    W -. "text" .-> SH --> R
    R -. "what the GPU can do" .-> GP --> F
    P --> I --> W
    C --> T --> W
    F --> S["Screen: ILI9341, ST7789, ST7796S,<br/>GC9A01 (round), Linux /dev/fb0,<br/>ZeroLag compositor"]
```

A touch is drawn **right away** inside `zl_ui_pointer()`, not at the next timer tick. Only the changed part of the screen is drawn, in strips that fit a small buffer, so a 240x320 screen works with a 7.5 KB buffer (16 rows). See [docs/design.md](docs/design.md).

## Quick start (on your PC, no board needed)

```sh
git clone https://github.com/Araham7/zerolag-ui
cd zerolag-ui
make test          # builds the library, runs the tests (core + lite edition)
make screens       # draws every gallery page into screenshots/*.png
./build/hello      # the first app of tutorials/00: makes hello.png
```

The smallest program:

```c
#include "zl_ui.h"

static uint16_t buf[240 * 16];                 /* draw buffer: 16 rows of the screen */
static uint8_t pool[24 * 1024];                /* widgets and texts live here */

static void flush(zl_ui_display *d, const zl_ui_area *a, const void *px)
{
	/* send the pixels of area a to your screen (SPI, parallel, framebuffer...) */
}

int main(void)
{
	zl_ui_display disp = { .w = 240, .h = 320, .fmt = ZL_UI_FMT_RGB565_SWAP,
	                       .buf = buf, .buf_px = 240 * 16, .flush = flush };
	zl_ui_init(&disp, pool, sizeof pool);
	zl_ui_label_create(NULL, "Hello");          /* NULL parent = the screen */
	zl_ui_button_create(NULL, "Press me");
	for (;;) {
		/* zl_ui_pointer(x, y, down) when the touch changes */
		zl_ui_tick(millis());                   /* timers, animations, then draws */
	}
}
```

Step by step guides for each board are in [**tutorials/**](tutorials/README.md).

## Where it runs

"Tested" below means what was really run. **No real board has been tested yet**: everything is checked on a PC (simulator, stand-in headers or cross compilers) and on simulated boards in `sim-boards/` (Uno on simavr, ESP32 and Cortex-M4 on QEMU), which give exact flash, RAM and instruction counts but not real chip speed. Please report what you see on your board.

| Target | Port / example | Status |
|---|---|---|
| PC simulator (Linux, macOS) | `ports/sim` | Runs, makes PNG screenshots, tests pass |
| ZeroLag OS (zl-compositor) | `ports/zerolag` | Runs against a stand-in compositor on PC (touch to commit about 0.3 ms) |
| Raspberry Pi / any Linux with `/dev/fb0` | `ports/linux-fb` | Runs on PC with a file as framebuffer |
| ESP32 (ESP-IDF 5) | `ports/esp-idf/example` | This example: written, not built. zerolag-ui as an ESP-IDF component is built with ESP-IDF 5.4 (`sim-boards/esp32`) and 5.3.1 (Studio's exported projects, on every push there) |
| Arduino 32-bit (ESP32, RP2040, SAMD, Due, Teensy, STM32duino) | `examples/*.ino` | Compiled and run on PC with stand-in Arduino headers |
| STM32 (HAL, CubeIDE) | `ports/stm32-hal` | Compiled with arm-none-eabi-gcc (Cortex-M4 and M0+) |
| ESP32, simulated | `sim-boards/esp32` | Built with ESP-IDF 5.4 and **run on Espressif's QEMU** next to LVGL 9.6.1: LVGL does 12% less work for a full redraw, zerolag-ui 1.4-1.6x less for touch and slider, 3.3x less UI memory, 1.5x smaller app ([numbers](docs/benchmark.md#on-a-simulated-esp32-espressifs-qemu)); instruction counts, not real chip speed |
| Cortex-M4 (STM32F4 core), simulated | `sim-boards/cortex-m4` | Built with arm-none-eabi-gcc and **run on QEMU** next to LVGL 9.6.1: same work for a full redraw, about half for slider and touch, 3.3x less UI memory, 1.75x less flash ([numbers](docs/benchmark.md#on-a-simulated-cortex-m4-the-stm32f4-core)); instruction counts, not real chip speed |
| GPU: OpenGL ES 2 | `ports/gles2` | Runs on PC with Mesa llvmpipe (software GPU); all 11 gallery pages match the CPU picture. Real GPU not tested yet |
| GPU: STM32 DMA2D | `ports/stm32-hal/zl_ui_dma2d.c` | Checked on PC against a DMA2D model (`tests/test_dma2d.c`); not run on a board |
| GPU: ESP32-P4 PPA | `ports/esp-idf/ppa` | Compiled on PC against the ESP-IDF 5.4 PPA headers; not built with ESP-IDF, not run |
| Display drivers ST7796S, GC9A01 | `src/drivers`, `examples/OwnDrivers_GC9A01_CST816` | Checked on PC against a model of the panel chip (`tests/test_lcd.c`): init order, 16-bit mode, and all 4 rotations show the picture turned, never mirrored ([round screen](screenshots/driver-gc9a01-round.png)). Not run on a real panel yet |
| Round and shaped screens | `zl_ui_display.visible`, `tests/test_clip.c` | Runs on PC: with a round 240x240 table the picture inside the circle is the same pixel for pixel (also after touch changes, 3 pixel formats); a whole screen sends 81 to 82% of the pixels, rows with nothing visible are never sent ([picture](screenshots/clip-round.png)). Not on a real panel yet |
| React icons and SVG files as icons | `tools/svg-icons.py`, `demos/svg_icons.c` | Runs on PC: 927 icons of 31 packs compared with Chromium, all 50,939 of the package drawn once ([details](docs/react-icons.md#what-works-and-how-it-was-checked)); `tests/svg-icons-test.py` and `tests/test_svg_icons.c` pass. Not seen on a real screen yet |
| Languages (shaping, bidi) | `src/zl_ui_shape.c`, `demos/languages.c` | Runs on PC: same glyphs as HarfBuzz on the test words of 17 scripts (`tools/shape-check.py`), `tests/test_shape.c` passes. Not drawn on a board or real GPU yet |
| Arduino Uno / Nano / Mega (lite) | `lite/examples`, `sim-boards/uno` | Built with avr-gcc for ATmega328P and **run on the simavr simulator** (cycle-exact CPU, SSD1306 model): 4-screen demo 12.6 KB flash, 751 B RAM; the newer tile, icon bar, PIN, tank and log widgets too; whole screen 31 to 93 ms, key press 29 ms, most of it the 400 kHz I2C bus ([numbers](docs/lite.md#measured-on-a-simulated-uno-simavr)); all 45 widgets of 0.2 in one program 30.3 KB flash, 2.1 KB RAM (Mega). Not yet on a real Uno |

Drivers in `src/drivers/` (written from the datasheets): displays **ILI9341, ST7789, ST7796S (320x480), GC9A01 (240x240 round)** (with offsets, rotation, mirror, inversion, and an optional init table from your module's datasheet); touch **XPT2046, FT6206/FT6336, GT911, CST816**. They need only 2 or 3 bus functions from your board.

## Size on a microcontroller (Cortex-M4, -Os)

| Part | Flash |
|---|---|
| Core + all 93 widgets + drivers | about 87 KB (the linker leaves out what you do not use; readings and notices: 4.9 KB, app shell: 6.1 KB, panel widgets: 6.7 KB, scope: 2.6 KB, drive panel: 2.9 KB, QR code and barcodes: 6.2 KB, looks: 2.9 KB, variables and languages: 1.2 KB, grid: 1.8 KB, picture files: 9.3 KB, TrueType: 5.2 KB; the core itself: 12.9 KB) |
| Each font: 12 / 14 / 16 / 20 / 28 / 40 px | 12 / 15 / 17 / 25 / 25 / 49 KB |
| Letters of one width (DejaVu Sans Mono) for the log, 12 or 14 px, linked only if used | 5 KB each |
| Icons made from React icons or SVG files: each 16 / 24 / 32 px | about 100 / 200 / 300 B |
| Digits only, 64 px (`zl_ui_font_num_64`, linked only if used) | 15 KB |
| Icon set, 16 px / 24 px, 194 icons (only if added) | 24 / 39 KB; 12 icons in both sizes: 3.7 KB |
| Shaper + bidi + Unicode tables (only if you add a script font) | about 32 KB |
| Script fonts (rules + 16 px): Hindi / Bangla / Urdu | 121 / 70 / 83 KB; made from your app's text only: Hindi 4 sizes 39 KB ([details](docs/languages.md#flash-size)) |
| Whole STM32 firmware (`ports/stm32-hal`) with the 14 and 16 px fonts | 52 KB flash, 45 KB RAM (24 KB pool + two 9.6 KB buffers) |

Turn off fonts you do not use in `src/zl_ui_conf.h` (`ZL_UI_FONT_40 0`, ...).

## Benchmark summary

Same screen in both toolkits (label, slider, switch, checkbox, button, bar, arc and a scrolling list), same 1/10 screen draw buffer, same compiler flags, on a PC (x86, -O2), best of 3 runs. **Lower is better** except scroll FPS.

| Test | 240x320 16-bit<br/>LVGL / zerolag-ui | 480x800 32-bit<br/>LVGL / zerolag-ui | 1080x2340 32-bit<br/>LVGL / zerolag-ui |
|---|---|---|---|
| Touch to pixels sent | 28.0 / **11.7** µs | 34.5 / **11.6** µs | 58.8 / **14.3** µs |
| Slider value change | 22.6 / **8.3** µs | 28.3 / **8.3** µs | 47.9 / **11.8** µs |
| Full screen redraw | 152.5 / **100.5** µs | 382.9 / **188.5** µs | 900.7 / **602.6** µs |
| Scroll (frames per second) | 6449 / **8347** | 3073 / **4846** | 1187 / **1514** |
| UI memory | 22.6 / **6.6** KB | 33.0 / **14.3** KB | 69.5 / **39.1** KB |

On a microcontroller the times are longer (slower CPU, SPI bus), but the ratio should be close. Run it yourself: `bench/run.sh` (downloads LVGL only to build it for the comparison; LVGL code is never copied into this repo). Full method: [docs/benchmark.md](docs/benchmark.md).

## Folder map

```
src/            the toolkit (zl_ui.h is the only header you need)
src/drivers/    ILI9341, ST7789, ST7796S, GC9A01, XPT2046, FT6206, GT911, CST816
src/fonts/      DejaVu Sans fonts, and script fonts made from Noto (Hindi, Bangla, Urdu...) as C arrays (+ their licenses)
ports/          sim, zerolag, linux-fb, esp-idf (+ ppa), stm32-hal (+ dma2d), gles2 (GPU)
examples/       Arduino sketches (32-bit boards)
lite/           zerolag-ui-lite for Uno / Nano / Mega: 51 widgets, 259 icons (own Arduino library)
demos/          gallery.c (every widget page), languages.c (Hindi, Bangla, Urdu, 20 languages), notices.c (marquee, big number, scroll bar, alerts), shell.c (app bar, navigation, settings, shade), panel.c (PIN, swipe, tanks, alarms, log), drive.c (scope, strip chart, CiA 402 drive), google_fonts.c (fonts from Google Fonts), icons.c (icon set), svg_icons.c (icons from SVG files), themes.c
tests/          core tests, one test per widget file, shaping test, DMA2D model test, LCD panel model test, Arduino compile check, word lists (tests/text)
bench/          speed comparison with LVGL
sim-boards/     the toolkit on simulated boards: Uno on simavr, Cortex-M4 and ESP32 on QEMU (with LVGL)
docs/           design, widgets, porting, benchmark, lite
website/        the website: build.py makes it from the Markdown files; live.c is the demo you can touch
tutorials/      step by step guides with full code for each board
LICENSE, NOTICE Apache License 2.0 and the credit that goes with every copy
tools/          font makers (Google Fonts by name, simple and script fonts), icon drawing tool and icon set, svg-icons.py (React icons and SVG files to C), Unicode table maker, shaping check vs HarfBuzz
```

## Documents

Easier to read on the [website](https://araham7.github.io/zerolag-ui/).

- [docs/getting-started.md](docs/getting-started.md): add zerolag-ui to a project, the whole first program
- [docs/layout-and-events.md](docs/layout-and-events.md): place widgets and react to them
- [docs/recipes.md](docs/recipes.md): several screens, live chart, PIN, theme picker, motor drive, your own widget
- [docs/faq.md](docs/faq.md): questions and answers
- [docs/gallery.md](docs/gallery.md): **pictures of every screen** (phone, ESP32 and Uno OLED sizes)
- [docs/themes.md](docs/themes.md): the 20 themes, theme picker, your own theme
- [docs/design.md](docs/design.md): how the core works (objects, layout, redraw, memory, input)
- [docs/widgets.md](docs/widgets.md): every widget with its functions
- [docs/icons.md](docs/icons.md): the 194 icons, how to use them, a small font with only yours
- [docs/porting.md](docs/porting.md): put zerolag-ui on a new board
- [docs/files.md](docs/files.md): pictures and fonts from an SD card
- [docs/images.md](docs/images.md): images in 11 formats (RGB565 to 1-bit, palettes) and animation
- [docs/react-icons.md](docs/react-icons.md): **React icons and your own SVG files** as icons, by name, with one command
- [docs/languages.md](docs/languages.md): **Hindi, Urdu, Bangla and other languages** (fonts, how shaping works, test results, limits)
- [docs/google-fonts.md](docs/google-fonts.md): **any Google Font by its name** (use, flash, limits, licenses)
- [docs/gpu.md](docs/gpu.md): **GPU and 2D engines** (OpenGL ES 2, STM32 DMA2D, ESP32-P4 PPA)
- [docs/benchmark.md](docs/benchmark.md): the LVGL comparison, method and raw numbers
- [docs/lite.md](docs/lite.md): **zerolag-ui-lite for small RAM boards**
- [zerolag-ui Studio](https://github.com/Araham7/zerolag-ui-studio): **drag and drop screen designer** for zerolag-ui (in the browser)
- [tutorials/](tutorials/README.md): ESP32, Arduino, STM32, Raspberry Pi, ZeroLag OS, Uno, wiring, and [measuring on your own board](tutorials/09-measure-on-your-board.md)

## Names

C functions and types start with `zl_ui_` (lite: `zll_`). Files start with `zl_ui_` or `w_` (widget files). Settings are `ZL_UI_*` macros in `src/zl_ui_conf.h`.

## License

zerolag-ui (and zerolag-ui-lite) is © 2026 Araham Abeddin, licensed under the **Apache License 2.0** ([LICENSE](LICENSE)).

- Free to use, change and ship, also in commercial and closed products.
- Whoever passes it on, in source or inside a firmware, changed or not, must include the license and the [NOTICE](NOTICE) with the credit to **Araham Abeddin** (in a product: in the manual, the documentation or an "About" screen), and must mark changed files.
- Your own app code stays yours, under any license you like.

The fonts in `src/fonts/` are made from fonts by other people and keep their own free licenses: `font_*.c` and `script_latn_*.c` from **DejaVu Sans** and **DejaVu Sans Mono** ([src/fonts/LICENSE-DejaVu.txt](src/fonts/LICENSE-DejaVu.txt), Bitstream Vera license), and the other `script_*.c` fonts from the **Noto** fonts by Google ([src/fonts/LICENSE-Noto-OFL.txt](src/fonts/LICENSE-Noto-OFL.txt), SIL Open Font License 1.1). The Unicode tables in `src/zl_ui_unidata.c` are made from the Unicode Character Database, and the Thai word list in `src/zl_ui_thai_words.c` from ICU's word list (both Unicode License V3, [src/LICENSE-Unicode.txt](src/LICENSE-Unicode.txt)). The CJK fonts are made from Noto Sans CJK (Adobe and Google, OFL). The demo fonts in `demos/fonts/` come from Google Fonts (Poppins, Rozha One, Pacifico, Bebas Neue, JetBrains Mono, Tiro Bangla, Tiro Kannada, Gulzar, Ramabhadra; all OFL, texts in that folder). The lite edition's 5x7 font is drawn by hand for this project.
