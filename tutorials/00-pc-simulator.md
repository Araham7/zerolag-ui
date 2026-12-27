# 00: Your first app on the PC simulator

Start here even if you have a board: on the PC you see the result in seconds and you learn the API without wiring anything.

**You need:** Linux or macOS with `git`, `make` and a C compiler (`gcc` or `clang`). Windows: use WSL.

## Step 1: get the code and build

```sh
git clone https://github.com/Araham7/zerolag-ui
cd zerolag-ui
make test
```

`make test` builds the library into `build/libzerolag-ui.a`, the demos and the tests, and runs the tests. The last lines should say `test_core: 18 checks, 0 failed` and `lite-gallery: PASS`.

## Step 2: run the first app

```sh
./build/hello
```

It prints `slider 24, heater on, ...` and writes `hello.png`:

![hello.png](../screenshots/hello.png)

## Step 3: read the code

This is `demos/hello.c`. Every file in `demos/` is built by `make`, so you can copy it to `demos/myapp.c`, change it and run `make && ./build/myapp`.

```c
/* hello.c: the first zerolag-ui app from tutorials/00-pc-simulator.md.
 * Builds a small "Room" screen, taps the switch and moves the slider like a finger would,
 * and saves the screen as hello.png.   make && ./build/hello */
#include "zl_ui_sim.h"
#include <stdio.h>

static uint8_t pool[32 * 1024];               /* all widgets and texts live here */
static zl_ui_obj *temp_label;

static void on_slider(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_VALUE_CHANGED)
		zl_ui_label_set_textf(temp_label, "Set to %d" ZL_UI_SYM_DEGREE "C", (int)zl_ui_get_value(o));
}

static void on_switch(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_VALUE_CHANGED)
		zl_ui_toast_show(zl_ui_is_checked(o) ? "Heater on" : "Heater off", 1500);
}

int main(int argc, char **argv)
{
	const char *out = argc > 1 ? argv[1] : "hello.png";
	zl_ui_sim sim;                             /* a 240x320 RGB565 "screen" with a 20-row buffer */
	if (zl_ui_sim_open(&sim, 240, 320, ZL_UI_FMT_RGB565, 20, pool, sizeof pool)) return 1;

	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 12, 10);

	zl_ui_set_font(zl_ui_label_create(s, "Living room"), zl_ui_theme_get()->title);
	temp_label = zl_ui_label_create(s, "Set to 21" ZL_UI_SYM_DEGREE "C");

	zl_ui_obj *sl = zl_ui_slider_create(s, 10, 30, 21);
	zl_ui_set_cb(sl, on_slider, NULL);

	zl_ui_obj *row = zl_ui_obj_create(s);      /* a row: text on the left, switch on the right */
	zl_ui_set_size(row, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_set_layout(row, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_BETWEEN, ZL_UI_PLACE_CENTER, false);
	zl_ui_label_create(row, "Heater");
	zl_ui_obj *sw = zl_ui_switch_create(row);
	zl_ui_set_cb(sw, on_switch, NULL);

	zl_ui_gauge_create(s, 0, 40, 23, ZL_UI_SYM_DEGREE "C");
	zl_ui_sim_wait(50);                        /* first draw */

	/* act like a finger: tap the switch, drag the slider to the right */
	zl_ui_sim_tap((sw->a.x0 + sw->a.x1) / 2, (sw->a.y0 + sw->a.y1) / 2);
	int y = (sl->a.y0 + sl->a.y1) / 2;
	zl_ui_sim_drag(sl->a.x0 + 70, y, sl->a.x0 + 150, y, 8);
	zl_ui_sim_wait(400);                       /* let the switch animation finish */

	printf("slider %d, heater %s, %u flushes\n", (int)zl_ui_get_value(sl), zl_ui_is_checked(sw) ? "on" : "off", sim.flushes);
	zl_ui_sim_png(&sim, out);
	zl_ui_sim_close(&sim);
	return 0;
}
```

## What each part does

1. **`zl_ui_sim_open`** makes a 240x320 "screen" in memory with a 20-row draw buffer, the same as a real ESP32 port would use. On a board this line is your own display setup (tutorials 01 to 06).
2. **`zl_ui_screen()`** is the active screen. Giving it a column layout puts the children under each other; `STRETCH` makes them as wide as the screen.
3. **Widgets** are made with `zl_ui_*_create(parent, ...)`. They take memory from your `pool`, never from malloc.
4. **Callbacks** (`zl_ui_set_cb`) get every event of the widget; check `e->code`. `VALUE_CHANGED` comes when the user changes a slider, switch, arc, dropdown...
5. **A row inside the column**: a plain container (`zl_ui_obj_create`) with a row layout and `PLACE_BETWEEN` puts the text left and the switch right.
6. **`zl_ui_sim_tap` / `zl_ui_sim_drag`** send touch the same way a touch driver would call `zl_ui_pointer(x, y, down)`.
7. **`zl_ui_sim_wait(ms)`** moves time forward and calls `zl_ui_tick`, so animations and toasts run.

## Step 4: try more

- Dark theme: add after `zl_ui_sim_open`:
  ```c
  zl_ui_theme t; zl_ui_theme_auto(&t, 240, 320, true); zl_ui_set_theme(&t);
  ```
- Phone size: open the simulator with `480, 800, ZL_UI_FMT_XRGB8888`; the theme picks bigger padding and fonts.
- All widgets: `make screens` draws the gallery pages into `screenshots/`. Their code is `demos/gallery.c`, a good place to copy widget code from. Marquee, big number, scroll bar and alert banners are in `demos/notices.c`, a whole settings screen with a notification shade is in `demos/shell.c`, and a lock screen and a machine screen (tanks, alarms, log) are in `demos/panel.c`. `demos/drive.c` has a scope and a motor drive panel, with a pretend drive (`demos/sim_drive.h`) to try it without a motor.
- Icons: `tools/svg-icons.py app_icons 16,24 LuHouse MdWifi` makes [React icons](../docs/react-icons.md) (or your SVG files) ready for every widget.
- The list of every widget and its functions: [docs/widgets.md](../docs/widgets.md).
