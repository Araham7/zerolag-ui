/* zll_sim.c: see zll_sim.h. Own small PNG writer (stored zlib blocks). */
#include "zll_sim.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void send(zll_display *d, uint8_t page, uint8_t x0, uint8_t x1, const uint8_t *px)
{
	zll_sim *s = (zll_sim *)d->user;
	memcpy(&s->ram[page][x0], px, (size_t)(x1 - x0));
	s->bytes += x1 - x0;
}

void zll_sim_open(zll_sim *s, uint8_t w, uint8_t h)
{
	memset(s, 0, sizeof *s);
	s->disp.w = w; s->disp.h = h; s->disp.send = send; s->disp.user = s;
	zll_init(&s->disp);
}

static uint32_t crc_t[256];
static uint32_t crc(uint32_t c, const uint8_t *p, size_t n)
{
	if (!crc_t[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t v = i; for (int k = 0; k < 8; k++) v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1; crc_t[i] = v; }
	c = ~c; while (n--) c = crc_t[(c ^ *p++) & 255] ^ (c >> 8); return ~c;
}
static void be(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static void chunk(FILE *f, const char *t, const uint8_t *d, uint32_t n)
{
	uint8_t h[8]; be(h, n); memcpy(h + 4, t, 4); fwrite(h, 1, 8, f); if (n) fwrite(d, 1, n, f);
	uint8_t c[4]; be(c, crc(crc(0, (const uint8_t *)t, 4), d, n)); fwrite(c, 1, 4, f);
}

int zll_sim_png(const zll_sim *s, const char *path, int sc)
{
	int W = s->disp.w * sc + 2 * sc * 2, H = s->disp.h * sc + 2 * sc * 2;
	size_t rn = (size_t)H * (1 + 3 * W);
	uint8_t *raw = calloc(rn, 1), *z = malloc(rn + rn / 65535 * 5 + 16);
	if (!raw || !z) return -1;
	for (int y = 0; y < H; y++) {
		uint8_t *r = raw + (size_t)y * (1 + 3 * W) + 1;
		for (int x = 0; x < W; x++) {
			int px = x / sc - 2, py = y / sc - 2, on = 0, edge = (x % sc == sc - 1) || (y % sc == sc - 1);
			if (px >= 0 && py >= 0 && px < s->disp.w && py < s->disp.h) on = (s->ram[py / 8][px] >> (py % 8)) & 1;
			uint8_t v = on ? (edge && sc > 2 ? 150 : 235) : 18;
			r[3 * x] = (uint8_t)(on ? v - 10 : 10); r[3 * x + 1] = (uint8_t)(on ? v : 14); r[3 * x + 2] = (uint8_t)(on ? 255 : 22);
		}
	}
	size_t o = 0; uint32_t a = 1, b = 0;
	z[o++] = 0x78; z[o++] = 0x01;
	for (size_t i = 0; i < rn;) {
		size_t n = rn - i > 65535 ? 65535 : rn - i;
		z[o++] = i + n == rn; z[o++] = n & 255; z[o++] = (uint8_t)(n >> 8); z[o++] = ~n & 255; z[o++] = (uint8_t)(~n >> 8);
		memcpy(z + o, raw + i, n); o += n;
		for (size_t k = 0; k < n; k++) { a = (a + raw[i + k]) % 65521; b = (b + a) % 65521; }
		i += n;
	}
	be(z + o, b << 16 | a); o += 4;
	FILE *f = fopen(path, "wb");
	if (!f) return -1;
	static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
	uint8_t ih[13]; be(ih, (uint32_t)W); be(ih + 4, (uint32_t)H); ih[8] = 8; ih[9] = 2; ih[10] = ih[11] = ih[12] = 0;
	fwrite(sig, 1, 8, f); chunk(f, "IHDR", ih, 13); chunk(f, "IDAT", z, (uint32_t)o); chunk(f, "IEND", NULL, 0);
	fclose(f); free(raw); free(z);
	return 0;
}
