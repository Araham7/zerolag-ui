/* check.h: small helpers for the widget tests. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#ifndef CHECK_H
#define CHECK_H
#include "zl_ui_sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t pool[256 * 1024];
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int changed, cancelled, clicked, ready, last;
static void on_ev(zl_ui_obj *o, zl_ui_event *e)
{
	(void)o;
	if (e->code == ZL_UI_EV_VALUE_CHANGED) { changed++; last = (int)e->param; }
	if (e->code == ZL_UI_EV_CANCEL) cancelled++;
	if (e->code == ZL_UI_EV_CLICKED) clicked++;
	if (e->code == ZL_UI_EV_READY) ready++;
}
static inline int cx(const zl_ui_obj *o) { return (o->a.x0 + o->a.x1) / 2; }
static inline int cy(const zl_ui_obj *o) { return (o->a.y0 + o->a.y1) / 2; }
static inline uint32_t drawn(void) { return zl_ui_stats_get()->px_drawn; }

/* What the partial redraws left on the screen must be the same as a full redraw. */
static inline bool same_as_full(zl_ui_sim *sim)
{
	size_t n = (size_t)sim->disp.w * sim->disp.h * 4;
	uint32_t *inc = malloc(n);
	zl_ui_refresh();
	memcpy(inc, sim->fb, n);
	zl_ui_area all = { 0, 0, sim->disp.w, sim->disp.h };
	zl_ui_invalidate_area(&all);
	zl_ui_refresh();
	bool ok = !memcmp(inc, sim->fb, n);
	free(inc);
	return ok;
}

static inline zl_ui_obj *fresh(void)
{
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj_clean(zl_ui_top_layer());
	zl_ui_obj_clean(s);
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 8, 8);
	changed = cancelled = clicked = ready = last = 0;
	return s;
}

/* Runs test(sim) in two pixel formats, then all themes, then checks that no memory is lost. */
static inline int run_tests(const char *name, void (*test)(zl_ui_sim *sim))
{
	static const int fmt[] = { ZL_UI_FMT_XRGB8888, ZL_UI_FMT_RGB565 };
	for (int k = 0; k < 2; k++) {
		zl_ui_sim sim;
		if (zl_ui_sim_open(&sim, 240, 320, fmt[k], k ? 7 : 40, pool, sizeof pool)) return 1;
		zl_ui_mem_info m0, m1;
		zl_ui_sim_wait(20);
		zl_ui_mem_get(&m0);
		test(&sim);
		for (int id = 0; id < ZL_UI_THEME_COUNT; id++) { zl_ui_use_theme((uint8_t)id); zl_ui_sim_wait(20); }
		zl_ui_obj_clean(zl_ui_top_layer());
		zl_ui_obj_clean(zl_ui_screen());
		zl_ui_mem_get(&m1);
		CHECK(m0.used == m1.used, "all memory given back: %zu, then %zu", m0.used, m1.used);
		zl_ui_sim_close(&sim);
	}
	printf("%s: %d checks, %d failed\n", name, checks, fails);
	return fails ? 1 : 0;
}
#endif
