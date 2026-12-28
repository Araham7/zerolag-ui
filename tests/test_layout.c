/* test_layout.c: grid, margins, smallest / biggest size, right to left, mouse, two fingers,
 * focus group. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"
static int n[40]; static int32_t par[40];
static void count(zl_ui_obj *o, zl_ui_event *e) { (void)o; if (e->code < 40) { n[e->code]++; par[e->code] = e->param; } }
#define AT(o, X, Y, W, H) CHECK((o)->a.x0 == (X) && (o)->a.y0 == (Y) && (o)->a.x1 - (o)->a.x0 == (W) && (o)->a.y1 - (o)->a.y0 == (H), "at %d,%d %dx%d", (o)->a.x0, (o)->a.y0, (o)->a.x1 - (o)->a.x0, (o)->a.y1 - (o)->a.y0)
static zl_ui_obj *box(zl_ui_obj *p, int w, int h) { zl_ui_obj *o = zl_ui_obj_create(p); zl_ui_set_size(o, (zl_coord)w, (zl_coord)h); return o; }

int main(void)
{
	(void)on_ev;
	zl_ui_sim sim; zl_ui_mem_info m0, m1;
	zl_ui_sim_open(&sim, 400, 300, ZL_UI_FMT_RGB565, 20, pool, sizeof pool); zl_ui_set_pad(zl_ui_screen(), 0, 0); zl_ui_sim_wait(30); zl_ui_mem_get(&m0);
	zl_ui_obj *g = box(NULL, 300, 200); zl_ui_set_pad(g, 0, 10); zl_ui_set_pos(g, 50, 40);
	const zl_coord cols[] = { 60, ZL_UI_FR(1), ZL_UI_FR(2) }, rows[] = { ZL_UI_CONTENT, ZL_UI_FR(1) };
	CHECK(zl_ui_set_grid(g, cols, 3, rows, 2), "grid");
	zl_ui_obj *a = box(g, 20, 30), *b = box(g, 20, 20), *c = box(g, 20, 20), *d = box(g, 20, 20);
	zl_ui_set_cell(d, 1, 1, 2, 1); zl_ui_set_cell_place(b, ZL_UI_PLACE_END, ZL_UI_PLACE_CENTER); zl_ui_sim_wait(20);
	AT(a, 50, 40, 60, 30); AT(b, 173, 45, 20, 20); AT(c, 203, 40, 147, 30); AT(d, 120, 80, 230, 160);
	zl_ui_set_margin(d, 5, 6, 7, 8); zl_ui_sim_wait(20); AT(d, 125, 86, 218, 146);
	zl_ui_set_rtl(g, true); zl_ui_sim_wait(20); AT(a, 290, 40, 60, 30); AT(c, 50, 40, 147, 30); CHECK(same_as_full(&sim), "mirrored"); zl_ui_set_rtl(g, false);
	zl_ui_obj *z = zl_ui_obj_create(NULL); zl_ui_set_size(z, ZL_UI_CONTENT, ZL_UI_CONTENT); zl_ui_set_pad(z, 0, 4); const zl_coord two[] = { ZL_UI_CONTENT, ZL_UI_CONTENT }; zl_ui_set_grid(z, two, 2, NULL, 0); for (int i = 0; i < 5; i++) box(z, 20 + i * 10, 10); zl_ui_sim_wait(20); CHECK(z->a.x1 - z->a.x0 == 60 + 50 + 4 && z->a.y1 - z->a.y0 == 38, "as big as its content %d %d", z->a.x1 - z->a.x0, z->a.y1 - z->a.y0);
	zl_ui_obj_del(z); zl_ui_obj_del(g);
	zl_ui_obj *r = box(NULL, 300, 60); zl_ui_set_pad(r, 0, 5); zl_ui_set_layout(r, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_START, ZL_UI_PLACE_START, false); a = box(r, 40, 20); b = box(r, 40, 20); zl_ui_set_margin(b, 10, 3, 0, 0); c = box(r, 40, 20); zl_ui_set_min_size(c, 0, 33); zl_ui_set_max_size(a, 30, 12); zl_ui_sim_wait(20);
	AT(a, 0, 0, 30, 12); AT(b, 45, 3, 40, 20); AT(c, 90, 0, 40, 33); zl_ui_set_rtl(r, true); zl_ui_sim_wait(20); AT(a, 270, 0, 30, 12); zl_ui_obj_del(r); zl_ui_sim_wait(20); zl_ui_mem_get(&m1); CHECK(m0.used == m1.used, "pool");

	zl_ui_obj *bt = zl_ui_button_create(NULL, "Mouse"); zl_ui_set_pos(bt, 20, 20); zl_ui_set_size(bt, 100, 40); zl_ui_set_cb(bt, count, NULL); zl_ui_look_fill(bt, ZL_UI_STATE_HOVER, 0x00ff00); zl_ui_look_radius(bt, 0, 0); zl_ui_sim_wait(20);
	zl_ui_hover(60, 40); zl_ui_sim_wait(20); CHECK(n[ZL_UI_EV_HOVER_IN] == 1 && (sim.fb[22 * 400 + 25] >> 8 & 255) > 240 && !(sim.fb[22 * 400 + 25] & 255), "over it"); zl_ui_hover(70, 41); CHECK(n[ZL_UI_EV_HOVER_IN] == 1, "once"); zl_ui_hover(200, 200); zl_ui_sim_wait(20); CHECK(n[ZL_UI_EV_HOVER_OUT] == 1 && (sim.fb[22 * 400 + 25] & 255) > 100, "left"); zl_ui_hover(60, 40); zl_ui_obj_del(bt); zl_ui_hover(-1, -1);

	static uint32_t px[40 * 40]; static const zl_ui_image_dsc im = { 40, 40, ZL_UI_IMG_ARGB8888, px };
	zl_ui_obj *i = zl_ui_image_create(NULL, &im); zl_ui_set_size(i, 200, 200); zl_ui_image_set_pinch(i, true); zl_ui_set_cb(i, count, NULL); zl_ui_set_flag(i, ZL_UI_CLICKABLE, true); zl_ui_sim_wait(20); memset(n, 0, sizeof n);
	zl_ui_touch((zl_coord[]){ 80 }, (zl_coord[]){ 100 }, 1); zl_ui_touch((zl_coord[]){ 80, 120 }, (zl_coord[]){ 100, 100 }, 2); zl_ui_touch((zl_coord[]){ 60, 140 }, (zl_coord[]){ 100, 100 }, 2); CHECK(par[ZL_UI_EV_PINCH] == 512 && par[ZL_UI_EV_ROTATE] == 0, "twice as far: %d", (int)par[ZL_UI_EV_PINCH]);
	zl_ui_touch((zl_coord[]){ 100, 100 }, (zl_coord[]){ 60, 140 }, 2); CHECK(par[ZL_UI_EV_ROTATE] == 900, "a quarter turn %d", (int)par[ZL_UI_EV_ROTATE]); zl_ui_touch((zl_coord[]){ 100 }, (zl_coord[]){ 60 }, 1); zl_ui_touch(NULL, NULL, 0); CHECK(!n[ZL_UI_EV_CLICKED], "no click after two fingers");
	zl_ui_touch((zl_coord[]){ 100 }, (zl_coord[]){ 60 }, 1); zl_ui_sim_wait(30); zl_ui_touch(NULL, NULL, 0); CHECK(n[ZL_UI_EV_CLICKED] == 1, "then one finger clicks again"); zl_ui_obj_del(i);

	zl_ui_obj *p = box(NULL, 200, 200), *b1 = zl_ui_button_create(p, "1"), *b2 = zl_ui_button_create(p, "2"), *b3 = zl_ui_button_create(NULL, "3"); (void)b1;
	zl_ui_focus_group(p); for (int k = 0; k < 3; k++) { zl_ui_key(ZL_UI_KEY_NEXT); zl_ui_obj *f = zl_ui_focused(); CHECK(f && f->parent == p, "stays in the group"); } zl_ui_focus_group(NULL); zl_ui_focus(b2); zl_ui_key(ZL_UI_KEY_NEXT); CHECK(zl_ui_focused() == b3, "all again");
	printf("test_layout: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
