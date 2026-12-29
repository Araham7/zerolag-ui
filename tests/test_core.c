/* test_core.c: touch, widgets, memory and partial-redraw checks on the host simulator. */
#include "zl_ui_sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t pool[256 * 1024];
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int clicks;
static void on_click(zl_ui_obj *o, zl_ui_event *e) { (void)o; if (e->code == ZL_UI_EV_CLICKED) clicks++; }
static int cx(zl_ui_obj *o) { return (o->a.x0 + o->a.x1) / 2; }
static int cy(zl_ui_obj *o) { return (o->a.y0 + o->a.y1) / 2; }

static void widgets(void)
{
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 10, 10);
	zl_ui_obj *b = zl_ui_button_create(s, "Tap");
	zl_ui_set_cb(b, on_click, NULL);
	zl_ui_obj *sw = zl_ui_switch_create(s);
	zl_ui_obj *sl = zl_ui_slider_create(s, 0, 100, 0);
	zl_ui_obj *r1 = zl_ui_radio_create(s, "A"), *r2 = zl_ui_radio_create(s, "B");
	zl_ui_obj *dd = zl_ui_dropdown_create(s, "One\nTwo\nThree", 0);
	zl_ui_sim_wait(50);

	zl_ui_sim_tap(cx(b), cy(b));
	CHECK(clicks == 1, "button clicks %d", clicks);

	/* the built-in fonts have the money, dash and quote signs (a missing one would be drawn as '?') */
	{
		const zl_ui_font *fs[] = { &zl_ui_font_12, &zl_ui_font_14, &zl_ui_font_16, &zl_ui_font_20, &zl_ui_font_28, &zl_ui_font_40 };
		static const uint32_t signs[] = { 0x20B9, 0x20AC, 0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D };
		for (int i = 0; i < 6; i++) for (int k = 0; k < 8; k++) {
			bool in = false;
			for (int c = 0; c < fs[i]->count; c++) in |= fs[i]->cp[c] == signs[k];
			CHECK(in, "U+%04X in the %d px font", (unsigned)signs[k], fs[i]->px);
		}
	}
	zl_ui_pointer((zl_coord)cx(b), (zl_coord)cy(b), true); zl_ui_sim_wait(20);
	zl_ui_pointer((zl_coord)(b->a.x1 + 40), (zl_coord)(b->a.y1 + 40), true); zl_ui_pointer((zl_coord)(b->a.x1 + 40), (zl_coord)(b->a.y1 + 40), false);
	CHECK(clicks == 1, "release outside must not click (%d)", clicks);

	zl_ui_sim_tap(cx(sw), cy(sw));
	CHECK(zl_ui_is_checked(sw), "switch on after tap");
	zl_ui_sim_tap(cx(sw), cy(sw));
	CHECK(!zl_ui_is_checked(sw), "switch off after 2nd tap");

	zl_ui_sim_drag(sl->a.x0 + 2, cy(sl), sl->a.x0 + (sl->a.x1 - sl->a.x0) * 3 / 4, cy(sl), 6);
	int v = zl_ui_get_value(sl);
	CHECK(v >= 70 && v <= 80, "slider value after drag to 75%%: %d", v);

	zl_ui_sim_tap(cx(r1), cy(r1)); zl_ui_sim_tap(cx(r2), cy(r2));
	CHECK(!zl_ui_is_checked(r1) && zl_ui_is_checked(r2), "radio B only");

	zl_ui_sim_tap(cx(dd), cy(dd));
	zl_ui_obj *pop = zl_ui_top_layer()->child;
	CHECK(pop != NULL, "dropdown opened");
	if (pop) {
		zl_ui_obj *list = pop->child, *row = zl_ui_child(list, 2);
		zl_ui_sim_tap(cx(row), cy(row));
		CHECK(zl_ui_get_selected(dd) == 2, "dropdown picked %d", zl_ui_get_selected(dd));
		CHECK(zl_ui_top_layer()->child == NULL, "dropdown closed");
	}
	/* keys: focus moves, enter clicks */
	zl_ui_key(ZL_UI_KEY_NEXT);
	CHECK(zl_ui_focused() == b, "first focus is the button");
	zl_ui_key(ZL_UI_KEY_ENTER);
	CHECK(clicks == 2, "enter clicks the button (%d)", clicks);
	zl_ui_obj_clean(s);
}

