/* test_look.c: looks of single widgets (gradient, shadow, outline, border sides, states,
 * transition) and label extras (spacing, lines, colored pieces).
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"
static zl_ui_sim sim;
static uint32_t px(int x, int y) { return sim.fb[y * sim.disp.w + x] & 0xffffff; }
static int near_(uint32_t a, uint32_t b, int d) { for (int i = 0; i < 24; i += 8) { int v = (int)(a >> i & 255) - (int)(b >> i & 255); if (v > d || v < -d) return 0; } return 1; }
#define PX(x, y, c) CHECK(near_(px(x, y), c, 14), "at %d,%d: %06x, want %06x", x, y, (unsigned)px(x, y), (unsigned)(c))

int main(void)
{
	(void)on_ev;
	zl_ui_mem_info m0, m1;
	zl_ui_sim_open(&sim, 400, 300, ZL_UI_FMT_XRGB8888, 20, pool, sizeof pool);
	zl_ui_use_theme(ZL_UI_THEME_LIGHT); zl_ui_sim_wait(50); zl_ui_mem_get(&m0);
	uint32_t bg = px(5, 5);

	zl_ui_obj *b = zl_ui_button_create(NULL, NULL); zl_ui_set_pos(b, 100, 100); zl_ui_set_size(b, 101, 81);
	zl_ui_gradient g = { ZL_UI_GRAD_LINEAR, 3, 0, { 0xff0000, 0x00ff00, 0x0000ff }, { 0, 128, 255 } };
	zl_ui_look_radius(b, 0, 0); zl_ui_look_shadow(b, 0, 0, 0, 0, 0, 0);
	zl_ui_look_gradient(b, 0, &g); zl_ui_sim_wait(30);
	PX(101, 140, 0xff0000); PX(150, 140, 0x00ff00); PX(199, 140, 0x0000ff); PX(125, 105, px(125, 175));
	g.angle = 90; zl_ui_look_gradient(b, 0, &g); zl_ui_sim_wait(30); PX(150, 101, 0xff0000); PX(150, 140, 0x00ff00); PX(150, 179, 0x0000ff); CHECK(same_as_full(&sim), "linear");
	g.kind = ZL_UI_GRAD_RADIAL; g.stops = 2; g.at[1] = 255; zl_ui_look_gradient(b, 0, &g); zl_ui_sim_wait(30); PX(150, 140, 0xff0000); PX(101, 101, 0x00ff00); PX(199, 179, 0x00ff00);
	g.kind = ZL_UI_GRAD_CONIC; g.angle = 0; zl_ui_look_gradient(b, 0, &g); zl_ui_sim_wait(30); PX(195, 142, 0xff0000); PX(195, 138, 0x00ff00); PX(105, 140, 0x808000);
	/* shadow to one side, outline with a gap, one border side */
	zl_ui_look_fill(b, 0, 0xffffff); zl_ui_look_shadow(b, 0, 0xff0000, 255, 4, 20, 0); zl_ui_sim_wait(30);
	PX(212, 140, 0xff0000); PX(90, 140, bg); PX(150, 92, bg); CHECK(same_as_full(&sim), "shadow");
	zl_ui_look_shadow(b, 0, 0, 0, 0, 0, 0); zl_ui_look_outline(b, 0, 0x00aa00, 3, 5); zl_ui_sim_wait(30);
	PX(93, 140, 0x00aa00); PX(97, 140, bg); PX(150, 187, 0x00aa00); PX(212, 140, bg);
	zl_ui_look_outline(b, 0, 0, 0, 0); zl_ui_look_border(b, 0, 0x0000ff, 4, ZL_UI_SIDE_BOTTOM | ZL_UI_SIDE_LEFT); zl_ui_sim_wait(30);
	PX(150, 178, 0x0000ff); PX(101, 140, 0x0000ff); PX(150, 101, 0xffffff); PX(199, 140, 0xffffff); CHECK(same_as_full(&sim), "border");
	/* states */
	zl_ui_look_fill(b, ZL_UI_STATE_PRESSED, 0x00ff00); zl_ui_look_fill(b, ZL_UI_STATE_DISABLED, 0x808080); zl_ui_look_opa(b, ZL_UI_STATE_DISABLED, 255);
	zl_ui_pointer(150, 140, true); zl_ui_sim_wait(20); PX(150, 140, 0x00ff00); zl_ui_pointer(150, 140, false); zl_ui_sim_wait(20); PX(150, 140, 0xffffff);
	zl_ui_look_fill(b, 0, 0x000000); zl_ui_look_transition(b, 200);
	zl_ui_sim_wait(30); zl_ui_pointer(150, 140, true); zl_ui_sim_wait(16); zl_ui_sim_wait(100); CHECK((px(150, 140) >> 8 & 255) > 80 && (px(150, 140) >> 8 & 255) < 190, "halfway %06x", (unsigned)px(150, 140));
	zl_ui_sim_wait(150); PX(150, 140, 0x00ff00); CHECK(same_as_full(&sim), "after the change");
	zl_ui_pointer(150, 140, false); zl_ui_sim_wait(300); PX(150, 140, 0x000000);
	zl_ui_use_theme(ZL_UI_THEME_DARK); zl_ui_sim_wait(400); PX(150, 140, 0x000000);
	zl_ui_look_clear(b); zl_ui_sim_wait(30); CHECK(near_(px(150, 140), zl_ui_theme_get()->primary, 10), "cleared"); CHECK(same_as_full(&sim), "clear");
	zl_ui_look_fill(b, 0, 0x123456); zl_ui_obj_del(b); zl_ui_sim_wait(30); zl_ui_mem_get(&m1); CHECK(m1.used == m0.used, "pool %u %u", (unsigned)m0.used, (unsigned)m1.used);

	/* labels */
	zl_ui_obj *l = zl_ui_label_create(NULL, "ABCDEF"); zl_ui_set_pos(l, 10, 10); zl_ui_sim_wait(30);
	int w0 = l->a.x1 - l->a.x0; zl_ui_label_set_spacing(l, 5, 0); zl_ui_sim_wait(30); CHECK(l->a.x1 - l->a.x0 == w0 + 30, "letters %d %d", w0, l->a.x1 - l->a.x0);
	zl_ui_label_set_text(l, "A\nB\nC"); zl_ui_sim_wait(30); int h0 = l->a.y1 - l->a.y0; zl_ui_label_set_spacing(l, 0, 7); zl_ui_sim_wait(30); CHECK(l->a.y1 - l->a.y0 == h0 + 14, "lines %d %d", h0, l->a.y1 - l->a.y0);
	zl_ui_label_set_spacing(l, 0, 0); zl_ui_label_set_markup(l, true); zl_ui_label_set_text(l, "aa[#ff0000]HHH[/]bb [[x"); zl_ui_sim_wait(30);
	CHECK(!strcmp(zl_ui_label_get_text(l), "aaHHHbb [x"), "%s", zl_ui_label_get_text(l));
	int red = 0; for (int y = 0; y < 60; y++) for (int x = 0; x < 200; x++) red += near_(px(x, y), 0xff0000, 20); CHECK(red > 10, "red pixels %d", red);
	zl_ui_label_set_markup(l, false); CHECK(!strcmp(zl_ui_label_get_text(l), "aa[#ff0000]HHH[/]bb [[x"), "raw again");
	zl_ui_label_set_text(l, "HH"); zl_ui_set_text_color(l, 0x00ff00); zl_ui_sim_wait(30); int g0 = 0, g1 = 0;
	for (int i = 0; i < 400 * 300; i++) g0 += (sim.fb[i] & 0xffffff) == 0x00ff00;
	zl_ui_label_set_decor(l, ZL_UI_UNDERLINE); zl_ui_sim_wait(30);
	for (int i = 0; i < 400 * 300; i++) g1 += (sim.fb[i] & 0xffffff) == 0x00ff00;
	CHECK(g1 >= g0 + (l->a.x1 - l->a.x0), "underline %d %d", g0, g1); CHECK(same_as_full(&sim), "label");
	zl_ui_obj_del(l); zl_ui_sim_wait(30); zl_ui_mem_get(&m1); CHECK(m1.used == m0.used, "pool after labels %u %u", (unsigned)m0.used, (unsigned)m1.used);
	printf("test_look: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
