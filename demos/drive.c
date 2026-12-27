/* drive.c: scope, strip chart and a CiA 402 drive faceplate with a pretend drive, saved as
 * PNG. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "shots.h"
#include "sim_drive.h"

/* A sine without the math library: a parabola for each half wave, v = -1000..1000 */
static int wave(int t, int period)
{
	int x = t % period * 2000 / period, h = x % 1000, y = 4 * h * (1000 - h) / 1000;
	return x < 1000 ? y : -y;
}

static void scopes(bool big)
{
	zl_ui_obj *s = shots_page(false);
	zl_ui_appbar_create(s, NULL, "Signals");
	zl_ui_obj *c = shots_box(s, ZL_UI_LAYOUT_COLUMN, true, true);
	zl_ui_obj *a = zl_ui_scope_create(c, ZL_UI_SCOPE_SWEEP, big ? 200 : 100, -120, 120);
	zl_ui_obj *b = zl_ui_scope_create(c, ZL_UI_SCOPE_ROLL, big ? 200 : 100, 0, 100);
	zl_ui_scope_add_trace(a, "U"); zl_ui_scope_add_trace(a, "V"); zl_ui_scope_add_trace(a, "W");
	zl_ui_scope_add_trace(b, "Temp"); zl_ui_scope_add_trace(b, "Load");
	zl_ui_scope_trigger(a, 0, 0, false);
	zl_ui_scope_note(a, "5 ms/div"); zl_ui_scope_note(b, "10 s/div");
	zl_ui_set_size(a, ZL_UI_FILL, 0); zl_ui_set_size(b, ZL_UI_FILL, 0);
	zl_ui_set_grow(a, 1); zl_ui_set_grow(b, 1);
	int n = big ? 340 : 170, per = big ? 90 : 45;
	for (int i = 0; i < n; i++) {
		int16_t v[3], w[2] = { (int16_t)(62 + i * 20 / n + wave(i, per * 4) / 120), (int16_t)(i / (n / 7) % 2 ? 48 + wave(i * 7, 31) / 300 : 20 + wave(i * 5, 23) / 400) };
		for (int k = 0; k < 3; k++) v[k] = (int16_t)(wave(i + per * k / 3 + per, per) / 10);
		zl_ui_scope_add(a, v); zl_ui_scope_add(b, w);
	}
}

static void run(zl_ui_obj *d, sim_drive *m, int n)
{
	while (n--) {
		sim_drive_step(m, zl_ui_drive_control(d), zl_ui_get_value(d));
		zl_ui_drive_update(d, m->sw, m->speed);
	}
}
static void drives(bool big)
{
	zl_ui_obj *s = shots_page(true);
	sim_drive m = { 0x0240, 0, 0 }, f = { 0x0208, 0, 0 };
	zl_ui_obj *d = zl_ui_drive_create(s, "Conveyor", 0, 3000, "rpm");
	zl_ui_set_value(d, 1500, false);
	run(d, &m, 2); zl_ui_drive_want(d, ZL_UI_402_RUN); run(d, &m, big ? 30 : 12);
	if (big) {
		zl_ui_obj *e = zl_ui_drive_create(s, "Lift", 0, 2000, "mm/s");
		zl_ui_set_value(e, 800, false);
		f.sw |= 0x0080; run(e, &f, 2);
	}
	zl_ui_obj *c = zl_ui_scope_create(s, ZL_UI_SCOPE_ROLL, big ? 200 : 100, 0, 2000);
	zl_ui_scope_add_trace(c, "rpm");
	zl_ui_set_size(c, ZL_UI_FILL, 0); zl_ui_set_grow(c, 1);
	sim_drive p = { 0x0627, 0, 0 };
	for (int i = 0; i < 160; i++) {
		if (i % 4 == 0) sim_drive_step(&p, 0x0F, i < 60 ? 900 : i < 110 ? 400 : 1500);
		int16_t v = (int16_t)p.speed;
		zl_ui_scope_add(c, &v);
	}
}

int main(int argc, char **argv)
{
	const char *out = argc > 1 ? argv[1] : "screenshots";
	return shots_sizes(out, "17-scope", scopes) || shots_sizes(out, "18-drive", drives) || shots_themes(out, "drive", 240, 320, drives);
}
