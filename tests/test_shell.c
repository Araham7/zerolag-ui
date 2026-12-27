/* test_shell.c: app bar, bottom navigation, settings row, tile and notification shade.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"

static void bars(zl_ui_sim *sim)
{
	zl_ui_obj *s = fresh();
	zl_ui_obj *b = zl_ui_appbar_create(s, ZL_UI_SYM_ARROW_L, "A very long title that can not fit in here");
	zl_ui_obj *act = zl_ui_appbar_action(b, ZL_UI_SYM_MENU);
	zl_ui_set_cb(b, on_ev, NULL);
	zl_ui_obj *n = zl_ui_bottomnav_create(s);
	for (int i = 0; i < 4; i++) zl_ui_bottomnav_add(n, ZL_UI_SYM_HOME, "Page");
	zl_ui_set_cb(n, on_ev, NULL);
	zl_ui_sim_wait(20);
	CHECK(act->a.x1 <= b->a.x1 && act->a.x0 > cx(b), "the action stays inside the bar");
	zl_ui_sim_tap(b->a.x0 + 15, cy(b));
	CHECK(cancelled == 1, "back arrow");
	zl_ui_set_cb(act, on_ev, NULL);
	zl_ui_sim_tap(cx(act), cy(act));
	CHECK(clicked == 1, "action clicked");
	zl_ui_sim_tap(n->a.x1 - 10, cy(n));
	CHECK(changed == 1 && last == 3 && zl_ui_get_value(n) == 3, "bottom bar: 4th place, %d", last);
	zl_ui_sim_tap(n->a.x1 - 10, cy(n));
	CHECK(changed == 1, "tap on the chosen one changes nothing");
	uint32_t p = drawn();
	zl_ui_set_value(n, 0, false); zl_ui_sim_wait(20);
	CHECK(drawn() - p <= (uint32_t)(zl_ui_width(n) * zl_ui_height(n) * 6 / 10), "draws two places, not the bar: %u px", drawn() - p);
	zl_ui_bottomnav_badge(n, 2, 120); zl_ui_bottomnav_badge(n, 1, -1); zl_ui_bottomnav_badge(n, 9, 3); zl_ui_sim_wait(20);
	zl_ui_set_value(n, 77, false); zl_ui_sim_wait(20);
	CHECK(zl_ui_get_value(n) == 3 && same_as_full(sim), "bars: partial = full redraw");
}

static void rows(zl_ui_sim *sim)
{
	zl_ui_obj *l = zl_ui_list_create(fresh());
	zl_ui_obj *r = zl_ui_settings_row_create(l, ZL_UI_SYM_BOLT, "Fast mode", "More power");
	zl_ui_obj *sw = zl_ui_settings_row_switch(r, false);
	zl_ui_set_cb(sw, on_ev, NULL);
	zl_ui_obj *v = zl_ui_settings_row_create(l, NULL, "Display", NULL);
	zl_ui_settings_row_value(v, "Auto");
	zl_ui_set_cb(v, on_ev, NULL);
	zl_ui_sim_wait(20);
	zl_ui_sim_tap(r->a.x0 + 30, cy(r));
	CHECK(zl_ui_is_checked(sw) && changed == 1, "tap on the row turns the switch on");
	zl_ui_sim_tap(cx(sw), cy(sw));
	CHECK(!zl_ui_is_checked(sw) && changed == 2, "tap on the switch turns it off");
	clicked = 0;
	zl_ui_sim_tap(cx(v), cy(v));
	CHECK(clicked == 1, "row clicked");
	zl_ui_key(ZL_UI_KEY_NEXT); zl_ui_key(ZL_UI_KEY_NEXT);
	zl_ui_focus(r); zl_ui_key(ZL_UI_KEY_ENTER); zl_ui_sim_wait(300);
	CHECK(zl_ui_is_checked(sw), "Enter on the row");
	zl_ui_settings_row_value(v, "A longer value text here"); zl_ui_settings_row_set_detail(r, NULL); zl_ui_sim_wait(20);
	CHECK(same_as_full(sim), "rows: partial = full redraw");
	zl_ui_obj *t = zl_ui_tile_create(zl_ui_screen(), ZL_UI_SYM_SUN, "Torch", false);
	zl_ui_set_cb(t, on_ev, NULL); changed = 0;
	zl_ui_sim_wait(20); zl_ui_sim_tap(cx(t), cy(t));
	CHECK(zl_ui_is_checked(t) && changed == 1, "tile on");
	zl_ui_tile_set_detail(t, "On"); zl_ui_sim_wait(20);
	CHECK(same_as_full(sim), "tile: partial = full redraw");
}

static void shade(zl_ui_sim *sim)
{
	zl_ui_obj *s = fresh();
	zl_ui_obj *b = zl_ui_button_create(s, "Below");
	zl_ui_set_cb(b, on_ev, NULL);
	zl_ui_obj *sh = zl_ui_shade_create();
	zl_ui_obj *q = zl_ui_tile_create(zl_ui_shade_tiles(sh), ZL_UI_SYM_SUN, "Torch", false);
	zl_ui_obj *n1 = zl_ui_shade_notify(sh, ZL_UI_SYM_STAR, "One", "Text of the first note, long enough to need two lines here", "9:00");
	zl_ui_obj *n2 = zl_ui_shade_notify(sh, NULL, "Two", NULL, NULL);
	zl_ui_sim_wait(20);
	CHECK(!zl_ui_shade_is_open(sh) && same_as_full(sim), "closed");
	zl_ui_key(ZL_UI_KEY_NEXT);
	CHECK(zl_ui_focused() == b, "closed: keys go to the screen below");
	zl_ui_sim_tap(cx(b), b->a.y1 - 4);
	CHECK(clicked == 1, "closed: the screen below takes touches");
	zl_ui_sim_drag(120, 3, 120, 260, 8); zl_ui_sim_wait(400);
	CHECK(zl_ui_shade_is_open(sh) && sh->a.y0 == 0, "pulled down: open, y %d", sh->a.y0);
	CHECK(n2->a.y0 < n1->a.y0, "the newest note is on top");
	CHECK(same_as_full(sim), "open: partial = full redraw");
	zl_ui_sim_tap(cx(q), cy(q));
	CHECK(zl_ui_is_checked(q), "tile inside");
	zl_ui_set_cb(n1, on_ev, NULL); zl_ui_set_cb(n2, on_ev, NULL);
	clicked = cancelled = 0;
	zl_ui_sim_tap(cx(n1), cy(n1));
	CHECK(clicked == 1 && !cancelled, "tap on a note");
	zl_ui_sim_drag(100, cy(n1), 130, cy(n1), 5); zl_ui_sim_wait(400);
	CHECK(clicked == 1 && !cancelled && zl_ui_shade_count(sh) == 2, "small swipe: springs back");
	zl_ui_sim_drag(60, cy(n1), 200, cy(n1), 6); zl_ui_sim_wait(400);
	CHECK(clicked == 1 && cancelled == 1 && zl_ui_shade_count(sh) == 1, "swiped away: %d left", zl_ui_shade_count(sh));
	CHECK(same_as_full(sim), "after the swipe");
	zl_ui_sim_tap(230, 320 - 14); zl_ui_sim_wait(20);
	CHECK(zl_ui_shade_count(sh) == 0 && zl_ui_shade_is_open(sh) && same_as_full(sim), "clear all");
	zl_ui_sim_drag(120, 310, 120, 40, 8); zl_ui_sim_wait(400);
	CHECK(!zl_ui_shade_is_open(sh) && same_as_full(sim), "pushed up: closed");
	for (int i = 0; i < 12; i++) zl_ui_shade_notify(sh, NULL, "Note", "Text", NULL);
	zl_ui_shade_open(sh, true); zl_ui_sim_wait(400);
	zl_ui_obj *nt = zl_ui_shade_notify(sh, NULL, "Newest", "Text", NULL)->parent; zl_ui_sim_wait(20);
	zl_ui_sim_drag(120, 220, 120, 120, 6); zl_ui_sim_wait(500);
	CHECK(nt->scroll_y > 50 && zl_ui_shade_count(sh) == 13, "notes scroll: %d", nt->scroll_y);
	zl_ui_focus(zl_ui_child(nt, 0)); zl_ui_key(ZL_UI_KEY_ESC); zl_ui_sim_wait(400);
	CHECK(!zl_ui_shade_is_open(sh) && same_as_full(sim), "ESC closes");
}

static void all(zl_ui_sim *sim) { bars(sim); rows(sim); shade(sim); }
int main(void) { return run_tests("test_shell", all); }
