/* test_hold.c: widgets that hold others: group box, grid box, split view, drawer, popup,
 * carousel, wizard, side tabs.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"

static void place(zl_ui_obj *o, int x, int y, int w, int h) { zl_ui_set_pos(o, (zl_coord)x, (zl_coord)y); zl_ui_set_size(o, (zl_coord)w, (zl_coord)h); }
static zl_ui_obj *btn(zl_ui_obj *page) { zl_ui_obj *b = zl_ui_button_create(page, "In"); place(b, 5, 5, 60, 30); return b; }
/* the page is where zl_ui_hold_room says, and what is in it can be touched */
static void in_place(zl_ui_obj *o, int page, zl_ui_obj *b, const char *what)
{
	zl_ui_area r;
	zl_ui_hold_room(o, page, &r);
	zl_ui_obj *p = zl_ui_hold_page(o, page);
	CHECK(p->a.x0 == o->a.x0 + r.x0 && p->a.y0 == o->a.y0 + r.y0 && p->a.x1 == o->a.x0 + r.x1 && p->a.y1 == o->a.y0 + r.y1, "%s: page at %d %d, room %d %d", what, p->a.x0, p->a.y0, r.x0, r.y0);
	int n = clicked;
	zl_ui_set_cb(b, on_ev, NULL); zl_ui_sim_tap(cx(b), cy(b));
	CHECK(clicked == n + 1, "%s: the button in it is clicked", what);
}
static zl_ui_obj *watch(zl_ui_obj *o) { zl_ui_set_cb(o, on_ev, NULL); zl_ui_sim_wait(30); changed = ready = 0; last = -1; return o; }

