/* more.c: turned pictures, text on a circle, dashes, new charts, table cells, calendar marks,
 * selection, saved as PNG. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "shots.h"
static uint32_t arrow[48 * 48];
static zl_ui_image_dsc pic = { 48, 48, ZL_UI_IMG_ARGB8888, arrow };
static zl_ui_obj *row(zl_ui_obj *p, int h)
{
	zl_ui_obj *r = zl_ui_obj_create(p);
	zl_ui_set_size(r, ZL_UI_FILL, (zl_coord)h);
	zl_ui_set_layout(r, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_BETWEEN, ZL_UI_PLACE_CENTER, false);
	return r;
}
static void page(bool big)
{
	const zl_ui_theme *t = zl_ui_theme_get();
	for (int y = 0; y < 48; y++) for (int x = 0; x < 48; x++) {                /* an arrow up */
		int ax = x < 24 ? 23 - x : x - 24;
		bool in = (y >= 4 && y < 24 && ax <= y - 4) || (y >= 24 && y < 44 && ax < 8);
		arrow[y * 48 + x] = in ? 0xff000000u | (uint32_t)(255 - y * 3) << 16 | (uint32_t)(80 + y * 3) << 8 | 40 : 0;
	}
	zl_ui_obj *s = shots_page(false), *r, *o;
	zl_ui_appbar_create(s, NULL, "More");
	zl_ui_obj *c = shots_box(s, ZL_UI_LAYOUT_COLUMN, true, true);
	r = row(c, big ? 100 : 50);
	for (int i = 0; i < 4; i++) { o = zl_ui_image_create(r, &pic); zl_ui_set_size(o, big ? 90 : 48, big ? 90 : 48); zl_ui_image_set_angle(o, i * 450); zl_ui_image_set_zoom(o, big ? 256 + i * 64 : 128 + i * 32); }
	r = row(c, big ? 170 : 86);
	zl_ui_obj *ring = zl_ui_obj_create(r); zl_ui_set_size(ring, big ? 170 : 86, big ? 170 : 86);
	o = zl_ui_arctext_create(ring, big ? "ZEROLAG UI" : "ZEROLAG", 270, false); zl_ui_set_size(o, ZL_UI_FILL, ZL_UI_FILL);
	o = zl_ui_arctext_create(ring, "watch", 90, true); zl_ui_set_size(o, ZL_UI_FILL, ZL_UI_FILL); zl_ui_set_text_color(o, t->primary);
	static const uint8_t K[] = { ZL_UI_CHART_CURVE, ZL_UI_CHART_STACKED, ZL_UI_CHART_SCATTER };
	for (int k = 0; k < (big ? 2 : 1); k++) {
		o = zl_ui_chart_create(r, K[k], 7); zl_ui_set_size(o, big ? 130 : 130, big ? 150 : 80);
		for (int q = 0; q < 2; q++) { int id = zl_ui_chart_series(o, q ? t->success : ZL_UI_COLOR_PRIMARY); for (int i = 0; i < 7; i++) zl_ui_chart_set(o, id, i, (int16_t)((k ? 15 : 25) + (i * 37 + q * 23) % (k ? 35 : 60))); }
	}
	static zl_coord xy[] = { 0, 0, 200, 0 };
	xy[2] = big ? 440 : 210; o = zl_ui_line_create(c, xy, 2, 3); zl_ui_line_set_dash(o, 12, 8);
	o = zl_ui_table_create(c, big ? 4 : 3, 3); zl_ui_table_set(o, 0, 0, "Pump"); zl_ui_table_set(o, 0, 1, "Bar"); zl_ui_table_set(o, 0, 2, "rpm"); zl_ui_table_set(o, 1, 0, "Pump 1 is off for service"); zl_ui_table_merge(o, 1, 0, 3); zl_ui_table_cell_color(o, 1, 0, t->warning, 0x101010);
	zl_ui_table_set(o, 2, 0, "Pump 2"); zl_ui_table_set(o, 2, 1, "4.2"); zl_ui_table_set(o, 2, 2, "1450"); zl_ui_table_col_width(o, 0, 2); if (big) { zl_ui_table_set(o, 3, 0, "Pump 3"); zl_ui_table_set(o, 3, 1, "9.8"); zl_ui_table_cell_color(o, 3, 1, t->danger, 0xffffff); zl_ui_table_set(o, 3, 2, "2900"); }
	if (big) {
		o = zl_ui_textarea_create(c, "", true); zl_ui_textarea_set_text(o, "Hold a word to select it"); zl_ui_textarea_select(o, 7, 11);
		zl_ui_obj *cal = zl_ui_calendar_create(c, 2026, 12, 28); zl_ui_set_size(cal, ZL_UI_FILL, 0); zl_ui_set_grow(cal, 1);
		zl_ui_calendar_mark(cal, 0, 12, 25, t->danger); zl_ui_calendar_mark(cal, 2026, 12, 25, t->primary); zl_ui_calendar_mark(cal, 2026, 12, 31, t->success);
	}
}
int main(int argc, char **argv) { return shots_sizes(argc > 1 ? argv[1] : "screenshots", "21-more", page); }
