# Put zerolag-ui on a new board (porting)

A port is small: one display struct with a `flush` function, input calls, and a millisecond clock. The ready ports in `ports/` are 80 to 130 lines each. The step by step version with full code is [tutorials/01-generic-mcu.md](../tutorials/01-generic-mcu.md).

```mermaid
flowchart TD
    A["1. Add src/ to your build<br/>(all .c files in src, src/fonts, src/drivers)"] --> B["2. Make a draw buffer<br/>and a memory pool"]
    B --> C["3. Write flush(): send an area of pixels"]
    C --> D["4. zl_ui_init(&disp, pool, size)"]
    D --> E["5. Make your widgets"]
    E --> F["6. Main loop:<br/>zl_ui_pointer / zl_ui_key on input<br/>zl_ui_tick(ms) often"]
```

## 1. Build

Compile every `.c` file in `src/`, `src/fonts/` and `src/drivers/` with a C99 compiler and add `src/` to the include path. Link with the math library (`-lm`) where your system needs it. There are no other dependencies.

- **CMake / ESP-IDF**: the `CMakeLists.txt` at the top makes a component (ESP-IDF) (the folder must be named `zerolag-ui`) or a static library `zerolag_ui` with plain CMake (`add_subdirectory(zerolag-ui)` and `target_link_libraries(app zerolag_ui)`).
- **Arduino**: the top folder is an Arduino library (`library.properties`); include `<zerolag_ui.h>`.
- **Make**: `make` builds `build/libzerolag-ui.a` for the host; for a cross build ask for the library only: `make CC=arm-none-eabi-gcc AR=arm-none-eabi-ar CFLAGS="-mcpu=cortex-m4 -mthumb -Os" build/libzerolag-ui.a` (run `make clean` first if you built for the PC before).

Settings are in `src/zl_ui_conf.h` (fonts on/off, number of dirty areas, timers, animations, long press time). Change them with `-D` flags or with your own `zl_ui_conf.h` earlier in the include path.

## 2. Draw buffer and pool

```c
#define W 240
#define H 320
#define ROWS 20
static uint16_t buf[W * ROWS];          /* 2 bytes per pixel for RGB565, 4 for XRGB8888 */
static uint8_t pool[24 * 1024];         /* objects and texts */
```

- The buffer must hold at least one full line (`W` pixels). More rows means fewer flushes: 10 to 20% of the screen is a good size on an MCU.
- Pool: start with 24 KB, then print `zl_ui_mem_get()`'s `max_used` after you open every screen of your app and set the pool a little above it.
- Put the buffer in DMA capable memory if your flush uses DMA (ESP32: `heap_caps_malloc(..., MALLOC_CAP_DMA)`).

## 3. flush()

```c
static void flush(zl_ui_display *d, const zl_ui_area *a, const void *px)
{
	int w = a->x1 - a->x0, h = a->y1 - a->y0;        /* x1, y1 are exclusive */
	/* set the window x0..x1-1, y0..y1-1 on the panel, then send w*h pixels from px */
}
```

The pixels are packed rows of the area (row length = area width). Pick the pixel format so the flush can send the buffer as it is:

| Screen | `fmt` |
|---|---|
| SPI or 8080 panel (ILI9341, ST7789, ST7796S, GC9A01, ILI9488 in 16-bit, ST7735...) | `ZL_UI_FMT_RGB565_SWAP` |
| RGB panel or DMA2D / LTDC in little endian RGB565 | `ZL_UI_FMT_RGB565` |
| Linux framebuffer 32 bpp, ZeroLag OS, PC | `ZL_UI_FMT_XRGB8888` |

If your board has a ready driver, use it: `zl_ui_lcd_flush` (with `display.user = &lcd`) drives ILI9341, ST7789, ST7796S and GC9A01 through your `cmd` and `pixels` bus functions.

### With DMA (two buffers)

```c
static uint16_t buf_a[W * ROWS], buf_b[W * ROWS];
disp.buf = buf_a; disp.buf2 = buf_b;
disp.wait = wait_dma;          /* block until the DMA that reads this buffer is done */
```

`flush` starts the DMA and returns at once; zerolag-ui draws the next strip into the other buffer meanwhile and calls `wait` before it touches a buffer again. See `ports/stm32-hal/zl_ui_stm32.c`.

### Whole frames

Ports that show a finished frame (page flip, compositor) set `frame`: it is called once after the last flush of a refresh.

## 4. Input

