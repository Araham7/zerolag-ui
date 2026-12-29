/* test_panel.c: PIN entry, swipe to unlock, tank, alarm list and log view.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"

static void pin(zl_ui_sim *sim)
{
	zl_ui_obj *p = zl_ui_pin_create(fresh(), 4);
	zl_ui_pin_set_ok(p, false);                                     /* first without the OK button */
	zl_ui_set_cb(p, on_ev, NULL);
	zl_ui_sim_wait(20);
	int w = zl_ui_width(p), h = zl_ui_height(p) - 32;            /* theme.touch of the small screen */
	zl_ui_sim_tap(p->a.x0 + w / 6, p->a.y1 - h * 7 / 8);            /* 1 */
	CHECK(!strcmp(zl_ui_pin_get(p), "1") && changed == 1 && !ready, "tap on 1: '%s'", zl_ui_pin_get(p));
	uint32_t px = drawn();
	zl_ui_sim_tap(p->a.x0 + w / 2, p->a.y1 - h / 8);                /* 0 */
	CHECK(drawn() - px < (uint32_t)(w * zl_ui_height(p)) * 2 / 3, "a key draws itself and the dots: %u px", drawn() - px);
	zl_ui_sim_tap(p->a.x0 + w / 6, p->a.y1 - h / 8);                /* the empty place */
	CHECK(!strcmp(zl_ui_pin_get(p), "10"), "0 and the empty place: '%s'", zl_ui_pin_get(p));
	zl_ui_sim_tap(p->a.x1 - w / 6, p->a.y1 - h / 8);
	CHECK(!strcmp(zl_ui_pin_get(p), "1"), "backspace");
	zl_ui_focus(p);
	zl_ui_key('2'); zl_ui_key('x'); zl_ui_key('3'); zl_ui_key('4'); zl_ui_key('5');
	CHECK(!strcmp(zl_ui_pin_get(p), "1234") && ready == 1, "keys, stops at 4 digits: '%s' %d", zl_ui_pin_get(p), ready);
	zl_ui_pin_result(p, false); zl_ui_sim_wait(130);
	CHECK(!zl_ui_pin_get(p)[0] && same_as_full(sim), "wrong: empty, shakes");
	zl_ui_sim_wait(600);
	CHECK(same_as_full(sim), "pin: partial = full redraw");
	zl_ui_key('7'); zl_ui_pin_result(p, true);
	CHECK(!zl_ui_pin_get(p)[0], "right: empty");
	p = zl_ui_pin_create(fresh(), 4); zl_ui_set_cb(p, on_ev, NULL); zl_ui_focus(p); zl_ui_sim_wait(20); ready = 0;   /* it has one by itself */
	zl_ui_sim_tap(p->a.x0 + w / 6, p->a.y1 - h / 8);
	CHECK(ready == 0, "OK button without a digit does nothing");
	zl_ui_key('1'); zl_ui_key('2'); zl_ui_key('3'); zl_ui_key('4'); zl_ui_sim_wait(20);
	CHECK(ready == 0 && same_as_full(sim), "with an OK button the last digit is not the end; it is lit");
	zl_ui_sim_tap(p->a.x0 + w / 6, p->a.y1 - h / 8);
	CHECK(ready == 1 && !strcmp(zl_ui_pin_get(p), "1234"), "OK button: '%s' %d", zl_ui_pin_get(p), ready);
	zl_ui_sim_tap(p->a.x0 + w / 2, p->a.y1 - h / 8); zl_ui_focus(p); zl_ui_key(ZL_UI_KEY_ENTER);
	CHECK(ready == 2 && !strcmp(zl_ui_pin_get(p), "1234"), "Enter is OK, once: '%s' %d", zl_ui_pin_get(p), ready);
	zl_ui_pin_result(p, true); zl_ui_sim_wait(20);
	CHECK(same_as_full(sim), "right: the OK button is dim again");
	CHECK(zl_ui_pin_create(NULL, 99) != NULL, "too many digits");
	zl_ui_sim_wait(20);
}

