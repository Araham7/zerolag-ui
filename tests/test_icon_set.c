/* test_icon_set.c: the icon set: every name in both sizes, drawn inside its box, in widgets,
 * next to a shaped script. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_sim.h"
#include "zl_ui_int.h"

#include <stdio.h>
#include <string.h>

static uint8_t pool[64 * 1024];
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static const struct { const char *text, *name; } set[] = {
#define X(text, name, group) { text, name },
	ZL_UI_ICON_LIST(X)
#undef X
};

static int ink(const zl_ui_sim *sim, int x0, int y0, int x1, int y1)
{
	int n = 0;
	for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) n += sim->fb[y * sim->disp.w + x] != sim->fb[0];
	return n;
}

static void font(const zl_ui_font *f, int px)
{
	uint8_t a[24 * 24], b[24 * 24];
	CHECK(f->count == ZL_UI_ICON_COUNT && f->px == px && f->line_h == px, "font %d", px);
	for (int i = 0; i < ZL_UI_ICON_COUNT; i++) {
		const char *s = set[i].text;
		uint32_t cp = zl_ui_utf8_next(&s);
		const zl_ui_font *own = NULL;
		const zl_ui_glyph *g = zl_ui_glyph_get(f, cp, &own);
		CHECK(!*s && g && own == f, "%s is one character of the %d px font", set[i].name, px);
		if (!g) continue;
		CHECK(g->x >= 0 && g->y >= 0 && g->x + g->w <= px && g->y + g->h <= px && g->adv == px, "%s %d px stays in its box", set[i].name, px);
		memset(a, 0, sizeof a);
		zl_ui_glyph_alpha(f, g, a);
		int full = 0;
		for (int k = 0; k < g->w * g->h; k++) full += a[k] > 200;
		CHECK(full >= 8, "%s %d px has clear lines (%d)", set[i].name, px, full);
		for (int j = 0; j < i; j++) {
			const zl_ui_glyph *h = &f->gl[j];
			if (h->w != g->w || h->h != g->h || h->x != g->x || h->y != g->y) continue;
			memset(b, 0, sizeof b);
			zl_ui_glyph_alpha(f, h, b);
			CHECK(memcmp(a, b, sizeof a), "%s and %s are the same picture", set[i].name, set[j].name);
		}
	}
}

int main(void)
{
	zl_ui_sim sim;
	font(&zl_ui_icons_16, 16);
	font(&zl_ui_icons_24, 24);
	if (zl_ui_sim_open(&sim, 200, 100, ZL_UI_FMT_XRGB8888, 7, pool, sizeof pool)) return 1;
	CHECK(zl_ui_icons_add(&zl_ui_icons_16) == 0 && zl_ui_icons_add(&zl_ui_icons_24) == 0 && zl_ui_icons_add(&zl_ui_icons_16) == 0 && zl_ui_nxfont == 2, "added once each");
	CHECK(!zl_ui_layout_fn, "icon fonts do not bring the shaper");
	const zl_ui_font *own;
	CHECK(zl_ui_glyph_get(&zl_ui_font_14, 0xE000, &own) && own == &zl_ui_icons_16, "small text takes 16 px");
	CHECK(zl_ui_glyph_get(&zl_ui_font_28, 0xE000, &own) && own == &zl_ui_icons_24, "big text takes 24 px");

	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj *l = zl_ui_icon_create(s, ZL_UI_ICON_HOME, &zl_ui_font_16);
	zl_ui_set_pos(l, 40, 30);
	zl_ui_sim_wait(50);
	int in = ink(&sim, l->a.x0, l->a.y0, l->a.x1, l->a.y1);
	CHECK(in > 40 && in == ink(&sim, 0, 0, 200, 100), "the icon is drawn, and only inside its label");
	zl_ui_label_set_text(l, ZL_UI_ICON_MINUS);
	zl_ui_sim_wait(50);
	int minus = ink(&sim, 0, 0, 200, 100);
	CHECK(minus > 8 && minus < in, "a new icon leaves nothing of the old one");

	int w;
	zl_ui_font_add(&zl_ui_font_deva_16);                  /* now with the shaper */
	w = zl_ui_text_width("\xE0\xA4\x98\xE0\xA4\xB0", &zl_ui_font_16, -1);
	CHECK(zl_ui_text_width(ZL_UI_ICON_HOME "\xE0\xA4\x98\xE0\xA4\xB0", &zl_ui_font_16, -1) == w + 16, "icon next to Hindi text");
	zl_ui_label_set_text(l, ZL_UI_ICON_HOME);
	zl_ui_sim_wait(50);
	CHECK(ink(&sim, 0, 0, 200, 100) == in, "same picture with the shaper on");
	zl_ui_sim_close(&sim);
	printf("test_icon_set: %d checks, %d failed\n", checks, fails);
	return fails != 0;
}
