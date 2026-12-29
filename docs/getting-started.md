# Getting started

zerolag-ui is plain C99. There is nothing to install: you add the `src/` folder to your project, give it a memory pool and one function that sends pixels to your screen, and create widgets.

```mermaid
flowchart LR
    A["1. Add zerolag-ui<br/>to your project"] --> B["2. Tell it about your screen<br/>zl_ui_display + flush()"]
    B --> C["3. Create widgets"]
    C --> D["4. Loop:<br/>touch + zl_ui_tick()"]
```

**No board yet?** Draw a screen in the browser with [zerolag-ui Studio](https://github.com/Araham7/zerolag-ui-studio): it shows the board's real pixels and exports a ready project for Arduino, ESP-IDF, STM32 or Linux. Or run the [PC simulator](../tutorials/00-pc-simulator.md).

## Pick your board

| You have | Edition | Guide |
|---|---|---|
| Only a PC | full | [PC simulator](../tutorials/00-pc-simulator.md) |
| ESP32, ESP32-S3 with ESP-IDF | full | [ESP32 with ESP-IDF](../tutorials/02-esp32-esp-idf.md) |
| ESP32, RP2040, SAMD, Due, Teensy with the Arduino IDE | full | [Arduino, 32-bit boards](../tutorials/03-arduino.md) |
| STM32 with CubeIDE | full | [STM32 with HAL](../tutorials/04-stm32-hal.md) |
| Raspberry Pi or another Linux board | full | [Linux framebuffer](../tutorials/05-raspberry-pi-linux.md) |
| ZeroLag OS phone | full | [ZeroLag OS app](../tutorials/06-zerolag-os.md) |
| Arduino Uno, Nano, Mega with an OLED | lite | [Uno, Nano, Mega](../tutorials/08-uno-nano-mega-lite.md) |
| Any other chip | full | [Any microcontroller](../tutorials/01-generic-mcu.md) |

## Add it to a project

**Arduino IDE.** Download the [ZIP of the repository](https://github.com/Araham7/zerolag-ui/archive/refs/heads/main.zip), then **Sketch → Include Library → Add .ZIP Library**. In the sketch: `#include <zerolag_ui.h>`. For an Uno, Nano or Mega copy the `lite` folder into your `libraries` folder as `zerolag-ui-lite` and use `#include <zl_lite.h>`.

**ESP-IDF.** Put the repository into your project as a component:

```sh
git clone https://github.com/Araham7/zerolag-ui components/zerolag-ui
```

**CMake.**

```cmake
include(FetchContent)
FetchContent_Declare(zerolag_ui GIT_REPOSITORY https://github.com/Araham7/zerolag-ui.git GIT_TAG main)
FetchContent_MakeAvailable(zerolag_ui)
target_link_libraries(my_app PRIVATE zerolag_ui)
```

For a product, replace `main` with one commit, so a later change can't surprise you.

**Any other build.** Compile `src/*.c`, `src/fonts/*.c` and, if you use them, `src/drivers/*.c`. Build with `-ffunction-sections -fdata-sections` and link with `-Wl,--gc-sections`: then only the widgets and fonts you use take flash.

## The whole program

```c
#include "zl_ui.h"

#define W 240
#define H 320

static uint16_t buf[W * 16];                   /* 16 rows of the screen */
static uint8_t pool[24 * 1024];                /* widgets and texts live here */
static zl_ui_display disp;
static zl_ui_obj *value;

extern void my_lcd_write(int x0, int y0, int x1, int y1, const void *px);
extern int my_touch_read(int *x, int *y);      /* 1 = finger on the glass */
extern uint32_t my_millis(void);

static void flush(zl_ui_display *d, const zl_ui_area *a, const void *px)
{
	(void)d;
	my_lcd_write(a->x0, a->y0, a->x1, a->y1, px);   /* x1, y1 are not included */
}

static void on_slider(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_VALUE_CHANGED)
		zl_ui_label_set_textf(value, "Speed %d %%", (int)zl_ui_get_value(o));
}

int main(void)
{
	disp.w = W; disp.h = H; disp.fmt = ZL_UI_FMT_RGB565_SWAP;   /* what SPI panels want */
	disp.buf = buf; disp.buf_px = W * 16; disp.flush = flush;
	zl_ui_init(&disp, pool, sizeof pool);
	zl_ui_use_theme(ZL_UI_THEME_DARK);

	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 12, 12);
	value = zl_ui_label_create(s, "Speed 40 %");
	zl_ui_set_cb(zl_ui_slider_create(s, 0, 100, 40), on_slider, NULL);

	bool was = false;
	for (;;) {
		int x = 0, y = 0;
		bool down = my_touch_read(&x, &y);
		if (down || was) zl_ui_pointer((zl_coord)x, (zl_coord)y, down);
		was = down;
		zl_ui_tick(my_millis());               /* timers, animations, drawing */
	}
}
```

The three `my_...` functions are yours. For ILI9341, ST7789, ST7796S and GC9A01 displays and XPT2046, FT6206, GT911 and CST816 touch chips, ready drivers are in `src/drivers/`; the board guides use them.

## How much memory?

| | Small screen (240x320) | Phone size (480x800) |
|---|---|---|
| Draw buffer | 7.5 KB (16 rows, 16-bit) | any number of rows |
| Pool for widgets and texts | 7 to 24 KB | 15 to 64 KB |
| Flash | from about 50 KB with two fonts | the same |

Ask how much of the pool is really used:

```c
#include "zl_ui.h"
#include <stdio.h>

void print_memory(void)
{
	zl_ui_mem_info m;
	zl_ui_mem_get(&m);
	printf("used %u, most ever %u, of %u bytes\n", (unsigned)m.used, (unsigned)m.max_used, (unsigned)m.total);
}
```

## Next

- [Layout and events](layout-and-events.md): place widgets and react to them
- [Recipes](recipes.md): short, complete answers to common tasks
- [All 93 widgets](widgets.md)
- [Hindi, Urdu, Bangla and other languages](languages.md)