static void text(void)
{
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj *ta = zl_ui_textarea_create(s, "type", true);
	zl_ui_obj *kb = zl_ui_keyboard_create(s, ta);
	zl_ui_sim_wait(20);
	const char *word = "hi";
	for (const char *p = word; *p; p++)
		for (int i = 0; i < 40; i++) if (!strcmp(zl_ui_buttons_text(kb, i), (char[]){ *p, 0 })) { zl_ui_send(kb, ZL_UI_EV_VALUE_CHANGED, i); break; }
	CHECK(!strcmp(zl_ui_textarea_get_text(ta), "hi"), "keyboard typed '%s'", zl_ui_textarea_get_text(ta));
	zl_ui_focus(ta);
	zl_ui_key(0x0939);                                  /* Hindi letter: UTF-8 stays whole */
	zl_ui_key(ZL_UI_KEY_BACKSPACE);
	CHECK(!strcmp(zl_ui_textarea_get_text(ta), "hi"), "backspace removed the whole UTF-8 char: '%s'", zl_ui_textarea_get_text(ta));
	zl_ui_obj_clean(s);
}

static void scroll(void)
{
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj *l = zl_ui_list_create(s);
	zl_ui_set_size(l, ZL_UI_FILL, 200);
	for (int i = 0; i < 30; i++) zl_ui_list_add(l, NULL, "Item", NULL);
	zl_ui_sim_wait(20);
	zl_ui_sim_drag(cx(l), l->a.y1 - 10, cx(l), l->a.y0 + 10, 10);
	CHECK(l->scroll_y > 100, "list scrolled %d", l->scroll_y);
	zl_ui_obj *tv = zl_ui_tabview_create(NULL);
	zl_ui_tabview_add(tv, "A"); zl_ui_tabview_add(tv, "B");
	zl_ui_obj_del(l);
	zl_ui_sim_wait(20);
	zl_ui_obj *bar = tv->child;
	zl_ui_sim_tap(bar->a.x0 + (bar->a.x1 - bar->a.x0) * 3 / 4, cy(bar));
	zl_ui_sim_wait(400);
	CHECK(zl_ui_get_selected(tv) == 1, "tab B selected (%d)", zl_ui_get_selected(tv));
	zl_ui_obj_clean(s);
}

static void memory(void)
{
	zl_ui_sim_wait(20);
	zl_ui_mem_info a, b;
	zl_ui_mem_get(&a);
	for (int k = 0; k < 50; k++) {
		zl_ui_obj *c = zl_ui_card_create(NULL);
		zl_ui_label_create(c, "Some text");
		zl_ui_chart_series(zl_ui_chart_create(c, ZL_UI_CHART_LINE, 32), 0xff0000);
		zl_ui_textarea_set_text(zl_ui_textarea_create(c, "x", false), "hello world");
		zl_ui_keyboard_create(c, NULL);
		zl_ui_table_set(zl_ui_table_create(c, 3, 3), 1, 1, "x");
		zl_ui_sim_wait(10);
		zl_ui_obj_del(c);
	}
	zl_ui_sim_wait(20);
	zl_ui_mem_get(&b);
	CHECK(a.used == b.used, "memory back after 50 create/delete: %zu -> %zu", a.used, b.used);
}


/* Deleting inside callbacks: zl_ui_obj_clean() from a timer or a click used to loop
 * forever. Objects are now freed when the callback returns; the tree must stay usable. */
