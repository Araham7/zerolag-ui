/* bench_lvgl.c: the same screen on LVGL (public API only). */
#include "bench_common.h"
#include "lvgl.h"

static uint32_t ms_now;
static uint32_t tick(void) { return ms_now; }
static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *px) { (void)a; (void)px; flushes++; lv_display_flush_ready(d); }
static int px_x, px_y, pressed;
static void read_cb(lv_indev_t *i, lv_indev_data_t *d) { (void)i; d->point.x = px_x; d->point.y = px_y; d->state = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED; }

int main(void)
{
	lv_init();
	lv_tick_set_cb(tick);
	lv_display_t *disp = lv_display_create(W, H);
	lv_display_set_buffers(disp, drawbuf, NULL, sizeof drawbuf, LV_DISPLAY_RENDER_MODE_PARTIAL);
	lv_display_set_flush_cb(disp, flush);
	lv_indev_t *in = lv_indev_create();
	lv_indev_set_type(in, LV_INDEV_TYPE_POINTER);
	lv_indev_set_read_cb(in, read_cb);
	lv_obj_t *s = lv_screen_active();
	lv_obj_set_flex_flow(s, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_all(s, 10, 0);
	lv_obj_set_style_pad_row(s, 10, 0);
	lv_label_set_text(lv_label_create(s), "Settings");
	lv_obj_t *sl = lv_slider_create(s); lv_obj_set_width(sl, lv_pct(100)); lv_slider_set_value(sl, 40, LV_ANIM_OFF);
	lv_switch_create(s);
	lv_checkbox_set_text(lv_checkbox_create(s), "Auto update");
	lv_obj_t *b = lv_button_create(s); lv_label_set_text(lv_label_create(b), "Apply");
	lv_obj_t *bar = lv_bar_create(s); lv_obj_set_width(bar, lv_pct(100)); lv_bar_set_value(bar, 60, LV_ANIM_OFF);
	lv_obj_t *arc = lv_arc_create(s); lv_arc_set_value(arc, 70);
	for (int i = 0; i < H / 12; i++) lv_label_set_text(lv_label_create(s), "Row of text in the list");
	lv_refr_now(disp);
	enum { N = 60 };
	uint64_t t[400];
	for (int i = 0; i < N; i++) { lv_obj_invalidate(s); uint64_t a = ns(); lv_refr_now(disp); t[i] = ns() - a; }
	double full = median_us(t, N);
	for (int i = 0; i < 300; i++) { uint64_t a = ns(); lv_slider_set_value(sl, i % 100, LV_ANIM_OFF); lv_refr_now(disp); t[i] = ns() - a; }
	double slider = median_us(t, 300);
	lv_area_t sa; lv_obj_get_coords(sl, &sa);
	int sx = sa.x1, sy = (sa.y1 + sa.y2) / 2, sw = sa.x2 - sa.x1;
	for (int i = 0; i < 300; i++) {
		px_x = sx + 10 + (i * 37) % (sw - 20); px_y = sy; pressed = 1;
		uint64_t a = ns();
		lv_indev_read(in);          /* read now (LVGL normally polls on a timer) */
		lv_refr_now(disp);
		t[i] = ns() - a;
		pressed = 0; lv_indev_read(in); ms_now += 20; lv_timer_handler();
	}
	double touch = median_us(t, 300);
	uint64_t a = ns(); int frames = 0;
	for (int k = 0; k < 200; k++) { lv_obj_scroll_to_y(s, (k % 50) * 12, LV_ANIM_OFF); lv_refr_now(disp); frames++; }
	double fps = frames / ((ns() - a) / 1e9);
	lv_mem_monitor_t mon; lv_mem_monitor(&mon);
	report("LVGL 9.6.1", full, slider, touch, (long)mon.max_used, fps);
	return 0;
}
