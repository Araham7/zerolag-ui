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

/* ---- small PNG writer: own deflate (fixed codes, LZ77), CRC32, Adler32 ---- */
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

/* deflate with fixed Huffman codes and LZ77 matches (RFC 1951): small, own code */
typedef struct { uint8_t *p; size_t n; uint32_t bits; int nb; } bitw;
static void putb(bitw *w, uint32_t v, int n)
{
	w->bits |= v << w->nb; w->nb += n;
	while (w->nb >= 8) { w->p[w->n++] = (uint8_t)w->bits; w->bits >>= 8; w->nb -= 8; }
}
static void puth(bitw *w, uint32_t code, int n)                /* Huffman codes go high bit first */
{
	uint32_t r = 0;
	for (int i = 0; i < n; i++) r |= ((code >> i) & 1) << (n - 1 - i);
	putb(w, r, n);
}
static void lit(bitw *w, int v)
{
	if (v < 144) puth(w, 0x30 + v, 8);
	else if (v < 256) puth(w, 0x190 + v - 144, 9);
	else if (v < 280) puth(w, v - 256, 7);
	else puth(w, 0xC0 + v - 280, 8);
}
static const uint16_t lbase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
static const uint8_t lext[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
static const uint16_t dbase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
static const uint8_t dext[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
static size_t deflate_fixed(const uint8_t *in, size_t n, uint8_t *out)
{
	enum { HB = 15, WIN = 32768, CHAIN = 48 };
	int32_t *head = malloc(sizeof(int32_t) << HB), *prev = malloc(sizeof(int32_t) * WIN);
	bitw w = { out, 0, 0, 0 };
	putb(&w, 1, 1); putb(&w, 1, 2);                                  /* one final block, fixed codes */
	for (int i = 0; i < 1 << HB; i++) head[i] = -1;
	for (size_t i = 0; i < n;) {
		int best = 0; size_t bd = 0;
		if (i + 3 <= n) {
			uint32_t hsh = ((uint32_t)in[i] << 10 ^ (uint32_t)in[i + 1] << 5 ^ in[i + 2]) & ((1u << HB) - 1);
			int32_t c = head[hsh];
			for (int k = 0; k < CHAIN && c >= 0 && i - (size_t)c <= WIN - 1; k++) {
				size_t m = 0, lim = n - i < 258 ? n - i : 258;
				while (m < lim && in[c + m] == in[i + m]) m++;
				if ((int)m > best) { best = (int)m; bd = i - (size_t)c; if (m == lim) break; }
				c = prev[c % WIN];
			}
		}
		size_t step = best >= 3 ? (size_t)best : 1;
		if (best >= 3) {
			int li = 28; while (lbase[li] > best) li--;
			lit(&w, 257 + li); putb(&w, (uint32_t)(best - lbase[li]), lext[li]);
			int di = 29; while (dbase[di] > bd) di--;
			puth(&w, (uint32_t)di, 5); putb(&w, (uint32_t)(bd - dbase[di]), dext[di]);
		} else lit(&w, in[i]);
		for (size_t k = 0; k < step; k++, i++) {
			if (i + 3 > n) continue;
			uint32_t hsh = ((uint32_t)in[i] << 10 ^ (uint32_t)in[i + 1] << 5 ^ in[i + 2]) & ((1u << HB) - 1);
			prev[i % WIN] = head[hsh]; head[hsh] = (int32_t)i;
		}
	}
	lit(&w, 256);
	if (w.nb) putb(&w, 0, 8 - w.nb);
	free(head); free(prev);
	return w.n;
}

int zl_ui_sim_png(const zl_ui_sim *s, const char *path)
{
	int w = s->disp.w, h = s->disp.h;
	size_t stride = 1 + 3 * (size_t)w, raw_n = (size_t)h * stride;
	uint8_t *raw = malloc(raw_n), *z = malloc(raw_n + raw_n / 8 + 64), *row = malloc(3 * (size_t)w);
	if (!raw || !z || !row) { free(raw); free(z); free(row); return -1; }
	for (int y = 0; y < h; y++) {                              /* PNG filter "up": rows that repeat become zeros */
		uint8_t *r = raw + (size_t)y * stride;
		*r++ = 2;
		for (int x = 0; x < w; x++) {
			uint32_t c = s->fb[(size_t)y * w + x];
			uint8_t v[3] = { (uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c };
			for (int k = 0; k < 3; k++) {
				uint8_t up = y ? row[3 * x + k] : 0;
				*r++ = (uint8_t)(v[k] - up);
				row[3 * x + k] = v[k];
			}
		}
	}
	size_t o = 0;
	z[o++] = 0x78; z[o++] = 0x01;
	o += deflate_fixed(raw, raw_n, z + o);
	uint32_t a = 1, b = 0;
	for (size_t k = 0; k < raw_n; k++) { a = (a + raw[k]) % 65521; b = (b + a) % 65521; }
	be32(z + o, b << 16 | a); o += 4;
	FILE *f = fopen(path, "wb");
	if (!f) { free(raw); free(z); free(row); return -1; }
	static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
	uint8_t ih[13]; be32(ih, (uint32_t)w); be32(ih + 4, (uint32_t)h); ih[8] = 8; ih[9] = 2; ih[10] = ih[11] = ih[12] = 0;
	fwrite(sig, 1, 8, f); chunk(f, "IHDR", ih, 13); chunk(f, "IDAT", z, (uint32_t)o); chunk(f, "IEND", NULL, 0);
	fclose(f); free(raw); free(z); free(row);
	return 0;
}
