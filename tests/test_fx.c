/* test_fx.c: effects on widgets: turned, zoomed, blended, masked, faded, blurred, glass; touches on a turned
 * widget; small redraws give the same picture as a whole one.   test_fx DIR: also writes pictures.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"
#include "zl_ui_int.h"
#include <math.h>

static uint32_t at(zl_ui_sim *s, int x, int y) { return ((uint32_t *)s->fb)[y * s->disp.w + x] & 0xffffff; }
static void all(zl_ui_obj *o) { zl_ui_invalidate(o); for (o = o->child; o; o = o->next) all(o); }
/* every kept picture is made again too */
static bool same_fresh(zl_ui_sim *sim)
{
	size_t n = (size_t)sim->disp.w * sim->disp.h * 4; uint32_t *inc = malloc(n); zl_ui_refresh(); memcpy(inc, sim->fb, n);
	all(zl_ui_screen()); zl_ui_refresh(); bool ok = !memcmp(inc, sim->fb, n); free(inc); return ok;
}
static uint8_t mem[24 << 20];
static int32_t last; static int clicks;
static void cb(zl_ui_obj *o, zl_ui_event *e) { (void)o; (void)on_ev; if (e->code == ZL_UI_EV_CLICKED) clicks++; if (e->code == ZL_UI_EV_VALUE_CHANGED) last = e->param; }
static bool near_(uint32_t a, uint32_t b, int t) { for (int k = 0; k < 24; k += 8) { int d = (int)(a >> k & 255) - (int)(b >> k & 255); if (d > t || d < -t) return false; } return true; }

