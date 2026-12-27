/* test_clip.c: shaped screens (zl_ui_display.visible).
 * The same UI is drawn twice, on a plain 240x240 screen and on the same screen with a
 * round visible table, also after touch changes (partial redraw). Inside the circle the
 * pictures must be the same pixel for pixel, less must be sent in total, and rows that
 * show nothing must never be sent.
 *
 *   build/test_clip            run the checks
 *   build/test_clip DIR        also write DIR/clip-round.png (glass view | what was sent) */
#include "zl_ui_sim.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

#define W 240
#define H 240
static uint8_t pool[256 * 1024];
static uint16_t round_rows[2 * H], band_rows[2 * H];
static uint8_t sent[H][W];
static unsigned long sent_px;
static void (*sim_flush)(zl_ui_display *, const zl_ui_area *, const void *);

static void count_flush(zl_ui_display *d, const zl_ui_area *a, const void *px)
{
	for (int y = a->y0; y < a->y1; y++) for (int x = a->x0; x < a->x1; x++) sent[y][x] = 1;
	sent_px += (unsigned long)(a->x1 - a->x0) * (unsigned long)(a->y1 - a->y0);
	sim_flush(d, a, px);
}

static zl_ui_obj *slider;
static void build(void)
{
	zl_ui_use_theme(ZL_UI_THEME_DARK);
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj *g = zl_ui_gauge_create(s, 0, 100, 64, "km/h");
	zl_ui_set_size(g, 200, 200);
	zl_ui_set_at(g, ZL_UI_AT_CENTER, 0, -6);
	slider = zl_ui_slider_create(s, 0, 100, 30);
	zl_ui_set_size(slider, 150, ZL_UI_CONTENT);
	zl_ui_set_at(slider, ZL_UI_AT_BOTTOM_MID, 0, -22);
	zl_ui_obj *l = zl_ui_label_create(s, "12:45");
	zl_ui_set_at(l, ZL_UI_AT_TOP_MID, 0, 12);
	zl_ui_obj *corner = zl_ui_button_create(s, "X");    /* in a corner: off the glass */
	zl_ui_set_at(corner, ZL_UI_AT_TOP_LEFT, 0, 0);
}

/* run the script; fb copy after each step into out[step] */
static void run(int fmt, int rows, const uint16_t *vis, uint32_t *out[3], unsigned long *px, unsigned long *px_first)
{
	zl_ui_sim sim;
	zl_ui_sim_open(&sim, W, H, fmt, rows, pool, sizeof pool);
	sim_flush = sim.disp.flush;
	sim.disp.flush = count_flush;
	memset(sent, 0, sizeof sent);
	sent_px = 0;
	for (int i = 0; i < W * H; i++) sim.fb[i] = 0xff00ff;   /* marker: never sent */
	zl_ui_display_set_visible(vis);
	build();
	zl_ui_sim_wait(30);
	memcpy(out[0], sim.fb, W * H * 4);
	*px_first = sent_px;
	int cy = (slider->a.y0 + slider->a.y1) / 2;
	zl_ui_sim_drag(slider->a.x0 + 20, cy, slider->a.x1 - 10, cy, 8);
	zl_ui_sim_wait(30);
	memcpy(out[1], sim.fb, W * H * 4);
	zl_ui_set_value(zl_ui_child(zl_ui_screen(), 0), 91, false);
	zl_ui_sim_wait(30);
	memcpy(out[2], sim.fb, W * H * 4);
	*px = sent_px;
	zl_ui_sim_close(&sim);
}

static void write_png(const uint32_t *fb, const char *path)
{
	static uint32_t img[(2 * W + 8) * H];
	for (int y = 0; y < H; y++) {
		for (int x = 0; x < W; x++) {
			bool in = x >= round_rows[2 * y] && x < round_rows[2 * y + 1];
			img[y * (2 * W + 8) + x] = in ? fb[y * W + x] : 0x2a2a2a;                      /* the glass */
			img[y * (2 * W + 8) + W + 8 + x] = in ? fb[y * W + x] : sent[y][x] ? 0xb08a28 : 0x000000;
		}
		for (int x = W; x < W + 8; x++) img[y * (2 * W + 8) + x] = 0xffffff;
	}
	zl_ui_sim s;
	memset(&s, 0, sizeof s);
	s.disp.w = 2 * W + 8; s.disp.h = H; s.fb = img;
	zl_ui_sim_png(&s, path);
}

int main(int argc, char **argv)
{
	for (int y = 0; y < H; y++) {                       /* circle, and a band of rows 40..199 */
		double dy = y + 0.5 - H / 2.0, r = W / 2.0, h = dy * dy < r * r ? sqrt(r * r - dy * dy) : 0;
		round_rows[2 * y] = (uint16_t)floor(W / 2.0 - h);
		round_rows[2 * y + 1] = (uint16_t)ceil(W / 2.0 + h);
		band_rows[2 * y] = 0; band_rows[2 * y + 1] = (y >= 40 && y < 200) ? W : 0;
	}
	uint32_t *a[3], *b[3];
	for (int i = 0; i < 3; i++) { a[i] = malloc(W * H * 4); b[i] = malloc(W * H * 4); }
	struct { int fmt, rows; } cfg[] = { { ZL_UI_FMT_XRGB8888, 12 }, { ZL_UI_FMT_RGB565, 7 }, { ZL_UI_FMT_RGB565_SWAP, 40 } };
	for (unsigned c = 0; c < sizeof cfg / sizeof cfg[0]; c++) {
		unsigned long pa, pb, fa, fb;
		run(cfg[c].fmt, cfg[c].rows, NULL, a, &pa, &fa);
		run(cfg[c].fmt, cfg[c].rows, round_rows, b, &pb, &fb);
		for (int k = 0; k < 3; k++) {
			long diff = 0;
			for (int y = 0; y < H; y++)
				for (int x = round_rows[2 * y]; x < round_rows[2 * y + 1]; x++) diff += a[k][y * W + x] != b[k][y * W + x];
			CHECK(diff == 0, "fmt %d step %d: %ld pixels differ inside the circle", cfg[c].fmt, k, diff);
		}
		/* the circle is 78.5% of the square: a whole screen may send at most 84% */
		CHECK(fb * 100 <= fa * 84, "fmt %d: whole screen sent %lu px with the circle vs %lu (%.1f%%)", cfg[c].fmt, fb, fa, 100.0 * fb / fa);
		CHECK(pb <= pa, "fmt %d: script sent %lu px with the circle vs %lu", cfg[c].fmt, pb, pa);
		printf("fmt %d, %2d-row buffer: whole screen %lu px sent with the round table, %lu without (%.1f%%); whole script %.1f%%\n",
		       cfg[c].fmt, cfg[c].rows, fb, fa, 100.0 * fb / fa, 100.0 * pb / pa);
		if (c == 0 && argc > 1) { char p[512]; snprintf(p, sizeof p, "%s/clip-round.png", argv[1]); write_png(b[2], p); }
	}
	/* rows 0..39 and 200..239 hidden: not one pixel of them may be sent */
	unsigned long pc, fc;
	run(ZL_UI_FMT_XRGB8888, 12, band_rows, b, &pc, &fc);
	int bad = 0;
	for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) bad += sent[y][x] && (y < 40 || y >= 200);
	CHECK(bad == 0, "hidden rows sent: %d px", bad);
	CHECK(b[0][10 * W + 10] == 0xff00ff, "hidden rows keep the marker");
	for (int i = 0; i < 3; i++) { free(a[i]); free(b[i]); }
	printf("test_clip: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
