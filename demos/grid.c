/* grid.c: a dashboard made with a grid, and the same from right to left, saved as PNG.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "shots.h"
static zl_ui_obj *tile(zl_ui_obj *g, const char *t, const char *v, int col, int row, int cs, int rs)
{
	zl_ui_obj *c = zl_ui_card_create(g);
	zl_ui_label_create(c, t);
	zl_ui_set_cell(c, col, row, cs, rs);
	zl_ui_obj *l = zl_ui_label_create(c, v);
	zl_ui_set_font(l, zl_ui_theme_get()->title);
	return c;
}
static void dash(bool rtl)
{
	zl_ui_obj *s = shots_page(false);
	zl_ui_set_rtl(s, rtl);
	zl_ui_appbar_create(s, NULL, rtl ? "Right to left" : "Grid");
	zl_ui_obj *g = shots_box(s, ZL_UI_LAYOUT_COLUMN, true, true);
	static const zl_coord cols[] = { ZL_UI_FR(1), ZL_UI_FR(1), ZL_UI_FR(1) }, rows[] = { ZL_UI_FR(1), ZL_UI_FR(1), ZL_UI_FR(2) };
	zl_ui_set_grid(g, cols, 3, rows, 3);
	tile(g, "Temp", "23.5", 0, 0, 1, 1); tile(g, "Humidity", "48 %", 1, 0, 1, 1); zl_ui_obj *a = tile(g, "Fan", "1450", 2, 0, 1, 2);
	zl_ui_look_fill(a, 0, zl_ui_theme_get()->primary); zl_ui_look_text(a, 0, zl_ui_theme_get()->on_primary);
	tile(g, "Power today", "4.2 kWh", 0, 1, 2, 1);
	zl_ui_obj *c = zl_ui_chart_create(g, ZL_UI_CHART_CURVE, 9); zl_ui_set_cell(c, 0, 2, 3, 1); zl_ui_chart_series(c, ZL_UI_COLOR_PRIMARY);
	for (int i = 0; i < 9; i++) zl_ui_chart_set(c, 0, i, (int16_t)(20 + i * 41 % 60));
}
int main(int argc, char **argv)
{
	enum { W = 360, H = 400, GAP = 10 };
	zl_ui_sim sim;
	if (zl_ui_sim_open(&sim, W, H, ZL_UI_FMT_XRGB8888, 40, shots_pool, sizeof shots_pool)) return 1;
	zl_ui_sim all = sim;
	all.disp.w = 2 * W + 3 * GAP; all.disp.h = H + 2 * GAP;
	all.fb = malloc((size_t)all.disp.w * all.disp.h * 4);
	if (!all.fb) return 1;
	for (int i = 0; i < all.disp.w * all.disp.h; i++) all.fb[i] = 0x808890;
	zl_ui_use_theme(ZL_UI_THEME_LIGHT);
	for (int k = 0; k < 2; k++) {
		dash(k); zl_ui_sim_wait(400);
		for (int y = 0; y < H; y++) memcpy(&all.fb[(size_t)(GAP + y) * all.disp.w + GAP + k * (W + GAP)], &sim.fb[(size_t)y * W], W * 4);
	}
	char p[512];
	snprintf(p, sizeof p, "%s/grid.png", argc > 1 ? argv[1] : "screenshots");
	return zl_ui_sim_png(&all, p);
}
