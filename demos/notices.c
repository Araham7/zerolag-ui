/* notices.c: marquee, big number, scroll bar and alert banner, saved as PNG. With a second
 * argument it writes the frames of the moving marquee there:
 *   ffmpeg -framerate 12.5 -i DIR/f%03d.png -vf "split[a][b];[a]palettegen[p];[b][p]paletteuse" notices.gif
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t pool[128 * 1024];
static zl_ui_obj *speed, *news;

static zl_ui_obj *box(zl_ui_obj *p, uint8_t layout)
{
	zl_ui_obj *b = zl_ui_obj_create(p);
	zl_ui_set_size(b, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_set_layout(b, layout, ZL_UI_PLACE_BETWEEN, layout == ZL_UI_LAYOUT_ROW ? ZL_UI_PLACE_CENTER : ZL_UI_PLACE_STRETCH, false);
	return b;
}

static void build(bool big)
{
	const zl_ui_theme *t = zl_ui_theme_get();
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj_clean(s);
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, t->pad, t->gap);

	news = zl_ui_marquee_create(s, "Line 2 is running at 72 percent. Next service on Monday at 9:00, please order the filter today.");
	zl_ui_marquee_create(s, "मशीन ठीक चल रही है। अगली सर्विस सोमवार को सुबह 9 बजे होगी, फ़िल्टर आज ही मँगवा लें।");
	zl_ui_marquee_create(s, "مشین ٹھیک چل رہی ہے۔ اگلی سروس پیر کی صبح 9 بجے ہوگی، فلٹر آج ہی منگوا لیں۔");

	zl_ui_obj *c = zl_ui_card_create(s);
	zl_ui_set_size(c, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_obj *r = box(c, ZL_UI_LAYOUT_ROW);
	speed = zl_ui_bignum_create(r, 72, 0, "km/h");
	zl_ui_obj *temp = zl_ui_bignum_create(r, 235, 1, ZL_UI_SYM_DEGREE "C");
	if (big) { zl_ui_set_font(speed, &zl_ui_font_num_64); zl_ui_set_font(temp, &zl_ui_font_num_64); }

	zl_ui_alert_create(s, ZL_UI_ALERT_INFO, "Update 2.1 is ready.", true);
	if (big) zl_ui_alert_create(s, ZL_UI_ALERT_SUCCESS, "Settings saved.", true);
	zl_ui_alert_create(s, ZL_UI_ALERT_WARNING, "Filter is 90% full. Change it this week.", true);
	zl_ui_alert_create(s, ZL_UI_ALERT_ERROR, "Motor too hot", false);
	if (big) zl_ui_alert_set_blink(zl_ui_alert_create(s, ZL_UI_ALERT_ERROR, "Blinking alarm, in full color", false), true);

	r = box(s, ZL_UI_LAYOUT_ROW);
	r->h = 0;
	zl_ui_set_grow(r, 1);                                  /* the rest of the screen */
	r->cross = ZL_UI_PLACE_STRETCH;
	zl_ui_obj *l = zl_ui_list_create(r);
	zl_ui_set_size(l, 0, ZL_UI_FILL);
	zl_ui_set_grow(l, 1);
	static const char *const names[] = { "Pump", "Fan", "Heater", "Conveyor", "Mixer", "Valve", "Light", "Door",
	                                    "Siren", "Camera", "Boiler", "Lift" };
	for (int i = 0; i < 12; i++) zl_ui_list_add(l, NULL, names[i], i % 3 ? "On" : "Off");
	zl_ui_scrollbar_attach(zl_ui_scrollbar_create(r, true), l);
	zl_ui_sim_wait(20);
	zl_ui_scroll_to(l, 0, 60, false);
}

