/* test_paint.c: the drawing pad: strokes, shapes, bucket, undo, tool bar.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"

#define W 240
#define H 200
static uint16_t px[W * H], old[W * H], was[W * H];
static int count(uint16_t c) { int n = 0; for (int i = 0; i < W * H; i++) n += px[i] == c; return n; }
#define AT(x, y) px[(y) * W + (x)]

int main(int argc, char **argv)
{
	zl_ui_sim sim;
	zl_ui_sim_open(&sim, 240, 320, ZL_UI_FMT_XRGB8888, 40, pool, sizeof pool);
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_NONE, 0, 0, false); zl_ui_set_pad(s, 0, 0);
	zl_ui_obj *o = zl_ui_paint_create(s, W, H, px, old);
	int bar = zl_ui_paint_bar_height();
	zl_ui_set_size(o, W, (zl_coord)(H + bar)); zl_ui_set_cb(o, on_ev, NULL);
	zl_ui_paint_clear(o); zl_ui_sim_wait(20);
	CHECK(count(0xFFFF) == W * H, "white"); changed = 0;
	zl_ui_paint_set_color(o, 0xFF0000); zl_ui_paint_set_size(o, 5);
	zl_ui_sim_drag(20, 20, 200, 20, 10); CHECK(AT(20, 20) == 0xF800 && AT(100, 20) == 0xF800 && AT(200, 20) == 0xF800 && AT(100, 30) == 0xFFFF && changed == 1, "a line of the pen, %d", changed); CHECK(same_as_full(&sim), "pen redraw");
	memcpy(was, px, sizeof px);
	zl_ui_paint_set_tool(o, ZL_UI_PAINT_BOX); zl_ui_paint_set_color(o, 0x0000FF); zl_ui_sim_drag(30, 40, 130, 120, 6); CHECK(AT(30, 80) == 0x001F && AT(129, 80) == 0x001F && AT(80, 80) == 0xFFFF, "a box"); CHECK(same_as_full(&sim), "box redraw");
	zl_ui_paint_set_tool(o, ZL_UI_PAINT_FILL); zl_ui_paint_set_color(o, 0x00FF00); zl_ui_sim_tap(80, 80); CHECK(AT(40, 50) == 0x07E0 && AT(120, 110) == 0x07E0 && AT(150, 80) == 0xFFFF && AT(30, 80) == 0x001F, "the bucket stays in the box");
	CHECK(zl_ui_paint_undo(o) && AT(80, 80) == 0xFFFF, "undo"); CHECK(zl_ui_paint_undo(o) && AT(80, 80) == 0x07E0, "and back"); zl_ui_sim_wait(20); CHECK(same_as_full(&sim), "undo redraw");
	zl_ui_paint_set_tool(o, ZL_UI_PAINT_CIRCLE); zl_ui_paint_set_color(o, 0x000000); zl_ui_sim_drag(150, 60, 230, 140, 6); CHECK(AT(190, 60) == 0 && AT(190, 140) == 0 && AT(190, 100) == 0xFFFF, "a circle"); CHECK(same_as_full(&sim), "circle redraw");
	zl_ui_paint_set_tool(o, ZL_UI_PAINT_ERASER); zl_ui_sim_drag(20, 20, 200, 20, 10); CHECK(count(0xF800) == 0, "the eraser takes all of it");
	zl_ui_paint_set_tool(o, ZL_UI_PAINT_SPRAY); zl_ui_paint_set_color(o, 0xFFFF00); zl_ui_sim_drag(60, 160, 180, 170, 10); CHECK(count(0xFFE0) > 60 && same_as_full(&sim), "spray %d", count(0xFFE0));
	/* a maze: the list is longer than the bucket's, nothing breaks */
	for (int i = 0; i < W * H; i++) px[i] = (i % W & 1) && i / W % 7 ? 0 : 0xFFFF;
	zl_ui_paint_set_tool(o, ZL_UI_PAINT_FILL); zl_ui_sim_tap(100, 0); CHECK(count(0xFFE0) > 1000, "maze");
	/* the bar: tool, color, size, clear */
	int kh = bar / 2, y1 = H + kh / 2, y2 = H + kh + kh / 2; zl_ui_paint_clear(o);
	zl_ui_sim_tap(12, y1); zl_ui_sim_tap(12 + 24 * 3, y2); zl_ui_sim_drag(50, 50, 90, 50, 4); CHECK(AT(70, 50) != 0xFFFF && AT(70, 50) != 0, "the red of the bar"); zl_ui_sim_wait(20); if (argc > 1) zl_ui_sim_png(&sim, argv[1]);
	zl_ui_sim_tap(12 + 24 * 9, y1); CHECK(count(0xFFFF) == W * H && same_as_full(&sim), "clear"); zl_ui_sim_tap(12 + 24 * 8, y1); CHECK(count(0xFFFF) < W * H, "undo of the bar");
	/* at the edges and out of it */
	zl_ui_paint_set_tool(o, ZL_UI_PAINT_PEN); zl_ui_paint_set_size(o, 40); zl_ui_sim_drag(0, 0, 239, 199, 8); zl_ui_sim_drag(120, 190, 120, 310, 6); CHECK(same_as_full(&sim), "edges");
	zl_ui_obj_del(o); o = zl_ui_paint_create(s, W, H, NULL, NULL); zl_ui_set_size(o, W, H); zl_ui_sim_drag(10, 10, 50, 50, 3); CHECK(!zl_ui_paint_undo(o), "no memory: nothing happens"); zl_ui_obj_del(o);
	printf("test_paint: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
