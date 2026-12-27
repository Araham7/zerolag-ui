/* live.c: zerolag-ui itself in the browser, for the website. The pages are ordinary
 * zerolag-ui code; the "board" is a pixel buffer that the page shows on a canvas.
 * Built by website/build.py with zig's C compiler (pip install ziglang) into live.wasm.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui.h"
#include "../demos/sim_drive.h"
#include <string.h>

#define W 320
#define H 480
#define EXPORT __attribute__((used, visibility("default")))

static uint32_t fb[W * H], buf[W * 24];
static uint8_t pool[256 * 1024], rgba[W * H * 4];
static zl_ui_display disp;
static int dirty, page, theme = ZL_UI_THEME_ZEROLAG, timer = -1;

static void flush(zl_ui_display *d, const zl_ui_area *a, const void *px)
{
	const uint32_t *p = px;
	(void)d;
	for (int y = a->y0; y < a->y1; y++) for (int x = a->x0; x < a->x1; x++) fb[y * W + x] = *p++;
	dirty = 1;
}

/* a slow wave from whole numbers: -100..100 */
static int wave(int t, int period)
{
	int x = ((t % period) + period) % period * 4000 / period;
	int y = x < 2000 ? x - 1000 : 3000 - x;
	return (y * 3 - y * y / 1000 * y / 1000) / 20;
}

