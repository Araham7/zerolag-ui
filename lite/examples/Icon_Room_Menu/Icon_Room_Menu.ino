/* Icon_Room_Menu: a room control menu with big icons, for zerolag-ui-lite 0.3 on an Arduino
 * Uno / Nano. LEFT / RIGHT pick a device, OK switches it on or off (pins D8..D11, e.g. LEDs or
 * relays), the picked icon is shown twice as big, and a short note says what changed.
 * A good first project: change the icons (see zll_icons.h) and the names.
 * Wiring: SSD1306 128x64 I2C (SDA A4, SCL A5); buttons to GND on D2 left, D3 right, D4 ok.
 * Status: compiled on a PC against stand-in Arduino headers; not yet run on a board. */
#include <Wire.h>
#include <zl_lite.h>

static zll_oled oled;
static zll_screen room;
static zll_obj title, icon[4], name, pick, big, state_led, note;
static uint8_t cur = 0, on[4];
static const uint8_t out_pin[4] = { 8, 9, 10, 11 };
static const char n0[] PROGMEM = "Light", n1[] PROGMEM = "Fan", n2[] PROGMEM = "Door", n3[] PROGMEM = "Music";
static const char *const names[4] = { n0, n1, n2, n3 };

static void oled_write(void *u, uint8_t ctrl, const uint8_t *d, uint8_t n)
{
	(void)u;
	Wire.beginTransmission(0x3C);
	Wire.write(ctrl);
	Wire.write(d, n);
	Wire.endTransmission();
}

static const uint8_t *picture(uint8_t i)
{
	switch (i) {
	case 0: return on[0] ? zll_i16_bulb_on : zll_i16_bulb;
	case 1: return zll_i16_fan;
	case 2: return on[2] ? zll_i16_unlock : zll_i16_lock;
	default: return on[3] ? zll_i16_play : zll_i16_pause;
	}
}

static void show_pick(void)
{
	zll_invalidate(&pick);
	pick.x = (uint8_t)(1 + cur * 22);                       /* move the frame */
	zll_invalidate(&pick);
	zll_invalidate(&big);
	big.data = picture(cur);
	zll_set_value(&state_led, on[cur]);
}

void setup()
{
	pinMode(2, INPUT_PULLUP); pinMode(3, INPUT_PULLUP); pinMode(4, INPUT_PULLUP);
	for (uint8_t i = 0; i < 4; i++) pinMode(out_pin[i], OUTPUT);
	Wire.begin(); Wire.setClock(400000);
	oled.write = oled_write; oled.chunk = 30;
	zll_oled_init(&oled, 128, 64);
	zll_init(&oled.disp);

	zll_label(&title, 0, 0, PSTR(" MY ROOM"), ZLL_PGM | ZLL_INVERT);
	zll_add(&room, &title);
	for (uint8_t i = 0; i < 4; i++) {
		zll_icon(&icon[i], (uint8_t)(4 + i * 22), 14, picture(i), 16, 16);
		zll_add(&room, &icon[i]);
	}
	zll_frame(&pick, 1, 11, 22, 22, NULL, 0);
	zll_icon_big(&big, 92, 14, picture(0), 16, 16, 2);    /* 32x32 */
	zll_led(&state_led, 4, 40, PSTR("on"), ZLL_PGM, 0);
	zll_add(&room, &pick); zll_add(&room, &big); zll_add(&room, &state_led);
	zll_label(&name, 30, 40, names[cur], ZLL_PGM);
	name.w = 40;                                            /* room for the longest name */
	zll_add(&room, &name);
	zll_show(&room);
}

void loop()
{
	static uint8_t last = 0x07;
	uint8_t now = (uint8_t)(digitalRead(2) | digitalRead(3) << 1 | digitalRead(4) << 2);
	uint8_t pressed = (uint8_t)(last & ~now);
	last = now;
	if (pressed & 1 && cur > 0) { cur--; show_pick(); zll_set_text(&name, names[cur], 1); }
	if (pressed & 2 && cur < 3) { cur++; show_pick(); zll_set_text(&name, names[cur], 1); }
	if (pressed & 4) {                                      /* OK: switch it */
		on[cur] = !on[cur];
		digitalWrite(out_pin[cur], on[cur] ? HIGH : LOW);
		icon[cur].data = picture(cur);
		zll_invalidate(&icon[cur]);
		show_pick();
		zll_toast(&note, on[cur] ? PSTR("Switched on") : PSTR("Switched off"), ZLL_PGM, 1200);
	}
	zll_tick(millis());
	delay(10);
}