/* A small screen in all 20 themes, side by side in one picture. */
static int all_themes(const char *path)
{
	enum { W = 240, H = 200, COLS = 5, GAP = 8 };
	zl_ui_sim sim;
	if (zl_ui_sim_open(&sim, W, H, ZL_UI_FMT_RGB565, 20, pool, sizeof pool)) return 1;
	zl_ui_font_clear();
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_obj *name = zl_ui_marquee_create(s, "");
	zl_ui_obj *r = box(s, ZL_UI_LAYOUT_ROW);
	zl_ui_bignum_create(r, 235, 1, ZL_UI_SYM_DEGREE "C");
	zl_ui_obj *sb = zl_ui_scrollbar_create(r, false);
	zl_ui_set_size(sb, 90, ZL_UI_CONTENT);
	zl_ui_scrollbar_set(sb, 100, 40, 20);
	zl_ui_alert_create(s, ZL_UI_ALERT_INFO, "Update is ready", true);
	zl_ui_alert_create(s, ZL_UI_ALERT_SUCCESS, "Saved", true);
	zl_ui_alert_create(s, ZL_UI_ALERT_WARNING, "Filter is 90% full", true);
	zl_ui_alert_set_blink(zl_ui_alert_create(s, ZL_UI_ALERT_ERROR, "Motor too hot", false), true);
	zl_ui_sim all = sim;                                   /* same struct, a bigger picture */
	all.disp.w = COLS * (W + GAP) + GAP; all.disp.h = (ZL_UI_THEME_COUNT + COLS - 1) / COLS * (H + GAP) + GAP;
	size_t n = (size_t)all.disp.w * all.disp.h;
	all.fb = malloc(n * 4);
	if (!all.fb) return 1;
	for (size_t i = 0; i < n; i++) all.fb[i] = 0x808890;
	for (int id = 0; id < ZL_UI_THEME_COUNT; id++) {
		zl_ui_use_theme((uint8_t)id);
		zl_ui_set_pad(s, 6, 6);
		zl_ui_marquee_set_text(name, zl_ui_theme_name((uint8_t)id));
		zl_ui_sim_wait(1000);
		int ox = GAP + id % COLS * (W + GAP), oy = GAP + id / COLS * (H + GAP);
		for (int y = 0; y < H; y++) memcpy(&all.fb[(size_t)(oy + y) * all.disp.w + ox], &sim.fb[(size_t)y * W], W * 4);
	}
	int e = zl_ui_sim_png(&all, path);
	free(all.fb);
	zl_ui_sim_close(&sim);
	return e;
}

int main(int argc, char **argv)
{
	const char *out = argc > 1 ? argv[1] : "screenshots", *frames = argc > 2 ? argv[2] : NULL;
	static const struct { int w, h, fmt, rows; const char *tag; } sizes[] = {
		{ 480, 800, ZL_UI_FMT_XRGB8888, 40, "phone" }, { 240, 320, ZL_UI_FMT_RGB565, 20, "esp32" } };
	char p[512];
	for (int k = 0; k < 2; k++) {
		zl_ui_sim sim;
		if (zl_ui_sim_open(&sim, sizes[k].w, sizes[k].h, sizes[k].fmt, sizes[k].rows, pool, sizeof pool)) return 1;
		zl_ui_font_clear();
		if (k) { zl_ui_font_add(&zl_ui_font_deva_14); zl_ui_font_add(&zl_ui_font_arab_14); }
		else { zl_ui_font_add(&zl_ui_font_deva_16); zl_ui_font_add(&zl_ui_font_arab_16); }
		for (int dark = 0; dark < 2; dark++) {
			zl_ui_use_theme(dark ? ZL_UI_THEME_DARK : ZL_UI_THEME_LIGHT);
			build(k == 0);
			zl_ui_sim_wait(2200);
			snprintf(p, sizeof p, "%s/%s-12-notices%s.png", out, sizes[k].tag, dark ? "-dark" : "");
			zl_ui_sim_png(&sim, p);
		}
		if (k && frames) {                                 /* 6 s at 12.5 frames a second */
			zl_ui_use_theme(ZL_UI_THEME_LIGHT);
			build(false);
			for (int i = 0; i < 75; i++) {
				zl_ui_sim_wait(80);
				if (i % 6 == 0) zl_ui_set_value(speed, 72 + (i / 6 * 5) % 9, false);
				snprintf(p, sizeof p, "%s/f%03d.png", frames, i);
				zl_ui_sim_png(&sim, p);
			}
		}
		zl_ui_sim_close(&sim);
	}
	snprintf(p, sizeof p, "%s/notices-themes.png", out);
	return all_themes(p);
}
