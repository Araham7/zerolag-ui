/* Uno_Thermostat: a 3-tab thermostat with zerolag-ui-lite 0.2 on an Arduino Uno / Nano.
 * Tabs (Home / Set / Graph), status bar with clock, 7-segment temperature, LED, spin box,
 * roller, toggle, line chart, and a message box before saving.
 * Wiring: SSD1306 128x64 I2C (SDA A4, SCL A5); buttons to GND on D2 up, D3 down, D4 left,
 * D5 right, D6 ok, D7 back; LM35 (or a potentiometer) on A0.
 * Status: compiled on a PC against stand-in Arduino headers; not yet run on a board. */
#include <Wire.h>
#include <zl_lite.h>

static zll_oled oled;
static zll_screen home, setp, graph;
static zll_obj tabs1, tabs2, tabs3, bar, temp, unit, heat, target_l, target, mode, eco, save, chart, ask;
static uint8_t history[48];
static int16_t target_c = 22;
static const uint8_t pins[6] = { 2, 3, 4, 5, 6, 7 };
static const uint8_t keys[6] = { ZLL_KEY_UP, ZLL_KEY_DOWN, ZLL_KEY_LEFT, ZLL_KEY_RIGHT, ZLL_KEY_OK, ZLL_KEY_BACK };

static void oled_write(void *u, uint8_t ctrl, const uint8_t *d, uint8_t n)
{
	(void)u;
	Wire.beginTransmission(0x3C);
	Wire.write(ctrl);
	Wire.write(d, n);
	Wire.endTransmission();
}

static void on_tab(zll_obj *o, uint8_t ev)
{
	if (ev != ZLL_EV_CHANGE) return;
	zll_screen *to[3] = { &home, &setp, &graph };
	zll_obj *t[3] = { &tabs1, &tabs2, &tabs3 };
	uint8_t v = (uint8_t)o->val;
	zll_set_value(t[v], v);                       /* every screen has its own tab row */
	zll_show(to[v]);
}

static void on_ask(zll_obj *o, uint8_t ev)
{
	if (ev == ZLL_EV_CLICK && o->val == 1) target_c = target.val;   /* "Yes" */
}
static void on_save(zll_obj *o, uint8_t ev) { (void)o; if (ev == ZLL_EV_CLICK) zll_popup(&ask); }

void setup()
{
	for (uint8_t i = 0; i < 6; i++) pinMode(pins[i], INPUT_PULLUP);
	Wire.begin(); Wire.setClock(400000);
	oled.write = oled_write; oled.chunk = 30;
	zll_oled_init(&oled, 128, 64);
	zll_init(&oled.disp);

	zll_tabs(&tabs1, 0, PSTR("Home\nSet\nGraph"), ZLL_PGM, on_tab);
	zll_statusbar(&bar, PSTR("Room"), ZLL_PGM, 90, 3);   /* shown under the tabs */
	bar.y = 11;
	zll_seg7(&temp, 0, 24, 30, 3, 0, 1);
	zll_label(&unit, 80, 46, PSTR("\x86" "C"), ZLL_PGM);
	zll_led(&heat, 96, 26, PSTR("Heat"), ZLL_PGM, 0);
	zll_add(&home, &tabs1); zll_add(&home, &bar); zll_add(&home, &temp); zll_add(&home, &unit); zll_add(&home, &heat);

	zll_tabs(&tabs2, 0, PSTR("Home\nSet\nGraph"), ZLL_PGM, on_tab);
	zll_spinbox(&target, 0, 13, 128, PSTR("Target \x86" "C"), ZLL_PGM, 10, 30, target_c, 1, NULL);
	zll_label(&target_l, 0, 31, PSTR("Mode"), ZLL_PGM);
	zll_roller(&mode, 40, 23, 88, PSTR("Auto\nComfort\nNight\nAway"), ZLL_PGM, 0, NULL);
	zll_button(&save, 0, 52, 36, PSTR("Save"), ZLL_PGM, on_save);
	zll_toggle(&eco, 42, 53, PSTR("Eco"), ZLL_PGM, false, NULL);
	zll_msgbox(&ask, PSTR("Save new target?"), PSTR("No\nYes"), ZLL_PGM, on_ask);
	zll_add(&setp, &tabs2); zll_add(&setp, &target); zll_add(&setp, &target_l); zll_add(&setp, &mode);
	zll_add(&setp, &save); zll_add(&setp, &eco);

	zll_tabs(&tabs3, 0, PSTR("Home\nSet\nGraph"), ZLL_PGM, on_tab);
	zll_chart(&chart, 0, 12, 128, 52, history, sizeof history);
	zll_add(&graph, &tabs3); zll_add(&graph, &chart);
	zll_show(&home);
}

void loop()
{
	static uint8_t last = 0x3F;
	static uint32_t sampled;
	uint8_t now = 0;
	for (uint8_t i = 0; i < 6; i++) if (digitalRead(pins[i])) now |= (uint8_t)(1 << i);
	uint8_t pressed = (uint8_t)(last & ~now);
	last = now;
	for (uint8_t i = 0; i < 6; i++) if (pressed & (1 << i)) zll_key(keys[i]);

	uint32_t ms = millis();
	if (ms - sampled >= 1000) {                   /* once a second */
		sampled = ms;
		int16_t t10 = (int16_t)((long)analogRead(A0) * 500 / 1023);   /* LM35: 0.1 C steps */
		zll_set_value(&temp, t10);
		zll_set_value(&heat, t10 < target_c * 10 ? 1 : 0);
		zll_chart_push(&chart, (uint8_t)(t10 / 5 > 100 ? 100 : t10 / 5));   /* 0..50 C as 0..100 */
		uint32_t s = ms / 1000;
		zll_clock_set(&bar, (uint8_t)(s / 3600 % 24), (uint8_t)(s / 60 % 60), (uint8_t)(s % 60));
	}
	zll_tick(ms);
	delay(10);
}
