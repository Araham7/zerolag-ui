/* zll_sim.c: see zll_sim.h. Own small PNG writer (own deflate: fixed codes, LZ77). */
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

int zll_sim_png(const zll_sim *s, const char *path, int sc)
{
	int W = s->disp.w * sc + 2 * sc * 2, H = s->disp.h * sc + 2 * sc * 2;
	size_t rn = (size_t)H * (1 + 3 * W);
	uint8_t *raw = calloc(rn, 1), *z = malloc(rn + rn / 8 + 64);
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
	o += deflate_fixed(raw, rn, z + o);
	for (size_t k = 0; k < rn; k++) { a = (a + raw[k]) % 65521; b = (b + a) % 65521; }
	be(z + o, b << 16 | a); o += 4;
	FILE *f = fopen(path, "wb");
	if (!f) return -1;
	static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
	uint8_t ih[13]; be(ih, (uint32_t)W); be(ih + 4, (uint32_t)H); ih[8] = 8; ih[9] = 2; ih[10] = ih[11] = ih[12] = 0;
	fwrite(sig, 1, 8, f); chunk(f, "IHDR", ih, 13); chunk(f, "IDAT", z, (uint32_t)o); chunk(f, "IEND", NULL, 0);
	fclose(f); free(raw); free(z);
	return 0;
}
