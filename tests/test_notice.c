/* test_notice.c: marquee, big number, scroll bar and alert banner on the host simulator.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t pool[256 * 1024];
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int changed, cancelled, clicked, last;
static void on_ev(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_VALUE_CHANGED) { changed++; last = (int)zl_ui_get_value(o); }
	if (e->code == ZL_UI_EV_CANCEL) cancelled++;
	if (e->code == ZL_UI_EV_CLICKED) clicked++;
}
static int cx(zl_ui_obj *o) { return (o->a.x0 + o->a.x1) / 2; }
static int cy(zl_ui_obj *o) { return (o->a.y0 + o->a.y1) / 2; }
static uint32_t drawn(void) { return zl_ui_stats_get()->px_drawn; }

/* What the partial redraws left on the screen must be the same as a full redraw. */
static bool same_as_full(zl_ui_sim *sim)
{
	size_t n = (size_t)sim->disp.w * sim->disp.h * 4;
	uint32_t *inc = malloc(n);
	memcpy(inc, sim->fb, n);
	zl_ui_area all = { 0, 0, sim->disp.w, sim->disp.h };
	zl_ui_invalidate_area(&all);
	zl_ui_refresh();
	bool ok = !memcmp(inc, sim->fb, n);
	free(inc);
	return ok;
}

static zl_ui_obj *fresh(void)
{
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj_clean(s);
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 8, 8);
	return s;
}

static void marquee(zl_ui_sim *sim)
{
	zl_ui_obj *s = fresh();
	zl_ui_obj *m = zl_ui_marquee_create(s, "Short");
	zl_ui_sim_wait(100);
	uint32_t p = drawn();
	zl_ui_sim_wait(3000);
	CHECK(drawn() == p, "text that fits stands still (%u px drawn)", drawn() - p);
	zl_ui_marquee_set_text(m, "A long line of news that is much wider than this small screen, so it has to scroll\nto the end");
	zl_ui_sim_wait(1000);
	p = drawn();
	zl_ui_sim_wait(100);
	CHECK(drawn() == p, "rests at the start");
	uint32_t f = zl_ui_stats_get()->frames;
	zl_ui_sim_wait(2000);
	f = zl_ui_stats_get()->frames - f;
	CHECK(f > 20, "moves (%u frames)", f);
	CHECK((drawn() - p) / f <= (uint32_t)(zl_ui_width(m) * zl_ui_height(m)), "redraws only its own box: %u px a frame", (drawn() - p) / f);
	CHECK(same_as_full(sim), "moving marquee: partial = full redraw");
	zl_ui_marquee_set_speed(m, 0);
	zl_ui_sim_wait(50); p = drawn(); zl_ui_sim_wait(2000);
	CHECK(drawn() == p, "speed 0 stands still");
	zl_ui_marquee_set_speed(m, 200);
	zl_ui_sim_wait(1500); p = drawn(); zl_ui_sim_wait(200);
	CHECK(drawn() != p, "moves again");
	zl_ui_set_hidden(m, true);
	zl_ui_sim_wait(50); p = drawn(); zl_ui_sim_wait(1000);
	CHECK(drawn() == p, "hidden: nothing is drawn");
	zl_ui_set_hidden(m, false);
	/* Urdu: rests with its start at the right edge */
	zl_ui_font_add(&zl_ui_font_arab_14);
	zl_ui_marquee_set_text(m, "یہ ایک لمبی خبر ہے جو اس چھوٹی اسکرین سے کہیں زیادہ چوڑی ہے اس لیے چلتی رہے گی");
	zl_ui_marquee_set_speed(m, -1);
	zl_ui_sim_wait(100);
	int ink = 0;
	for (int y = m->a.y0; y < m->a.y1; y++) for (int x = m->a.x1 - 12; x < m->a.x1; x++) ink += sim->fb[y * sim->disp.w + x] != sim->fb[0];
	CHECK(ink > 0, "right to left text starts at the right edge");
	zl_ui_sim_wait(4000);
	CHECK(same_as_full(sim), "moving Urdu marquee: partial = full redraw");
	zl_ui_font_clear();
}

