/* gallery: every widget on screens, saved as PNG (phone and small MCU sizes). */
#include "zl_ui_sim.h"
#include <stdio.h>
#include <stdlib.h>

static uint8_t pool[512 * 1024];

static zl_ui_obj *page(const char *title)
{
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj_clean(s);
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, zl_ui_theme_get()->pad, zl_ui_theme_get()->gap);
	zl_ui_obj *t = zl_ui_label_create(s, title);
	zl_ui_set_font(t, zl_ui_theme_get()->title);
	return s;
}

static zl_ui_obj *row(zl_ui_obj *p)
{
	zl_ui_obj *r = zl_ui_obj_create(p);
	zl_ui_set_size(r, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_set_layout(r, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_START, ZL_UI_PLACE_CENTER, true);
	return r;
}

static void basic(void)
{
	zl_ui_obj *s = page("Basic widgets");
	zl_ui_obj *r = row(s);
	zl_ui_button_create(r, "Filled");
	zl_ui_button_set_kind(zl_ui_button_create(r, "Outline"), ZL_UI_BTN_OUTLINE);
	zl_ui_button_set_kind(zl_ui_button_create(r, "Text"), ZL_UI_BTN_TEXT);
	zl_ui_button_set_kind(zl_ui_button_create(r, "Delete"), ZL_UI_BTN_DANGER);
	zl_ui_button_set_kind(zl_ui_button_create(r, ZL_UI_SYM_PLUS), ZL_UI_BTN_ROUND);
	r = row(s);
	zl_ui_set_checked(zl_ui_checkbox_create(r, "Checkbox"), true);
	zl_ui_checkbox_create(r, "Off");
	r = row(s);
	zl_ui_set_checked(zl_ui_radio_create(r, "Radio A"), true);
	zl_ui_radio_create(r, "Radio B");
	r = row(s);
	zl_ui_set_checked(zl_ui_switch_create(r), true);
	zl_ui_switch_create(r);
	zl_ui_led_create(r, 0x22cc55);
	zl_ui_led_set(zl_ui_led_create(r, 0xff3333), 60);
	zl_ui_led_create(r, 0xffaa00);
	zl_ui_avatar_create(r, "AA", 0x7c4dff);
	zl_ui_badge_create(r, 7);
	zl_ui_divider_create(s, false);
	r = row(s);
	zl_ui_chip_create(r, "ESP32", false);
	zl_ui_chip_create(r, "ZeroLag", true);
	zl_ui_icon_create(r, ZL_UI_SYM_SETTINGS " " ZL_UI_SYM_HOME " " ZL_UI_SYM_STAR " " ZL_UI_SYM_BOLT " " ZL_UI_SYM_MUSIC, zl_ui_theme_get()->large);
	zl_ui_obj *c = zl_ui_card_create(s);
	zl_ui_set_size(c, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_label_create(c, "Card");
	zl_ui_obj *l = zl_ui_label_create(c, "A card holds other widgets. Long text wraps by words to the next line, adapted to the screen width.");
	zl_ui_set_size(l, ZL_UI_FILL, ZL_UI_CONTENT);
	static const zl_coord pts[] = { 0, 30, 30, 5, 60, 25, 90, 0, 120, 20 };
	zl_ui_line_create(c, pts, 5, 3);
}

static void values(void)
{
	zl_ui_obj *s = page("Values");
	zl_ui_slider_create(s, 0, 100, 60);
	zl_ui_range_create(s, 0, 100, 20, 75);
	zl_ui_bar_create(s, 0, 100, 40);
	zl_ui_obj *r = row(s);
	zl_ui_obj *a = zl_ui_arc_create(r, 0, 100, 70);
	zl_ui_knob_create(r, 0, 11, 7);
	zl_ui_progress_ring_create(r, 64);
	zl_ui_colorpicker_create(r, 200);
	zl_ui_joystick_create(r);
	(void)a;
	r = row(s);
	zl_ui_spinbox_create(r, 0, 99, 21, 1);
	zl_ui_rating_create(r, 5, 4);
	zl_ui_spinner_create(r);
	zl_ui_level_create(r, 12, 70);
	zl_ui_segmented_create(s, "Day\nWeek\nMonth");
	zl_ui_stepper_create(s, 4, 2);
}

static void text_page(void)
{
	zl_ui_obj *s = page("Text input");
	zl_ui_obj *t = zl_ui_textarea_create(s, "Wi-Fi name", true);
	zl_ui_textarea_set_text(t, "ZeroLag-Home");
	zl_ui_obj *p = zl_ui_textarea_create(s, "Password", true);
	zl_ui_textarea_set_text(p, "secret12");
	zl_ui_textarea_set_password(p, true);
	zl_ui_obj *m = zl_ui_textarea_create(s, "Notes", false);
	zl_ui_textarea_set_text(m, "Multi line text area. It wraps words and keeps the cursor in view.");
	zl_ui_focus(m);
	zl_ui_obj *b = zl_ui_buttons_create(s, "1\n2\n3\n\n4\n5\n6\n\n\x02" "OK\nC");
	(void)b;
	zl_ui_keyboard_create(s, m);
}

static void list_page(void)
{
	zl_ui_obj *s = page("Lists and pickers");
	zl_ui_obj *l = zl_ui_list_create(s);
	zl_ui_list_section(l, "CONNECTIONS");
	zl_ui_list_add(l, ZL_UI_SYM_BOLT, "Wi-Fi", "ZeroLag-Home");
	zl_ui_list_add(l, ZL_UI_SYM_MUSIC, "Bluetooth", "On");
	zl_ui_list_section(l, "DEVICE");
	zl_ui_list_add(l, ZL_UI_SYM_SUN, "Display", ZL_UI_SYM_RIGHT);
	zl_ui_list_add(l, ZL_UI_SYM_SETTINGS, "System", ZL_UI_SYM_RIGHT);
	zl_ui_obj *r = row(s);
	zl_ui_dropdown_create(r, "Hindi\nEnglish\nBangla", 0);
	zl_ui_roller_create(r, "08\n09\n10\n11\n12", 2, 3);
	zl_ui_roller_create(r, "00\n15\n30\n45", 1, 3);
	zl_ui_obj *a = zl_ui_accordion_create(s, "Advanced", true);
	zl_ui_label_create(zl_ui_accordion_content(a), "Hidden settings live here.");
	zl_ui_accordion_create(s, "About", false);
}

static void tabs_page(void)
{
	zl_ui_obj *s = page("Tabs and tiles");
	zl_ui_obj *sb = zl_ui_statusbar_create(s);
	zl_ui_statusbar_set(sb, "12:45", 3, 72);
	zl_ui_obj *tv = zl_ui_tabview_create(s);
	zl_ui_set_size(tv, ZL_UI_FILL, ZL_UI_PCT(60));
	zl_ui_obj *t1 = zl_ui_tabview_add(tv, "Home");
	zl_ui_tabview_add(tv, "Music");
	zl_ui_tabview_add(tv, "Settings");
	zl_ui_label_create(t1, "Swipe left or tap a tab.");
	zl_ui_slider_create(t1, 0, 100, 30);
	zl_ui_set_checked(zl_ui_checkbox_create(t1, "Auto update"), true);
	zl_ui_dots_create(s, 3, 0);
}

static void win_page(void)
{
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj_clean(s);
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 0, 0);
	zl_ui_obj *m = zl_ui_menu_create(s, "Settings");
	zl_ui_set_size(m, ZL_UI_FILL, ZL_UI_PCT(50));
	zl_ui_obj *root = zl_ui_menu_root(m);
	zl_ui_obj *disp = zl_ui_menu_page(m, "Display");
	zl_ui_menu_link(root, ZL_UI_SYM_SUN, "Display", disp);
	zl_ui_menu_link(root, ZL_UI_SYM_BOLT, "Battery", NULL);
	zl_ui_menu_link(root, ZL_UI_SYM_HOME, "Home screen", NULL);
	zl_ui_menu_link(disp, NULL, "Brightness", NULL);
	zl_ui_obj *w = zl_ui_window_create(s, "Window", true);
	zl_ui_set_size(w, ZL_UI_FILL, ZL_UI_PCT(45));
	zl_ui_label_create(zl_ui_window_content(w), "A window has a title bar and a scrolling body.");
	zl_ui_button_create(zl_ui_window_content(w), "Save");
}

static void overlay_page(void)
{
	zl_ui_obj *s = page("Popups");
	zl_ui_obj *b = zl_ui_button_create(s, "Hold for help");
	zl_ui_dropdown_create(s, "Low\nMedium\nHigh", 1);
	zl_ui_tooltip_create(b, "Tooltip above the button");
	zl_ui_msgbox_create("Delete file?", "This can't be undone.", "Cancel\nDelete");
	zl_ui_toast_show("Saved " ZL_UI_SYM_OK, 3000);
}

static uint8_t heat[48];
static void chart_page(void)
{
	zl_ui_obj *s = page("Charts");
	zl_ui_obj *c = zl_ui_chart_create(s, ZL_UI_CHART_AREA, 16);
	int a = zl_ui_chart_series(c, ZL_UI_COLOR_PRIMARY), b2 = zl_ui_chart_series(c, 0xf2662d);
	for (int i = 0; i < 16; i++) { zl_ui_chart_set(c, a, i, (int16_t)(50 + 30 * ((i * 37) % 11) / 11 - i)); zl_ui_chart_set(c, b2, i, (int16_t)(20 + (i * 53) % 40)); }
	zl_ui_obj *r = row(s);
	zl_ui_obj *bar = zl_ui_chart_create(r, ZL_UI_CHART_BAR, 7);
	zl_ui_set_size(bar, ZL_UI_PCT(55), 110);
	int k = zl_ui_chart_series(bar, 0x22a35a);
	for (int i = 0; i < 7; i++) zl_ui_chart_set(bar, k, i, (int16_t)(30 + (i * 29) % 70));
	zl_ui_obj *p = zl_ui_pie_create(r, true);
	zl_ui_set_size(p, 110, 110);
	zl_ui_pie_add(p, 45, 0x2f6fe4); zl_ui_pie_add(p, 25, 0xf2662d); zl_ui_pie_add(p, 30, 0x22a35a);
	zl_ui_obj *p2 = zl_ui_pie_create(r, false);
	zl_ui_set_size(p2, 80, 80);
	zl_ui_pie_add(p2, 60, 0x7c4dff); zl_ui_pie_add(p2, 40, 0xf5b301);
	zl_ui_obj *sp = zl_ui_sparkline_create(s, 24);
	for (int i = 0; i < 24; i++) zl_ui_chart_push(sp, 0, (int16_t)(40 + (i * 17) % 35));
	for (int i = 0; i < 48; i++) heat[i] = (uint8_t)((i * 41 + (i / 8) * 30) % 256);
	zl_ui_heatmap_create(s, 8, 6, heat);
}

static void gauge_page(void)
{
	zl_ui_obj *s = page("Gauges");
	zl_ui_obj *r = row(s);
	zl_ui_gauge_create(r, 0, 120, 72, "km/h");
	zl_ui_clock_create(r, 10, 9, 36);
	zl_ui_compass_create(r, 35);
	r = row(s);
	zl_ui_thermometer_create(r, -10, 50, 31);
	zl_ui_scale_create(r, 0, 100, 4, 5, true);
	zl_ui_obj *c = zl_ui_obj_create(r);
	zl_ui_set_layout(c, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_START, false);
	zl_ui_segment_display_create(c, "12:45", 0);
	zl_ui_obj *g = zl_ui_segment_display_create(c, "-3.14", 0);
	zl_ui_set_accent(g, 0x22dd66);
	zl_ui_obj *ic = zl_ui_obj_create(c);
	zl_ui_set_layout(ic, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_START, ZL_UI_PLACE_CENTER, false);
	zl_ui_battery_create(ic, 80, false); zl_ui_battery_create(ic, 12, true); zl_ui_signal_create(ic, 3);
	zl_ui_scale_create(s, 0, 50, 5, 2, false);
}

static void table_page(void)
{
	zl_ui_obj *s = page("Table and calendar");
	zl_ui_obj *t = zl_ui_table_create(s, 4, 3);
	const char *v[4][3] = { { "Sensor", "Value", "Unit" }, { "Temperature", "31.4", "C" }, { "Humidity", "62", "%" }, { "Pressure", "1008", "hPa" } };
	for (int r = 0; r < 4; r++) for (int c = 0; c < 3; c++) zl_ui_table_set(t, r, c, v[r][c]);
	zl_ui_calendar_create(s, 2026, 12, 27);
}

static void dark_page(void)
{
	zl_ui_theme th; zl_ui_theme_auto(&th, zl_ui_display_get()->w, zl_ui_display_get()->h, true);
	zl_ui_set_theme(&th);
	basic();
}

int main(int argc, char **argv)
{
	const char *out = argc > 1 ? argv[1] : "screenshots";
	struct { int w, h, fmt, rows; const char *tag; } sizes[] = {
		{ 480, 800, ZL_UI_FMT_XRGB8888, 40, "phone" }, { 240, 320, ZL_UI_FMT_RGB565, 20, "esp32" } };
	for (int k = 0; k < 2; k++) {
		zl_ui_sim sim;
		if (zl_ui_sim_open(&sim, sizes[k].w, sizes[k].h, sizes[k].fmt, sizes[k].rows, pool, sizeof pool)) return 1;
		char p[256];
		basic(); zl_ui_sim_wait(400);
		snprintf(p, sizeof p, "%s/%s-01-basic.png", out, sizes[k].tag); zl_ui_sim_png(&sim, p);
		values(); zl_ui_sim_wait(400);
		snprintf(p, sizeof p, "%s/%s-02-values.png", out, sizes[k].tag); zl_ui_sim_png(&sim, p);
		static void (*const pg[])(void) = { text_page, list_page, tabs_page, win_page, overlay_page, chart_page, gauge_page, table_page, dark_page };
		static const char *nm[] = { "03-text", "04-lists", "05-tabs", "06-menu-window", "07-popups", "08-charts", "09-gauges", "10-table-calendar", "11-dark-theme" };
		for (int i = 0; i < 9; i++) {
			zl_ui_obj_clean(zl_ui_top_layer());
			pg[i](); zl_ui_sim_wait(400);
			snprintf(p, sizeof p, "%s/%s-%s.png", out, sizes[k].tag, nm[i]); zl_ui_sim_png(&sim, p);
		}
		zl_ui_mem_info m; zl_ui_mem_get(&m);
		printf("%s: %dx%d, pool used %zu (max %zu), last render %u us\n", sizes[k].tag, sizes[k].w, sizes[k].h, m.used, m.max_used, zl_ui_stats_get()->last_render_us);
		zl_ui_sim_close(&sim);
	}
	return 0;
}
