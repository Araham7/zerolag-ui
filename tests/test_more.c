/* test_more.c: one style for many widgets, chart cursor, jobs of other tasks, packed pictures.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"

static int locks, deep, jobs;
static void lock(bool take) { deep += take ? 1 : -1; if (take) locks++; }
static void job(void *u) { jobs += *(int *)u; CHECK(deep > 0, "a job runs in the lock"); }
static uint32_t at(zl_ui_sim *s, int x, int y) { return ((uint32_t *)s->fb)[y * s->disp.w + x] & 0xffffff; }
/* the packer of Studio, in C: pixels of n bytes */
static size_t pack(const uint8_t *px, int w, int h, int n, uint8_t *out, size_t head)
{
	size_t o = head + (size_t)h * 4;
	for (int y = 0; y < h; y++) {
		const uint8_t *r = px + (size_t)y * w * n;
		for (int k = 0; k < 4; k++) out[head + y * 4 + k] = (uint8_t)(o >> (8 * k));
		for (int x = 0; x < w;) {
			int run = 1;
			while (x + run < w && run < 129 && !memcmp(r + (x + run) * n, r + x * n, (size_t)n)) run++;
			if (run > 1) { out[o++] = (uint8_t)(run + 126); memcpy(out + o, r + x * n, (size_t)n); o += (size_t)n; x += run; continue; }
			int lit = 1;
			while (x + lit < w && lit < 128 && (x + lit + 1 >= w || memcmp(r + (x + lit) * n, r + (x + lit + 1) * n, (size_t)n))) lit++;
			out[o++] = (uint8_t)(lit - 1); memcpy(out + o, r + x * n, (size_t)(lit * n)); o += (size_t)(lit * n); x += lit;
		}
	}
	return o;
}

