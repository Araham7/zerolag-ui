/* uno-sim.c: runs sim-boards/uno/bench.elf on simavr (a cycle-exact ATmega328P model) with
 * simavr's SSD1306 OLED model on the TWI bus, prints the measured times and saves the OLED
 * picture as PNG. Test tool only: it links the system's libsimavr (GPL), nothing of it is
 * copied here.  Build: make -C sim-boards/uno   Run: sim-boards/uno/uno-sim [out.png]
 * "uno-sim --panel out-dir" runs panel.elf, the newer widgets, and saves its three screens. */
#include <simavr/sim_avr.h>
#include <simavr/sim_elf.h>
#include <simavr/avr_ioport.h>
#include <simavr/parts/ssd1306_virt.h>
#include <simavr/avr_twi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

static uint64_t mark_at[256];
static uint32_t twi_bytes, bytes_at[256], twi_starts, starts_at[256];
static void on_twi(struct avr_irq_t *irq, uint32_t value, void *param)
{
	(void)irq; (void)param;
	avr_twi_msg_irq_t m; m.u.v = value;
	if (m.u.twi.msg & TWI_COND_START) twi_starts++;
	if (m.u.twi.msg & (TWI_COND_WRITE | TWI_COND_ADDR)) twi_bytes++;
}
static int done, failed;
static const char *panel_dir;
static ssd1306_t oled;
static void png(const char *path, const ssd1306_t *o);
static void on_mark(struct avr_t *avr, avr_io_addr_t addr, uint8_t v, void *param)
{
	(void)addr; (void)param;
	mark_at[v] = avr->cycle; bytes_at[v] = twi_bytes; starts_at[v] = twi_starts;
	if (v == 0xFF) done = 1;
	if (panel_dir && v >= 100 && v < 0xFF) { printf("FAIL: check %d in panel.c\n", v - 100); failed++; }
	if (panel_dir && v >= 60 && v < 63) {
		static const char *const nm[3] = { "tiles", "pin", "plant" };
		char p[512]; snprintf(p, sizeof p, "%s/uno-%s.png", panel_dir, nm[v - 60]);
		png(p, &oled);
	}
	avr->data[addr] = v;
}

static void png(const char *path, const ssd1306_t *o)
{
	enum { S = 4, W = 128 * S, H = 64 * S };
	static uint8_t raw[H * (1 + 3 * W)];
	for (int y = 0; y < H; y++) {
		uint8_t *r = raw + y * (1 + 3 * W); *r++ = 0;
		for (int x = 0; x < W; x++) {
			int on = (o->vram[(y / S) / 8][x / S] >> ((y / S) % 8)) & 1;
			*r++ = on ? 225 : 10; *r++ = on ? 235 : 14; *r++ = on ? 255 : 22;
		}
	}
	uLongf zn = compressBound(sizeof raw);
	uint8_t *z = malloc(zn);
	compress2(z, &zn, raw, sizeof raw, 9);
	FILE *f = fopen(path, "wb");
	if (!f) return;
	static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
	uint8_t ih[13] = { 0, 0, W >> 8, W & 255, 0, 0, H >> 8, H & 255, 8, 2, 0, 0, 0 };
	fwrite(sig, 1, 8, f);
	const char *t[3] = { "IHDR", "IDAT", "IEND" }; const uint8_t *d[3] = { ih, z, NULL }; uint32_t n[3] = { 13, (uint32_t)zn, 0 };
	for (int i = 0; i < 3; i++) {
		uint8_t h[8] = { n[i] >> 24, n[i] >> 16, n[i] >> 8, n[i], 0, 0, 0, 0 };
		memcpy(h + 4, t[i], 4); fwrite(h, 1, 8, f); if (n[i]) fwrite(d[i], 1, n[i], f);
		uint32_t c = crc32(crc32(0, (const uint8_t *)t[i], 4), d[i] ? d[i] : (const uint8_t *)"", n[i]);
		uint8_t cb[4] = { c >> 24, c >> 16, c >> 8, c }; fwrite(cb, 1, 4, f);
	}
	fclose(f); free(z);
}

int main(int argc, char **argv)
{
	if (argc > 2 && !strcmp(argv[1], "--panel")) panel_dir = argv[2];
	const char *elf = panel_dir ? "sim-boards/uno/panel.elf" : "sim-boards/uno/bench.elf", *out = argc > 1 ? argv[1] : "build/uno-sim.png";
	elf_firmware_t fw = { 0 };
	if (elf_read_firmware(elf, &fw)) { fprintf(stderr, "cannot read %s\n", elf); return 1; }
	avr_t *avr = avr_make_mcu_by_name("atmega328p");
	if (!avr) return 1;
	avr_init(avr);
	avr->frequency = 16000000;
	avr_load_firmware(avr, &fw);
	ssd1306_init(avr, &oled, 128, 64);
	ssd1306_wiring_t w = { .chip_select = { 'B', 2 }, .data_instruction = { 'B', 1 }, .reset = { 'B', 0 } };
	ssd1306_connect_twi(&oled, &w);
	avr_register_io_write(avr, 0x3E, on_mark, NULL);            /* GPIOR0 */
	avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_TWI_GETIRQ(0), TWI_IRQ_OUTPUT), on_twi, NULL);
	int sp = 0x8FF;                                             /* deepest stack, once main has set it up */
	while (!done) {
		int st = avr_run(avr);
		if (st == cpu_Done || st == cpu_Crashed) { fprintf(stderr, "simulation stopped (%d)\n", st); return 1; }
		int now = avr->data[93] | avr->data[94] << 8;
		if (now > 0x100 && now < sp) sp = now;
		if (avr->cycle > 16000000ull * 60) { fprintf(stderr, "timeout\n"); return 1; }
	}
/* CPU time is cycle exact. simavr's TWI does not wait for the I2C bus, so the bus time is
 * added from the bytes sent: 9 bit times per byte and about 2 per start/stop at 400 kHz. */
#define CPU(a, b) ((double)(mark_at[b] - mark_at[a]) / 16.0)
#define BUS(a, b) (((bytes_at[b] - bytes_at[a]) * 9.0 + (starts_at[b] - starts_at[a]) * 2.0) / 0.4)
#define ROW(name, a, b) printf("%-24s %8.0f us  = CPU %6.0f us + I2C %6.0f us (%u bytes)\n", name, CPU(a, b) + BUS(a, b), CPU(a, b), BUS(a, b), bytes_at[b] - bytes_at[a])
	printf("ATmega328P 16 MHz (simavr, cycle exact), SSD1306 128x64 over I2C 400 kHz\n");
	if (panel_dir) {
		ROW("whole screen: tiles", 10, 20);
		ROW("whole screen: PIN", 11, 21);
		ROW("whole screen: tanks, log", 12, 22);
		ROW("PIN: turn a digit", 30, 31);
		ROW("tank: new level", 40, 41);
		ROW("log: new line", 50, 51);
		printf("deepest stack: %d bytes\n%s\n", 0x8FF - sp, failed ? "FAIL" : "PASS");
		return failed;
	}
	const char *nm[4] = { "whole screen: menu", "whole screen: controls", "whole screen: dashboard", "whole screen: gauge" };
	for (int i = 0; i < 4; i++) ROW(nm[i], 10 + i, 20 + i);
	ROW("slider value change", 30, 31);
	ROW("key to screen (list)", 40, 41);
	ROW("key to screen, again", 50, 51);
	png(out, &oled);
	printf("OLED picture: %s\n", out);
	return 0;
}
