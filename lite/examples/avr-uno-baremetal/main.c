/* main.c: zerolag-ui-lite on a bare ATmega328P (Arduino Uno / Nano board, no Arduino core).
 * SSD1306 128x64 on I2C (A4 = SDA, A5 = SCL), 4 buttons to ground on D2..D5:
 * D2 up, D3 down, D4 ok, D5 back. 16 MHz.
 *   make -C lite/examples/avr-uno-baremetal && avrdude -c arduino -p m328p -P /dev/ttyUSB0 -U flash:w:zll-uno.hex
 * Status: built with avr-gcc and its size measured; not yet run on a real Uno. */
#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/delay.h>
#include "zl_lite.h"
#include "../../sim/screens.h"

/* ---- millis on Timer0 ---- */
static volatile uint32_t ms;
ISR(TIMER0_COMPA_vect) { ms++; }
static uint32_t millis_(void) { uint32_t m; cli(); m = ms; sei(); return m; }

/* ---- minimal TWI (I2C) master, 400 kHz ---- */
static void twi_wait(void) { while (!(TWCR & (1 << TWINT))) {} }
static void twi_start(uint8_t addr)
{
	TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN); twi_wait();
	TWDR = (uint8_t)(addr << 1); TWCR = (1 << TWINT) | (1 << TWEN); twi_wait();
}
static void twi_byte(uint8_t b) { TWDR = b; TWCR = (1 << TWINT) | (1 << TWEN); twi_wait(); }
static void twi_stop(void) { TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN); }

static void oled_write(void *u, uint8_t ctrl, const uint8_t *d, uint8_t n)
{
	(void)u;
	twi_start(0x3C);
	twi_byte(ctrl);
	while (n--) twi_byte(*d++);
	twi_stop();
}

static zll_oled oled;

int main(void)
{
	TCCR0A = (1 << WGM01); OCR0A = 249; TCCR0B = (1 << CS01) | (1 << CS00); TIMSK0 = (1 << OCIE0A);   /* 1 ms */
	TWSR = 0; TWBR = 12;                                       /* 400 kHz at 16 MHz */
	DDRD &= (uint8_t)~0x3C; PORTD |= 0x3C;                     /* D2..D5 inputs with pull-ups */
	sei();
	_delay_ms(50);
	oled.write = oled_write; oled.chunk = 32;
	zll_oled_init(&oled, 128, 64);
	zll_init(&oled.disp);
	make_screens();
	zll_screen *screens[4] = { &scr_menu, &scr_ctl, &scr_dash, &scr_gauge };
	uint8_t cur = 0, last = 0x3C;
	zll_show(screens[cur]);
	for (;;) {
		uint8_t now = PIND & 0x3C, pressed = (uint8_t)(last & ~now);  /* falling edges */
		last = now;
		if (pressed & (1 << 2)) zll_key(ZLL_KEY_UP);
		if (pressed & (1 << 3)) zll_key(ZLL_KEY_DOWN);
		if (pressed & (1 << 4)) zll_key(ZLL_KEY_OK);
		if (pressed & (1 << 5)) { cur = (uint8_t)((cur + 1) & 3); zll_show(screens[cur]); }   /* back = next screen */
		zll_tick(millis_());
		_delay_ms(10);                                         /* simple debounce */
	}
}