static void swipe(zl_ui_sim *sim)
{
	zl_ui_obj *s = zl_ui_swipe_create(fresh(), "Swipe to unlock");
	zl_ui_set_cb(s, on_ev, NULL);
	zl_ui_sim_wait(20);
	int k = s->a.x0 + 15, y = cy(s);
	zl_ui_sim_tap(s->a.x1 - 10, y);
	zl_ui_sim_drag(cx(s), y, s->a.x1 - 2, y, 6); zl_ui_sim_wait(300);
	CHECK(!ready, "a tap or drag beside the knob does nothing");
	zl_ui_sim_drag(k, y, cx(s), y, 6); zl_ui_sim_wait(300);
	CHECK(!ready && same_as_full(sim), "half way: goes back");
	zl_ui_sim_drag(k, y, s->a.x1 + 5, y, 8); zl_ui_sim_wait(50);
	CHECK(ready == 1 && same_as_full(sim), "to the end: READY %d", ready);
	zl_ui_sim_drag(k, y, s->a.x1, y, 8);
	CHECK(ready == 1, "only once");
	zl_ui_swipe_reset(s); zl_ui_sim_wait(300);
	zl_ui_sim_drag(k, y, s->a.x1, y, 8);
	CHECK(ready == 2, "again after the reset");
	zl_ui_swipe_reset(s); zl_ui_sim_wait(300);
	zl_ui_focus(s);
	for (int i = 0; i < 4; i++) zl_ui_key(ZL_UI_KEY_RIGHT);
	CHECK(ready == 3, "with keys");
}

static void tank(zl_ui_sim *sim)
{
	zl_ui_obj *t = zl_ui_tank_create(fresh(), 0, 1000, 500, "L");
	zl_ui_set_size(t, 120, 200);
	zl_ui_tank_set_limits(t, 100, 900);
	zl_ui_sim_wait(20);
	uint32_t p = drawn();
	zl_ui_set_value(t, 520, false); zl_ui_sim_wait(20);
	CHECK(drawn() - p > 0 && drawn() - p < 120 * 200 / 3, "a small change draws a band: %u px", drawn() - p);
	CHECK(same_as_full(sim), "tank: partial = full redraw");
	static const int v[] = { 1000, 0, 95, 100, 101, 899, 901, -50, 5000, 333 };
	for (size_t i = 0; i < sizeof v / sizeof *v; i++) { zl_ui_set_value(t, v[i], false); zl_ui_sim_wait(20); CHECK(same_as_full(sim), "tank at %d", v[i]); }
	zl_ui_set_size(t, 60, 40); zl_ui_sim_wait(20);
	CHECK(same_as_full(sim), "very small tank");
	zl_ui_tank_create(NULL, 5, 5, 5, NULL); zl_ui_tank_create(NULL, INT32_MIN, INT32_MAX, 0, "x"); zl_ui_sim_wait(20);
}

static void alarms(zl_ui_sim *sim)
{
	zl_ui_obj *a = zl_ui_alarms_create(fresh());
	zl_ui_set_cb(a, on_ev, NULL);
	zl_ui_alarms_raise(a, 1, ZL_UI_ALARM_WARNING, "Oil low", "10:01");
	zl_ui_alarms_raise(a, 2, ZL_UI_ALARM_ERROR, "Motor too hot, the machine was stopped", "10:02");
	zl_ui_alarms_raise(a, 2, ZL_UI_ALARM_ERROR, "Motor too hot, the machine was stopped", "10:05");
	zl_ui_sim_wait(20);
	CHECK(zl_ui_alarms_count(a, false) == 2 && zl_ui_alarms_count(a, true) == 2, "the same alarm is not listed twice");
	zl_ui_obj *top = zl_ui_child(a, 0);
	uint32_t p = drawn();
	zl_ui_sim_wait(1000);
	CHECK(drawn() - p > 0 && drawn() - p < 8 * 24 * 24, "blinking draws only the marks: %u px", drawn() - p);
	CHECK(same_as_full(sim), "alarms: partial = full redraw");
	zl_ui_sim_tap(cx(top), cy(top));
	CHECK(changed == 1 && last == 2 && zl_ui_alarms_count(a, true) == 1, "tap = seen, id %d", last);
	zl_ui_sim_tap(cx(top), cy(top));
	CHECK(changed == 1, "seen only once");
	zl_ui_alarms_gone(a, 1); zl_ui_sim_wait(20);
	CHECK(zl_ui_alarms_count(a, false) == 2, "gone but not seen: stays");
	zl_ui_alarms_gone(a, 2); zl_ui_sim_wait(20);
	CHECK(zl_ui_alarms_count(a, false) == 1, "gone and seen: leaves the list");
	zl_ui_alarms_raise(a, 1, ZL_UI_ALARM_WARNING, "Oil low", "10:09"); zl_ui_alarms_ack(a, 1); zl_ui_sim_wait(20);
	CHECK(zl_ui_alarms_count(a, false) == 1 && !zl_ui_alarms_count(a, true), "back again, then seen");
	for (int i = 10; i < 30; i++) zl_ui_alarms_raise(a, i, (uint8_t)(i % 3), "Door open", NULL);
	for (int i = 10; i < 20; i++) zl_ui_alarms_gone(a, i);
	zl_ui_alarms_gone(a, 777); zl_ui_alarms_ack(a, 777); zl_ui_sim_wait(20);
	CHECK(zl_ui_alarms_count(a, false) == 21, "many");
	zl_ui_alarms_ack(a, -1); zl_ui_sim_wait(20);
	CHECK(zl_ui_alarms_count(a, false) == 11 && !zl_ui_alarms_count(a, true) && same_as_full(sim), "all seen: %d", zl_ui_alarms_count(a, false));
}

