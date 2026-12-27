/* zl_ui_sim.c: host simulator port (see zl_ui_sim.h). */
#define _POSIX_C_SOURCE 199309L
#include "zl_ui_sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static uint32_t now_ms;

uint32_t zl_ui_sim_us(void)
{
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return (uint32_t)(t.tv_sec * 1000000u + t.tv_nsec / 1000);
}

static void flush(zl_ui_display *d, const zl_ui_area *a, const void *px)
{
	zl_ui_sim *s = d->user;
	int w = a->x1 - a->x0;
	for (int y = a->y0; y < a->y1; y++)
		for (int x = a->x0; x < a->x1; x++) {
			size_t i = (size_t)(y - a->y0) * w + (x - a->x0);
			uint32_t c;
			if (d->fmt == ZL_UI_FMT_XRGB8888) c = ((const uint32_t *)px)[i];
			else {
				uint16_t p = ((const uint16_t *)px)[i];
				if (d->fmt == ZL_UI_FMT_RGB565_SWAP) p = (uint16_t)(p << 8 | p >> 8);
				unsigned r = (p >> 11) & 31, g = (p >> 5) & 63, b = p & 31;
				c = (r << 3 | r >> 2) << 16 | (g << 2 | g >> 4) << 8 | (b << 3 | b >> 2);
			}
			s->fb[(size_t)y * d->w + x] = c;
		}
	s->flushes++;
}

int zl_ui_sim_open(zl_ui_sim *s, int w, int h, int fmt, int rows, void *pool, size_t n)
{
	memset(s, 0, sizeof *s);
	s->fb = calloc((size_t)w * h, 4);
	size_t bpp = fmt == ZL_UI_FMT_XRGB8888 ? 4 : 2;
	s->buf = malloc((size_t)w * rows * bpp);
	if (!s->fb || !s->buf) return -1;
	s->disp.w = (zl_coord)w; s->disp.h = (zl_coord)h; s->disp.fmt = (uint8_t)fmt;
	s->disp.buf = s->buf; s->disp.buf_px = (uint32_t)(w * rows);
	s->disp.flush = flush; s->disp.user = s;
	now_ms = 0;
	if (zl_ui_init(&s->disp, pool, n)) return -1;
	zl_ui_set_clock_us(zl_ui_sim_us);
	return 0;
}

void zl_ui_sim_close(zl_ui_sim *s) { free(s->fb); free(s->buf); }

void zl_ui_sim_wait(uint32_t ms)
{
	for (uint32_t t = 0; t < ms; t += 10) { now_ms += 10; zl_ui_tick(now_ms); }
	zl_ui_tick(now_ms);
}

void zl_ui_sim_tap(int x, int y)
{
	zl_ui_pointer((zl_coord)x, (zl_coord)y, true);
	zl_ui_sim_wait(60);
	zl_ui_pointer((zl_coord)x, (zl_coord)y, false);
	zl_ui_sim_wait(20);
}

void zl_ui_sim_drag(int x0, int y0, int x1, int y1, int steps)
{
	zl_ui_pointer((zl_coord)x0, (zl_coord)y0, true);
	zl_ui_sim_wait(20);
	for (int i = 1; i <= steps; i++) {
		zl_ui_pointer((zl_coord)(x0 + (x1 - x0) * i / steps), (zl_coord)(y0 + (y1 - y0) * i / steps), true);
		now_ms += 16; zl_ui_tick(now_ms);
	}
	zl_ui_pointer((zl_coord)x1, (zl_coord)y1, false);
	zl_ui_sim_wait(400);
}

/* ---- minimal PNG writer: zlib "stored" blocks, CRC32, Adler32 ---- */
static uint32_t crc_tab[256];
static uint32_t crc(uint32_t c, const uint8_t *p, size_t n)
{
	if (!crc_tab[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t v = i; for (int k = 0; k < 8; k++) v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1; crc_tab[i] = v; }
	c = ~c;
	while (n--) c = crc_tab[(c ^ *p++) & 255] ^ (c >> 8);
	return ~c;
}
static void be32(uint8_t *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void chunk(FILE *f, const char *type, const uint8_t *data, uint32_t n)
{
	uint8_t h[8]; be32(h, n); memcpy(h + 4, type, 4);
	fwrite(h, 1, 8, f); if (n) fwrite(data, 1, n, f);
	uint32_t c = crc(crc(0, (const uint8_t *)type, 4), data, n);
	uint8_t t[4]; be32(t, c); fwrite(t, 1, 4, f);
}

int zl_ui_sim_png(const zl_ui_sim *s, const char *path)
{
	int w = s->disp.w, h = s->disp.h;
	size_t raw_n = (size_t)h * (1 + 3 * w), blocks = raw_n / 65535 + 1;
	uint8_t *raw = malloc(raw_n), *z = malloc(raw_n + blocks * 5 + 6);
	if (!raw || !z) return -1;
	for (int y = 0; y < h; y++) {
		uint8_t *r = raw + (size_t)y * (1 + 3 * w);
		*r++ = 0;
		for (int x = 0; x < w; x++) { uint32_t c = s->fb[(size_t)y * w + x]; *r++ = c >> 16; *r++ = c >> 8; *r++ = c; }
	}
	size_t o = 0; uint32_t a = 1, b = 0;
	z[o++] = 0x78; z[o++] = 0x01;
	for (size_t i = 0; i < raw_n;) {
		size_t n = raw_n - i > 65535 ? 65535 : raw_n - i;
		z[o++] = i + n == raw_n; z[o++] = n & 255; z[o++] = n >> 8; z[o++] = ~n & 255; z[o++] = (~n >> 8) & 255;
		memcpy(z + o, raw + i, n); o += n;
		for (size_t k = 0; k < n; k++) { a = (a + raw[i + k]) % 65521; b = (b + a) % 65521; }
		i += n;
	}
	be32(z + o, b << 16 | a); o += 4;
	FILE *f = fopen(path, "wb");
	if (!f) { free(raw); free(z); return -1; }
	static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
	uint8_t ih[13]; be32(ih, (uint32_t)w); be32(ih + 4, (uint32_t)h); ih[8] = 8; ih[9] = 2; ih[10] = ih[11] = ih[12] = 0;
	fwrite(sig, 1, 8, f); chunk(f, "IHDR", ih, 13); chunk(f, "IDAT", z, (uint32_t)o); chunk(f, "IEND", NULL, 0);
	fclose(f); free(raw); free(z);
	return 0;
}
