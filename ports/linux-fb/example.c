/* example.c: Settings screen on a Linux framebuffer (Raspberry Pi with a DSI/SPI/HDMI screen).
 *   ZL_UI_INPUT=/dev/input/event0 ./zerolag-ui-fb */
#include "zl_ui_linux_fb.h"
#include <signal.h>
#include <stdio.h>

static uint8_t pool[256 * 1024];
static volatile int stop;
static void on_sig(int s) { (void)s; stop = 1; }

int main(void)
{
	zl_ui_linux_fb fb;
	if (zl_ui_linux_fb_open(&fb, NULL, NULL, pool, sizeof pool)) return 1;
	signal(SIGINT, on_sig); signal(SIGTERM, on_sig);
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 16, 12);
	zl_ui_set_font(zl_ui_label_create(s, "Raspberry Pi"), zl_ui_theme_get()->title);
	zl_ui_slider_create(s, 0, 100, 40);
	zl_ui_switch_create(s);
	zl_ui_gauge_create(s, 0, 100, 63, "%");
	zl_ui_linux_fb_run(&fb, &stop);
	zl_ui_linux_fb_close(&fb);
	return 0;
}
