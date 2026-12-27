/* test_svg_icons.c: fonts and pictures made by tools/svg-icons.py, in real widgets on the
 * host simulator. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_sim.h"
#include "zl_ui_int.h"
#include "../demos/svg/own_icons.c"
#include "../demos/svg/own_color.c"

#include <stdio.h>

static uint8_t pool[64 * 1024];
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* The box of the pixels that differ from the background, inside a. */
static zl_ui_area ink(const zl_ui_sim *s, const zl_ui_area *a)
{
	zl_ui_area r = { 9999, 9999, -1, -1 };
	uint32_t bg = s->fb[0];
	for (int y = a->y0; y < a->y1; y++)
		for (int x = a->x0; x < a->x1; x++)
			if (s->fb[y * s->disp.w + x] != bg) {
				if (x < r.x0) r.x0 = (zl_coord)x;
				if (x >= r.x1) r.x1 = (zl_coord)(x + 1);
				if (y < r.y0) r.y0 = (zl_coord)y;
				if (y >= r.y1) r.y1 = (zl_coord)(y + 1);
			}
	return r;
}

int main(void)
{
	zl_ui_sim sim;
	if (zl_ui_sim_open(&sim, 240, 200, ZL_UI_FMT_XRGB8888, 20, pool, sizeof pool)) return 1;
	zl_ui_icons_add(&own_icons_16);
	zl_ui_icons_add(&own_icons_24);
	zl_ui_icons_add(&own_icons_32);
	zl_ui_obj *s = zl_ui_screen();

	const char *t = OWN_ICONS_TANK;
	CHECK(zl_ui_utf8_next(&t) == 0xF007 && !*t, "the name is one code point");
	const zl_ui_font *own = NULL;
	CHECK(zl_ui_glyph_get(&zl_ui_font_16, 0xF007, &own) && own == &own_icons_16, "16 px text takes the 16 px icon");
	CHECK(zl_ui_glyph_get(&zl_ui_font_28, 0xF007, &own) && own != &own_icons_16, "28 px text takes a bigger one");

	/* alone: a box of exactly 24 x 24, the tank (20 x 20 with its line) in the middle */
	zl_ui_obj *o = zl_ui_icon_create(s, OWN_ICONS_TANK, &own_icons_24);
	zl_ui_set_pos(o, 20, 20);
	zl_ui_sim_wait(50);
	CHECK(o->a.x1 - o->a.x0 == 24 && o->a.y1 - o->a.y0 == 24, "icon box %d x %d", o->a.x1 - o->a.x0, o->a.y1 - o->a.y0);
	zl_ui_area k = ink(&sim, &o->a);
	CHECK(k.x0 - o->a.x0 == 3 && o->a.x1 - k.x1 == 3 && k.y0 - o->a.y0 == 2 && o->a.y1 - k.y1 == 2,
	      "the tank is in the middle: %d %d %d %d", k.x0 - o->a.x0, o->a.x1 - k.x1, k.y0 - o->a.y0, o->a.y1 - k.y1);
	zl_ui_obj_del(o);

	/* in a text: on the middle of the capital letters */
	zl_ui_obj *a = zl_ui_label_create(s, "H"), *b = zl_ui_label_create(s, OWN_ICONS_TANK);
	zl_ui_set_font(a, &zl_ui_font_16); zl_ui_set_font(b, &zl_ui_font_16);
	zl_ui_set_pos(a, 20, 60); zl_ui_set_pos(b, 60, 60);
	zl_ui_sim_wait(50);
	zl_ui_area ka = ink(&sim, &a->a), kb = ink(&sim, &b->a);
	int d = ka.y0 + ka.y1 - kb.y0 - kb.y1;
	CHECK(d >= -2 && d <= 2, "icon and letter: middles are %d half pixels apart", d);
	zl_ui_obj_clean(s);

	/* a color picture keeps its colors: the lower half of the weather icon is the blue cloud */
	o = zl_ui_image_create(s, &own_color_weather_48);
	zl_ui_set_pos(o, 20, 20);
	zl_ui_sim_wait(50);
	uint32_t c = sim.fb[(o->a.y0 + 36) * 240 + o->a.x0 + 26] & 0xFFFFFF;
	CHECK(c == 0x90A4C8, "cloud color %06X", (unsigned)c);
	zl_ui_sim_close(&sim);
	printf("svg icons: %d checks, %d failed\n", checks, fails);
	return fails != 0;
}
