/* test_drive.c: scope / strip chart and the CiA 402 drive faceplate.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"
#include "../demos/sim_drive.h"

static void feed(zl_ui_obj *s, int n, int from)
{
	for (int i = from; i < from + n; i++) {
		int16_t v[2] = { (int16_t)((i * 37) % 200 - 100), (int16_t)(i % 60 * 3 - 90) };
		zl_ui_scope_add(s, v);
	}
}

static void scope(zl_ui_sim *sim)
{
	for (int mode = 0; mode < 2; mode++) {
		zl_ui_obj *s = zl_ui_scope_create(fresh(), (uint8_t)mode, 100, -100, 100);
		zl_ui_set_size(s, ZL_UI_FILL, 160);
		zl_ui_set_cb(s, on_ev, NULL);
		zl_ui_scope_add(s, NULL);                              /* no trace yet */
		CHECK(zl_ui_scope_add_trace(s, "A") == 0 && zl_ui_scope_add_trace(s, "Speed") == 1, "traces");
		zl_ui_scope_note(s, "10 ms/div");
		zl_ui_sim_wait(600);
		CHECK(same_as_full(sim), "empty scope %d", mode);
		for (int i = 0; i < 230; i += 7) {
			feed(s, 7, i); zl_ui_sim_wait(20);
			if (!same_as_full(sim)) { CHECK(0, "mode %d: partial = full redraw at %d", mode, i); break; }
		}
		zl_ui_sim_wait(600);
		uint32_t p = drawn();
		feed(s, 1, 500); zl_ui_refresh();
		if (mode) CHECK(drawn() - p > 0 && drawn() - p < 160 * 25, "sweep draws a few columns: %u px", drawn() - p);
		zl_ui_sim_tap(cx(s), cy(s));
		CHECK(changed == 1 && last == 1, "tap = hold");
		zl_ui_sim_wait(600); p = drawn();
		feed(s, 20, 0); zl_ui_sim_wait(600);
		CHECK(drawn() == p, "on hold nothing is drawn: %u px", drawn() - p);
		zl_ui_sim_tap(cx(s), cy(s)); feed(s, 30, 0); zl_ui_sim_wait(600);
		CHECK(last == 0 && same_as_full(sim), "goes on");
		static const int16_t wild[4] = { 32767, -32768, 0, 0 };
		zl_ui_scope_add(s, wild); zl_ui_sim_wait(20);
		CHECK(zl_ui_scope_add_trace(s, NULL) == 2 && zl_ui_scope_add_trace(s, "D") == 3 && zl_ui_scope_add_trace(s, "E") == -1, "at most 4");
		zl_ui_scope_trace_color(s, 3, 0x00ff00); zl_ui_scope_trace_color(s, 9, 0);
		zl_ui_scope_add(s, wild); zl_ui_scope_clear(s); zl_ui_scope_add(s, wild); zl_ui_sim_wait(20);
		CHECK(same_as_full(sim), "values far outside, cleared");
	}
	/* trigger: a full picture stands until the signal rises through 0 */
	zl_ui_obj *s = zl_ui_scope_create(fresh(), ZL_UI_SCOPE_SWEEP, 50, -100, 100);
	zl_ui_set_size(s, ZL_UI_FILL, 160);
	zl_ui_scope_add_trace(s, "A"); zl_ui_scope_trigger(s, 0, 0, false);
	int16_t v = -50;
	for (int i = 0; i < 50; i++) zl_ui_scope_add(s, &v);
	zl_ui_sim_wait(600);
	uint32_t p = drawn();
	for (int i = 0; i < 80; i++) zl_ui_scope_add(s, &v);
	zl_ui_sim_wait(600);
	CHECK(drawn() == p, "waits for the trigger");
	v = 20; zl_ui_scope_add(s, &v); zl_ui_sim_wait(20);
	CHECK(drawn() > p && same_as_full(sim), "rising edge starts the next picture");
	zl_ui_scope_trigger(s, 0, 0, true); zl_ui_scope_trigger(s, -1, 0, false); zl_ui_scope_trigger(s, 77, 0, false); zl_ui_sim_wait(20);
	CHECK(same_as_full(sim), "trigger off");
	zl_ui_scope_create(NULL, 0, 0, 5, 5); zl_ui_sim_wait(20);
}

static void profile(void)
{
	static const struct { uint16_t sw; uint8_t st; } t[] = {
		{ 0x0000, ZL_UI_402_NOT_READY }, { 0x0250, ZL_UI_402_DISABLED }, { 0x0270, ZL_UI_402_DISABLED }, { 0x0231, ZL_UI_402_READY },
		{ 0x0233, ZL_UI_402_SWITCHED_ON }, { 0x0637, ZL_UI_402_ENABLED }, { 0x0217, ZL_UI_402_QUICK_STOP },
		{ 0x021F, ZL_UI_402_FAULT_REACTION }, { 0x0218, ZL_UI_402_FAULT }, { 0x0238, ZL_UI_402_FAULT } };
	for (size_t i = 0; i < sizeof t / sizeof *t; i++) CHECK(zl_ui_402_state(t[i].sw) == t[i].st, "statusword %04x: %d", t[i].sw, zl_ui_402_state(t[i].sw));
	CHECK(zl_ui_402_control(ZL_UI_402_FAULT, ZL_UI_402_RUN) == 0 && zl_ui_402_control(ZL_UI_402_NO_DATA, ZL_UI_402_RUN) == 0, "no run from a fault");
	CHECK(zl_ui_402_control(ZL_UI_402_ENABLED, ZL_UI_402_QUICK) == 2 && zl_ui_402_control(ZL_UI_402_ENABLED, ZL_UI_402_OFF) == 7, "stops");
}

