/* gpu-test.c: draws every gallery page twice, on the CPU and with the OpenGL ES 2
 * renderer, and compares the two pictures pixel by pixel. Also times a full redraw.
 *   gpu-test [out_dir]   -> out_dir/gpu-<page>.png and gpu-cpu-<page>.png */
#define main gallery_main
#include "../../demos/gallery.c"
#undef main
/* the language pages too (Hindi, Bangla, Urdu, 20 languages, Nastaliq): packed script fonts */
#define main languages_main
#define pool lpool
#define page lpage
#define row lrow
#define text ltext
#include "../../demos/languages.c"
#undef main
#undef pool
#undef page
#undef row
#undef text

#include "zl_ui_egl.h"
#include "zl_ui_gles2.h"

#include <string.h>
#include <GLES2/gl2.h>

static zl_ui_gles2 *gl;
static uint8_t *rgba;

static void use_gpu(zl_ui_sim *s, bool on)
{
	static void (*cpu_flush)(zl_ui_display *, const zl_ui_area *, const void *);
	if (!cpu_flush) cpu_flush = s->disp.flush;
	s->disp.gpu = on ? zl_ui_gles2_gpu(gl) : NULL;
	s->disp.flush = on ? zl_ui_gles2_flush : cpu_flush;
}

static void redraw(void) { zl_ui_obj *sc = zl_ui_screen(); zl_ui_invalidate_area(&sc->a); zl_ui_refresh(); }

static void gl_to_fb(uint32_t *fb, int n)
{
	for (int i = 0; i < n; i++) fb[i] = (uint32_t)rgba[i * 4] << 16 | (uint32_t)rgba[i * 4 + 1] << 8 | rgba[i * 4 + 2];
}

int main(int argc, char **argv)
{
	const char *out = argc > 1 ? argv[1] : "build";
	if (zl_ui_egl_headless_open()) { printf("no EGL / OpenGL ES 2 here, test skipped\n"); return 0; }
	const char *ren = zl_ui_egl_renderer();
	printf("GPU: %s\n", ren);
	const int W = 480, H = 800, N = W * H;
	gl = zl_ui_gles2_create(W, H);
	if (!gl) { printf("FAIL: renderer setup\n"); return 1; }
	rgba = malloc((size_t)N * 4);
	uint32_t *cpu = malloc((size_t)N * 4);
	zl_ui_sim sim;
	if (zl_ui_sim_open(&sim, W, H, ZL_UI_FMT_XRGB8888, 40, pool, sizeof pool)) return 1;
	static void (*const pg[])(void) = { basic, values, text_page, list_page, tabs_page, win_page, overlay_page, chart_page, gauge_page, table_page, dark_page,
		hindi, bangla, urdu, world, nastaliq, cjk, thai };
	static const char *nm[] = { "01-basic", "02-values", "03-text", "04-lists", "05-tabs", "06-menu-window", "07-popups", "08-charts", "09-gauges", "10-table-calendar", "11-dark-theme",
		"lang-01-hindi", "lang-02-bangla", "lang-03-urdu", "lang-04-world", "lang-05-nastaliq", "lang-06-cjk", "lang-07-thai" };
	int fails = 0;
	double cpu_us = 0, gpu_us = 0;
	for (int i = 0; i < 18; i++) {
		if (i == 11) { zl_ui_use_theme(0); zl_ui_font_add_world(); }
		zl_ui_obj_clean(zl_ui_top_layer());
		use_gpu(&sim, false);
		pg[i](); zl_ui_sim_wait(400);
		redraw();
		memcpy(cpu, sim.fb, (size_t)N * 4);
		/* time: best of 5 full redraws each */
		uint32_t best_c = ~0u, best_g = ~0u;
		for (int k = 0; k < 5; k++) { uint32_t t = zl_ui_sim_us(); redraw(); t = zl_ui_sim_us() - t; if (t < best_c) best_c = t; }
		use_gpu(&sim, true);
		for (int k = 0; k < 6; k++) { uint32_t t = zl_ui_sim_us(); redraw(); glFinish(); t = zl_ui_sim_us() - t; if (k && t < best_g) best_g = t; }
		unsigned calls, quads;
		zl_ui_gles2_stats(gl, &calls, &quads);
		redraw();
		zl_ui_gles2_stats(gl, &calls, &quads);
		zl_ui_gles2_read(gl, rgba);
		gl_to_fb(sim.fb, N);
		int bad = 0, maxd = 0;
		for (int p = 0; p < N; p++) {
			int d = 0;
			for (int c = 0; c < 3; c++) {
				int a = (int)(cpu[p] >> (16 - 8 * c) & 255), b = rgba[p * 4 + c];
				int e = a > b ? a - b : b - a;
				if (e > d) d = e;
			}
			if (d > maxd) maxd = d;
			if (d > 24) bad++;
		}
		double pct = 100.0 * bad / N;
		bool ok = pct < 0.5;
		if (!ok) fails++;
		printf("%-18s %s  differ %.3f%% of pixels (max %d)  draw calls %u, quads %u  full redraw CPU %u us, GPU %u us\n",
		       nm[i], ok ? "ok  " : "FAIL", pct, maxd, calls, quads, best_c, best_g);
		if (i < 11) { cpu_us += best_c; gpu_us += best_g; }
		char p[256];
		snprintf(p, sizeof p, "%s/gpu-%s.png", out, nm[i]);
		zl_ui_sim_png(&sim, p);
		if (!ok) {
			for (int q = 0; q < N; q++) sim.fb[q] = cpu[q];
			snprintf(p, sizeof p, "%s/gpu-cpu-%s.png", out, nm[i]);
			zl_ui_sim_png(&sim, p);
		}
	}
	printf("all 11 gallery pages: CPU %.0f us, GPU %.0f us (renderer: %s)\n", cpu_us, gpu_us, ren);
	printf("gpu-test: %s\n", fails ? "FAIL" : "PASS");
	zl_ui_sim_close(&sim);
	zl_ui_gles2_destroy(gl);
	zl_ui_egl_close();
	return fails ? 1 : 0;
}
