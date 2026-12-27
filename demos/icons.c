/* icons.c: the icon set, every icon and in use (app bar, tiles, rows, navigation), as PNG.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "shots.h"

static void all(bool big)
{
	static const char *const icon[] = {
#define X(text, name, group) text,
		ZL_UI_ICON_LIST(X)
#undef X
	};
	const zl_ui_theme *t = zl_ui_theme_get();
	zl_ui_obj *s = shots_page(false);
	zl_ui_obj *b = shots_box(s, ZL_UI_LAYOUT_ROW, true, false);
	zl_ui_set_pad(b, big ? 12 : 4, big ? 14 : 2);
	for (int i = 0; i < ZL_UI_ICON_COUNT; i++) zl_ui_icon_create(b, icon[i], big ? t->large : t->small);
}

static void use(bool big)
{
	zl_ui_obj *s = shots_page(false);
	zl_ui_obj *bar = zl_ui_appbar_create(s, ZL_UI_ICON_MENU, "Farm");
	if (big) zl_ui_appbar_action(bar, ZL_UI_ICON_SEARCH);
	zl_ui_appbar_action(bar, ZL_UI_ICON_BELL);
	zl_ui_obj *b = shots_box(s, ZL_UI_LAYOUT_COLUMN, true, true);
	zl_ui_obj *g = shots_box(b, ZL_UI_LAYOUT_ROW, false, false);
	zl_ui_set_pad(g, 0, zl_ui_theme_get()->gap);
	static const struct { const char *icon, *text, *detail; bool on; } tile[] = {
		{ ZL_UI_ICON_PUMP, "Pump", "72%", true }, { ZL_UI_ICON_FAN, "Fan", "Off", false },
		{ ZL_UI_ICON_BULB, "Light", "On", true }, { ZL_UI_ICON_VALVE, "Valve", "Shut", false } };
	for (int i = 0; i < (big ? 4 : 2); i++) {
		zl_ui_obj *o = zl_ui_tile_create(g, tile[i].icon, tile[i].text, tile[i].on);
		zl_ui_tile_set_detail(o, tile[i].detail);
		zl_ui_set_size(o, big ? 223 : 111, ZL_UI_CONTENT);
	}
	zl_ui_obj *l = zl_ui_list_create(b);
	zl_ui_set_size(l, ZL_UI_FILL, 0);
	zl_ui_set_grow(l, 1);
	zl_ui_settings_row_switch(zl_ui_settings_row_create(l, ZL_UI_ICON_WIFI, "Wi-Fi", "Farm-2G"), true);
	zl_ui_settings_row_value(zl_ui_settings_row_create(l, ZL_UI_ICON_TANK, "Water tank", "Main, 500 l"), "64%");
	if (big) {
		zl_ui_settings_row_value(zl_ui_settings_row_create(l, ZL_UI_ICON_THERMOMETER, "Temperature", "Greenhouse"), "27 " ZL_UI_SYM_DEGREE "C");
		zl_ui_settings_row_value(zl_ui_settings_row_create(l, ZL_UI_ICON_SPROUT, "Soil", "Bed 3 is dry"), "31%");
		zl_ui_button_create(b, ZL_UI_ICON_DOWNLOAD " Save report");
	}
	zl_ui_obj *n = zl_ui_bottomnav_create(s);
	zl_ui_bottomnav_add(n, ZL_UI_ICON_HOME, "Home");
	zl_ui_bottomnav_add(n, ZL_UI_ICON_CHART_LINE, "Charts");
	zl_ui_bottomnav_add(n, ZL_UI_ICON_RAIN, "Weather");
	zl_ui_bottomnav_add(n, ZL_UI_ICON_GEAR, "Setup");
}

int main(int argc, char **argv)
{
	const char *out = argc > 1 ? argv[1] : ".";
	zl_ui_icons_add(&zl_ui_icons_24);
	zl_ui_icons_add(&zl_ui_icons_16);
	return shots_sizes(out, "icons", all) || shots_sizes(out, "icons-in-use", use) || shots_themes(out, "icons", 240, 240, use);
}
