/* bench.c: zerolag-ui-lite timing firmware for the ATmega328P (Arduino Uno, 16 MHz), run on
 * the simavr simulator by uno-sim.c. Same code path as a real Uno: the 4 demo screens of
 * lite/sim/screens.h, drawn to an SSD1306 OLED over the real TWI (I2C) hardware at 400 kHz.
 * It writes a marker to GPIOR0 before and after each measured step; the simulator notes the
 * CPU cycle of each write. */
#include <avr/io.h>
#include <avr/interrupt.h>
#include "zl_lite.h"
#include "../../lite/sim/screens.h"

#define MARK(v) (GPIOR0 = (v))

static volatile uint32_t ms;
ISR(TIMER0_COMPA_vect) { ms++; }

static void twi_wait(void) { while (!(TWCR & (1 << TWINT))) {} }
static void oled_write(void *u, uint8_t ctrl, const uint8_t *d, uint8_t n)
{
	(void)u;
	TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN); twi_wait();
	TWDR = 0x3C << 1; TWCR = (1 << TWINT) | (1 << TWEN); twi_wait();
	TWDR = ctrl; TWCR = (1 << TWINT) | (1 << TWEN); twi_wait();
	while (n--) { TWDR = *d++; TWCR = (1 << TWINT) | (1 << TWEN); twi_wait(); }
	TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
	while (TWCR & (1 << TWSTO)) {}
}

static zll_oled oled;

int main(void)
{
	TCCR0A = (1 << WGM01); OCR0A = 249; TCCR0B = (1 << CS01) | (1 << CS00); TIMSK0 = (1 << OCIE0A);
	TWSR = 0; TWBR = 12;                                       /* 400 kHz at 16 MHz */
	sei();
	oled.write = oled_write; oled.chunk = 32;
	zll_oled_init(&oled, 128, 64);
	zll_init(&oled.disp);
	make_screens();
	zll_screen *s[4] = { &scr_menu, &scr_ctl, &scr_dash, &scr_gauge };
	for (uint8_t i = 0; i < 4; i++) { MARK(10 + i); zll_show(s[i]); zll_render(); MARK(20 + i); }   /* whole screens */
	zll_show(&scr_ctl); zll_render();
	MARK(30); zll_set_value(&c_sl, 70); zll_render(); MARK(31);                                    /* one slider value */
	zll_show(&scr_menu); zll_render();
	MARK(40); zll_key(ZLL_KEY_DOWN); MARK(41);                                                     /* key to screen */
	MARK(50); zll_key(ZLL_KEY_DOWN); MARK(51);
	zll_show(&scr_dash); zll_render();                                                             /* picture of this one */
	MARK(0xFF);
	for (;;) {}
}