static int rebuilds, deletes_seen;
static zl_ui_obj *rebuilt_btn;
static void rebuild(zl_ui_obj *scr, int n)
{
	zl_ui_obj_clean(scr);                              /* the call that used to hang */
	for (int i = 0; i < n; i++) zl_ui_label_create(scr, "row");
	rebuilt_btn = zl_ui_button_create(scr, "Again");
	rebuilds++;
}
static void timer_rebuild(void *u) { (void)u; rebuild(zl_ui_screen(), 20); }
static void click_rebuild(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code != ZL_UI_EV_CLICKED) return;
	zl_ui_obj *scr = zl_ui_screen();
	rebuild(scr, 15);                                  /* o itself is deleted here */
	CHECK(zl_ui_child_count(scr) == 16, "new children only, right after clean: %d", zl_ui_child_count(scr));
	CHECK(zl_ui_child(scr, 0) != o, "first child is a new one");
	zl_ui_set_cb(rebuilt_btn, click_rebuild, NULL);
}
static void on_delete_kill_next(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code != ZL_UI_EV_DELETE) return;
	deletes_seen++;
	if (o->next) zl_ui_obj_del(o->next);               /* a DELETE handler deletes its sibling */
}
static void del_self(zl_ui_obj *o, zl_ui_event *e) { if (e->code == ZL_UI_EV_CLICKED) { zl_ui_obj_del(o); zl_ui_obj_del(o); } }
static void many_screens_timer(void *u)
{
	zl_ui_obj **scr = u;                               /* more subtrees than the table holds */
	for (int i = 0; i < 20; i++) zl_ui_obj_clean(scr[i]);
}

static void deferred_delete(void)
{
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj_clean(s);
	zl_ui_sim_wait(20);
	zl_ui_mem_info a, b;
	zl_ui_mem_get(&a);

	int t = zl_ui_timer_add(10, timer_rebuild, NULL);
	zl_ui_sim_wait(35);                                /* about 3 runs, each cleans 21 objects */
	zl_ui_timer_del(t);
	CHECK(rebuilds >= 3, "timer rebuilt the screen %d times", rebuilds);
	CHECK(zl_ui_child_count(s) == 21, "screen has the last build only: %d", zl_ui_child_count(s));

	zl_ui_set_cb(rebuilt_btn, click_rebuild, NULL);
	zl_ui_sim_wait(20);
	for (int k = 0; k < 3; k++) { int r = rebuilds; zl_ui_sim_tap(cx(rebuilt_btn), cy(rebuilt_btn)); CHECK(rebuilds == r + 1, "tap %d rebuilt", k); }

	zl_ui_obj_clean(s);
	zl_ui_obj *row = zl_ui_obj_create(s);
	for (int i = 0; i < 5; i++) zl_ui_set_cb(zl_ui_label_create(row, "x"), on_delete_kill_next, NULL);
	zl_ui_obj *me = zl_ui_button_create(s, "Bye");
	zl_ui_set_cb(me, del_self, NULL);
	zl_ui_sim_wait(20);
	zl_ui_sim_tap(cx(me), cy(me));
	CHECK(zl_ui_child_count(s) == 1, "button deleted itself (twice, safely)");
	zl_ui_obj_del(row);
	CHECK(deletes_seen == 5, "each label got one DELETE: %d", deletes_seen);

	zl_ui_obj *scr[20];
	for (int i = 0; i < 20; i++) { scr[i] = zl_ui_screen_create(); for (int j = 0; j < 4; j++) zl_ui_label_create(scr[i], "y"); }
	t = zl_ui_timer_add(5, many_screens_timer, scr);
	zl_ui_sim_wait(8);
	zl_ui_timer_del(t);
	int left = 0;
	for (int i = 0; i < 20; i++) { left += zl_ui_child_count(scr[i]); zl_ui_obj_del(scr[i]); }
	CHECK(left == 0, "20 screens cleaned from one timer: %d left", left);

	zl_ui_obj_clean(s);
	zl_ui_sim_wait(20);
	zl_ui_mem_get(&b);
	CHECK(a.used == b.used, "memory back after deletes inside callbacks: %zu -> %zu", a.used, b.used);
}