static zl_ui_obj *root(const char *title)
{
	const zl_ui_theme *t = zl_ui_theme_get();
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 0, 0);
	zl_ui_appbar_create(s, NULL, title);
	zl_ui_obj *b = zl_ui_obj_create(s);
	zl_ui_set_size(b, ZL_UI_FILL, 0);
	zl_ui_set_grow(b, 1);
	zl_ui_set_layout(b, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(b, t->pad, t->gap);
	zl_ui_set_flag(b, ZL_UI_SCROLLABLE, true);
	return b;
}
static zl_ui_obj *row(zl_ui_obj *p)
{
	zl_ui_obj *r = zl_ui_obj_create(p);
	zl_ui_set_size(r, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_set_layout(r, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_BETWEEN, ZL_UI_PLACE_CENTER, false);
	return r;
}

/* ---- 0: a machine panel in Hindi or English */
static zl_ui_obj *tank, *scope, *temp;
static int tick_n;
static void machine_tick(void *u)
{
	(void)u;
	tick_n++;
	int16_t v[2] = { (int16_t)(55 + wave(tick_n, 70) / 4 + wave(tick_n * 7, 31) / 16), (int16_t)(35 + wave(tick_n * 3, 110) / 6) };
	zl_ui_scope_add(scope, v);
	if (tick_n % 4 == 0) zl_ui_set_value(tank, 60 + wave(tick_n, 400) * 3 / 10, false);
	if (tick_n % 10 == 0) zl_ui_set_value(temp, 425 + wave(tick_n, 300) / 6, false);
}
static void p_machine(void)
{
	zl_ui_obj *b = root("पंप स्टेशन 2"), *r = row(b);
	tank = zl_ui_tank_create(r, 0, 100, 64, "%");
	zl_ui_tank_set_limits(tank, 40, 85);
	zl_ui_set_size(tank, 104, 130);
	scope = zl_ui_scope_create(r, ZL_UI_SCOPE_ROLL, 90, 0, 100);
	zl_ui_scope_add_trace(scope, "बहाव"); zl_ui_scope_add_trace(scope, "दबाव");
	zl_ui_set_size(scope, 0, 130); zl_ui_set_grow(scope, 1);
	for (int i = 0; i < 90; i++) { int16_t v[2] = { (int16_t)(55 + wave(i, 70) / 4 + wave(i * 7, 31) / 16), (int16_t)(35 + wave(i * 3, 110) / 6) }; zl_ui_scope_add(scope, v); }
	tick_n = 90;
	r = row(b);
	temp = zl_ui_bignum_create(r, 425, 1, "\xC2\xB0" "C");
	zl_ui_set_font(temp, zl_ui_theme_get()->title);
	zl_ui_obj *t = zl_ui_tile_create(r, ZL_UI_ICON_PUMP, "पंप", true);
	zl_ui_set_size(t, 140, ZL_UI_CONTENT);
	zl_ui_obj *al = zl_ui_alarms_create(b);
	zl_ui_alarms_raise(al, 1, ZL_UI_ALARM_WARNING, "फ़िल्टर बदलें", "10:42");
	zl_ui_alarms_raise(al, 2, ZL_UI_ALARM_ERROR, "मोटर बहुत गरम", "10:47");
	zl_ui_button_set_kind(zl_ui_button_create(b, ZL_UI_ICON_ESTOP " बंद करें"), ZL_UI_BTN_DANGER);
	timer = zl_ui_timer_add(80, machine_tick, NULL);
}

/* ---- 1: controls */
static zl_ui_obj *arc_l;
static void on_arc(zl_ui_obj *o, zl_ui_event *e) { if (e->code == ZL_UI_EV_VALUE_CHANGED) zl_ui_label_set_textf(arc_l, "%d %%", (int)zl_ui_get_value(o)); }
static void p_controls(void)
{
	zl_ui_obj *b = root("Controls"), *r = row(b);
	zl_ui_obj *a = zl_ui_arc_create(r, 0, 100, 65);
	zl_ui_set_size(a, 130, 130);
	arc_l = zl_ui_label_create(a, "65 %");
	zl_ui_set_font(arc_l, zl_ui_theme_get()->title);
	zl_ui_set_at(arc_l, ZL_UI_AT_CENTER, 0, 0);
	zl_ui_set_cb(a, on_arc, NULL);
	zl_ui_set_size(zl_ui_knob_create(r, 0, 100, 40), 96, 96);
	zl_ui_slider_create(b, 0, 100, 40);
	zl_ui_range_create(b, 0, 100, 25, 75);
	zl_ui_segmented_create(b, "Auto\nManual\nOff");
	r = row(b);
	zl_ui_checkbox_create(r, "Wi-Fi"); zl_ui_set_checked(zl_ui_switch_create(r), true); zl_ui_radio_create(r, "Low");
	zl_ui_rating_create(b, 5, 3);
	r = row(b);
	zl_ui_obj *w[] = { zl_ui_spinbox_create(r, 0, 100, 12, 1), zl_ui_dropdown_create(r, "Red\nGreen\nBlue", 0) };
	for (int i = 0; i < 2; i++) { w[i]->w = 0; zl_ui_set_grow(w[i], 1); }
}

/* ---- 2: motor drive with a pretend drive */
static zl_ui_obj *drv, *drv_sc;
static sim_drive sd;
static void drive_tick(void *u)
{
	(void)u;
	sim_drive_step(&sd, zl_ui_drive_control(drv), zl_ui_get_value(drv));
	zl_ui_drive_update(drv, sd.sw, sd.speed);
	int16_t v = (int16_t)sd.speed;
	zl_ui_scope_add(drv_sc, &v);
}
static void p_drive(void)
{
	zl_ui_obj *b = root("Motor drive");
	drv = zl_ui_drive_create(b, "Conveyor", 0, 3000, "rpm");
	zl_ui_set_value(drv, 1500, false);
	drv_sc = zl_ui_scope_create(b, ZL_UI_SCOPE_ROLL, 120, 0, 3000);
	zl_ui_scope_add_trace(drv_sc, "rpm");
	zl_ui_set_size(drv_sc, ZL_UI_FILL, 110);
	memset(&sd, 0, sizeof sd); sd.sw = 0x0240;
	timer = zl_ui_timer_add(60, drive_tick, NULL);
}

/* ---- 3: phone settings, shade and bottom bar */
static void p_phone(void)
{
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj *b = root("Settings");
	zl_ui_set_pad(b, 0, 0);
	zl_ui_obj *l = zl_ui_list_create(b);
	zl_ui_set_size(l, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_settings_row_switch(zl_ui_settings_row_create(l, ZL_UI_ICON_WIFI, "Wi-Fi", "ZeroLag-Home"), true);
	zl_ui_settings_row_switch(zl_ui_settings_row_create(l, ZL_UI_ICON_BLUETOOTH, "Bluetooth", NULL), false);
	zl_ui_settings_row_value(zl_ui_settings_row_create(l, ZL_UI_ICON_GLOBE, "Language", NULL), "हिन्दी");
	zl_ui_settings_row_value(zl_ui_settings_row_create(l, ZL_UI_ICON_BATTERY, "Battery", "About 9 hours left"), "76 %");
	zl_ui_settings_row_value(zl_ui_settings_row_create(l, ZL_UI_ICON_INFO, "About", NULL), NULL);
	zl_ui_obj *n = zl_ui_bottomnav_create(s);
	zl_ui_bottomnav_add(n, ZL_UI_ICON_HOME, "Home"); zl_ui_bottomnav_add(n, ZL_UI_ICON_CHAT, "Chat"); zl_ui_bottomnav_add(n, ZL_UI_ICON_GEAR, "Settings");
	zl_ui_bottomnav_badge(n, 1, 4); zl_ui_set_value(n, 2, false);
	zl_ui_obj *sh = zl_ui_shade_create(), *t = zl_ui_shade_tiles(sh);
	const char *ic[] = { ZL_UI_ICON_WIFI, ZL_UI_ICON_BLUETOOTH, ZL_UI_ICON_BULB, ZL_UI_ICON_MUTE }, *nm[] = { "Wi-Fi", "Bluetooth", "Torch", "Silent" };
	for (int i = 0; i < 4; i++) { zl_ui_obj *q = zl_ui_tile_create(t, ic[i], nm[i], !i); zl_ui_set_size(q, ZL_UI_PCT(45), ZL_UI_CONTENT); zl_ui_set_grow(q, 1); }
	zl_ui_shade_notify(sh, ZL_UI_ICON_DOWNLOAD, "Update ready", "Version 2.1 can be installed now.", "9:02");
	zl_ui_shade_notify(sh, ZL_UI_ICON_CHAT, "Diya", "The pump is running again.", "9:41");
}

/* ---- 4: charts and gauges */
static uint8_t heat[60];
static void p_charts(void)
{
	zl_ui_obj *b = root("Charts and gauges");
	zl_ui_obj *c = zl_ui_chart_create(b, ZL_UI_CHART_AREA, 24);
	int s0 = zl_ui_chart_series(c, ZL_UI_COLOR_PRIMARY), s1 = zl_ui_chart_series(c, zl_ui_theme_get()->warning);
	for (int i = 0; i < 24; i++) { zl_ui_chart_set(c, s0, i, (int16_t)(60 + wave(i, 17) / 4)); zl_ui_chart_set(c, s1, i, (int16_t)(30 + wave(i * 3, 29) / 5)); }
	zl_ui_obj *r = row(b);
	zl_ui_set_size(zl_ui_gauge_create(r, 0, 120, 72, "km/h"), 130, 130);
	zl_ui_obj *p = zl_ui_pie_create(r, true);
	zl_ui_set_size(p, 110, 110);
	zl_ui_pie_add(p, 45, zl_ui_theme_get()->primary); zl_ui_pie_add(p, 25, zl_ui_theme_get()->warning); zl_ui_pie_add(p, 30, zl_ui_theme_get()->success);
	for (int i = 0; i < 60; i++) heat[i] = (uint8_t)((i * 41 + i / 12 * 30) % 256);
	zl_ui_set_size(zl_ui_heatmap_create(b, 12, 5, heat), ZL_UI_FILL, 80);
}

/* ---- 5: languages */
static void p_languages(void)
{
	zl_ui_obj *b = root("Languages");
	zl_ui_marquee_create(b, "मशीन ठीक चल रही है। अगली सर्विस सोमवार को सुबह 9 बजे होगी, फ़िल्टर आज ही मँगवा लें।");
	zl_ui_label_create(b, "नमस्ते! क्षमता, कृपया, स्टेशन");
	zl_ui_label_create(b, "السلام علیکم! موٹر چل رہی ہے");
	zl_ui_label_create(b, "নমস্কার! পাম্প চালু আছে");
	zl_ui_label_create(b, "Mixed: speed गति رفتار গতি 72 %");
	zl_ui_obj *r = row(b);
	zl_ui_set_grow(zl_ui_button_create(r, "शुरू"), 1); zl_ui_set_grow(zl_ui_button_create(r, "شروع"), 1); zl_ui_set_grow(zl_ui_button_create(r, "শুরু"), 1);
	zl_ui_dropdown_create(b, "हिन्दी\nاردو\nবাংলা\nEnglish", 0);
	zl_ui_checkbox_create(b, "अपने आप चालू करें");
}

/* ---- 6: keyboard */
static void p_text(void)
{
	zl_ui_obj *b = root("Text input");
	zl_ui_obj *t = zl_ui_textarea_create(b, "Wi-Fi name", true);
	zl_ui_textarea_set_text(t, "ZeroLag-Home");
	zl_ui_obj *m = zl_ui_textarea_create(b, "Type here", false);
	zl_ui_set_size(m, ZL_UI_FILL, 110);
	zl_ui_keyboard_create(b, m);
	zl_ui_focus(m);
}

static void (*const PAGES[])(void) = { p_machine, p_controls, p_drive, p_phone, p_charts, p_languages, p_text };

static void show(void)
{
	if (timer >= 0) { zl_ui_timer_del(timer); timer = -1; }
	zl_ui_obj_clean(zl_ui_top_layer());
	zl_ui_obj_clean(zl_ui_screen());
	PAGES[page]();
}

EXPORT int live_w(void) { return W; }
EXPORT int live_h(void) { return H; }
EXPORT uint8_t *live_pixels(void) { return rgba; }
EXPORT void live_start(int p, int th)
{
	page = p >= 0 && p < (int)(sizeof PAGES / sizeof PAGES[0]) ? p : 0;
	if (th >= 0 && th < ZL_UI_THEME_COUNT) theme = th;
	if (!disp.w) {
		disp.w = W; disp.h = H; disp.fmt = ZL_UI_FMT_XRGB8888; disp.buf = buf; disp.buf_px = W * 24; disp.flush = flush;
		zl_ui_init(&disp, pool, sizeof pool);
		zl_ui_icons_add(&zl_ui_icons_16); zl_ui_icons_add(&zl_ui_icons_24);
		zl_ui_font_add(&zl_ui_font_deva_14); zl_ui_font_add(&zl_ui_font_deva_16); zl_ui_font_add(&zl_ui_font_deva_20);
		zl_ui_font_add(&zl_ui_font_arab_16); zl_ui_font_add(&zl_ui_font_beng_16);
	}
	zl_ui_use_theme((uint8_t)theme);
	show();
}
EXPORT void live_theme(int th) { if (th >= 0 && th < ZL_UI_THEME_COUNT) { theme = th; zl_ui_use_theme((uint8_t)th); } }
EXPORT const char *live_theme_names(void) { return zl_ui_theme_names(); }
EXPORT void live_pointer(int x, int y, int down) { zl_ui_pointer((zl_coord)x, (zl_coord)y, down != 0); }
EXPORT void live_key(int k) { zl_ui_key((uint32_t)k); }
/* one step; 1 = the picture changed (then read live_pixels) */
EXPORT int live_tick(uint32_t ms)
{
	zl_ui_tick(ms);
	if (!dirty) return 0;
	dirty = 0;
	for (int i = 0; i < W * H; i++) { rgba[i * 4] = (uint8_t)(fb[i] >> 16); rgba[i * 4 + 1] = (uint8_t)(fb[i] >> 8); rgba[i * 4 + 2] = (uint8_t)fb[i]; rgba[i * 4 + 3] = 255; }
	return 1;
}
