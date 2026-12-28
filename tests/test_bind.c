/* test_bind.c: variables and languages. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"
static zl_ui_var speed = { 40 }, temp = { 235, 1 }, name = { 0, 0, "Fan" };
static int n_changed;
static void on_var(zl_ui_var *v) { (void)v; n_changed++; }
int main(void)
{
	(void)on_ev;
	zl_ui_sim sim; zl_ui_mem_info m0, m1;
	zl_ui_sim_open(&sim, 320, 240, ZL_UI_FMT_RGB565, 20, pool, sizeof pool); zl_ui_sim_wait(30); zl_ui_mem_get(&m0);
	zl_ui_obj *sl = zl_ui_slider_create(NULL, 0, 100, 0), *ar = zl_ui_arc_create(NULL, 0, 100, 0), *l = zl_ui_label_create(NULL, ""), *sw = zl_ui_switch_create(NULL), *dd = zl_ui_dropdown_create(NULL, "a\nb\nc", 0), *w = zl_ui_label_create(NULL, "too fast");
	zl_ui_set_pos(sl, 10, 10); zl_ui_set_size(sl, 200, 30); zl_ui_set_pos(ar, 10, 50); zl_ui_set_pos(l, 150, 60);
	zl_ui_var on = { 1 }, item = { 2 };
	zl_ui_bind_value(sl, &speed); zl_ui_bind_value(ar, &speed); zl_ui_bind_value(sw, &on); zl_ui_bind_value(dd, &item);
	zl_ui_var *const v[] = { &name, &speed, &temp }; zl_ui_bind_text(l, zl_ui_label_set_text, "{0}: {1} rpm, {2} C {9}", v, 3);
	zl_ui_bind_show(w, &speed, ZL_UI_MORE, 80); zl_ui_bind_enable(sl, &on, ZL_UI_IS, 1); speed.changed = on_var;
	CHECK(zl_ui_get_value(sl) == 40 && zl_ui_get_value(ar) == 40 && zl_ui_is_checked(sw) && zl_ui_get_selected(dd) == 2, "start values");
	CHECK(!strcmp(zl_ui_label_get_text(l), "Fan: 40 rpm, 23.5 C {9}"), "%s", zl_ui_label_get_text(l)); CHECK(w->flags & ZL_UI_HIDDEN, "hidden at 40");
	zl_ui_var_set(&speed, 90); CHECK(zl_ui_get_value(sl) == 90 && zl_ui_get_value(ar) == 90 && !(w->flags & ZL_UI_HIDDEN) && n_changed == 1, "code sets it"); zl_ui_var_set(&speed, 90); CHECK(n_changed == 1, "no change, no call");
	zl_ui_sim_wait(30); zl_ui_sim_drag(190, 25, 60, 25, 6); CHECK(speed.value == zl_ui_get_value(sl) && speed.value < 50 && zl_ui_get_value(ar) == speed.value && (w->flags & ZL_UI_HIDDEN), "the user moves it: %d", (int)speed.value);
	zl_ui_var_set(&on, 0); CHECK((sl->flags & ZL_UI_DISABLED) && !zl_ui_is_checked(sw), "disabled"); zl_ui_var_set(&temp, -5); zl_ui_var_set_text(&name, "\xE0\xA4\xAA\xE0\xA4\x82\xE0\xA4\x96\xE0\xA4\xBE");
	CHECK(strstr(zl_ui_label_get_text(l), "-0.5 C") && strstr(zl_ui_label_get_text(l), "\xE0\xA4\xAA"), "%s", zl_ui_label_get_text(l)); zl_ui_sim_wait(400); CHECK(same_as_full(&sim), "picture");
	zl_ui_obj_clean(zl_ui_screen()); zl_ui_var_set(&speed, 7); zl_ui_var_set(&name, 0); zl_ui_sim_wait(30); zl_ui_mem_get(&m1); CHECK(m0.used == m1.used, "pool %u %u", (unsigned)m0.used, (unsigned)m1.used);
	static const char *const a[] = { "\xE0\xA4\x97\xE0\xA4\xA4\xE0\xA4\xBF", "Velocidad" }, *const b[] = { NULL, "Alto" }; static const zl_ui_translation t[] = { { "Speed", a }, { "Stop", b } };
	zl_ui_tr_table(t, 2); CHECK(!strcmp(zl_ui_tr("Speed"), "Speed"), "0"); zl_ui_tr_use(2); CHECK(!strcmp(zl_ui_tr("Speed"), "Velocidad") && !strcmp(zl_ui_tr("Stop"), "Alto") && !strcmp(zl_ui_tr("x"), "x"), "2"); zl_ui_tr_use(1); CHECK(!strcmp(zl_ui_tr("Stop"), "Stop"), "not translated yet");
	printf("test_bind: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
