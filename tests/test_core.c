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

int main(void)
{
	zl_ui_sim sim;
	zl_ui_sim_open(&sim, 480, 800, ZL_UI_FMT_XRGB8888, 40, pool, sizeof pool);
	widgets();
	text();
	scroll();
	memory();
	themes();
	zl_ui_sim_close(&sim);
	partial(ZL_UI_FMT_XRGB8888, 40);
	partial(ZL_UI_FMT_RGB565, 7);
	printf("test_core: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
