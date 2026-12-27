/* shell.c: app bar, bottom navigation, settings rows, quick settings tiles and the
 * notification shade, saved as PNG. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "shots.h"

static void settings(bool big)
{
	zl_ui_obj *s = shots_page(false);
	zl_ui_obj *bar = zl_ui_appbar_create(s, ZL_UI_SYM_ARROW_L, "Settings");
	zl_ui_appbar_action(bar, ZL_UI_SYM_STAR_O);
	zl_ui_appbar_action(bar, ZL_UI_SYM_MENU);
	zl_ui_obj *c = shots_box(s, ZL_UI_LAYOUT_COLUMN, true, true);
	zl_ui_obj *l = zl_ui_list_create(c);
	zl_ui_settings_row_switch(zl_ui_settings_row_create(l, ZL_UI_SYM_BOLT, "Fast mode", "Uses more power"), true);
	zl_ui_settings_row_switch(zl_ui_settings_row_create(l, ZL_UI_SYM_MUSIC, "Sounds", NULL), false);
	zl_ui_settings_row_value(zl_ui_settings_row_create(l, ZL_UI_SYM_SUN, "Display", big ? "Brightness, theme, text size" : NULL), "Auto");
	zl_ui_settings_row_value(zl_ui_settings_row_create(l, ZL_UI_SYM_SETTINGS, "System", big ? "Version 2.1" : NULL), NULL);
	if (big) {
		zl_ui_obj *r = zl_ui_settings_row_create(l, ZL_UI_SYM_EDIT, "Units", NULL);
		zl_ui_dropdown_create(r, "Metric\nImperial", 0);
		zl_ui_obj *g = shots_box(c, ZL_UI_LAYOUT_ROW, false, false);
		zl_ui_tile_set_detail(zl_ui_tile_create(g, ZL_UI_SYM_CLOUD, "Wi-Fi", true), "ZeroLag-Home");
		zl_ui_tile_create(g, ZL_UI_SYM_SUN, "Torch", false);
	}
	zl_ui_obj *n = zl_ui_bottomnav_create(s);
	zl_ui_bottomnav_add(n, ZL_UI_SYM_HOME, "Home");
	zl_ui_bottomnav_add(n, ZL_UI_SYM_STAR, "Saved");
	zl_ui_bottomnav_add(n, ZL_UI_SYM_HEART, "Health");
	zl_ui_bottomnav_add(n, ZL_UI_SYM_SETTINGS, "Settings");
	zl_ui_set_value(n, 3, false);
	zl_ui_bottomnav_badge(n, 1, 4);
	zl_ui_bottomnav_badge(n, 2, -1);
}

static void shade(bool big)
{
	settings(big);
	zl_ui_obj *sh = zl_ui_shade_create(), *t = zl_ui_shade_tiles(sh);
	static const char *const ic[] = { ZL_UI_SYM_CLOUD, ZL_UI_SYM_BOLT, ZL_UI_SYM_SUN, ZL_UI_SYM_MUSIC };
	static const char *const nm[] = { "Wi-Fi", "Saver", "Torch", "Silent" };
	for (int i = 0; i < 4; i++) {
		zl_ui_obj *q = zl_ui_tile_create(t, ic[i], nm[i], i == 0 || i == 3);
		zl_ui_set_size(q, ZL_UI_PCT(45), ZL_UI_CONTENT);
		zl_ui_set_grow(q, 1);
		if (big) zl_ui_tile_set_detail(q, i == 0 ? "ZeroLag-Home" : i == 3 ? "On" : "Off");
	}
	zl_ui_shade_notify(sh, ZL_UI_SYM_CLOUD, "Update ready", "Version 2.1 can be installed now.", "9:02");
	zl_ui_shade_notify(sh, ZL_UI_SYM_WARNING, "Filter 90% full", "Change it this week, then reset the counter in Settings.", "11:40");
	if (big) zl_ui_shade_notify(sh, ZL_UI_SYM_HEART, "Good morning", NULL, "7:00");
	zl_ui_shade_open(sh, true);
}

int main(int argc, char **argv)
{
	const char *out = argc > 1 ? argv[1] : "screenshots";
	return shots_sizes(out, "13-app-shell", settings) || shots_sizes(out, "14-shade", shade) || shots_themes(out, "shell", 240, 260, settings);
}
