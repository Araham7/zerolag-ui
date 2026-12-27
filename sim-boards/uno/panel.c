/* panel.c: the newer widgets of zerolag-ui-lite (tile, icon bar, PIN entry, tank, log) on the
 * ATmega328P, run on simavr by uno-sim.c. Presses the same keys as lite/sim/lite-gallery.c, so
 * the OLED must show the same pictures as the PC simulator. GPIOR0 60..62 = picture is ready,
 * 100 + n = check n failed. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include <avr/io.h>
#include <string.h>
#include "zl_lite.h"
#include "../../lite/sim/screens4.h"
#include "../../lite/sim/screens5.h"

#define MARK(v) (GPIOR0 = (v))
#define CHECK(n, c) do { if (!(c)) MARK(100 + (n)); } while (0)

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
static void keys(const char *k)                            /* U D L R O(k) B(ack) */
{
	for (; *k; k++) zll_key(*k == 'U' ? ZLL_KEY_UP : *k == 'D' ? ZLL_KEY_DOWN : *k == 'L' ? ZLL_KEY_LEFT : *k == 'R' ? ZLL_KEY_RIGHT : *k == 'O' ? ZLL_KEY_OK : ZLL_KEY_BACK);
}

static zll_oled oled;

int main(void)
{
	TWSR = 0; TWBR = 12;                                       /* 400 kHz at 16 MHz */
	oled.write = oled_write; oled.chunk = 32;
	zll_oled_init(&oled, 128, 64);
	zll_init(&oled.disp);
	make_screens4(); make_screens5();

	MARK(10); zll_show(&s_tiles); zll_render(); MARK(20);
	keys("ROOODDRLL");
	CHECK(1, (ti[1].flags & ZLL_CHECKED) && ti_events == 3 && ib.val == 3);
	MARK(60);

	MARK(11); zll_show(&s_pin); zll_render(); MARK(21);
	keys("OUODO");
	MARK(30); keys("U"); MARK(31);
	keys("U");
	MARK(61);
	keys("OBOO");
	CHECK(2, pn_done == 1 && !strcmp(pn_buf, "1900") && !zll_editing(&pn));

	MARK(12); zll_show(&s_plant); zll_render(); MARK(22);
	CHECK(3, !memcmp(lg_buf, "Start", 6) && !memcmp(lg_buf + 48, "Valve 2 open", 12));
	MARK(62);
	MARK(40); zll_set_value(&tk[0], 700); zll_render(); MARK(41);
	MARK(50); zll_log_add(&lg, PSTR("New line"), ZLL_PGM); zll_render(); MARK(51);
	zll_set_value(&tk[0], 1000); zll_set_value(&tk[1], 0); zll_render();
	uint16_t sent = zll_pages_sent();
	for (uint8_t i = 1; i < 9; i++) zll_tick(i * 100u);
	CHECK(4, zll_pages_sent() == sent);
	MARK(0xFF);
	for (;;) {}
}
