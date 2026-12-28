/* codes.c: QR code and barcodes, and a screen that moves over another one, saved as PNG.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "shots.h"

static void codes(bool big)
{
	zl_ui_obj *s = shots_page(false);
	zl_ui_appbar_create(s, NULL, "Scan me");
	zl_ui_obj *c = shots_box(s, ZL_UI_LAYOUT_COLUMN, true, true);
	zl_ui_set_layout(c, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_CENTER, false);
	zl_ui_obj *q = zl_ui_qrcode_create(c, "https://araham7.github.io/zerolag-ui/");
	zl_ui_set_size(q, big ? 280 : 148, big ? 280 : 148);
	zl_ui_barcode_create(c, ZL_UI_BARCODE_EAN13, "890123456789");
	if (big) zl_ui_barcode_create(c, ZL_UI_BARCODE_128, "Zerolag-UI 42");
}

static zl_ui_obj *page(const char *title, uint8_t bg, const char *t)
{
	zl_ui_obj *s = zl_ui_screen_create();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 0, 0);
	zl_ui_appbar_create(s, NULL, title);
	zl_ui_obj *c = shots_box(s, ZL_UI_LAYOUT_COLUMN, true, true);
	zl_ui_button_create(c, t);
	zl_ui_slider_create(c, 0, 100, bg);
	zl_ui_set_checked(zl_ui_checkbox_create(c, "Night mode"), true, false);
	return s;
}

/* six movements, halfway, in one picture */
static int moves(const char *out)
{
	static const uint8_t A[6] = { ZL_UI_SCR_MOVE_LEFT, ZL_UI_SCR_OVER_LEFT, ZL_UI_SCR_AWAY_LEFT, ZL_UI_SCR_MOVE_UP, ZL_UI_SCR_OVER_UP, ZL_UI_SCR_FADE };
	enum { W = 240, H = 240, GAP = 8 };
	zl_ui_sim sim;
	if (zl_ui_sim_open(&sim, W, H, ZL_UI_FMT_RGB565, 20, shots_pool, sizeof shots_pool)) return 1;
	zl_ui_sim all = sim;
	all.disp.w = 3 * (W + GAP) + GAP; all.disp.h = 2 * (H + GAP) + GAP;
	all.fb = malloc((size_t)all.disp.w * all.disp.h * 4);
	if (!all.fb) return 1;
	for (int i = 0; i < all.disp.w * all.disp.h; i++) all.fb[i] = 0x808890;
	for (int k = 0; k < 6; k++) {
		zl_ui_use_theme(ZL_UI_THEME_LIGHT);
		zl_ui_screen_load(page("Home", 30, "Settings"));
		zl_ui_obj *n = page("Settings", 80, "Save");
		zl_ui_sim_wait(50);
		zl_ui_screen_load_anim(n, A[k], 400, true);
		zl_ui_sim_wait(k == 5 ? 80 : 100);
		int ox = GAP + k % 3 * (W + GAP), oy = GAP + k / 3 * (H + GAP);
		for (int y = 0; y < H; y++) memcpy(&all.fb[(size_t)(oy + y) * all.disp.w + ox], &sim.fb[(size_t)y * W], W * 4);
		zl_ui_sim_wait(500);
	}
	char p[512];
	snprintf(p, sizeof p, "%s/screen-moves.png", out);
	int e = zl_ui_sim_png(&all, p);
	free(all.fb); zl_ui_sim_close(&sim);
	return e;
}

int main(int argc, char **argv)
{
	const char *out = argc > 1 ? argv[1] : "screenshots";
	return shots_sizes(out, "19-codes", codes) || moves(out);
}
