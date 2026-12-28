/* panel.c: PIN entry, swipe to unlock, tank, alarm list and log view, saved as PNG.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "shots.h"

static void lock(bool big)
{
	zl_ui_obj *s = shots_page(true);
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_CENTER, ZL_UI_PLACE_CENTER, false);
	zl_ui_label_create(s, "Enter PIN");
	zl_ui_obj *p = zl_ui_pin_create(s, 4);
	zl_ui_pin_set_ok(p, true);
	if (big) zl_ui_set_size(p, 340, 420);
	zl_ui_focus(p); zl_ui_key('1'); zl_ui_key('2'); zl_ui_focus(NULL);
	zl_ui_swipe_create(s, "Swipe to unlock");
}

static void machine(bool big)
{
	zl_ui_obj *s = shots_page(false);
	zl_ui_appbar_create(s, NULL, "Mixer 2");
	zl_ui_obj *c = shots_box(s, ZL_UI_LAYOUT_COLUMN, true, true);
	zl_ui_obj *r = shots_box(c, ZL_UI_LAYOUT_ROW, false, false);
	static const int v[] = { 640, 80, 930 };
	for (int i = 0; i < (big ? 3 : 2); i++) {
		zl_ui_obj *t = zl_ui_tank_create(r, 0, 1000, v[i], "L");
		zl_ui_tank_set_limits(t, 100, 900);
		zl_ui_set_size(t, 0, big ? 220 : 96); zl_ui_set_grow(t, 1);
	}
	zl_ui_obj *a = zl_ui_alarms_create(c);
	if (big) zl_ui_alarms_raise(a, 1, ZL_UI_ALARM_INFO, "Filter change in 3 days", "8:15");
	zl_ui_alarms_raise(a, 2, ZL_UI_ALARM_WARNING, "Tank 2 almost empty", "10:42");
	if (big) zl_ui_alarms_raise(a, 3, ZL_UI_ALARM_ERROR, "Motor too hot, mixer stopped", "10:47");
	zl_ui_alarms_ack(a, 1);
	if (big) { zl_ui_alarms_raise(a, 4, ZL_UI_ALARM_ERROR, "Door was open", "9:30"); zl_ui_alarms_gone(a, 4); }
	zl_ui_obj *l = zl_ui_log_create(c, 40, 60);
	zl_ui_set_size(l, ZL_UI_FILL, 0); zl_ui_set_grow(l, 1);
	zl_ui_log_add(l, ZL_UI_LOG_DIM, "10:41:07 can0 up, 500 kbit/s");
	zl_ui_log_add(l, ZL_UI_LOG_OK, "10:41:09 drive 1 ready");
	zl_ui_log_add(l, ZL_UI_LOG_NORMAL, "10:42:30 speed 1450 rpm");
	zl_ui_log_add(l, ZL_UI_LOG_WARN, "10:42:51 tank 2 at 8 %");
	zl_ui_log_add(l, ZL_UI_LOG_ERROR, "10:47:02 motor 96 C, stop");
}

int main(int argc, char **argv)
{
	const char *out = argc > 1 ? argv[1] : "screenshots";
	return shots_sizes(out, "15-lock", lock) || shots_sizes(out, "16-machine", machine) || shots_themes(out, "panel", 240, 320, machine);
}
