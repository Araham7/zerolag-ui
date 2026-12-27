# Benchmark: zerolag-ui and LVGL 9.6.1

**Result: zerolag-ui was faster than LVGL 9.6.1 in every test, at every screen size, and used less memory.** Touch to screen was 2.4 to 4.1 times faster, a slider change 2.7 to 4.1 times faster, a full redraw 1.5 to 2 times faster, and UI memory 1.8 to 3.4 times smaller.

These numbers are from a **PC** (x86, shared cloud machine). On simulated microcontrollers (QEMU, instruction counts) the picture is closer: zerolag-ui still needs 1.4 to 2.1 times less work for a slider or a touch and 3.3 times less UI memory, but a full redraw costs about the same on a Cortex-M4 and LVGL needs 12% less on an ESP32 ([Cortex-M4](#on-a-simulated-cortex-m4-the-stm32f4-core), [ESP32](#on-a-simulated-esp32-espressifs-qemu)). On a real microcontroller every time is longer, and the SPI transfer to the screen often costs more than the drawing, so measure on your own board before you promise numbers. The test is in `bench/` so anyone can run it again.

## What is measured

Both programs build the same screen: a title label, slider, switch, checkbox, button, bar, arc, and one text row per 12 px of screen height (26 rows on 240x320, 195 on 1080x2340), in a scrollable column.

| Test | How |
|---|---|
| Touch to pixels sent | Press on the slider at a new place, until the last flush of the changed area returned. Median of 300. zerolag-ui draws inside `zl_ui_pointer()`; LVGL gets the press from its input device read and `lv_refr_now()` is called right after, so LVGL's input timer period is **not** counted (this helps LVGL). |
| Slider value change | Set a new value in code and refresh. Median of 300. |
| Full screen redraw | Mark the whole screen dirty and refresh. Median of 60. |
| Scroll | Scroll the column by 12 px and refresh the whole screen, 200 frames, frames per second. |
| UI memory | Most memory ever taken from the toolkit's own pool after building the screen (zerolag-ui: `zl_ui_mem_get().max_used`, LVGL: `lv_mem_monitor().max_used`). The draw buffer is not counted (same for both). |

## Keeping it fair

- **Same compiler and flags** for both: `cc -O2 -std=gnu99`, same machine, same run.
- **Same draw buffer**: 1/10 of the screen, one buffer, a flush that only counts (so the test measures the toolkit, not a screen bus).
- **Same color depth**: LVGL is built twice, with `LV_COLOR_DEPTH 16` and `32`.
- **Same widget sizes and font size**: LVGL keeps its default sizes and a 14 px font at every resolution, so the zerolag-ui test fixes its theme to the same size class with a 14 px font too (otherwise zerolag-ui would draw bigger text on big screens and lose time for it).
- **LVGL configuration**: our `bench/lv_conf.h` sets the color depth, no OS, no logging, 256 KB for LVGL's built-in allocator, the Montserrat 14 and 20 fonts (14 as default) and the default theme; everything else is LVGL's default.
- **Black box**: LVGL is downloaded at the tag `v9.6.1` by `bench/fetch-lvgl.sh` into a cache folder, built, and used only through its public API. No LVGL code is copied into this repository and none of it was read to write zerolag-ui.
- **Best of 3**: the whole benchmark ran 3 times on 2026-12-27; the table shows the best value of each test for each toolkit (lowest time, highest FPS). A shared cloud CPU gives some noise, and taking the best of each side is the same rule for both.

## Results (2026-12-27, best of 3)

### 240x320, 16-bit (ESP32 class screen)

| Test | LVGL 9.6.1 | zerolag-ui | zerolag-ui is |
|---|---|---|---|
| Touch to pixels sent | 28.0 µs | **11.7 µs** | 2.4x faster |
| Slider value change | 22.6 µs | **8.3 µs** | 2.7x faster |
| Full screen redraw | 152.5 µs | **100.5 µs** | 1.5x faster |
| Scroll | 6,449 fps | **8,347 fps** | 1.3x faster |
| UI memory | 22,592 B | **6,624 B** | 3.4x smaller |

### 480x800, 32-bit (small phone / Raspberry Pi DSI screen)

| Test | LVGL 9.6.1 | zerolag-ui | zerolag-ui is |
|---|---|---|---|
| Touch to pixels sent | 34.5 µs | **11.6 µs** | 3.0x faster |
| Slider value change | 28.3 µs | **8.3 µs** | 3.4x faster |
| Full screen redraw | 382.9 µs | **188.5 µs** | 2.0x faster |
| Scroll | 3,073 fps | **4,846 fps** | 1.6x faster |
| UI memory | 33,040 B | **14,304 B** | 2.3x smaller |

### 1080x2340, 32-bit (phone like Poco F1 class)

| Test | LVGL 9.6.1 | zerolag-ui | zerolag-ui is |
|---|---|---|---|
| Touch to pixels sent | 58.8 µs | **14.3 µs** | 4.1x faster |
| Slider value change | 47.9 µs | **11.8 µs** | 4.1x faster |
| Full screen redraw | 900.7 µs | **602.6 µs** | 1.5x faster |
| Scroll | 1,187 fps | **1,514 fps** | 1.3x faster |
| UI memory | 69,456 B | **39,072 B** | 1.8x smaller |

### Code size (x86, -Os, same test program)

| | LVGL 9.6.1 (default config) | zerolag-ui (everything) |
|---|---|---|
| Program code (text) | about 454 KB | about 78 KB |

LVGL can be made much smaller by turning features off in `lv_conf.h`; this line only compares the two as they come.

## On a simulated Cortex-M4 (the STM32F4 core)

`sim-boards/cortex-m4/run.sh` builds the same benchmark screen (240x320, 16-bit, same draw buffer, `-O2`, same flags) for both toolkits with the real **arm-none-eabi-gcc 13.2** for a Cortex-M4 with FPU, and runs each on **QEMU 8.2**'s MPS2 AN386 board (a Cortex-M4). QEMU runs with `-icount 0`, so every instruction counts as 1 ns: the numbers below are **instructions executed**, an exact count of the work, not the speed of a real chip (a real STM32F4 also has wait states, caches and about 1.2 to 1.5 cycles per instruction, the same for both toolkits). Run on 2026-12-27:

| Test (fewer is better) | LVGL 9.6.1 | zerolag-ui | |
|---|---|---|---|
| Full screen redraw | 1,497 k instructions | **1,474 k** | about the same |
| Slider value change | 264 k | **127 k** | 2.1x less work |
| Touch to pixels sent | 314 k | **179 k** | 1.75x less work |
| Scroll (frames per 1 s of instructions) | 629 | **634** | about the same |
| UI memory used | 16.3 KB | **4.9 KB** | 3.3x less |
| Whole program flash (`arm-none-eabi-size`) | 351 KB | **201 KB** | 1.75x less |

So on this core the full redraw costs the same in both; zerolag-ui needs about half the work for the small updates a user causes (slider, touch), and much less memory and flash. The flash figure is the whole program (toolkit, its fonts, the screen, printf); both have a 64 KB memory pool for this test.

## On a simulated ESP32 (Espressif's QEMU)

`sim-boards/esp32/run.sh` builds the same benchmark screen with **ESP-IDF 5.4** (the real xtensa-esp32-elf-gcc 14.2, `-O2`, one core) for both toolkits and runs each on **Espressif's own QEMU** (esp_develop 9.0.0) for the ESP32, again with `-icount 0`, so the numbers are **instructions executed** (exact, read from the ESP32's own `esp_timer`, so to the nearest 1,000), not a real ESP32's speed. Run on 2026-12-27:

| Test (fewer is better) | LVGL 9.6.1 | zerolag-ui | |
|---|---|---|---|
| Full screen redraw | **1,627 k instructions** | 1,850 k | LVGL does 12% less work |
| Slider value change | 290 k | **178 k** | 1.6x less work |
| Touch to pixels sent | 344 k | **248 k** | 1.4x less work |
| Scroll (frames per 1 s of instructions) | 571 | 569 | about the same |
| UI memory used | 16.3 KB | **4.9 KB** | 3.3x less |
| App image (`idf.py size`, ESP-IDF included) | 489 KB | **320 KB** | 1.5x less |

On the ESP32's Xtensa core LVGL needs less work for a full redraw; zerolag-ui still needs less for the updates a user causes, and much less memory. Of the image, zerolag-ui has 102 KB of code and 170 KB of constants (mostly its fonts); LVGL has 395 KB of code and 45 KB of constants. Static RAM (DRAM used, both with a 64 KB pool): zerolag-ui 96 KB, LVGL 89 KB; zerolag-ui fills only 4.9 KB of its pool, so a real app can give it a much smaller one.

## Why zerolag-ui is faster on the PC

- **Render on input**: a touch is drawn inside the input call, there is no timer or event queue between the finger and the pixels.
- **Small dirty areas**: a slider change redraws the old and new knob boxes, not the whole widget row.
- **Span fills**: rows inside a shape are filled with 32-bit and 64-bit stores; the antialias math runs only on edge pixels.
- **Cheap arcs**: no square root inside the ring and no `atan2` per pixel.
- **Plain structs**: a widget is one struct in one pool block, styles are a few bytes inside it, no style lists to walk at draw time.

## Where the result can be different

- **Real MCUs**: the CPU is 10 to 50 times slower than this PC and caches are tiny. The simulated Cortex-M4 and ESP32 above show the full-redraw lead of the PC is gone on these cores, while the small updates keep most of it. The SPI bus time is the same for both toolkits, so the whole "touch to light" time gets closer. To measure your own board, flash `examples/Board_Bench` (ESP32 + ILI9341) or `lite/examples/Uno_Bench` and send the printed `ZLBENCH` line: [tutorials/09](../tutorials/09-measure-on-your-board.md). Real numbers go here once measured.
- **GPU or DMA2D**: LVGL has drivers for 2D accelerators (DMA2D, VGLite, SDL...). zerolag-ui now has OpenGL ES 2, DMA2D and PPA too ([gpu.md](gpu.md)), but they are not yet run on real hardware, and the numbers above are CPU only. On a chip with an accelerator LVGL may still win the full redraw until we measure.
- **Features**: LVGL has more features (styles with states and transitions, many image formats, file systems...). zerolag-ui is smaller partly because it does less. For languages, zerolag-ui has its own shaper and bidi (Hindi, Bangla, Urdu and 20+ more, [languages.md](languages.md)); LVGL has bidi and Arabic/Persian joining built in but needs HarfBuzz (through FreeType) for Hindi or Bangla conjuncts. The tests above use English text only.

## Text in other languages

`demos/languages.c` draws four 480x800 pages with label, buttons, checkbox and lists in Hindi, Bangla, Urdu and 20 languages. Full redraw on the same PC (x86, -O2, 2026-12-27, one run): Hindi 2.7 ms, Bangla 2.0 ms, Urdu 1.0 ms, 20 languages 1.6 ms, Urdu Nastaliq 9.3 ms; memory pool used 5.8 KB. Shaping is done again each time text is drawn, so a busy Hindi screen costs more than the same screen in English. Not compared with LVGL + HarfBuzz yet.

## Run it yourself

```sh
bench/run.sh           # needs git and cc; the first run also downloads and builds LVGL
```

It prints one line per toolkit and screen size. The 3 runs used above, as lowest..highest of each value:

```
LVGL 9.6.1 240x320 16-bit:   full 152.5..257.3 µs  slider 22.6..36.8  touch 28.0..45.2  ram 22592  scroll 4017..6449
zerolag-ui 240x320 16-bit:   full 100.5..159.4 µs  slider  8.3..12.5  touch 11.7..17.9  ram 6624   scroll 6985..8347
LVGL 9.6.1 480x800 32-bit:   full 382.9..516.0 µs  slider 28.3..43.3  touch 34.5..50.9  ram 33040  scroll 2383..3073
zerolag-ui 480x800 32-bit:   full 188.5..294.1 µs  slider  8.3..13.3  touch 11.6..18.2  ram 14304  scroll 4782..4846
LVGL 9.6.1 1080x2340 32-bit: full 900.7..962.4 µs  slider 47.9..51.4  touch 58.8..59.7  ram 69456  scroll 1101..1187
zerolag-ui 1080x2340 32-bit: full 602.6..1289.9 µs slider 11.8..16.6  touch 14.3..23.1  ram 39072  scroll 939..1514
```

The machine is shared with other work, so single runs move a lot: in one of the three runs zerolag-ui's 1080x2340 full redraw and scroll were slower than LVGL's best. That is why the tables compare the best run of each side. Touch and slider times were faster in every run, even when zerolag-ui's slowest run is put next to LVGL's fastest.

## GPU renderer (OpenGL ES 2)

`make test-gpu` draws all 11 gallery pages (480x800, 32-bit) with the CPU renderer and with the OpenGL ES 2 renderer, and compares them pixel by pixel. Run on 2026-12-27 on the same PC, with **Mesa llvmpipe**, which is a software GPU on the same CPU cores, not a real GPU:

| All 11 pages, full redraw each (best of 5) | Time |
|---|---|
| CPU renderer | 6.1 ms |
| OpenGL ES 2 on llvmpipe | 11.4 ms |

The 5 language pages (Hindi, Bangla, Urdu, 20 languages, Nastaliq) match too. The pictures match (0.000% of pixels differ by more than 24 of 255, biggest channel difference 3). A normal page is one draw call. Because llvmpipe runs on the CPU, this is **not** the speed of a real GPU, and we have not compared with LVGL's GPU support. Real GPU numbers (Raspberry Pi, Adreno on the Poco F1) will be added here when they are measured. See [gpu.md](gpu.md).
