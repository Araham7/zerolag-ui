/* themes.c: one screen, switched through every ready theme while the app runs
 * (zl_ui_use_theme), saved as screenshots/theme-NN.png and one overview picture. */
#include "zl_ui_sim.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 240
#define H 320
#define COLS 5
static uint8_t pool[64 * 1024];

int main(int argc, char **argv)
{
	const char *out = argc > 1 ? argv[1] : "screenshots";
	zl_ui_sim sim;
	if (zl_ui_sim_open(&sim, W, H, ZL_UI_FMT_RGB565, 20, pool, sizeof pool)) return 1;
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 8, 6);
	zl_ui_obj *sb = zl_ui_statusbar_create(s);
	zl_ui_statusbar_set(sb, "12:45", 3, 76);
	zl_ui_obj *name = zl_ui_label_create(s, "");
	zl_ui_obj *dd = zl_ui_dropdown_create(s, zl_ui_theme_names(), 0);      /* a theme picker */
	zl_ui_obj *row = zl_ui_obj_create(s);
	zl_ui_set_size(row, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_set_layout(row, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_BETWEEN, ZL_UI_PLACE_CENTER, false);
	zl_ui_checkbox_create(row, "Wi-Fi");
	zl_ui_obj *sw = zl_ui_switch_create(row);
	zl_ui_set_checked(sw, true);
	zl_ui_slider_create(s, 0, 100, 65);
	zl_ui_bar_create(s, 0, 100, 40);
	zl_ui_obj *r2 = zl_ui_obj_create(s);
	zl_ui_set_size(r2, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_set_layout(r2, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_BETWEEN, ZL_UI_PLACE_CENTER, false);
	zl_ui_arc_create(r2, 0, 100, 70);
	zl_ui_obj *ch = zl_ui_chart_create(r2, ZL_UI_CHART_AREA, 16);
	zl_ui_set_size(ch, 120, 70);
	int se = zl_ui_chart_series(ch, ZL_UI_COLOR_PRIMARY);
	for (int i = 0; i < 16; i++) zl_ui_chart_push(ch, se, (int16_t)(40 + (i * 37) % 50));
	zl_ui_obj *r3 = zl_ui_obj_create(s);
	zl_ui_set_size(r3, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_set_layout(r3, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_EVENLY, ZL_UI_PLACE_CENTER, false);
	zl_ui_button_create(r3, "Save");
	zl_ui_obj *b2 = zl_ui_button_create(r3, "Cancel");
	zl_ui_button_set_kind(b2, ZL_UI_BTN_OUTLINE);
	zl_ui_obj *b3 = zl_ui_button_create(r3, "Delete");
	zl_ui_button_set_kind(b3, ZL_UI_BTN_DANGER);

	int rows = (ZL_UI_THEME_COUNT + COLS - 1) / COLS, gap = 8;
	zl_ui_sim all = sim;                          /* same struct, a bigger picture */
	all.disp.w = (zl_coord)(COLS * (W + gap) + gap); all.disp.h = (zl_coord)(rows * (H + gap) + gap);
	all.fb = calloc((size_t)all.disp.w * all.disp.h, 4);
	for (size_t i = 0; i < (size_t)all.disp.w * all.disp.h; i++) all.fb[i] = 0x808890;
	char p[512];
	for (int id = 0; id < ZL_UI_THEME_COUNT; id++) {
		zl_ui_use_theme((uint8_t)id);             /* switch while the app runs */
		zl_ui_label_set_textf(name, "Theme %d: %s", id, zl_ui_theme_name((uint8_t)id));
		zl_ui_set_selected(dd, id, false);
		zl_ui_sim_wait(400);
		snprintf(p, sizeof p, "%s/theme-%02d.png", out, id);
		zl_ui_sim_png(&sim, p);
		int ox = gap + (id % COLS) * (W + gap), oy = gap + (id / COLS) * (H + gap);
		for (int y = 0; y < H; y++) memcpy(&all.fb[(size_t)(oy + y) * all.disp.w + ox], &sim.fb[(size_t)y * W], W * 4);
	}
	snprintf(p, sizeof p, "%s/themes-all.png", out);
	zl_ui_sim_png(&all, p);
	printf("themes: %d ready themes drawn\n", ZL_UI_THEME_COUNT);
	free(all.fb);
	zl_ui_sim_close(&sim);
	return 0;
}