/* Keyboard: in dark themes every key has its own visible shape (it used to be the same
 * colour as the keyboard), and the space bar shows a space sign. */
static void keyboard_look(const zl_ui_sim *sim)
{
	zl_ui_use_theme(ZL_UI_THEME_DARK);
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj_clean(s);
	zl_ui_obj *k = zl_ui_keyboard_create(s, NULL);
	zl_ui_sim_wait(30);
	zl_color panel = k->st.bg, muted = zl_ui_theme_get()->muted;
	size_t same = 0, all = 0;
	for (int y = k->a.y0; y < k->a.y1; y++)
		for (int x = k->a.x0; x < k->a.x1; x++, all++) same += (sim->fb[y * sim->disp.w + x] & 0xffffff) == panel;
	CHECK(same * 2 < all, "dark keyboard: keys stand out (%zu of %zu pixels are panel colour)", same, all);
	int cx0 = (k->a.x0 + k->a.x1) / 2, found = 0;
	for (int y = k->a.y1 - (k->a.y1 - k->a.y0) / 4; y < k->a.y1; y++)
		found |= (sim->fb[y * sim->disp.w + cx0] & 0xffffff) == muted;
	CHECK(found, "space bar shows its sign");
	zl_ui_obj_del(k);
	zl_ui_use_theme(ZL_UI_THEME_LIGHT);
}

/* Partial redraw must give exactly the same picture as drawing everything again. */
static void partial(int fmt, int rows)
{
	zl_ui_sim sim;
	zl_ui_sim_open(&sim, 320, 480, fmt, rows, pool, sizeof pool);
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 8, 8);
	zl_ui_obj *sl = zl_ui_slider_create(s, 0, 100, 10);
	zl_ui_obj *sw = zl_ui_switch_create(s);
	zl_ui_obj *ar = zl_ui_arc_create(s, 0, 100, 20);
	zl_ui_obj *l = zl_ui_list_create(s);
	zl_ui_set_size(l, ZL_UI_FILL, 150);
	for (int i = 0; i < 20; i++) zl_ui_list_add(l, ZL_UI_SYM_STAR, "Row", "x");
	zl_ui_obj *c = zl_ui_card_create(s);
	zl_ui_obj *lab = zl_ui_label_create(c, "count 0");
	zl_ui_sim_wait(50);
	for (int k = 0; k < 40; k++) {
		zl_ui_set_value(sl, (k * 37) % 100, false);
		zl_ui_set_value(ar, (k * 53) % 100, false);
		zl_ui_label_set_textf(lab, "count %d%s", k, k % 3 ? "" : " and longer");
		if (k % 7 == 0) zl_ui_sim_tap(cx(sw), cy(sw));
		if (k % 9 == 0) zl_ui_sim_drag(cx(l), l->a.y1 - 5, cx(l), l->a.y1 - 40, 3);
		zl_ui_sim_wait(20);
	}
	zl_ui_sim_wait(600);
	size_t n = (size_t)320 * 480;
	uint32_t *inc = malloc(n * 4);
	memcpy(inc, sim.fb, n * 4);
	zl_ui_area all = { 0, 0, 320, 480 };
	zl_ui_invalidate_area(&all);
	zl_ui_refresh();
	size_t diff = 0;
	for (size_t i = 0; i < n; i++) diff += inc[i] != sim.fb[i];
	CHECK(diff == 0, "partial redraw differs from full redraw in %zu pixels (fmt %d, %d rows)", diff, fmt, rows);
	if (diff) { zl_ui_sim_png(&sim, "screenshots/test-partial-full.png"); memcpy(sim.fb, inc, n * 4); zl_ui_sim_png(&sim, "screenshots/test-partial-inc.png"); }
	free(inc);
	zl_ui_sim_close(&sim);
}