static sim_drive m;
static void cycles(zl_ui_obj *d, int n)                    /* 10 ms bus cycle */
{
	while (n--) {
		sim_drive_step(&m, zl_ui_drive_control(d), zl_ui_get_value(d));
		zl_ui_drive_update(d, m.sw, m.speed);
		zl_ui_sim_wait(10);
	}
}
static void press(zl_ui_obj *b) { zl_ui_sim_tap(cx(b), cy(b)); }
#define ST zl_ui_402_state(m.sw)

static void drive(zl_ui_sim *sim)
{
	zl_ui_obj *d = zl_ui_drive_create(fresh(), "Conveyor", 0, 3000, "rpm");
	zl_ui_set_cb(d, on_ev, NULL);
	m = (sim_drive){ 0x0240, 0, 0 };
	zl_ui_obj *row = zl_ui_child(d, 2), *start = zl_ui_child(row, 0), *stop = zl_ui_child(row, 1), *reset = zl_ui_child(row, 2), *quick = zl_ui_child(d, 3);
	zl_ui_sim_wait(20);
	press(start);
	CHECK(zl_ui_drive_control(d) == 0 && (start->flags & ZL_UI_DISABLED), "no data: no start");
	zl_ui_set_value(d, 1500, false);
	cycles(d, 3);
	CHECK(ST == ZL_UI_402_DISABLED && !(start->flags & ZL_UI_DISABLED), "off by itself");
	press(start); cycles(d, 40);
	CHECK(ST == ZL_UI_402_ENABLED && m.speed == 1500 && changed >= 3, "start: state %d, %d rpm", ST, (int)m.speed);
	CHECK(same_as_full(sim), "drive: partial = full redraw");
	uint32_t p = drawn();
	zl_ui_drive_update(d, m.sw, 1499); zl_ui_refresh();
	CHECK(drawn() - p > 0 && drawn() - p < (uint32_t)(zl_ui_width(d) * zl_ui_height(d) / 4), "a new speed draws the number line: %u px", drawn() - p);
	press(stop); cycles(d, 40);
	CHECK(ST == ZL_UI_402_DISABLED && !m.speed, "stop: state %d", ST);
	press(start); cycles(d, 40);
	zl_ui_pointer(cx(quick), cy(quick), true); zl_ui_sim_wait(20);
	CHECK(zl_ui_drive_control(d) == 2, "quick stop acts when the finger goes down");
	cycles(d, 2); CHECK(ST == ZL_UI_402_QUICK_STOP, "quick stop state");
	zl_ui_pointer(cx(quick), cy(quick), false); cycles(d, 20);
	CHECK(ST == ZL_UI_402_DISABLED && !m.speed, "stopped, stays off");
	/* fault while running */
	press(start); cycles(d, 40);
	m.sw = 0x0208; cycles(d, 20);
	CHECK(zl_ui_drive_control(d) == 0 && (start->flags & ZL_UI_DISABLED) && !(reset->flags & ZL_UI_DISABLED), "fault: only reset");
	press(start); cycles(d, 5);
	CHECK(ST == ZL_UI_402_FAULT, "start does nothing in a fault");
	press(reset); cycles(d, 40);
	CHECK(ST == ZL_UI_402_DISABLED && zl_ui_drive_control(d) == 0, "after the reset it does NOT run by itself");
	/* a reset that does not help: bit 7 goes back to 0 for the next try */
	m.sw = 0x0208; zl_ui_drive_update(d, m.sw, 0); zl_ui_drive_reset(d);
	CHECK(zl_ui_drive_control(d) == 0x80, "reset bit");
	for (int i = 0; i < 60; i++) { zl_ui_drive_update(d, 0x0208, 0); zl_ui_sim_wait(10); }
	CHECK(zl_ui_drive_control(d) == 0, "reset bit goes back");
	/* the drive switches itself off, and the connection is lost */
	m = (sim_drive){ 0x0240, 0, 0 }; cycles(d, 2); press(start); cycles(d, 20);
	m.sw = 0x0240; cycles(d, 20);
	CHECK(ST == ZL_UI_402_DISABLED, "switched off by the drive: does not start again");
	press(start); cycles(d, 20);
	CHECK(ST == ZL_UI_402_ENABLED, "start again");
	for (int i = 0; i < 120; i++) zl_ui_sim_wait(10);
	CHECK(zl_ui_drive_control(d) == 0, "no data for 1 s: controlword 0");
	cycles(d, 20);
	CHECK(ST == ZL_UI_402_DISABLED, "connection is back: does not start by itself");
	m.sw = 0x0040; cycles(d, 2);
	CHECK(start->flags & ZL_UI_DISABLED, "drive is on local control");
	zl_ui_obj *sl = zl_ui_child(d, 1);
	press(sl);
	CHECK(zl_ui_get_value(d) > 1300 && zl_ui_get_value(d) < 1700, "slider sets the target: %d", (int)zl_ui_get_value(d));
	zl_ui_set_range(d, -500, 500); zl_ui_sim_wait(20);
	CHECK(zl_ui_get_value(d) == 500 && zl_ui_get_value(sl) == 500 && same_as_full(sim), "new range");
}

static void all(zl_ui_sim *sim) { profile(); scope(sim); drive(sim); }
int main(void) { return run_tests("test_drive", all); }