int main(void)
{
	zl_ui_sim sim;
	zl_ui_sim_open(&sim, 320, 240, ZL_UI_FMT_XRGB8888, 40, pool, sizeof pool);
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_NONE, 0, 0, false); zl_ui_set_pad(s, 0, 0);
	/* style */
	zl_ui_obj *b[3], *st = zl_ui_style_create();
	for (int i = 0; i < 3; i++) { b[i] = zl_ui_button_create(s, ""); zl_ui_set_pos(b[i], (zl_coord)(10 + i * 100), 10); zl_ui_set_size(b[i], 80, 40); zl_ui_add_style(b[i], st); }
	zl_ui_look_fill(st, ZL_UI_STATE_NORMAL, 0x112233); zl_ui_look_fill(b[2], ZL_UI_STATE_NORMAL, 0x445566); zl_ui_sim_wait(20);
	CHECK(at(&sim, 50, 30) == 0x112233 && at(&sim, 150, 30) == 0x112233 && at(&sim, 250, 30) == 0x445566, "style, and one of its own %06x", (unsigned)at(&sim, 50, 30));
	zl_ui_look_fill(st, ZL_UI_STATE_NORMAL, 0x00ff00); zl_ui_look_outline(st, ZL_UI_STATE_NORMAL, 0xff0000, 3, 2); zl_ui_sim_wait(20);
	CHECK(at(&sim, 50, 30) == 0x00ff00 && at(&sim, 150, 30) == 0x00ff00 && at(&sim, 50, 6) == 0xff0000 && at(&sim, 250, 6) == 0xff0000, "all follow"); CHECK(same_as_full(&sim), "style redraw");
	zl_ui_add_style(b[1], NULL); zl_ui_sim_wait(20); CHECK(at(&sim, 150, 30) != 0x00ff00 && same_as_full(&sim), "taken off"); zl_ui_obj_del(b[0]); zl_ui_obj_del(st); zl_ui_sim_wait(20); CHECK(at(&sim, 250, 6) != 0xff0000 && at(&sim, 250, 30) == 0x445566 && same_as_full(&sim), "the style is gone");
	zl_ui_obj_clean(s);
	/* chart cursor */
	zl_ui_obj *c = zl_ui_chart_create(s, ZL_UI_CHART_LINE, 11); zl_ui_set_pos(c, 10, 10); zl_ui_set_size(c, 300, 150); zl_ui_set_cb(c, on_ev, NULL);
	zl_ui_sim_wait(20); CHECK(same_as_full(&sim), "chart alone"); zl_ui_sim_tap(160, 80); CHECK(zl_ui_chart_get_cursor(c) == -1, "off at first"); CHECK(same_as_full(&sim), "tapped"); zl_ui_chart_set_cursor(c, true);
	zl_ui_sim_tap(160, 80); CHECK(zl_ui_chart_get_cursor(c) == 5 && last == 5, "the middle point: %d", zl_ui_chart_get_cursor(c)); zl_ui_sim_drag(160, 80, 305, 80, 6); CHECK(zl_ui_chart_get_cursor(c) == 10, "dragged to the last"); zl_ui_sim_wait(20); CHECK(same_as_full(&sim), "cursor redraw");
	zl_ui_chart_show_cursor(c, -1); CHECK(zl_ui_chart_get_cursor(c) == -1, "hidden"); zl_ui_obj_del(c);
	c = zl_ui_chart_create(s, ZL_UI_CHART_BAR, 4); zl_ui_set_size(c, 200, 100); zl_ui_chart_set_cursor(c, true); zl_ui_sim_wait(20); zl_ui_sim_tap(185, 50); CHECK(zl_ui_chart_get_cursor(c) == 3, "bars %d", zl_ui_chart_get_cursor(c)); zl_ui_obj_del(c);
	/* lock and jobs */
	int one = 1; zl_ui_set_lock(lock);
	for (int i = 0; i < 16; i++) CHECK(zl_ui_async(job, &one), "job %d", i);
	CHECK(!zl_ui_async(job, &one), "the list is full"); zl_ui_sim_wait(20); CHECK(jobs == 16 && deep == 0 && locks > 16, "%d jobs, depth %d", jobs, deep); zl_ui_set_lock(NULL);
	/* packed pictures: the same pixels as the plain ones, forwards and backwards */
	enum { W = 150, H = 40 }; static uint16_t a565[W * H]; static uint32_t a32[W * H]; static uint8_t a8[W * H], p2[W * H * 4], p4[W * H * 6], p1[W * H * 3];
	uint32_t pal[256]; uint32_t r = 7;
	for (int i = 0; i < 256; i++) pal[i] = (uint32_t)i * 0x010305u | 0xff000000u;
	for (int i = 0; i < W * H; i++) { if (i % 37 < 9 || !(i / W % 5)) r = r * 1103515245u + 12345u; a565[i] = (uint16_t)(r >> 8); a32[i] = r ^ r << 9; a8[i] = (uint8_t)(r >> 16); }
	size_t n2 = pack((uint8_t *)a565, W, H, 2, p2, 0), n4 = pack((uint8_t *)a32, W, H, 4, p4, 0), n1 = pack(a8, W, H, 1, p1, 1024); memcpy(p1, pal, 1024);
	zl_ui_image_dsc q2 = { W, H, ZL_UI_IMG_RLE565, p2 }, o2 = { W, H, ZL_UI_IMG_RGB565, a565 }, q4 = { W, H, ZL_UI_IMG_RLE8888, p4 }, o4 = { W, H, ZL_UI_IMG_ARGB8888, a32 }, q1 = { W, H, ZL_UI_IMG_RLE_I8, p1 };
	int bad = 0;
	for (int k = 0; k < 2; k++) for (int i = 0; i < W * H; i++) { int j = k ? W * H - 1 - i : i, x = j % W, y = j / W; bad += zl_ui_image_pixel(&q2, x, y) != zl_ui_image_pixel(&o2, x, y); bad += zl_ui_image_pixel(&q4, x, y) != zl_ui_image_pixel(&o4, x, y); bad += zl_ui_image_pixel(&q1, x, y) != pal[a8[j]]; }
	CHECK(!bad, "%d pixels differ", bad); CHECK(n2 < sizeof a565 && n4 < sizeof a32 && n1 < sizeof a8 + 1024, "smaller");
	zl_ui_obj *im = zl_ui_image_create(s, &q2); zl_ui_sim_wait(20); uint32_t v = at(&sim, 70, 20); zl_ui_obj_del(im); im = zl_ui_image_create(s, &o2); zl_ui_sim_wait(20); CHECK(at(&sim, 70, 20) == v, "on the screen");
	printf("test_more: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