```c
/* touch or mouse: call when the state changes, and while the finger moves */
zl_ui_pointer(x, y, down);

/* keys, buttons, encoder */
zl_ui_key(ZL_UI_KEY_NEXT);     /* encoder turn right */
zl_ui_key(ZL_UI_KEY_PREV);     /* encoder turn left */
zl_ui_key(ZL_UI_KEY_ENTER);    /* encoder press */
zl_ui_key('a');                /* printable key (Unicode) into the focused text area */
```

Both draw at once (render on input). Calling `zl_ui_pointer` with the same position and state again is cheap, so polling every loop is fine; the examples only call it while the finger is down and once when it goes up.

Touch drivers in `src/drivers/`: `zl_ui_xpt2046_read`, `zl_ui_ft6x06_read`, `zl_ui_gt911_read`, `zl_ui_cst816_read`. They return true while touched and give screen pixels after the calibration in `cal` (`zl_ui_touch_map`).

**Calibrate an XPT2046**: print the raw values (or set `cal.raw_x0 = 0, raw_x1 = 4095` and look where a tap lands) at the left, right, top and bottom edges, then put them in `raw_x0`, `raw_x1`, `raw_y0`, `raw_y1`. Use `swap_xy`, `flip_x`, `flip_y` if the axes are turned.

## 5. Clock

```c
zl_ui_tick(millis());          /* every 5 to 10 ms, or when your OS timer fires */
```

`zl_ui_tick` runs long press detection, timers and animations, then draws what changed. Pass a millisecond counter that only goes up (it may wrap after 49 days). Optionally `zl_ui_set_clock_us(fn)` gives a microsecond clock so `zl_ui_stats_get()->last_render_us` shows how long the last refresh took.

## 6. Theme for your screen

`zl_ui_init` picks a theme for the screen size. To change it:

```c
zl_ui_theme t;
zl_ui_theme_auto(&t, W, H, true);    /* dark */
t.primary = ZL_UI_RGB(0, 160, 120);
zl_ui_set_theme(&t);
```

## 7. GPU or 2D engine (optional)

If your chip has one, set `disp.gpu` before `zl_ui_init()`: `zl_ui_dma2d_gpu()` (STM32 with DMA2D), `zl_ui_ppa_gpu(bytes)` (ESP32-P4), or `zl_ui_gles2_gpu(g)` (OpenGL ES 2 on Linux / Raspberry Pi / ZeroLag OS). Anything the engine does not draw is drawn by the CPU, so a wrong or missing engine never leaves a hole. Details and the interface for your own engine: [gpu.md](gpu.md).

## 8. Other languages (optional)

Add the script fonts your product needs, once, after `zl_ui_init()`: `zl_ui_font_add(&zl_ui_font_deva_16);` (Hindi), `zl_ui_font_add(&zl_ui_font_arab_16);` (Urdu)... Each font is its own `.c` file, so the linker keeps only the fonts you add. Plan the flash: about 32 KB for the shaper, the script's rules once (20 to 60 KB, Nastaliq 400 KB) and 40 to 130 KB per size. Much less with a font made from your app's own text (`--text`, a Hindi screen set in about 15 KB, see [languages.md](languages.md#flash-size)). Put the fonts in flash, not RAM: they are `const`. Nothing in your port changes.

## Checklist when the screen stays black or looks wrong

| What you see | Look at |
|---|---|
| Nothing at all | backlight pin, reset pin, `zl_ui_lcd_init` called after reset, SPI mode 0, CS low while sending |
| Colors wrong (blue and red swapped) | `lcd.bgr` (try 0 or 1) |
| Colors inverted | `lcd.invert` (most ST7789 need 1, ILI9341 0) |
| Picture mirrored (text reads backwards) | `lcd.mirror = 1` |
| Dark, pale or wrong contrast (often GC9A01, some ST7796S) | your module's power / gamma table in `lcd.init_seq` (see [wiring](../tutorials/07-wiring.md#gc9a01-round-displays-128-240x240)) |
| Picture moved, garbage border | `lcd.x_off`, `lcd.y_off` (240x240 and 135x240 ST7789 panels) |
| Noise in blocks | wrong `fmt` (use `RGB565_SWAP` for SPI panels) or the buffer is reused before the DMA finished (add `wait`) |
| Touch lands in the wrong place | the calibration numbers, `swap_xy`, `flip_x`, `flip_y`, display `rotation` |
| `zl_ui_init` returns not 0, widgets missing | pool too small (`zl_ui_mem_get`) |
