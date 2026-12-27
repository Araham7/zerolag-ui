/* bench_zlui.c: the comparison screen on zerolag-ui. */
#include "bench_common.h"
#include "zl_ui.h"

#ifndef POOL_KB
#define POOL_KB 256
#endif
static uint8_t pool[POOL_KB * 1024];
static void flush(zl_ui_display *d, const zl_ui_area *a, const void *px) { (void)d; (void)a; (void)px; flushes++; }
static uint32_t now_ms;

int main(void)
{
	zl_ui_display d = { .w = W, .h = H, .fmt = DEPTH == 16 ? ZL_UI_FMT_RGB565 : ZL_UI_FMT_XRGB8888, .buf = drawbuf, .buf_px = BUF_PX, .flush = flush };
	zl_ui_init(&d, pool, sizeof pool);
	/* Fair: LVGL keeps the same widget sizes and a 14 px font at every resolution, so we do too. */
	zl_ui_theme th; zl_ui_theme_auto(&th, 480, 800, false); th.normal = &zl_ui_font_14; zl_ui_set_theme(&th);
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 10, 10);
	zl_ui_label_create(s, "Settings");
	zl_ui_obj *sl = zl_ui_slider_create(s, 0, 100, 40);
	zl_ui_switch_create(s);
	zl_ui_checkbox_create(s, "Auto update");
	zl_ui_button_create(s, "Apply");
	zl_ui_bar_create(s, 0, 100, 60);
	zl_ui_arc_create(s, 0, 100, 70);
	for (int i = 0; i < H / 12; i++) zl_ui_label_create(s, "Row of text in the list");
	zl_ui_set_flag(s, ZL_UI_SCROLLABLE, true);
	zl_ui_tick(0);
	enum { N = 60 };
	uint64_t t[400];
	zl_ui_area all = { 0, 0, W, H };
	for (int i = 0; i < N; i++) { zl_ui_invalidate_area(&all); uint64_t a = ns(); zl_ui_refresh(); t[i] = ns() - a; }
	double full = median_us(t, N);
	for (int i = 0; i < 300; i++) { uint64_t a = ns(); zl_ui_set_value(sl, i % 100, false); zl_ui_refresh(); t[i] = ns() - a; }
	double slider = median_us(t, 300);
	/* touch: press on the slider at a new place, measure until it is on screen */
	int sx = sl->a.x0, sy = (sl->a.y0 + sl->a.y1) / 2, sw = sl->a.x1 - sl->a.x0;
	for (int i = 0; i < 300; i++) {
		uint64_t a = ns();
		zl_ui_pointer((zl_coord)(sx + 10 + (i * 37) % (sw - 20)), (zl_coord)sy, true);   /* renders right away */
		t[i] = ns() - a;
		zl_ui_pointer((zl_coord)(sx + 10), (zl_coord)sy, false);
		now_ms += 20; zl_ui_tick(now_ms);
	}
	double touch = median_us(t, 300);
	/* scroll: move the screen content, one full redraw per frame */
	uint64_t a = ns(); int frames = 0;
	for (int k = 0; k < 200; k++) { zl_ui_scroll_to(s, 0, (zl_coord)((k % 50) * 12), false); zl_ui_refresh(); frames++; }
	double fps = frames / ((ns() - a) / 1e9);
	zl_ui_mem_info m; zl_ui_mem_get(&m);
	report("zerolag-ui", full, slider, touch, (long)m.max_used, fps);
	return 0;
}