static void logs(zl_ui_sim *sim)
{
	zl_ui_obj *l = zl_ui_log_create(fresh(), 40, 30);
	zl_ui_set_size(l, 230, 150);
	zl_ui_sim_wait(20);
	zl_ui_mem_info m0, m1;
	zl_ui_mem_get(&m0);
	for (int i = 0; i < 100; i++) zl_ui_log_addf(l, (uint8_t)(i % 5), "%03d line of the machine log that is too long", i);
	zl_ui_log_add(l, 0, "one\ntwo\n"); zl_ui_log_add(l, 0, ""); zl_ui_log_add(l, 0, "tab\there");
	zl_ui_mem_get(&m1);
	CHECK(m0.used == m1.used, "lines take no more memory");
	zl_ui_sim_wait(20);
	CHECK(same_as_full(sim), "log: newest lines");
	uint32_t *a = malloc(240 * 320 * 4), diff = 0;
	zl_ui_sim_drag(100, 60, 100, 120, 6); zl_ui_sim_wait(20);
	memcpy(a, sim->fb, 240 * 320 * 4);
	zl_ui_log_add(l, 0, "new"); zl_ui_sim_wait(20);
	for (int y = 20; y < 130; y++) for (int x = 10; x < 200; x++) diff += a[y * 240 + x] != sim->fb[y * 240 + x];
	free(a);
	CHECK(!diff, "looking back: the text stands still, %u px differ", diff);
	zl_ui_focus(l);
	zl_ui_key(ZL_UI_KEY_HOME); zl_ui_sim_wait(20);
	for (int i = 0; i < 60; i++) zl_ui_log_add(l, 0, "fill");     /* the ring turns under the view */
	zl_ui_key(ZL_UI_KEY_END); zl_ui_key(ZL_UI_KEY_UP); zl_ui_key(ZL_UI_KEY_DOWN); zl_ui_sim_wait(20);
	CHECK(same_as_full(sim), "log: keys");
	zl_ui_log_clear(l); zl_ui_sim_wait(20);
	zl_ui_log_create(NULL, 0, 0); zl_ui_log_add(l, 0, "\xE0\xA4\x95\xE0\xA4\x95\xE0\xA4\x95\xE0\xA4\x95\xE0\xA4\x95\xE0\xA4\x95\xE0\xA4\x95\xE0\xA4\x95\xE0\xA4\x95\xE0\xA4\x95\xE0\xA4\x95"); zl_ui_sim_wait(20);
	CHECK(same_as_full(sim), "log: cleared, a cut in a long letter");
	CHECK(!zl_ui_log_create(NULL, 2000, 250), "too big for the pool: NULL");
}

static void all(zl_ui_sim *sim) { pin(sim); swipe(sim); tank(sim); alarms(sim); logs(sim); }
int main(void) { return run_tests("test_panel", all); }
