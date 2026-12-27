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
