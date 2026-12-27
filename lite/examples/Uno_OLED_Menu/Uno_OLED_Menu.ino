/* Uno_OLED_Menu: zerolag-ui-lite on an Arduino Uno / Nano with a 0.96" SSD1306 OLED.
 * Wiring: OLED SDA -> A4, SCL -> A5, VCC -> 5V (or 3.3V), GND. Buttons to GND on
 * D2 (up), D3 (down), D4 (ok), D5 (back / next screen).
 * For an SH1106 (1.3" OLEDs) set oled.sh1106 = 1.
 * Status: compiled on a PC against stand-in Arduino headers, and the same code was built
 * with avr-gcc for the ATmega328P (about 10 KB flash, 0.7 KB RAM); not yet run on a board. */
#include <Wire.h>
#include <zl_lite.h>

static zll_oled oled;
static zll_screen menu, info;
static zll_obj title, list, t2, temp, bar, back_hint;
static const uint8_t PIN_UP = 2, PIN_DOWN = 3, PIN_OK = 4, PIN_BACK = 5;

static void oled_write(void *u, uint8_t ctrl, const uint8_t *d, uint8_t n)
{
	(void)u;
	Wire.beginTransmission(0x3C);
	Wire.write(ctrl);
	Wire.write(d, n);
	Wire.endTransmission();
}

static void on_pick(zll_obj *o, uint8_t ev)
{
	if (ev == ZLL_EV_CLICK && o->val == 1) zll_show(&info);   /* "Sensor" opens the info screen */
}

void setup()
{
	pinMode(PIN_UP, INPUT_PULLUP); pinMode(PIN_DOWN, INPUT_PULLUP);
	pinMode(PIN_OK, INPUT_PULLUP); pinMode(PIN_BACK, INPUT_PULLUP);
	Wire.begin();
	Wire.setClock(400000);
	oled.write = oled_write;
	oled.chunk = 30;                     /* Wire's buffer on AVR is 32 bytes */
	zll_oled_init(&oled, 128, 64);
	zll_init(&oled.disp);

	zll_label(&title, 0, 0, PSTR(" MENU"), ZLL_PGM | ZLL_INVERT);
	zll_list(&list, 0, 12, 128, 50, PSTR("Lights\nSensor\nTimer\nAbout"), ZLL_PGM, on_pick);
	zll_add(&menu, &title); zll_add(&menu, &list);

	zll_label(&t2, 0, 0, PSTR("Sensor"), ZLL_PGM);
	zll_number(&temp, 0, 16, 128, PSTR("Temp"), ZLL_PGM, 0, 1, "C");
	zll_bar(&bar, 0, 30, 128, 9, 0, 1023, 0);
	zll_label(&back_hint, 0, 54, PSTR("back: D5"), ZLL_PGM);
	zll_add(&info, &t2); zll_add(&info, &temp); zll_add(&info, &bar); zll_add(&info, &back_hint);
	zll_show(&menu);
}

void loop()
{
	static uint8_t last = 0xFF;
	uint8_t now = (uint8_t)((digitalRead(PIN_UP) << 0) | (digitalRead(PIN_DOWN) << 1) | (digitalRead(PIN_OK) << 2) | (digitalRead(PIN_BACK) << 3));
	uint8_t pressed = (uint8_t)(last & ~now);
	last = now;
	if (pressed & 1) zll_key(ZLL_KEY_UP);
	if (pressed & 2) zll_key(ZLL_KEY_DOWN);
	if (pressed & 4) zll_key(ZLL_KEY_OK);
	if (pressed & 8) zll_show(&menu);
	int a0 = analogRead(A0);                 /* e.g. an LM35 or a potentiometer */
	zll_set_value(&temp, (int16_t)((long)a0 * 500 / 1023));   /* LM35: 10 mV per degree, 0.1 C steps */
	zll_set_value(&bar, (int16_t)a0);
	zll_tick(millis());
	delay(10);
}
