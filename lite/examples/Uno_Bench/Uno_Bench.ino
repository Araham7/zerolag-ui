/* Uno_Bench: measures zerolag-ui-lite on an Arduino Uno / Nano with a 128x64 SSD1306 OLED
 * (I2C: SDA A4, SCL A5) and prints the numbers on the serial monitor (115200 baud), so they
 * can go into docs/lite.md. The times include sending the pixels over I2C at 400 kHz.
 * Flash and RAM: read the two lines the Arduino IDE prints after "Verify".
 * Status: compiled on a PC against stand-in headers; not yet run on a real board. */
#include <Wire.h>
#include <zl_lite.h>

static zll_oled oled;
static zll_screen scr;
static zll_obj title, slider, bar, toggle, list;

static void oled_write(void *u, uint8_t ctrl, const uint8_t *d, uint8_t n)
{
	(void)u;
	Wire.beginTransmission(0x3C);
	Wire.write(ctrl);
	Wire.write(d, n);
	Wire.endTransmission();
}

static int free_ram(void)
{
#ifdef __AVR__
	extern int __heap_start, *__brkval;
	int v;
	return (int)&v - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
#else
	return -1;
#endif
}

void setup()
{
	Serial.begin(115200);
	Wire.begin(); Wire.setClock(400000);
	oled.write = oled_write; oled.chunk = 30;
	zll_oled_init(&oled, 128, 64);
	zll_init(&oled.disp);
	zll_label(&title, 0, 0, PSTR("Settings"), ZLL_PGM);
	zll_slider(&slider, 0, 12, 128, 0, 100, 40, NULL);
	zll_bar(&bar, 0, 24, 128, 6, 0, 100, 60);
	zll_toggle(&toggle, 0, 33, PSTR("Auto"), ZLL_PGM, true, NULL);
	zll_list(&list, 0, 44, 128, 20, PSTR("Wi-Fi\nDisplay\nAbout"), ZLL_PGM, NULL);
	zll_add(&scr, &title); zll_add(&scr, &slider); zll_add(&scr, &bar); zll_add(&scr, &toggle); zll_add(&scr, &list);
	Serial.println(F("ZLBENCH start"));
}

void loop()
{
	unsigned long best_full = 0xFFFFFFFF, best_val = 0xFFFFFFFF, best_key = 0xFFFFFFFF;
	for (uint8_t i = 0; i < 10; i++) {
		unsigned long a = micros(); zll_show(&scr); zll_render(); a = micros() - a;          /* whole screen */
		if (a < best_full) best_full = a;
		a = micros(); zll_set_value(&slider, (int16_t)(i * 10)); zll_render(); a = micros() - a;   /* one value */
		if (a < best_val) best_val = a;
		a = micros(); zll_key(i & 1 ? ZLL_KEY_UP : ZLL_KEY_DOWN); a = micros() - a;          /* a key press, drawn at once */
		if (a < best_key) best_key = a;
	}
	Serial.print(F("ZLBENCH uno full_screen_us=")); Serial.print(best_full);
	Serial.print(F(" value_change_us=")); Serial.print(best_val);
	Serial.print(F(" key_to_screen_us=")); Serial.print(best_key);
	Serial.print(F(" free_ram_bytes=")); Serial.println(free_ram());
	delay(5000);
}