static void themes(void)
{
	zl_ui_obj *b = zl_ui_button_create(NULL, "Theme");
	zl_ui_sim_wait(20);
	int names = 1;
	for (const char *p = zl_ui_theme_names(); *p; p++) names += *p == '\n';
	CHECK(names == ZL_UI_THEME_COUNT, "theme names %d", names);
	for (int id = 0; id < ZL_UI_THEME_COUNT; id++) {
		zl_ui_use_theme((uint8_t)id);
		zl_ui_sim_wait(20);
		zl_ui_theme t; zl_ui_theme_preset(&t, 480, 800, (uint8_t)id);
		CHECK(zl_ui_theme_get()->bg == t.bg && zl_ui_screen()->st.bg == t.bg, "theme %d applied to the screen", id);
		CHECK(b->st.bg == t.primary, "theme %d restyled the button", id);
	}
	zl_ui_use_theme(ZL_UI_THEME_LIGHT);
	zl_ui_obj_del(b);
}

/* a text color reaches the texts inside; without one nothing changes */
static int count_px(zl_ui_sim *s, uint32_t c) { int n = 0; for (int i = 0; i < 480 * 800; i++) n += (((const uint32_t *)s->fb)[i] & 0xFFFFFF) == c; return n; }
static void text_color(zl_ui_sim *sim)
{
	const uint32_t C = 0xff00ff;
	zl_ui_use_theme(ZL_UI_THEME_DARK);
	zl_ui_obj_clean(zl_ui_screen());
	zl_ui_obj *box = zl_ui_obj_create(zl_ui_screen()), *in = zl_ui_obj_create(box);
	zl_ui_set_layout(box, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_START, false);
	zl_ui_label_create(in, "Inner"); zl_ui_obj *own = zl_ui_label_create(box, "Own");
	zl_ui_sim_wait(50);
	CHECK(!count_px(sim, C), "no color yet");
	zl_ui_set_text_color(box, C); zl_ui_invalidate(zl_ui_screen()); zl_ui_sim_wait(50);
	int both = count_px(sim, C);
	CHECK(both > 20, "the color reaches a label two levels down: %d", both);
	zl_ui_set_text_color(own, 0x00ff00); zl_ui_sim_wait(50);
	CHECK(count_px(sim, C) < both && count_px(sim, C) > 0 && count_px(sim, 0x00ff00) > 5, "a label's own color wins");
	zl_ui_obj_clean(zl_ui_screen());
	zl_ui_obj *w[] = { zl_ui_clock_create(zl_ui_screen(), 10, 10, 30), zl_ui_calendar_create(zl_ui_screen(), 2026, 12, 28), zl_ui_pin_create(zl_ui_screen(), 4), zl_ui_buttons_create(zl_ui_screen(), "1\n2\n3") };
	for (int i = 0; i < 4; i++) {
		for (int k = 0; k < 4; k++) zl_ui_set_hidden(w[k], k != i);
		zl_ui_set_text_color(w[i], C); zl_ui_sim_wait(50);
		CHECK(count_px(sim, C) > 5, "widget %d draws its text in the color", i);
	}
	zl_ui_obj_clean(zl_ui_screen());
	zl_ui_use_theme(ZL_UI_THEME_LIGHT);
}