static void bignum(zl_ui_sim *sim)
{
	zl_ui_obj *s = fresh();
	zl_ui_obj *b = zl_ui_bignum_create(s, 235, 1, ZL_UI_SYM_DEGREE "C");
	zl_ui_sim_wait(50);
	uint32_t p = drawn();
	zl_ui_set_value(b, 236, false);
	zl_ui_sim_wait(20);
	int one = (int)(drawn() - p), h = zl_ui_height(b), dig = zl_ui_text_width("0", b->st.font, 1);
	CHECK(one > 0 && one <= (dig + 2) * h, "23.5 to 23.6 draws one digit: %d px of %d", one, zl_ui_width(b) * h);
	CHECK(same_as_full(sim), "one digit: partial = full redraw");
	p = drawn();
	zl_ui_set_value(b, 236, false); zl_ui_sim_wait(20);
	CHECK(drawn() == p, "same value draws nothing");
	static const int32_t v[] = { 99, 100, -5, -128, 1000, 9, 0, INT32_MIN, INT32_MAX, 235 };
	for (int i = 0; i < 10; i++) {
		zl_ui_set_value(b, v[i], false); zl_ui_sim_wait(20);
		CHECK(zl_ui_get_value(b) == v[i] && same_as_full(sim), "value %d: partial = full redraw", (int)v[i]);
	}
	zl_ui_set_text_align(b, ZL_UI_ALIGN_RIGHT);
	zl_ui_set_value(b, 987, true); zl_ui_sim_wait(400);
	CHECK(zl_ui_get_value(b) == 987 && same_as_full(sim), "animated count");
	zl_ui_bignum_set_unit(b, "km/h"); zl_ui_sim_wait(20);
	CHECK(same_as_full(sim), "new unit");
	zl_ui_set_font(b, &zl_ui_font_num_64); zl_ui_sim_wait(20);
	CHECK(zl_ui_height(b) == zl_ui_font_num_64.line_h, "64 px digits");
}

