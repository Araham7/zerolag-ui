/* example.c: a zerolag-ui Settings screen as a ZeroLag OS app. */
#include "zl_ui_zerolag.h"
#include <stdio.h>

static uint8_t pool[128 * 1024];

int main(void)
{
	zl_ui_zerolag z;
	if (zl_ui_zerolag_open(&z, 480, 800, pool, sizeof pool)) { fprintf(stderr, "zerolag-ui: no compositor\n"); return 1; }
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 16, 12);
	zl_ui_set_font(zl_ui_label_create(s, "Settings"), zl_ui_theme_get()->title);
	zl_ui_slider_create(s, 0, 100, 50);
	zl_ui_switch_create(s);
	zl_ui_button_create(s, "Tap me");
	zl_ui_zerolag_run(&z);
	printf("zerolag-ui: commits %u\n", z.commits);
	zl_ui_zerolag_close(&z);
	return 0;
}
