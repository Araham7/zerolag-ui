/* svg_icons.c: icons made from SVG files by tools/svg-icons.py, used in ready widgets and as
 * color pictures; saved as PNG. The drawings are our own (demos/svg). A React icon goes the
 * same way, by its name. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "shots.h"
#include "svg/own_icons.c"
#include "svg/own_color.c"

static void page(bool big)
{
	zl_ui_obj *s = shots_page(false);
	zl_ui_appbar_action(zl_ui_appbar_create(s, ZL_UI_SYM_ARROW_L, "Greenhouse"), OWN_ICONS_SIGNAL);
	zl_ui_obj *c = shots_box(s, ZL_UI_LAYOUT_COLUMN, true, true);
	if (big) {
		zl_ui_obj *r = shots_box(c, ZL_UI_LAYOUT_ROW, false, false);
		zl_ui_image_create(r, &own_color_weather_48);
		zl_ui_image_create(r, &own_color_sprout_48);
		zl_ui_label_create(r, "24" ZL_UI_SYM_DEGREE "C outside\n" OWN_ICONS_DROP " 61%   " OWN_ICONS_THERMO " 27" ZL_UI_SYM_DEGREE "C");
	}
	zl_ui_obj *l = zl_ui_list_create(c);
	zl_ui_settings_row_switch(zl_ui_settings_row_create(l, OWN_ICONS_FAN, "Fan", big ? "Starts at 28 degrees" : NULL), true);
	zl_ui_settings_row_switch(zl_ui_settings_row_create(l, OWN_ICONS_VALVE, "Water valve", big ? "Closed" : NULL), false);
	zl_ui_settings_row_value(zl_ui_settings_row_create(l, OWN_ICONS_TANK, "Tank", big ? "Filled this morning" : NULL), "55%");
	if (big) zl_ui_settings_row_value(zl_ui_settings_row_create(l, OWN_ICONS_BATTERY, "Battery", NULL), "60%");
	zl_ui_obj *g = shots_box(c, ZL_UI_LAYOUT_ROW, false, false);
	zl_ui_tile_create(g, OWN_ICONS_LAMP, "Lamps", true);
	if (big) zl_ui_tile_create(g, OWN_ICONS_DROP, "Mist", false);
	if (big) {                                             /* the same icon in the 3 sizes of the set */
		g = shots_box(c, ZL_UI_LAYOUT_ROW, false, false);
		zl_ui_icon_create(g, OWN_ICONS_THERMO, &own_icons_16);
		zl_ui_icon_create(g, OWN_ICONS_THERMO, &own_icons_24);
		zl_ui_icon_create(g, OWN_ICONS_THERMO, &own_icons_32);
		zl_ui_button_create(g, OWN_ICONS_FAN "  Air now");
	}
	zl_ui_obj *n = zl_ui_bottomnav_create(s);
	zl_ui_bottomnav_add(n, OWN_ICONS_THERMO, "Climate");
	zl_ui_bottomnav_add(n, OWN_ICONS_DROP, "Water");
	zl_ui_bottomnav_add(n, OWN_ICONS_LAMP, "Light");
}

int main(int argc, char **argv)
{
	const char *out = argc > 1 ? argv[1] : "screenshots";
	zl_ui_icons_add(&own_icons_16);
	zl_ui_icons_add(&own_icons_24);
	zl_ui_icons_add(&own_icons_32);
	return shots_sizes(out, "svg-icons", page) || shots_themes(out, "svg-icons", 240, 260, page);
}