/* colors of single parts (zl_ui_set_color) */
static void part_colors(zl_ui_sim *sim)
{
	const uint32_t C = 0xff00ff, K = 0x00ffff;
	zl_ui_mem_info m0, m1;
	zl_ui_use_theme(ZL_UI_THEME_DARK);
	zl_ui_obj_clean(zl_ui_screen()); zl_ui_sim_wait(50);
	zl_ui_mem_get(&m0);
	zl_ui_set_layout(zl_ui_screen(), ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_START, false);
	zl_ui_obj *a = zl_ui_slider_create(zl_ui_screen(), 0, 100, 50), *b = zl_ui_slider_create(zl_ui_screen(), 0, 100, 50);
	zl_ui_set_size(a, 200, 30); zl_ui_set_size(b, 200, 30);
	CHECK(zl_ui_set_color(a, ZL_UI_C_PRIMARY, C) && zl_ui_set_color(a, ZL_UI_C_KNOB, K), "set");
	zl_ui_sim_wait(50);
	int n = count_px(sim, C);
	CHECK(n > 100 && count_px(sim, K) > 50, "filled part %d, knob %d", n, count_px(sim, K));
	CHECK(b->st.accent == zl_ui_theme_get()->primary && zl_ui_theme_get()->primary != C, "the other slider and the theme keep theirs");
	zl_ui_use_theme(ZL_UI_THEME_LIGHT); zl_ui_sim_wait(50);
	CHECK(count_px(sim, C) > 100 && b->st.accent == zl_ui_theme_get()->primary, "stays after a theme switch");
	zl_ui_set_color(a, ZL_UI_C_PRIMARY, 0x123456); zl_ui_sim_wait(50);
	CHECK(!count_px(sim, C) && count_px(sim, 0x123456) > 100, "changed again");
	zl_ui_clear_colors(a); zl_ui_sim_wait(50);
	CHECK(!count_px(sim, 0x123456) && !count_px(sim, K) && a->st.accent == b->st.accent, "back to the theme");
	zl_ui_obj *r[4]; for (int i = 0; i < 4; i++) { r[i] = zl_ui_button_create(zl_ui_screen(), "x"); zl_ui_set_color(r[i], ZL_UI_C_BACK, C); }
	zl_ui_sim_wait(50); CHECK(count_px(sim, C) > 400, "button faces");
	/* a container colors what is inside, a widget's own color wins, and one made later follows */
	zl_ui_obj_clean(zl_ui_screen());
	zl_ui_obj *box = zl_ui_obj_create(zl_ui_screen()); zl_ui_set_size(box, 300, 200);
	zl_ui_obj *x = zl_ui_button_create(box, "in"), *y = zl_ui_button_create(box, "own"); zl_ui_set_pos(y, 0, 60);
	zl_ui_set_color(y, ZL_UI_C_PRIMARY, K); zl_ui_set_color(box, ZL_UI_C_PRIMARY, C);
	zl_ui_obj *z = zl_ui_button_create(box, "later"); zl_ui_set_pos(z, 0, 120); zl_ui_sim_wait(50);
	CHECK(x->st.bg == C && y->st.bg == K && z->st.bg == C, "%06x %06x %06x", (unsigned)x->st.bg, (unsigned)y->st.bg, (unsigned)z->st.bg);
	zl_ui_use_theme(ZL_UI_THEME_DARK); zl_ui_sim_wait(50);
	CHECK(x->st.bg == C && y->st.bg == K && z->st.bg == C, "the same after a theme switch: %06x %06x %06x", (unsigned)x->st.bg, (unsigned)y->st.bg, (unsigned)z->st.bg);
	/* a chip that is on shows the chosen color, and its own face again when it is off */
	zl_ui_obj *ch = zl_ui_chip_create(zl_ui_screen(), "chip", false); zl_ui_set_pos(ch, 0, 300); zl_ui_set_color(ch, ZL_UI_C_BACK, C); zl_ui_sim_wait(50);
	zl_ui_sim_tap(cx(ch), cy(ch)); zl_ui_sim_wait(50); CHECK(ch->st.bg == zl_ui_theme_get()->primary, "chip on");
	zl_ui_sim_tap(cx(ch), cy(ch)); zl_ui_sim_wait(50); CHECK(ch->st.bg == C, "chip off again");
	zl_ui_obj_clean(zl_ui_screen()); zl_ui_sim_wait(50);
	zl_ui_mem_get(&m1);
	CHECK(m1.used == m0.used, "nothing left in the pool: %u, %u", (unsigned)m0.used, (unsigned)m1.used);
	zl_ui_use_theme(ZL_UI_THEME_LIGHT);
}

