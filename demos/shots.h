/* shots.h: draws a demo page at phone and ESP32 size in a light and a dark theme, and a page
 * in all 20 themes, as PNG. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#ifndef SHOTS_H
#define SHOTS_H
#include "zl_ui_sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t shots_pool[256 * 1024];

/* An empty screen; the page's own column. */
static zl_ui_obj *shots_page(bool padded)
{
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj_clean(zl_ui_top_layer());
	zl_ui_obj_clean(s);
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	if (padded) zl_ui_set_pad(s, zl_ui_theme_get()->pad, zl_ui_theme_get()->gap); else zl_ui_set_pad(s, 0, 0);
	return s;
}

/* A container of the page that takes the rest of the screen (grow) or its content's height. */
static inline zl_ui_obj *shots_box(zl_ui_obj *p, uint8_t layout, bool grow, bool padded)
{
	zl_ui_obj *b = zl_ui_obj_create(p);
	zl_ui_set_size(b, ZL_UI_FILL, grow ? 0 : ZL_UI_CONTENT);
	zl_ui_set_layout(b, layout, ZL_UI_PLACE_START, layout == ZL_UI_LAYOUT_ROW ? ZL_UI_PLACE_CENTER : ZL_UI_PLACE_STRETCH, layout == ZL_UI_LAYOUT_ROW);
	zl_ui_set_grow(b, grow);
	if (padded) zl_ui_set_pad(b, zl_ui_theme_get()->pad, zl_ui_theme_get()->gap);
	return b;
}

/* <out>/phone-<name>.png, esp32-<name>.png and the same with -dark */
static int shots_sizes(const char *out, const char *name, void (*build)(bool big))
{
	static const struct { int w, h, fmt, rows; const char *tag; } sz[] = {
		{ 480, 800, ZL_UI_FMT_XRGB8888, 40, "phone" }, { 240, 320, ZL_UI_FMT_RGB565, 20, "esp32" } };
	char p[512];
	for (int k = 0; k < 2; k++) {
		zl_ui_sim sim;
		if (zl_ui_sim_open(&sim, sz[k].w, sz[k].h, sz[k].fmt, sz[k].rows, shots_pool, sizeof shots_pool)) return 1;
		for (int dark = 0; dark < 2; dark++) {
			zl_ui_use_theme(dark ? ZL_UI_THEME_DARK : ZL_UI_THEME_LIGHT);
			build(k == 0);
			zl_ui_sim_wait(600);
			snprintf(p, sizeof p, "%s/%s-%s%s.png", out, sz[k].tag, name, dark ? "-dark" : "");
			zl_ui_sim_png(&sim, p);
		}
		zl_ui_sim_close(&sim);
	}
	return 0;
}

/* build() is drawn at w x h in every theme, side by side in one picture */
static inline int shots_themes(const char *out, const char *name, int w, int h, void (*build)(bool big))
{
	enum { COLS = 5, GAP = 8 };
	zl_ui_sim sim;
	if (zl_ui_sim_open(&sim, w, h, ZL_UI_FMT_RGB565, 20, shots_pool, sizeof shots_pool)) return 1;
	zl_ui_sim all = sim;                                   /* same struct, a bigger picture */
	all.disp.w = (zl_coord)(COLS * (w + GAP) + GAP); all.disp.h = (zl_coord)((ZL_UI_THEME_COUNT + COLS - 1) / COLS * (h + GAP) + GAP);
	size_t n = (size_t)all.disp.w * all.disp.h;
	all.fb = malloc(n * 4);
	if (!all.fb) return 1;
	for (size_t i = 0; i < n; i++) all.fb[i] = 0x808890;
	for (int id = 0; id < ZL_UI_THEME_COUNT; id++) {
		zl_ui_use_theme((uint8_t)id);
		build(false);
		zl_ui_sim_wait(600);
		int ox = GAP + id % COLS * (w + GAP), oy = GAP + id / COLS * (h + GAP);
		for (int y = 0; y < h; y++) memcpy(&all.fb[(size_t)(oy + y) * all.disp.w + ox], &sim.fb[(size_t)y * w], (size_t)w * 4);
	}
	char p[512];
	snprintf(p, sizeof p, "%s/%s-themes.png", out, name);
	int e = zl_ui_sim_png(&all, p);
	free(all.fb);
	zl_ui_sim_close(&sim);
	return e;
}
#endif
