/* Greenhouse_Minimal: the smallest zerolag-ui-lite sketch. Arduino Uno / Nano / Mega with
 * a 128x64 SSD1306 OLED on I2C (SDA A4, SCL A5 on Uno), buttons to GND on D2 (up), D3 (down),
 * D4 (ok), an LM35 or a potentiometer on A0.
 * Status: compiled on a PC against stand-in Arduino headers; not yet run on a board. */
#include <Wire.h>
#include <zl_lite.h>

static zll_oled oled;
static zll_screen scr;
static zll_obj title, temp, fan, save;

static void oled_write(void *u, uint8_t ctrl, const uint8_t *d, uint8_t n)
{
	Wire.beginTransmission(0x3C);       /* most 0.96" SSD1306 boards */
	Wire.write(ctrl);
	Wire.write(d, n);
	Wire.endTransmission();
}

static void on_save(zll_obj *o, uint8_t ev) { if (ev == ZLL_EV_CLICK) { /* save settings */ } }

void setup()
{
	pinMode(2, INPUT_PULLUP); pinMode(3, INPUT_PULLUP); pinMode(4, INPUT_PULLUP);
	Wire.begin(); Wire.setClock(400000);
	oled.write = oled_write; oled.chunk = 30;       /* AVR Wire buffer is 32 bytes */
	zll_oled_init(&oled, 128, 64);                  /* oled.sh1106 = 1 for 1.3" SH1106 */
	zll_init(&oled.disp);

	zll_label(&title, 0, 0, PSTR("Greenhouse"), ZLL_PGM | ZLL_INVERT);
	zll_number(&temp, 0, 16, 128, PSTR("Temp"), ZLL_PGM, 241, 1, "C");   /* 24.1 C */
	zll_toggle(&fan, 0, 30, PSTR("Fan"), ZLL_PGM, false, NULL);
	zll_button(&save, 32, 48, 64, PSTR("Save"), ZLL_PGM | ZLL_CENTER, on_save);
	zll_add(&scr, &title); zll_add(&scr, &temp); zll_add(&scr, &fan); zll_add(&scr, &save);
	zll_show(&scr);
}

void loop()
{
	static uint8_t last = 0xFF;
	uint8_t now = digitalRead(2) | digitalRead(3) << 1 | digitalRead(4) << 2;
	uint8_t pressed = last & ~now; last = now;          /* buttons to GND */
	if (pressed & 1) zll_key(ZLL_KEY_UP);
	if (pressed & 2) zll_key(ZLL_KEY_DOWN);
	if (pressed & 4) zll_key(ZLL_KEY_OK);
	zll_set_value(&temp, analogRead(A0) * 500L / 1023);   /* LM35 on A0, 0.1 C steps */
	zll_tick(millis());
	delay(10);
}