static int32_t par; static int n_par, row_clicks;
static void on_par(zl_ui_obj *o, zl_ui_event *e) { (void)o; if (e->code == ZL_UI_EV_VALUE_CHANGED) { par = e->param; n_par++; } }
static void on_row(zl_ui_obj *o, zl_ui_event *e) { (void)o; if (e->code == ZL_UI_EV_CLICKED) row_clicks++; }
static void test_joystick_and_rows(void)
{
	int x, y;
	zl_ui_obj_clean(zl_ui_screen());
	zl_ui_obj *j = zl_ui_joystick_create(zl_ui_screen());
	zl_ui_set_cb(j, on_par, NULL); zl_ui_sim_wait(20); n_par = 0;
	int cx = (j->a.x0 + j->a.x1) / 2, cy = (j->a.y0 + j->a.y1) / 2;
	zl_ui_pointer((zl_coord)(cx + 15), (zl_coord)cy, true); zl_ui_sim_wait(20);
	zl_ui_joystick_get(j, &x, &y);
	CHECK(x > 20 && y == 0 && n_par == 1 && (int16_t)par == x, "joystick right: %d, %d, param %d", x, y, (int16_t)par);
	zl_ui_pointer((zl_coord)(cx + 15), (zl_coord)(cy - 15), true); zl_ui_sim_wait(20);
	zl_ui_joystick_get(j, &x, &y);
	CHECK(y < -20 && par >> 16 == y, "and up: %d, param %d", y, (int)(par >> 16));
	zl_ui_pointer((zl_coord)(cx + 15), (zl_coord)(cy - 15), false);
	zl_ui_joystick_get(j, &x, &y);
	CHECK(x == 0 && y == 0 && par == 0, "let go: 0, 0 at once: %d, %d, param %d", x, y, (int)par);
	zl_ui_sim_wait(300);
	zl_ui_obj_clean(zl_ui_screen());
	zl_ui_obj *l = zl_ui_list_create(zl_ui_screen()), *r = NULL;
	zl_ui_list_section(l, "S"); zl_ui_list_add(l, NULL, "a", NULL); zl_ui_list_section(l, "T"); r = zl_ui_list_add(l, NULL, "b", NULL);
	zl_ui_set_cb(l, on_par, NULL); zl_ui_set_cb(r, on_row, NULL); zl_ui_sim_wait(20); n_par = 0;
	zl_ui_sim_tap((r->a.x0 + r->a.x1) / 2, (r->a.y0 + r->a.y1) / 2);
	CHECK(n_par == 1 && par == 1 && row_clicks == 1, "list: row %d, %d events", (int)par, n_par);
	zl_ui_obj_clean(zl_ui_screen());
	zl_ui_obj *m = zl_ui_menu_create(zl_ui_screen(), "M"), *a = zl_ui_menu_link(zl_ui_menu_root(m), NULL, "x", NULL);
	(void)a; zl_ui_obj *b = zl_ui_menu_link(zl_ui_menu_root(m), NULL, "y", NULL);
	zl_ui_set_cb(m, on_par, NULL); zl_ui_sim_wait(20); n_par = 0;
	zl_ui_sim_tap((b->a.x0 + b->a.x1) / 2, (b->a.y0 + b->a.y1) / 2);
	CHECK(n_par == 1 && par == 1, "menu: link %d, %d events", (int)par, n_par);
	zl_ui_obj_clean(zl_ui_screen());
}

int main(void)
{
	zl_ui_sim sim;
	zl_ui_sim_open(&sim, 480, 800, ZL_UI_FMT_XRGB8888, 40, pool, sizeof pool);
	widgets();
	text();
	scroll();
	memory();
	deferred_delete();
	keyboard_look(&sim);
	themes();
	text_color(&sim);
	part_colors(&sim);
	test_joystick_and_rows();
	zl_ui_sim_close(&sim);
	partial(ZL_UI_FMT_XRGB8888, 40);
	partial(ZL_UI_FMT_RGB565, 7);
	printf("test_core: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
