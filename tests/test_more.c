/* test_more.c: turned pictures, picture button, text on a circle, dashes, new charts, table
 * cells, calendar marks, text selection. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"
static zl_ui_sim sim;
static uint32_t px(int x, int y) { return sim.fb[y * sim.disp.w + x] & 0xffffff; }
static int near_(uint32_t a, uint32_t b) { for (int i = 0; i < 24; i += 8) { int v = (int)(a >> i & 255) - (int)(b >> i & 255); if (v > 8 || v < -8) return 0; } return 1; }
static int ink(int x0, int y0, int x1, int y1) { uint32_t bg = px(398, 298); int n = 0; for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) n += px(x, y) != bg; return n; }
static int count(uint32_t c, int x0, int y0, int x1, int y1) { int n = 0; for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) n += px(x, y) == c; return n; }
static uint32_t pic[20 * 20], pic2[20 * 20];

int main(void)
{
	zl_ui_mem_info m0, m1;
	zl_ui_sim_open(&sim, 400, 300, ZL_UI_FMT_XRGB8888, 20, pool, sizeof pool);
	zl_ui_use_theme(ZL_UI_THEME_LIGHT); zl_ui_sim_wait(50); zl_ui_mem_get(&m0);
	uint32_t bg = px(5, 5);
	for (int i = 0; i < 400; i++) { pic[i] = i % 20 < 10 ? 0xffff0000 : 0xff0000ff; pic2[i] = 0xff00ff00; }
	zl_ui_image_dsc im = { 20, 20, ZL_UI_IMG_ARGB8888, pic }, im2 = { 20, 20, ZL_UI_IMG_ARGB8888, pic2 };

	zl_ui_obj *o = zl_ui_image_create(NULL, &im); zl_ui_set_pos(o, 100, 100); zl_ui_set_size(o, 80, 80); zl_ui_sim_wait(20);
	CHECK(near_(px(135, 140), 0xff0000) && near_(px(145, 140), 0x0000ff), "straight");
	zl_ui_image_set_angle(o, 900); zl_ui_sim_wait(20); CHECK(near_(px(140, 134), 0xff0000) && near_(px(140, 146), 0x0000ff) && px(128, 140) == bg, "90 degrees %06x %06x", (unsigned)px(140, 134), (unsigned)px(140, 146));
	zl_ui_image_set_angle(o, 1800); zl_ui_sim_wait(20); CHECK(near_(px(134, 140), 0x0000ff) && near_(px(146, 140), 0xff0000), "180 degrees %06x %06x", (unsigned)px(134, 140), (unsigned)px(146, 140));
	zl_ui_image_set_angle(o, 0); zl_ui_image_set_zoom(o, 768); zl_ui_sim_wait(20); CHECK(near_(px(114, 140), 0xff0000) && near_(px(166, 140), 0x0000ff) && px(105, 140) == bg, "3 times");
	zl_ui_image_set_zoom(o, 0); zl_ui_sim_wait(20); CHECK(near_(px(103, 140), 0xff0000) && near_(px(176, 176), 0x0000ff) && px(98, 140) == bg, "fit %06x %06x %06x", (unsigned)px(103, 140), (unsigned)px(176, 176), (unsigned)px(98, 140));
	zl_ui_image_set_angle(o, 450); zl_ui_sim_wait(20); CHECK(px(98, 140) == bg && px(182, 140) == bg && same_as_full(&sim), "cut at the widget");
	zl_ui_obj_del(o);

	o = zl_ui_imgbutton_create(NULL, &im, NULL, &im2); zl_ui_set_pos(o, 50, 50); zl_ui_set_cb(o, on_ev, NULL); zl_ui_sim_wait(20);
	CHECK(o->a.x1 - o->a.x0 == 20 && near_(px(52, 60), 0xff0000), "picture button"); zl_ui_sim_tap(60, 60); zl_ui_sim_wait(20); CHECK(near_(px(52, 60), 0x00ff00) && zl_ui_is_checked(o), "stays on"); zl_ui_obj_del(o);

	o = zl_ui_arctext_create(NULL, "MMMMMM", 270, false); zl_ui_set_pos(o, 100, 50); zl_ui_set_size(o, 200, 200); zl_ui_set_text_color(o, 0xff00ff); zl_ui_sim_wait(20);
	CHECK(ink(150, 50, 250, 80) > 100 && !ink(100, 120, 300, 250), "at the top"); zl_ui_arctext_set_angle(o, 90); zl_ui_sim_wait(20); CHECK(ink(150, 220, 250, 250) > 100 && !ink(100, 50, 300, 180), "at the bottom"); CHECK(same_as_full(&sim), "arc text"); zl_ui_obj_del(o);

	static const zl_coord xy[] = { 0, 0, 100, 0 };
	o = zl_ui_line_create(NULL, xy, 2, 3); zl_ui_set_pos(o, 20, 20); o->st.accent = 0xff0000; zl_ui_line_set_dash(o, 10, 10); zl_ui_sim_wait(20);
	CHECK(near_(px(25, 21), 0xff0000) && px(36, 21) == bg && near_(px(46, 21), 0xff0000) && px(56, 21) == bg, "dashes"); zl_ui_obj_del(o);

	o = zl_ui_chart_create(NULL, ZL_UI_CHART_STACKED, 2); zl_ui_set_pos(o, 0, 0); zl_ui_set_size(o, 200, 108); int a = zl_ui_chart_series(o, 0xff0000), b = zl_ui_chart_series(o, 0x00ff00);
	for (int i = 0; i < 2; i++) { zl_ui_chart_set(o, a, i, 30); zl_ui_chart_set(o, b, i, 40); } zl_ui_sim_wait(20); CHECK(near_(px(52, 90), 0xff0000) && near_(px(52, 50), 0x00ff00) && px(52, 20) != 0x00ff00, "stacked"); zl_ui_obj_del(o);
	o = zl_ui_chart_create(NULL, ZL_UI_CHART_SCATTER, 2); zl_ui_set_pos(o, 0, 0); zl_ui_set_size(o, 208, 108); a = zl_ui_chart_series(o, 0x0000ff); zl_ui_chart_set_xy(o, a, 0, 50, 50); zl_ui_chart_set_xy(o, a, 1, 100, 0); zl_ui_sim_wait(20);
	CHECK((px(104, 54) & 255) > 200 && (px(104, 54) >> 16) < 60, "a dot in the middle %06x", (unsigned)px(104, 54)); zl_ui_obj_del(o);
	o = zl_ui_chart_create(NULL, ZL_UI_CHART_CURVE, 5); zl_ui_set_pos(o, 0, 0); zl_ui_set_size(o, 200, 100); a = zl_ui_chart_series(o, 0x0000ff); for (int i = 0; i < 5; i++) zl_ui_chart_set(o, a, i, (int16_t)(i % 2 * 100)); zl_ui_sim_wait(20); CHECK(count(0x0000ff, 0, 0, 200, 100) > 150 && same_as_full(&sim), "curve"); zl_ui_obj_del(o);

	o = zl_ui_table_create(NULL, 3, 3); zl_ui_set_pos(o, 0, 0); zl_ui_set_size(o, 300, 100); for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) zl_ui_table_set(o, r, c, "x");
	zl_ui_table_merge(o, 1, 0, 2); zl_ui_table_cell_color(o, 1, 0, 0xffcc00, 0x000000); zl_ui_table_set_clickable(o, true); zl_ui_set_cb(o, on_ev, NULL); zl_ui_sim_wait(20);
	int rh = (o->a.y1 - o->a.y0) > 0 ? zl_ui_theme_get()->normal->line_h + zl_ui_theme_get()->pad : 1;
	CHECK(px(20, rh + 4) == 0xffcc00 && px(180, rh + 4) == 0xffcc00 && px(220, rh + 4) != 0xffcc00, "one cell over two"); zl_ui_sim_tap(150, rh * 3 / 2); CHECK(zl_ui_table_selected(o) == 3, "tap in it: %d", zl_ui_table_selected(o)); zl_ui_sim_tap(250, rh * 5 / 2); CHECK(zl_ui_table_selected(o) == 8, "%d", zl_ui_table_selected(o));
	zl_ui_table_col_width(o, 0, 4); zl_ui_sim_wait(20); zl_ui_sim_tap(150, rh / 2); CHECK(zl_ui_table_selected(o) == 0, "wide column %d", zl_ui_table_selected(o)); CHECK(same_as_full(&sim), "table"); zl_ui_obj_del(o);

	o = zl_ui_calendar_create(NULL, 2026, 12, 28); zl_ui_set_pos(o, 0, 0); zl_ui_set_size(o, 280, 280); zl_ui_sim_wait(20); CHECK(!count(0xff00ff, 0, 0, 280, 280), "no marks");
	zl_ui_calendar_mark(o, 2026, 12, 25, 0xff00ff); zl_ui_calendar_mark(o, 0, 12, 31, 0xff00ff); zl_ui_calendar_mark(o, 2025, 12, 1, 0xff00ff); zl_ui_sim_wait(20); int n2 = count(0xff00ff, 0, 0, 280, 280); CHECK(n2 >= 6, "two marks %d", n2); zl_ui_calendar_clear_marks(o); zl_ui_sim_wait(20); CHECK(!count(0xff00ff, 0, 0, 280, 280), "gone"); zl_ui_obj_del(o);

	o = zl_ui_textarea_create(NULL, "", true); zl_ui_set_pos(o, 10, 10); zl_ui_set_size(o, 380, 44); zl_ui_textarea_set_text(o, "hello big world"); zl_ui_sim_wait(400);
	int f, t, x = o->a.x0 + zl_ui_theme_get()->pad + zl_ui_text_width("hello b", o->st.font, -1);
	zl_ui_sim_tap(x, 32); zl_ui_key('X'); CHECK(!strcmp(zl_ui_textarea_get_text(o), "hello bXig world"), "typed where tapped: %s", zl_ui_textarea_get_text(o)); zl_ui_key(ZL_UI_KEY_BACKSPACE);
	zl_ui_sim_wait(500); zl_ui_sim_tap(x, 32); zl_ui_sim_tap(x, 32); CHECK(zl_ui_textarea_selection(o, &f, &t) && f == 6 && t == 9, "word %d %d", f, t); zl_ui_sim_wait(20); CHECK(same_as_full(&sim), "selection");
	zl_ui_textarea_copy(o, true); CHECK(!strcmp(zl_ui_textarea_get_text(o), "hello  world"), "cut"); zl_ui_textarea_set_cursor(o, 0); zl_ui_textarea_paste(o); CHECK(!strcmp(zl_ui_textarea_get_text(o), "bighello  world"), "paste %s", zl_ui_textarea_get_text(o));
	zl_ui_textarea_select(o, 0, 3); zl_ui_key('A'); CHECK(!strcmp(zl_ui_textarea_get_text(o), "Ahello  world"), "typed over"); zl_ui_textarea_select(o, 2, 5); zl_ui_textarea_set_text(o, "new"); CHECK(!strcmp(zl_ui_textarea_get_text(o), "new"), "set while selected");
	zl_ui_obj_del(o); zl_ui_sim_wait(20); zl_ui_mem_get(&m1); CHECK(m1.used - m0.used < 32, "pool %u %u (only the clipboard)", (unsigned)m0.used, (unsigned)m1.used);
	printf("test_more: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