static void scrollbar(zl_ui_sim *sim)
{
	/* own numbers */
	zl_ui_obj *s = fresh();
	zl_ui_obj *h = zl_ui_scrollbar_create(s, false);
	zl_ui_set_cb(h, on_ev, NULL);
	zl_ui_scrollbar_set(h, 1000, 250, 0);
	zl_ui_sim_wait(50);
	uint32_t p = drawn();
	zl_ui_set_value(h, 10, false); zl_ui_sim_wait(20);
	CHECK(drawn() - p < (uint32_t)(zl_ui_width(h) * zl_ui_height(h) / 2), "a small move draws only the thumb: %u px", drawn() - p);
	zl_ui_set_value(h, 0, false);
	changed = 0;
	zl_ui_sim_drag(h->a.x0 + 5, cy(h), h->a.x1 + 40, cy(h), 8);
	CHECK(changed > 0 && last == 750, "dragged to the end: %d after %d events", last, changed);
	zl_ui_sim_tap(cx(h), cy(h));
	CHECK(last > 330 && last < 420, "tap beside the thumb: %d", last);
	zl_ui_scrollbar_set(h, 200, 250, 0); zl_ui_sim_wait(20);
	CHECK(zl_ui_get_value(h) == 0 && same_as_full(sim), "everything fits: hidden");

	/* following a list */
	s = fresh();
	zl_ui_obj *r = zl_ui_obj_create(s);
	zl_ui_set_size(r, ZL_UI_FILL, 160);
	zl_ui_set_layout(r, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_obj *sb = zl_ui_scrollbar_create(r, true);      /* laid out before its list */
	zl_ui_obj *l = zl_ui_list_create(r);
	zl_ui_set_size(l, 150, ZL_UI_FILL);
	zl_ui_scrollbar_attach(sb, l);
	for (int i = 0; i < 20; i++) zl_ui_list_add(l, NULL, "Row", NULL);
	zl_ui_sim_wait(50);
	zl_ui_scroll_to(l, 0, 60, false); zl_ui_sim_wait(20);
	CHECK(l->scroll_y == 60 && zl_ui_get_value(sb) == 60, "bar follows the list: %d", (int)zl_ui_get_value(sb));
	CHECK(same_as_full(sim), "following: partial = full redraw");
	zl_ui_sim_drag(cx(sb), sb->a.y0 + 20, cx(sb), sb->a.y1 + 50, 8);
	zl_ui_area in = l->a;
	CHECK(l->scroll_y > 60 && l->scroll_y >= l->content_h - (in.y1 - in.y0) && zl_ui_get_value(sb) == l->scroll_y, "dragging moves the list to its end: %d", l->scroll_y);
	zl_ui_set_value(sb, 30, true); zl_ui_sim_wait(400);
	CHECK(l->scroll_y == 30, "set_value moves the list: %d", l->scroll_y);
	zl_ui_focus(sb); zl_ui_key(ZL_UI_KEY_HOME);
	CHECK(l->scroll_y == 0, "Home key");
	zl_ui_list_add(l, NULL, "One more", NULL); zl_ui_sim_wait(20);
	zl_ui_key(ZL_UI_KEY_END); zl_ui_sim_wait(20);
	CHECK(zl_ui_get_value(sb) == l->scroll_y && same_as_full(sim), "longer list, End key");
	zl_ui_obj_clean(l); zl_ui_sim_wait(20);
	CHECK(l->scroll_y == 0 && zl_ui_get_value(sb) == 0 && same_as_full(sim), "empty list: bar hidden");
	zl_ui_obj_del(l); zl_ui_sim_wait(20);                  /* the bar must forget it */
	zl_ui_set_value(sb, 5, false); zl_ui_sim_wait(20);
	zl_ui_scrollbar_set(sb, 100, 10, 50); zl_ui_sim_wait(20);
	CHECK(zl_ui_get_value(sb) == 50 && same_as_full(sim), "works on its own after its list is deleted");
	/* bar deleted before the target, and two bars on one object */
	zl_ui_obj *t = zl_ui_obj_create(s), *b2 = zl_ui_scrollbar_create(s, true);
	zl_ui_scrollbar_attach(sb, t); zl_ui_scrollbar_attach(b2, t);
	zl_ui_obj_del(sb);
	CHECK(t->own_bar, "second bar still follows");
	zl_ui_obj_del(b2);
	CHECK(!t->own_bar, "no bar left");
	zl_ui_obj_del(t); zl_ui_sim_wait(20);
}

static void alert(zl_ui_sim *sim)
{
	zl_ui_obj *s = fresh();
	zl_ui_obj *a = zl_ui_alert_create(s, ZL_UI_ALERT_ERROR, "Motor too hot. Stop the machine and let it cool down before the next run.", true);
	zl_ui_obj *b = zl_ui_alert_create(s, ZL_UI_ALERT_INFO, "Short", false);
	zl_ui_set_cb(a, on_ev, NULL);
	zl_ui_sim_wait(50);
	CHECK(zl_ui_height(a) > zl_ui_height(b), "long text wraps: %d and %d px high", zl_ui_height(a), zl_ui_height(b));
	int hb = zl_ui_height(b);
	zl_ui_alert_set(b, ZL_UI_ALERT_WARNING, "Now this one is long too, and needs more than one line on the screen"); zl_ui_sim_wait(20);
	CHECK(zl_ui_height(b) > hb && same_as_full(sim), "new text grows");
	uint32_t f = zl_ui_stats_get()->frames;
	zl_ui_alert_set_blink(a, true);
	zl_ui_sim_wait(4000);
	f = zl_ui_stats_get()->frames - f;
	CHECK(f >= 7 && f <= 10, "blinking draws only at each change: %u frames in 4 s", f);
	zl_ui_alert_set_blink(a, false); zl_ui_sim_wait(20);
	CHECK(same_as_full(sim), "blink off");
	clicked = cancelled = 0;
	zl_ui_sim_tap(a->a.x0 + 40, cy(a));
	CHECK(clicked == 1 && !cancelled, "tap on the text is a click");
	int x = a->a.x1 - 8, y = cy(a);
	zl_ui_pointer((zl_coord)x, (zl_coord)y, true); zl_ui_sim_wait(20);
	zl_ui_pointer((zl_coord)(x - 100), (zl_coord)y, true); zl_ui_pointer((zl_coord)(x - 100), (zl_coord)y, false);
	CHECK(!cancelled, "slid off the close button: stays");
	clicked = 0;
	zl_ui_sim_tap(x, y); zl_ui_sim_wait(20);
	CHECK(cancelled == 1 && !clicked && zl_ui_child_count(s) == 1, "closed: %d cancel, %d click, %d left", cancelled, clicked, zl_ui_child_count(s));
	CHECK(same_as_full(sim), "closed: partial = full redraw");
	a = zl_ui_alert_create(s, ZL_UI_ALERT_SUCCESS, "Saved", true);
	zl_ui_focus(a); zl_ui_key(ZL_UI_KEY_ENTER);
	CHECK(zl_ui_child_count(s) == 1, "Enter closes");
}

int main(void)
{
	static const int fmt[] = { ZL_UI_FMT_XRGB8888, ZL_UI_FMT_RGB565 };
	for (int k = 0; k < 2; k++) {
		zl_ui_sim sim;
		if (zl_ui_sim_open(&sim, 240, 320, fmt[k], k ? 7 : 40, pool, sizeof pool)) return 1;
		zl_ui_mem_info m0, m1;
		zl_ui_sim_wait(20);
		zl_ui_mem_get(&m0);
		marquee(&sim); bignum(&sim); scrollbar(&sim); alert(&sim);
		for (int id = 0; id < ZL_UI_THEME_COUNT; id++) { zl_ui_use_theme((uint8_t)id); zl_ui_sim_wait(20); }
		zl_ui_obj_clean(zl_ui_screen());
		zl_ui_mem_get(&m1);
		CHECK(m0.used == m1.used, "all memory given back: %zu, then %zu", m0.used, m1.used);
		zl_ui_sim_close(&sim);
	}
	printf("test_notice: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