int main(void)
{
	zl_ui_sim sim;
	zl_ui_sim_open(&sim, 480, 480, ZL_UI_FMT_XRGB8888, 40, pool, sizeof pool);
	zl_ui_obj *s = zl_ui_screen(), *b, *c, *o;
	zl_ui_set_layout(s, ZL_UI_LAYOUT_NONE, 0, 0, false); zl_ui_set_pad(s, 0, 0);
	zl_ui_mem_info m0, m1;
	zl_ui_mem_get(&m0);

	o = zl_ui_groupbox_create(s, "Motor"); place(o, 10, 10, 200, 120); b = btn(zl_ui_hold_page(o, 0)); watch(o); in_place(o, 0, b, "group box"); zl_ui_obj_del(o);

	o = zl_ui_gridbox_create(s, 3, 6); place(o, 0, 0, 306, 200); zl_ui_obj *g[4];
	for (int i = 0; i < 4; i++) { g[i] = zl_ui_button_create(o, "x"); g[i]->h = 40; }
	zl_ui_sim_wait(20); CHECK(g[0]->a.y0 == g[2]->a.y0 && g[3]->a.y0 > g[0]->a.y1 - 1 && g[3]->a.x0 == g[0]->a.x0 && g[1]->a.x0 == g[0]->a.x1 + 6, "three columns"); zl_ui_obj_del(o);

	for (int v = 0; v < 2; v++) {
		o = zl_ui_split_create(s, v, 50); place(o, 10, 10, 300, 300); b = btn(zl_ui_hold_page(o, 0)); c = btn(zl_ui_hold_page(o, 1)); watch(o);
		in_place(o, 0, b, "split 1"); in_place(o, 1, c, "split 2");
		zl_ui_sim_drag(160, 160, v ? 160 : 220, v ? 220 : 160, 8); zl_ui_sim_wait(20);
		CHECK(zl_ui_get_value(o) >= 69 && zl_ui_get_value(o) <= 71 && changed > 0, "divider dragged to %d", (int)zl_ui_get_value(o));
		in_place(o, 1, c, "split 2 after"); CHECK(same_as_full(&sim), "split redraw");
		zl_ui_sim_drag(160, 160, 10, 10, 8); int before = zl_ui_get_value(o); zl_ui_sim_drag(60, 60, 200, 200, 8); CHECK(zl_ui_get_value(o) == before, "only the divider drags"); zl_ui_obj_del(o);
	}

	static const int P[4][4] = { { 0, 0, 200, 480 }, { 280, 0, 200, 480 }, { 0, 0, 480, 160 }, { 0, 320, 480, 160 } }, AWAY[4][2] = { { -150, 0 }, { 150, 0 }, { 0, -120 }, { 0, 120 } };
	for (int e = 0; e < 4; e++) {
		o = zl_ui_drawer_create(s, (uint8_t)e, false); place(o, P[e][0], P[e][1], P[e][2], P[e][3]); b = btn(zl_ui_hold_page(o, 0)); watch(o);
		CHECK(!zl_ui_get_value(o) && zl_ui_has_flag(o, ZL_UI_HIDDEN), "drawer %d starts closed", e);
		zl_ui_set_value(o, 1, true); zl_ui_sim_wait(60); CHECK(o->a.x0 != P[e][0] || o->a.y0 != P[e][1], "slides"); zl_ui_sim_wait(400);
		CHECK(o->a.x0 == P[e][0] && o->a.y0 == P[e][1] && !changed && same_as_full(&sim), "drawer %d is at its place", e); in_place(o, 0, b, "drawer");
		int mx = cx(o), my = cy(o); zl_ui_sim_drag(mx, my, mx + AWAY[e][0], my + AWAY[e][1], 6); zl_ui_sim_wait(400);
		CHECK(!zl_ui_get_value(o) && changed == 1 && zl_ui_has_flag(o, ZL_UI_HIDDEN) && same_as_full(&sim), "drawer %d pushed away", e);
		zl_ui_set_value(o, 1, true); zl_ui_sim_wait(400); CHECK(o->a.x0 == P[e][0] && o->a.y0 == P[e][1], "and again at its place");
		zl_ui_sim_tap(e == 0 ? 400 : 60, e == 3 ? 60 : 400); zl_ui_sim_wait(400); CHECK(!zl_ui_get_value(o), "a tap beside it closes"); zl_ui_sim_wait(20); CHECK(same_as_full(&sim), "gone"); zl_ui_obj_del(o); zl_ui_obj_clean(s);
	}

	o = zl_ui_popup_create(s, "Really?", true); place(o, 100, 100, 260, 200); b = btn(zl_ui_hold_page(o, 0)); watch(o); in_place(o, 0, b, "popup");
	zl_ui_sim_tap(o->a.x1 - 10, o->a.y0 + 10); zl_ui_sim_wait(20); CHECK(!zl_ui_get_value(o) && changed == 1 && same_as_full(&sim), "the cross closes"); zl_ui_set_value(o, 1, true); zl_ui_sim_wait(20); zl_ui_obj_del(o); zl_ui_sim_wait(20); CHECK(same_as_full(&sim), "deleted while open"); zl_ui_obj_clean(s);

	o = zl_ui_carousel_create(s, 0); place(o, 10, 10, 300, 200); b = btn(zl_ui_hold_add(o, NULL, NULL)); c = btn(zl_ui_hold_add(o, NULL, NULL)); zl_ui_hold_add(o, NULL, NULL); watch(o); in_place(o, 0, b, "carousel 1");
	zl_ui_sim_drag(250, 100, 60, 100, 6); zl_ui_sim_wait(500); CHECK(zl_ui_get_value(o) == 1 && last == 1 && same_as_full(&sim), "to page 2: %d", (int)zl_ui_get_value(o)); in_place(o, 1, c, "carousel 2");
	zl_ui_set_value(o, 2, true); zl_ui_sim_wait(400); zl_ui_sim_drag(250, 100, 60, 100, 6); zl_ui_sim_wait(400); CHECK(zl_ui_get_value(o) == 2, "stops at the last"); zl_ui_obj_del(o);
	o = zl_ui_carousel_create(s, 600); place(o, 10, 10, 300, 200); zl_ui_hold_add(o, NULL, NULL); zl_ui_hold_add(o, NULL, NULL); watch(o); zl_ui_sim_wait(800); CHECK(zl_ui_get_value(o) == 1, "by itself"); zl_ui_sim_wait(600); CHECK(zl_ui_get_value(o) == 0, "and round: %d", (int)zl_ui_get_value(o)); zl_ui_obj_del(o);

	o = zl_ui_wizard_create(s, "Back", "Next", "Finish"); place(o, 10, 10, 300, 300); b = btn(zl_ui_hold_add(o, NULL, "Wi-Fi")); c = btn(zl_ui_hold_add(o, NULL, "Name")); watch(o); in_place(o, 0, b, "wizard 1");
	zl_ui_sim_tap(290, 295); CHECK(zl_ui_get_value(o) == 1 && !ready, "next"); in_place(o, 1, c, "wizard 2"); zl_ui_sim_tap(290, 295); CHECK(ready == 1, "finish"); zl_ui_sim_tap(30, 295); CHECK(zl_ui_get_value(o) == 0, "back"); zl_ui_sim_wait(20); CHECK(same_as_full(&sim), "wizard redraw"); zl_ui_obj_del(o);

	o = zl_ui_sidetabs_create(s); place(o, 10, 10, 400, 300); b = btn(zl_ui_hold_add(o, ZL_UI_SYM_STAR, "One")); c = btn(zl_ui_hold_add(o, NULL, "Two")); watch(o); in_place(o, 0, b, "side 1");
	zl_ui_sim_tap(30, 10 + zl_ui_theme_get()->touch * 2); CHECK(zl_ui_get_value(o) == 1 && last == 1, "side tab 2"); in_place(o, 1, c, "side 2"); zl_ui_sim_wait(20); CHECK(same_as_full(&sim), "side redraw"); zl_ui_obj_del(o);

	zl_ui_sim_wait(20); zl_ui_mem_get(&m1); CHECK(m1.used <= m0.used + 64, "pool %u %u", (unsigned)m0.used, (unsigned)m1.used);
	printf("test_hold: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