int main(int argc, char **argv)
{
	zl_ui_sim sim;
	zl_ui_sim_open(&sim, 480, 320, ZL_UI_FMT_XRGB8888, 37, mem, sizeof mem);
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_NONE, 0, 0, false); zl_ui_set_pad(s, 0, 0); zl_ui_set_bg(s, 0x204060, 255);
	/* an effect that does nothing changes nothing */
	zl_ui_obj *b = zl_ui_button_create(s, "Turn me"); zl_ui_set_pos(b, 100, 100); zl_ui_set_size(b, 120, 40); zl_ui_set_cb(b, cb, NULL);
	zl_ui_sim_wait(20); static uint32_t was[480 * 320]; memcpy(was, sim.fb, sizeof was);
	zl_ui_fx_blend(b, ZL_UI_BLEND_NORMAL); zl_ui_fx_fade(b, 0, 0); zl_ui_sim_wait(20); CHECK(!memcmp(was, sim.fb, sizeof was), "nothing to do: the same");
	/* through the picture, not turned: the same but for rounding */
	zl_ui_fx_fade(b, ZL_UI_SIDE_LEFT, 1); zl_ui_sim_wait(20); int far = 0; for (int y = 105; y < 135; y++) for (int x = 103; x < 215; x++) far += !near_(((uint32_t *)sim.fb)[y * 480 + x], was[y * 480 + x], 2);
	CHECK(!far, "%d pixels are different", far); zl_ui_fx_clear(b); zl_ui_sim_wait(20); CHECK(!memcmp(was, sim.fb, sizeof was), "as before after clear");
	/* a quarter turn: the 120 x 40 button stands */
	zl_ui_fx_turn(b, 900); zl_ui_sim_wait(20);
	CHECK(near_(at(&sim, 160, 65), at(&sim, 160, 176), 3) && at(&sim, 160, 65) != 0x204060 && at(&sim, 105, 120) == 0x204060, "it stands: %06x", (unsigned)at(&sim, 160, 65)); CHECK(same_fresh(&sim), "turned redraw");
	clicks = 0; zl_ui_sim_tap(160, 70); CHECK(clicks == 1, "a tap where it is now"); zl_ui_sim_tap(108, 120); CHECK(clicks == 1, "no tap where it was"); CHECK(same_fresh(&sim), "tapped redraw");
	for (int a = 0; a < 3600; a += 370) { zl_ui_fx_turn(b, a); zl_ui_fx_zoom(b, 128 + a / 8); zl_ui_sim_wait(20); CHECK(same_fresh(&sim), "at %d", a); }
	zl_ui_fx_pivot(b, 0, 0); zl_ui_fx_zoom(b, 256); zl_ui_fx_turn(b, 900); zl_ui_sim_wait(20); CHECK(at(&sim, 80, 160) != 0x204060 && at(&sim, 160, 160) == 0x204060, "around its corner"); CHECK(same_fresh(&sim), "corner redraw");
	zl_ui_obj_del(b); zl_ui_sim_wait(20); CHECK(at(&sim, 80, 160) == 0x204060, "gone");
	/* a slider upside down goes the other way; one in a turned box too */
	zl_ui_obj *box = zl_ui_obj_create(s); zl_ui_set_pos(box, 100, 60); zl_ui_set_size(box, 240, 60); zl_ui_set_pad(box, 0, 0); zl_ui_set_bg(box, 0x306090, 255);
	zl_ui_obj *sl = zl_ui_slider_create(box, 0, 100, 0); zl_ui_set_pos(sl, 20, 20); zl_ui_set_size(sl, 200, 24); zl_ui_set_cb(sl, cb, NULL);
	zl_ui_fx_turn(box, 1800); zl_ui_sim_wait(20); zl_ui_sim_drag(310, 88, 135, 88, 8); CHECK(zl_ui_get_value(sl) > 90, "dragged to the left: %d", (int)zl_ui_get_value(sl)); CHECK(same_fresh(&sim), "slider in a turned box");
	zl_ui_set_value(sl, 40, false); zl_ui_sim_wait(20); CHECK(same_fresh(&sim), "its value by code"); zl_ui_obj_del(box);
	/* blend */
	static const struct { uint8_t m; uint32_t want; } BL[] = { { ZL_UI_BLEND_ADD, 0xa06070 }, { ZL_UI_BLEND_SUBTRACT, 0x002050 }, { ZL_UI_BLEND_MULTIPLY, 0x100806 }, { ZL_UI_BLEND_SCREEN, 0x905868 }, { ZL_UI_BLEND_DARKEN, 0x202010 }, { ZL_UI_BLEND_LIGHTEN, 0x804060 }, { ZL_UI_BLEND_DIFFERENCE, 0x602050 } };
	box = zl_ui_obj_create(s); zl_ui_set_pos(box, 10, 10); zl_ui_set_size(box, 50, 50); zl_ui_set_bg(box, 0x802010, 255); zl_ui_set_radius(box, 0); zl_ui_set_border(box, 0, 0);
	for (unsigned i = 0; i < sizeof BL / sizeof *BL; i++) { zl_ui_fx_blend(box, BL[i].m); zl_ui_sim_wait(20); CHECK(near_(at(&sim, 30, 30), BL[i].want, 2), "blend %d: %06x, not %06x", BL[i].m, (unsigned)at(&sim, 30, 30), (unsigned)BL[i].want); }
	/* mask and fade */
	static const uint8_t half[4] = { 255, 0, 255, 0 }; static const zl_ui_image_dsc m = { 2, 2, ZL_UI_IMG_A8, half };
	zl_ui_fx_clear(box); zl_ui_fx_mask(box, &m); zl_ui_sim_wait(20); CHECK(at(&sim, 20, 30) == 0x802010 && at(&sim, 50, 30) == 0x204060, "half of it"); zl_ui_fx_mask(box, NULL);
	zl_ui_fx_fade(box, ZL_UI_SIDE_RIGHT, 40); zl_ui_sim_wait(20); CHECK(at(&sim, 12, 30) == 0x802010 && near_(at(&sim, 40, 30), 0x503038, 6), "half way: %06x", (unsigned)at(&sim, 40, 30)); CHECK(same_fresh(&sim), "fade redraw");
	/* blur: the edge gets soft, the light stays */
	zl_ui_fx_clear(box); zl_ui_set_pos(box, 100, 100); zl_ui_fx_blur(box, 8); zl_ui_sim_wait(20); CHECK(near_(at(&sim, 125, 125), 0x802010, 3) && near_(at(&sim, 100, 125), 0x503038, 10) && near_(at(&sim, 84, 125), 0x204060, 3), "soft edge %06x", (unsigned)at(&sim, 100, 125)); CHECK(same_fresh(&sim), "blur redraw");
	zl_ui_obj_del(box);
	/* glass: what is behind it is soft, what is beside it not; it follows a change behind it */
	zl_ui_obj *st = zl_ui_obj_create(s); zl_ui_set_pos(st, 200, 0); zl_ui_set_size(st, 40, 320); zl_ui_set_bg(st, 0xffffff, 255); zl_ui_set_radius(st, 0); zl_ui_set_border(st, 0, 0);
	zl_ui_obj *g = zl_ui_obj_create(s); zl_ui_set_pos(g, 150, 100); zl_ui_set_size(g, 140, 100); zl_ui_set_bg(g, 0, 0); zl_ui_set_radius(g, 0); zl_ui_set_border(g, 0, 0); zl_ui_fx_glass(g, 12);
	zl_ui_label_create(g, "Glass"); zl_ui_sim_wait(20); uint32_t e = at(&sim, 200, 170); CHECK(e != 0x204060 && e != 0xffffff && at(&sim, 199, 60) == 0x204060 && at(&sim, 201, 60) == 0xffffff, "glass %06x", (unsigned)e); CHECK(same_fresh(&sim), "glass redraw");
	zl_ui_set_bg(st, 0xff0000, 255); zl_ui_sim_wait(20); CHECK(at(&sim, 200, 170) != e && same_fresh(&sim), "it follows what is behind"); zl_ui_set_pos(st, 230, 0); zl_ui_sim_wait(20); CHECK(same_fresh(&sim), "and where that is");
	zl_ui_obj_clean(s);
	/* an effect in an effect, moved in time, in a list that scrolls */
	zl_ui_obj *l = zl_ui_obj_create(s); zl_ui_set_pos(l, 20, 20); zl_ui_set_size(l, 300, 200); zl_ui_set_layout(l, ZL_UI_LAYOUT_COLUMN, 0, 0, false); zl_ui_set_flag(l, ZL_UI_SCROLLABLE, true); zl_ui_obj *sp = NULL;
	for (int i = 0; i < 12; i++) { char t[20]; snprintf(t, sizeof t, "Row %d", i); zl_ui_obj *q = zl_ui_button_create(l, t); if (i == 2) sp = q; if (i == 1) zl_ui_fx_blur(q, 3); }
	zl_ui_fx_turn(l, 150); zl_ui_anim(sp, zl_ui_fx_turn, 0, 3600, 600, ZL_UI_EASE_IN_OUT, false); bool same = true;
	for (int i = 0; i < 12; i++) { zl_ui_sim_wait(60); same &= same_fresh(&sim); }
	CHECK(same, "moved in time"); zl_ui_sim_drag(170, 190, 170, 60, 10); zl_ui_sim_wait(500); CHECK(l->scroll_y > 60, "the turned list scrolls: %d", l->scroll_y); CHECK(same_fresh(&sim), "scrolled");
	if (argc > 1) {
		zl_ui_obj_clean(s); zl_ui_set_bg(s, zl_ui_theme_get()->bg, 255);
		static uint32_t ph[160 * 120]; for (int y = 0; y < 120; y++) for (int x = 0; x < 160; x++) ph[y * 160 + x] = 0xff000000u | (uint32_t)(x * 255 / 160) << 16 | (uint32_t)(y * 2) << 8 | (((x / 20 + y / 20) & 1) ? 220 : 90);
		static const zl_ui_image_dsc pic = { 160, 120, ZL_UI_IMG_ARGB8888, ph };
		zl_ui_obj *c = zl_ui_knob_create(s, 0, 100, 62); zl_ui_set_pos(c, 30, 20); zl_ui_set_size(c, 90, 90);
		zl_ui_obj *t = zl_ui_button_create(s, "Turned"); zl_ui_set_pos(t, 150, 50); zl_ui_fx_turn(t, 3300); t = zl_ui_slider_create(s, 0, 100, 60); zl_ui_set_pos(t, 210, 60); zl_ui_set_size(t, 120, 24); zl_ui_fx_turn(t, 2700);
		t = zl_ui_label_create(s, "Out of focus"); zl_ui_set_font(t, &zl_ui_font_20); zl_ui_set_pos(t, 320, 20); zl_ui_fx_blur(t, 4); t = zl_ui_label_create(s, "Fades away at the end"); zl_ui_set_font(t, &zl_ui_font_16); zl_ui_set_pos(t, 310, 70); zl_ui_fx_fade(t, ZL_UI_SIDE_RIGHT, 110);
		t = zl_ui_image_create(s, &pic); zl_ui_set_pos(t, 20, 150); g = zl_ui_obj_create(s); zl_ui_set_pos(g, 60, 185); zl_ui_set_size(g, 150, 60); zl_ui_set_bg(g, 0xffffff, 90); zl_ui_set_radius(g, 14); zl_ui_fx_glass(g, 14); zl_ui_label_create(g, "Frosted glass");
		t = zl_ui_image_create(s, &pic); zl_ui_set_pos(t, 230, 150); for (int i = 0; i < 3; i++) { g = zl_ui_obj_create(s); zl_ui_set_pos(g, 245 + i * 45, 180); zl_ui_set_size(g, 60, 60); zl_ui_set_radius(g, 30); zl_ui_set_border(g, 0, 0); zl_ui_set_bg(g, i == 0 ? 0xff3030 : i == 1 ? 0x30c030 : 0x3060ff, 255); zl_ui_fx_blend(g, i == 0 ? ZL_UI_BLEND_SCREEN : i == 1 ? ZL_UI_BLEND_MULTIPLY : ZL_UI_BLEND_DIFFERENCE); }
		zl_ui_obj *k = zl_ui_obj_create(s); zl_ui_set_pos(k, 400, 150); zl_ui_set_size(k, 70, 120); zl_ui_set_bg(k, 0xff8800, 255); static uint8_t star[64 * 64]; for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) { float a = atan2f(y - 31.5f, x - 31.5f), r = sqrtf((x - 31.5f) * (x - 31.5f) + (y - 31.5f) * (y - 31.5f)); star[y * 64 + x] = r < 22 + 9 * cosf(5 * a) ? 255 : 0; }
		static const zl_ui_image_dsc ms = { 64, 64, ZL_UI_IMG_A8, star }; zl_ui_fx_mask(k, &ms);
		zl_ui_sim_wait(400); char f[200]; snprintf(f, sizeof f, "%s/effects.png", argv[1]); zl_ui_sim_png(&sim, f);
	}
	zl_ui_obj_clean(s); zl_ui_sim_wait(20); CHECK(!zl_ui_g.fx, "no effect is left");
	printf("test_fx: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
