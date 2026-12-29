/* zl_ui_pic.c: pictures from files on the board: PNG, JPEG (baseline), GIF (moving), BMP.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin
 *
 * Written from the standards: PNG (ISO/IEC 15948) with DEFLATE (RFC 1951), JPEG (ITU T.81,
 * baseline and extended Huffman, 8 bit), GIF89a, BMP. The file is read in small pieces, so
 * only the finished picture and a little work memory are needed (PNG: 32 KB + two rows). */
#include "zl_ui_int.h"
#include <stdio.h>

/* ================================================================== files and memory */

static void *std_open(const char *p) { return fopen(p, "rb"); }
static size_t std_read(void *f, void *b, size_t n) { return fread(b, 1, n, (FILE *)f); }
static void std_close(void *f) { fclose((FILE *)f); }
const zl_ui_files zl_ui_files_stdio = { std_open, std_read, std_close };
static const zl_ui_files *files = &zl_ui_files_stdio;
static void *(*big_alloc)(size_t n);
static void (*big_free)(void *p);
void zl_ui_files_use(const zl_ui_files *f) { files = f; }
void zl_ui_pic_memory(void *(*a)(size_t), void (*f)(void *)) { big_alloc = a; big_free = f; }
#define get zl_ui_big_get
#define put zl_ui_big_put
void *zl_ui_big_get(size_t n) { return big_alloc ? big_alloc(n) : zl_ui_alloc(n); }
void zl_ui_big_put(void *p) { if (!p) return; if (big_alloc) big_free(p); else zl_ui_free(p); }

void *zl_ui_file_open(const char *path) { return files->open(path); }
size_t zl_ui_file_read(void *f, void *b, size_t n) { return files->read(f, b, n); }
void zl_ui_file_close(void *f) { files->close(f); }
uint8_t *zl_ui_file_all(const char *path, size_t *n)
{
	uint8_t tmp[256];
	void *f = files->open(path);
	size_t k, all = 0;
	if (!f) return NULL;
	while ((k = files->read(f, tmp, sizeof tmp)) > 0) all += k;             /* how long it is; no seek needed */
	files->close(f);
	uint8_t *b = get(all + 1);
	if (!b || !(f = files->open(path))) { put(b); return NULL; }
	for (*n = 0; *n < all && (k = files->read(f, b + *n, all - *n)) > 0; ) *n += k;
	files->close(f);
	return b;
}

typedef struct {
	const uint8_t *p, *e;                      /* what is in memory now */
	void *f;
	uint8_t *buf;
	bool end;
} rd_t;
#define RD_BUF 1024
static int u8(rd_t *r)
{
	if (r->p < r->e) return *r->p++;
	if (!r->f) { r->end = true; return 0; }
	size_t n = files->read(r->f, r->buf, RD_BUF);
	if (!n) { r->end = true; return 0; }
	r->p = r->buf; r->e = r->buf + n;
	return *r->p++;
}
static uint32_t le16(rd_t *r) { uint32_t a = (uint32_t)u8(r); return a | (uint32_t)u8(r) << 8; }
static uint32_t le32(rd_t *r) { uint32_t a = le16(r); return a | le16(r) << 16; }
static uint32_t be16(rd_t *r) { uint32_t a = (uint32_t)u8(r); return a << 8 | (uint32_t)u8(r); }
static uint32_t be32(rd_t *r) { uint32_t a = be16(r); return a << 16 | be16(r); }
static void skip(rd_t *r, uint32_t n) { while (n-- && !r->end) u8(r); }

/* the finished picture */
typedef struct { zl_ui_image_dsc *d; uint8_t fmt; void *px; int w, h; } out_t;
static bool out_new(out_t *o, uint32_t w, uint32_t h, bool alpha)
{
	if (!w || !h || w > 8192 || h > 8192) return false;
	if (o->fmt == ZL_UI_PIC_AUTO) o->fmt = alpha ? ZL_UI_IMG_ARGB8888 : ZL_UI_IMG_RGB565;
	o->w = (int)w; o->h = (int)h;
	o->px = get((size_t)w * h * (o->fmt == ZL_UI_IMG_RGB565 ? 2 : 4));
	return o->px != NULL;
}
static inline void out_px(out_t *o, int x, int y, unsigned r, unsigned g, unsigned b, unsigned a)
{
	size_t k = (size_t)y * (size_t)o->w + (size_t)x;
	if (o->fmt == ZL_UI_IMG_RGB565) ((uint16_t *)o->px)[k] = (uint16_t)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3);
	else ((uint32_t *)o->px)[k] = a << 24 | r << 16 | g << 8 | b;
}

/* ================================================================== DEFLATE and PNG */

typedef struct { uint16_t count[16], sym[288]; } huff_t;
typedef struct {
	rd_t *r;
	uint32_t left;                             /* bytes left of this IDAT */
	uint32_t bits; int nbits;
	uint8_t *win; uint32_t wp;                 /* the last 32 KB */
	bool bad, done;
	/* rows */
	uint8_t *row, *prev; uint32_t at, stride; int bpp;
	int w, h, depth, type, pass, y, pw, ph; bool lace;
	const uint8_t *pal; int npal; const uint8_t *trns; int ntrns;
	out_t *o;
} png_t;

static int zbyte(png_t *z)
{
	while (!z->left) {                             /* the next IDAT */
		skip(z->r, 4);
		uint32_t n = be32(z->r), id = be32(z->r);
		if (id != 0x49444154 || z->r->end) { z->bad = true; return 0; }
		z->left = n;
	}
	z->left--;
	return u8(z->r);
}
static uint32_t zbits(png_t *z, int n)
{
	while (z->nbits < n) { z->bits |= (uint32_t)zbyte(z) << z->nbits; z->nbits += 8; if (z->bad) return 0; }
	uint32_t v = z->bits & ((1u << n) - 1);
	z->bits >>= n; z->nbits -= n;
	return v;
}
static bool huff(huff_t *h, const uint8_t *len, int n)
{
	uint16_t o[16];
	memset(h->count, 0, sizeof h->count);
	for (int i = 0; i < n; i++) h->count[len[i]]++;
	int left = 1;
	for (int i = 1; i < 16; i++) { left = left * 2 - h->count[i]; if (left < 0) return false; }
	o[1] = 0;
	for (int i = 1; i < 15; i++) o[i + 1] = (uint16_t)(o[i] + h->count[i]);
	for (int i = 0; i < n; i++) if (len[i]) h->sym[o[len[i]]++] = (uint16_t)i;
	h->count[0] = 0;
	return true;
}
static int zsym(png_t *z, const huff_t *h)
{
	int code = 0, first = 0, idx = 0;
	for (int l = 1; l < 16; l++) {
		code |= (int)zbits(z, 1);
		int c = h->count[l];
		if (code - c < first) return h->sym[idx + code - first];
		idx += c; first = (first + c) << 1; code <<= 1;
		if (z->bad) break;
	}
	z->bad = true;
	return 0;
}

static const uint8_t LX[7] = { 0, 4, 0, 2, 0, 1, 0 }, LY[7] = { 0, 0, 4, 0, 2, 0, 1 }, LDX[7] = { 8, 8, 4, 4, 2, 2, 1 }, LDY[7] = { 8, 8, 8, 4, 4, 2, 2 };
static int chans(int t) { return t == 2 ? 3 : t == 6 ? 4 : t == 4 ? 2 : 1; }
static void png_pass(png_t *z)                     /* the size of the next pass that holds something */
{
	for (;; z->pass++) {
		if (!z->lace) { z->pw = z->w; z->ph = z->h; }
		else if (z->pass > 6) { z->done = true; return; }
		else { z->pw = (z->w - LX[z->pass] + LDX[z->pass] - 1) / LDX[z->pass]; z->ph = (z->h - LY[z->pass] + LDY[z->pass] - 1) / LDY[z->pass]; if (z->pw <= 0 || z->ph <= 0) continue; }
		z->stride = ((uint32_t)z->pw * (uint32_t)(z->depth * chans(z->type)) + 7) / 8;
		z->y = 0; z->at = 0;
		memset(z->prev, 0, z->stride + 1);
		return;
	}
}
static void png_row(png_t *z)
{
	uint8_t *c = z->row + 1, *p = z->prev + 1;
	int f = z->row[0], bp = z->bpp;
	for (uint32_t i = 0; i < z->stride; i++) {
		int a = i >= (uint32_t)bp ? c[i - (uint32_t)bp] : 0, b = p[i], q = i >= (uint32_t)bp ? p[i - (uint32_t)bp] : 0, v = 0;
		if (f == 1) v = a; else if (f == 2) v = b; else if (f == 3) v = (a + b) / 2;
		else if (f == 4) { int s = a + b - q, x = s > a ? s - a : a - s, y = s > b ? s - b : b - s, w = s > q ? s - q : q - s; v = x <= y && x <= w ? a : y <= w ? b : q; }
		c[i] = (uint8_t)(c[i] + v);
	}
	int n = chans(z->type), sx = z->lace ? LDX[z->pass] : 1, ox = z->lace ? LX[z->pass] : 0, Y = z->lace ? LY[z->pass] + z->y * LDY[z->pass] : z->y;
	for (int x = 0; x < z->pw; x++) {
		unsigned v[4] = { 0, 0, 0, 255 }, raw[4] = { 0, 0, 0, 0 };
		for (int k = 0; k < n; k++) {
			if (z->depth == 8) raw[k] = v[k] = c[x * n + k];
			else if (z->depth == 16) { raw[k] = (unsigned)c[(x * n + k) * 2] << 8 | c[(x * n + k) * 2 + 1]; v[k] = c[(x * n + k) * 2]; }
			else { int bit = x * z->depth, m = (1 << z->depth) - 1; raw[k] = (unsigned)(c[bit >> 3] >> (8 - z->depth - (bit & 7)) & m); v[k] = z->type == 3 ? raw[k] : raw[k] * 255 / (unsigned)m; }
		}
		unsigned a = 255;
		if (z->type == 3) { int i = (int)raw[0]; a = i < z->ntrns ? z->trns[i] : 255; if (i < z->npal) { v[0] = z->pal[i * 3]; v[1] = z->pal[i * 3 + 1]; v[2] = z->pal[i * 3 + 2]; } else v[0] = v[1] = v[2] = 0; }
		else if (n < 3) { if (n == 2) a = v[1]; else if (z->ntrns >= 2 && raw[0] == ((unsigned)z->trns[0] << 8 | z->trns[1])) a = 0; v[1] = v[2] = v[0]; }
		else if (n == 4) a = v[3];
		else if (z->ntrns >= 6 && raw[0] == ((unsigned)z->trns[0] << 8 | z->trns[1]) && raw[1] == ((unsigned)z->trns[2] << 8 | z->trns[3]) && raw[2] == ((unsigned)z->trns[4] << 8 | z->trns[5])) a = 0;
		out_px(z->o, ox + x * sx, Y, v[0], v[1], v[2], a);
	}
	uint8_t *t = z->row; z->row = z->prev; z->prev = t;
	z->at = 0;
	if (++z->y >= z->ph) { if (z->lace) { z->pass++; png_pass(z); } else z->done = true; }
}
static void zout(png_t *z, uint8_t b)
{
	z->win[z->wp++ & 32767] = b;
	if (z->done) return;
	z->row[z->at++] = b;
	if (z->at == z->stride + 1) png_row(z);
}
static void inflate(png_t *z, huff_t *lit, huff_t *dist)
{
	static const uint16_t LB[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
	static const uint8_t LE[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
	static const uint16_t DB[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
	static const uint8_t ORD[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
	uint8_t len[320];
	zbits(z, 16);                                  /* the zlib header */
	for (uint32_t last = 0; !last && !z->bad && !z->done; ) {
		last = zbits(z, 1);
		uint32_t t = zbits(z, 2);
		if (t == 0) {
			z->bits = 0; z->nbits = 0;
			uint32_t n = (uint32_t)zbyte(z); n |= (uint32_t)zbyte(z) << 8; zbyte(z); zbyte(z);
			while (n-- && !z->bad) zout(z, (uint8_t)zbyte(z));
			continue;
		}
		if (t == 3) { z->bad = true; return; }
		if (t == 1) {
			int i = 0;
			for (; i < 144; i++) len[i] = 8;
			for (; i < 256; i++) len[i] = 9;
			for (; i < 280; i++) len[i] = 7;
			for (; i < 288; i++) len[i] = 8;
			huff(lit, len, 288); memset(len, 5, 30); huff(dist, len, 30);
		} else {
			int nl = (int)zbits(z, 5) + 257, nd = (int)zbits(z, 5) + 1, nc = (int)zbits(z, 4) + 4, i = 0;
			memset(len, 0, 19);
			for (int k = 0; k < nc; k++) len[ORD[k]] = (uint8_t)zbits(z, 3);
			if (nl > 286 || nd > 30 || !huff(lit, len, 19)) { z->bad = true; return; }
			while (i < nl + nd && !z->bad) {
				int s = zsym(z, lit), rep = 0; uint8_t v = 0;
				if (s < 16) { len[i++] = (uint8_t)s; continue; }
				if (s == 16) { if (!i) { z->bad = true; return; } v = len[i - 1]; rep = 3 + (int)zbits(z, 2); }
				else rep = s == 17 ? 3 + (int)zbits(z, 3) : 11 + (int)zbits(z, 7);
				if (i + rep > nl + nd) { z->bad = true; return; }
				while (rep--) len[i++] = v;
			}
			uint8_t d[30]; memcpy(d, len + nl, (size_t)nd);
			if (z->bad || !huff(lit, len, nl) || !huff(dist, d, nd)) { z->bad = true; return; }
		}
		while (!z->bad && !z->done) {
			int s = zsym(z, lit);
			if (s < 256) { zout(z, (uint8_t)s); continue; }
			if (s == 256) break;
			s -= 257; if (s > 28) { z->bad = true; return; }
			int n = LB[s] + (int)zbits(z, LE[s]), ds = zsym(z, dist);
			if (ds > 29) { z->bad = true; return; }
			uint32_t back = DB[ds] + zbits(z, ds < 4 ? 0 : ds / 2 - 1);
			if (back > z->wp) { z->bad = true; return; }
			while (n-- && !z->done) zout(z, z->win[(z->wp - back) & 32767]);
		}
	}
	if (!z->done) z->bad = true;
}
static bool png(rd_t *r, out_t *o)
{
	png_t z;
	memset(&z, 0, sizeof z);
	z.r = r; z.o = o;
	uint8_t *mem = NULL, pal[768], trns[256];
	skip(r, 4);                                    /* the rest of the signature */
	bool ok = false;
	while (!r->end) {
		uint32_t n = be32(r), id = be32(r);
		if (id == 0x49484452 && n == 13) {          /* IHDR */
			z.w = (int)be32(r); z.h = (int)be32(r); z.depth = u8(r); z.type = u8(r); int c = u8(r), f = u8(r); z.lace = u8(r) == 1;
			if (c || f || z.w < 1 || z.h < 1 || z.w > 8192 || z.h > 8192 || !(z.depth == 8 || (z.depth == 16 && z.type != 3) || ((z.type == 0 || z.type == 3) && (z.depth == 1 || z.depth == 2 || z.depth == 4))) || z.type > 6 || z.type == 1 || z.type == 5) return false;
		} else if (id == 0x504C5445 && n <= 768) { for (uint32_t i = 0; i < n; i++) pal[i] = (uint8_t)u8(r); z.pal = pal; z.npal = (int)n / 3; }
		else if (id == 0x74524E53 && n <= 256) { for (uint32_t i = 0; i < n; i++) trns[i] = (uint8_t)u8(r); z.trns = trns; z.ntrns = (int)n; }
		else if (id == 0x49444154) {                /* IDAT: all of them are read here */
			if (!z.w || (z.type == 3 && !z.pal)) return false;
			z.bpp = ZMAX(1, z.depth * chans(z.type) / 8);
			size_t row = ((size_t)z.w * (size_t)(z.depth * chans(z.type)) + 7) / 8 + 1, hs = sizeof(huff_t);
			if (!out_new(o, (uint32_t)z.w, (uint32_t)z.h, z.type == 4 || z.type == 6 || z.ntrns) || !(mem = get(32768 + 2 * row + 2 * hs))) return false;
			huff_t *h = (huff_t *)(void *)mem;
			z.win = mem + 2 * hs; z.row = z.win + 32768; z.prev = z.row + row; z.left = n;
			png_pass(&z);
			inflate(&z, h, h + 1);
			ok = z.done && !z.bad;
			break;
		} else if (id == 0x49454E44) break;
		else skip(r, n);
		skip(r, 4);                                 /* the checksum */
	}
	put(mem);
	return ok;
}

/* ================================================================== JPEG */

typedef struct { uint8_t bits[17], val[256]; int32_t maxc[18]; int32_t off[17]; } jh_t;
typedef struct {
	rd_t *r;
	uint32_t bits; int nbits; bool marker, bad;
	uint16_t q[4][64];
	jh_t dc[2], ac[2];
	struct { uint8_t id, h, v, q, td, ta; int pred; int bw; int16_t *px; } c[4];
	int nc, w, h, hm, vm, ri; bool adobe_rgb;
	int mk, eob; int16_t *co[4];                    /* progressive: the marker that ended a part, blocks to skip, all coefficients */
} jpg_t;
static const uint8_t ZZ[64] = { 0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 };

static int jbit(jpg_t *j, int n)
{
	while (j->nbits < n) {
		int b = 0;
		if (!j->marker) {
			b = u8(j->r);
			if (b == 0xFF) { int m = u8(j->r); if (m) { j->marker = true; j->mk = m; b = 0; if (m >= 0xD0 && m <= 0xD7) j->marker = true; else if (m != 0xD9) j->bad = j->r->end; } }
			if (j->r->end) j->marker = true;
		}
		j->bits = j->bits << 8 | (uint32_t)b; j->nbits += 8;
	}
	j->nbits -= n;
	return (int)(j->bits >> j->nbits & ((1u << n) - 1));
}
static int jsym(jpg_t *j, const jh_t *h)
{
	int32_t c = 0;
	for (int l = 1; l <= 16; l++) { c = c << 1 | jbit(j, 1); if (c <= h->maxc[l]) return h->val[(h->off[l] + c) & 255]; }
	j->bad = true;
	return 0;
}
static int jval(jpg_t *j, int n) { if (!n) return 0; int v = jbit(j, n); return v < 1 << (n - 1) ? v - (1 << n) + 1 : v; }

/* inverse DCT in whole numbers (Loeffler, Ligtenberg, Moschytz; 13 bits) */
static void idct(int32_t *b, int16_t *out, int stride)
{
#define F(x) ((int32_t)((x) * 8192 + .5))
	for (int pass = 0; pass < 2; pass++) {
		for (int i = 0; i < 64; i++) b[i] = ZCLAMP(b[i], -12000, 12000);      /* only a broken file has more */
		for (int i = 0; i < 8; i++) {
			int32_t *p = pass ? b + i * 8 : b + i;
			int s = pass ? 1 : 8;
			int32_t z1 = (p[2 * s] + p[6 * s]) * F(.541196100), t2 = z1 - p[6 * s] * F(1.847759065), t3 = z1 + p[2 * s] * F(.765366865), t0 = (p[0] + p[4 * s]) * 8192, t1 = (p[0] - p[4 * s]) * 8192;
			int32_t a0 = t0 + t3, a3 = t0 - t3, a1 = t1 + t2, a2 = t1 - t2;
			int32_t o0 = p[7 * s], o1 = p[5 * s], o2 = p[3 * s], o3 = p[s], y1 = o0 + o3, y2 = o1 + o2, y3 = o0 + o2, y4 = o1 + o3, y5 = (y3 + y4) * F(1.175875602);
			o0 *= F(.298631336); o1 *= F(2.053119869); o2 *= F(3.072711026); o3 *= F(1.501321110);
			y1 *= -F(.899976223); y2 *= -F(2.562915447); y3 = y5 - y3 * F(1.961570560); y4 = y5 - y4 * F(.390180644);
			o0 += y1 + y3; o1 += y2 + y4; o2 += y2 + y3; o3 += y1 + y4;
			int sh = pass ? 18 : 11; int32_t rn = 1 << (sh - 1);
			p[0] = (a0 + o3 + rn) >> sh; p[7 * s] = (a0 - o3 + rn) >> sh; p[s] = (a1 + o2 + rn) >> sh; p[6 * s] = (a1 - o2 + rn) >> sh;
			p[2 * s] = (a2 + o1 + rn) >> sh; p[5 * s] = (a2 - o1 + rn) >> sh; p[3 * s] = (a3 + o0 + rn) >> sh; p[4 * s] = (a3 - o0 + rn) >> sh;
		}
	}
#undef F
	for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) out[y * stride + x] = (int16_t)ZCLAMP(b[y * 8 + x] + 128, 0, 255);
}
static void jblock(jpg_t *j, int ci, int16_t *out, int stride)
{
	int32_t b[64];
	memset(b, 0, sizeof b);
	const uint16_t *q = j->q[j->c[ci].q];
	const jh_t *ac = &j->ac[j->c[ci].ta];
	j->c[ci].pred += jval(j, jsym(j, &j->dc[j->c[ci].td]) & 15);
	b[0] = j->c[ci].pred * q[0];
	for (int k = 1; k < 64 && !j->bad; k++) {
		int s = jsym(j, ac), n = s & 15;
		k += s >> 4;
		if (!n) { if (s != 0xF0) break; continue; }
		if (k > 63) { j->bad = true; break; }
		b[ZZ[k]] = jval(j, n) * q[k];
	}
	idct(b, out, stride);
}
/* what the blocks of one place (all colours) show */
static void jput(jpg_t *j, out_t *o, int x, int y)
{
	int mw = j->hm * 8, mh = j->vm * 8;
	for (int yy = 0; yy < mh && y * mh + yy < j->h; yy++)
		for (int xx = 0; xx < mw && x * mw + xx < j->w; xx++) {
			int v[3] = { 0, 128, 128 };
			for (int c = 0; c < j->nc && c < 3; c++) v[c] = j->c[c].px[yy * j->c[c].v / j->vm * j->c[c].bw + xx * j->c[c].h / j->hm];
			int r = v[0], g = v[0], b = v[0];
			if (j->nc >= 3 && j->adobe_rgb) { g = v[1]; b = v[2]; }
			else if (j->nc >= 3) {
				int cb = v[1] - 128, cr = v[2] - 128;
				r = v[0] + ((91881 * cr + 32768) >> 16); g = v[0] - ((22554 * cb + 46802 * cr + 32768) >> 16); b = v[0] + ((116130 * cb + 32768) >> 16);
				r = ZCLAMP(r, 0, 255); g = ZCLAMP(g, 0, 255); b = ZCLAMP(b, 0, 255);
			}
			out_px(o, x * mw + xx, y * mh + yy, (unsigned)r, (unsigned)g, (unsigned)b, 255);
		}
}
static void jrestart(jpg_t *j)                         /* to the next byte, over the marker */
{
	if (!j->marker) { int a = u8(j->r); while (!j->r->end) { int b = u8(j->r); if (a == 0xFF && b >= 0xD0 && b <= 0xD7) break; a = b; } }
	j->nbits = 0; j->bits = 0; j->marker = false; j->mk = 0; j->eob = 0;
	for (int c = 0; c < j->nc; c++) j->c[c].pred = 0;
}

/* ---- progressive: the picture comes in parts, each makes the numbers of all blocks finer.
 * ss..se: which numbers; ah, al: which bits */
static void pblock(jpg_t *j, int ci, int16_t *b, int ss, int se, int ah, int al)
{
	int bit = 1 << al;
	if (!ss) {
		if (!ah) { j->c[ci].pred += jval(j, jsym(j, &j->dc[j->c[ci].td]) & 15); b[0] = (int16_t)(j->c[ci].pred * bit); }
		else if (jbit(j, 1)) b[0] = (int16_t)(b[0] | bit);
		return;
	}
	const jh_t *h = &j->ac[j->c[ci].ta];
	if (!ah) {
		if (j->eob) { j->eob--; return; }
		for (int k = ss; k <= se && !j->bad; k++) {
			int s = jsym(j, h), r = s >> 4, n = s & 15;
			if (!n) { if (r < 15) { j->eob = (1 << r) - 1; if (r) j->eob += jbit(j, r); break; } k += 15; continue; }
			k += r; if (k > 63) { j->bad = true; break; }
			b[ZZ[k]] = (int16_t)(jval(j, n) * bit);
		}
		return;
	}
	int k = ss;
	if (!j->eob)
		for (; k <= se && !j->bad; k++) {
			int s = jsym(j, h), r = s >> 4, n = s & 15, v = 0;
			if (n) v = jbit(j, 1) ? bit : -bit;
			else if (r < 15) { j->eob = 1 << r; if (r) j->eob += jbit(j, r); break; }
			for (; k <= se; k++) {                         /* over the zeros; numbers that are there get their bit */
				int16_t *p = &b[ZZ[k]];
				if (*p) { if (jbit(j, 1) && !(*p & bit)) *p = (int16_t)(*p + (*p > 0 ? bit : -bit)); }
				else if (!r--) { if (v) *p = (int16_t)v; break; }
			}
		}
	if (j->eob) {
		for (; k <= se; k++) { int16_t *p = &b[ZZ[k]]; if (*p && jbit(j, 1) && !(*p & bit)) *p = (int16_t)(*p + (*p > 0 ? bit : -bit)); }
		j->eob--;
	}
}
static bool pstart(jpg_t *j)
{
	int mx = (j->w + j->hm * 8 - 1) / (j->hm * 8), my = (j->h + j->vm * 8 - 1) / (j->vm * 8);
	for (int c = 0; c < j->nc; c++) {
		size_t n = (size_t)(mx * j->c[c].h) * (size_t)(my * j->c[c].v) * 64 * sizeof(int16_t);
		if (!(j->co[c] = get(n))) return false;
		memset(j->co[c], 0, n);
	}
	return true;
}
static void pscan(jpg_t *j, const uint8_t *in, int n, int ss, int se, int ah, int al)
{
	int mx = (j->w + j->hm * 8 - 1) / (j->hm * 8), my = (j->h + j->vm * 8 - 1) / (j->vm * 8), left = j->ri, c = in[0];
	int bw = mx, bh = my;
	if (n == 1) { bw = ((j->w * j->c[c].h + j->hm - 1) / j->hm + 7) / 8; bh = ((j->h * j->c[c].v + j->vm - 1) / j->vm + 7) / 8; }
	j->nbits = 0; j->bits = 0; j->marker = false; j->mk = 0; j->eob = 0;
	for (int i = 0; i < j->nc; i++) j->c[i].pred = 0;
	for (int y = 0; y < bh && !j->bad; y++)
		for (int x = 0; x < bw && !j->bad; x++) {
			if (j->ri && !left) { jrestart(j); left = j->ri; }
			left--;
			if (n == 1) { pblock(j, c, j->co[c] + ((size_t)y * (size_t)(mx * j->c[c].h) + (size_t)x) * 64, ss, se, ah, al); continue; }
			for (int i = 0; i < n; i++) { c = in[i]; for (int v = 0; v < j->c[c].v; v++) for (int h = 0; h < j->c[c].h; h++) pblock(j, c, j->co[c] + ((size_t)(y * j->c[c].v + v) * (size_t)(mx * j->c[c].h) + (size_t)(x * j->c[c].h + h)) * 64, ss, se, ah, al); }
		}
}
static bool pend(jpg_t *j, out_t *o)
{
	int mx = (j->w + j->hm * 8 - 1) / (j->hm * 8), my = (j->h + j->vm * 8 - 1) / (j->vm * 8);
	size_t n = 0;
	for (int c = 0; c < j->nc; c++) { j->c[c].bw = j->c[c].h * 8; n += (size_t)(j->c[c].h * j->c[c].v) * 64; }
	int16_t *mem = out_new(o, (uint32_t)j->w, (uint32_t)j->h, false) ? get(n * sizeof(int16_t)) : NULL, *p = mem;
	if (!mem) return false;
	for (int c = 0; c < j->nc; c++) { j->c[c].px = p; p += j->c[c].h * j->c[c].v * 64; }
	for (int y = 0; y < my; y++)
		for (int x = 0; x < mx; x++) {
			for (int c = 0; c < j->nc; c++) for (int v = 0; v < j->c[c].v; v++) for (int h = 0; h < j->c[c].h; h++) {
				const int16_t *b = j->co[c] + ((size_t)(y * j->c[c].v + v) * (size_t)(mx * j->c[c].h) + (size_t)(x * j->c[c].h + h)) * 64;
				const uint16_t *q = j->q[j->c[c].q];
				int32_t t[64];
				for (int k = 0; k < 64; k++) t[ZZ[k]] = b[ZZ[k]] * q[k];
				idct(t, j->c[c].px + v * 8 * j->c[c].bw + h * 8, j->c[c].bw);
			}
			jput(j, o, x, y);
		}
	put(mem);
	return true;
}

static bool jscan(jpg_t *j, out_t *o)
{
	int mw = j->hm * 8, mh = j->vm * 8, mx = (j->w + mw - 1) / mw, my = (j->h + mh - 1) / mh, left = j->ri;
	if (!out_new(o, (uint32_t)j->w, (uint32_t)j->h, false)) return false;
	size_t n = 0;
	for (int c = 0; c < j->nc; c++) { j->c[c].bw = j->c[c].h * 8; n += (size_t)(j->c[c].h * j->c[c].v) * 64; }
	/* one row of blocks and the last row of the one before it, for smooth colours */
	int16_t *mem = get(n * sizeof(int16_t));
	if (!mem) return false;
	int16_t *p = mem;
	for (int c = 0; c < j->nc; c++) { j->c[c].px = p; p += j->c[c].h * j->c[c].v * 64; }
	for (int y = 0; y < my && !j->bad; y++)
		for (int x = 0; x < mx && !j->bad; x++) {
			if (j->ri && !left) { jrestart(j); left = j->ri; }
			left--;
			for (int c = 0; c < j->nc; c++)
				for (int v = 0; v < j->c[c].v; v++)
					for (int h = 0; h < j->c[c].h; h++) jblock(j, c, j->c[c].px + v * 8 * j->c[c].bw + h * 8, j->c[c].bw);
			jput(j, o, x, y);
		}
	put(mem);
	return !j->bad;
}
static bool jpeg(rd_t *r, out_t *o)
{
	jpg_t *j = get(sizeof *j);
	bool ok = false, prog = false, any = false;
	if (!j) return false;
	memset(j, 0, sizeof *j);
	j->r = r;
	for (int m = u8(r); !r->end || j->mk; ) {         /* the FF of the first marker after FF D8 was read */
		if (j->mk) { m = j->mk; j->mk = 0; }
		else {
			while (m != 0xFF && !r->end) m = u8(r);
			while (m == 0xFF && !r->end) m = u8(r);
		}
		if (m == 0xD9) break;
		if (m == 0x01 || (m >= 0xD0 && m <= 0xD8)) { m = u8(r); continue; }
		int n = (int)be16(r) - 2;
		if (m == 0xDB) while (n > 0) { int t = u8(r), w = t >> 4; for (int i = 0; i < 64; i++) j->q[t & 3][i] = (uint16_t)(w ? be16(r) : (uint32_t)u8(r)); n -= 65 + (w ? 64 : 0); }
		else if (m == 0xC4) while (n > 0) {
			int t = u8(r), k = 0, c = 0; jh_t *h = t >> 4 ? &j->ac[t & 1] : &j->dc[t & 1];
			for (int i = 1; i <= 16; i++) h->bits[i] = (uint8_t)u8(r);
			for (int i = 1; i <= 16; i++) { h->off[i] = k - c; c += h->bits[i]; k += h->bits[i]; h->maxc[i] = h->bits[i] ? c - 1 : -1; c <<= 1; }
			for (int i = 0; i < k; i++) { int v = u8(r); if (i < 256) h->val[i] = (uint8_t)v; }
			n -= 17 + k;
		} else if (m == 0xC0 || m == 0xC1 || (m == 0xC2 && !j->w)) {
			prog = m == 0xC2;
			int p = u8(r); j->h = (int)be16(r); j->w = (int)be16(r); j->nc = u8(r); n -= 6;
			if (p != 8 || !j->w || !j->h || (j->nc != 1 && j->nc != 3)) break;
			for (int c = 0; c < j->nc; c++) { j->c[c].id = (uint8_t)u8(r); int s = u8(r); j->c[c].h = (uint8_t)(s >> 4); j->c[c].v = (uint8_t)(s & 15); j->c[c].q = (uint8_t)(u8(r) & 3); n -= 3; j->hm = ZMAX(j->hm, s >> 4); j->vm = ZMAX(j->vm, s & 15); }
			if (j->nc == 1) j->c[0].h = j->c[0].v = 1, j->hm = j->vm = 1;
			bool bad = false;
			for (int c = 0; c < j->nc; c++) if (!j->c[c].h || !j->c[c].v || j->c[c].h > 4 || j->c[c].v > 4) bad = true;
			if (bad) break;
			skip(r, (uint32_t)ZMAX(0, n));
			if (prog && !pstart(j)) break;
		} else if (m >= 0xC2 && m <= 0xCF && m != 0xC8 && m != 0xCC) break;                 /* the rare kinds */
		else if (m == 0xDD) { j->ri = (int)be16(r); skip(r, (uint32_t)ZMAX(0, n - 2)); }
		else if (m == 0xEE && n >= 12) { char a[12]; for (int i = 0; i < 12; i++) a[i] = (char)u8(r); j->adobe_rgb = !memcmp(a, "Adobe", 5) && a[11] == 0; skip(r, (uint32_t)(n - 12)); }
		else if (m == 0xDA) {
			int k = u8(r);
			if (prog) {
				uint8_t in[4]; int cnt = 0;
				if (k < 1 || k > j->nc) break;
				for (int i = 0; i < k; i++) { int id = u8(r), t = u8(r); for (int c = 0; c < j->nc; c++) if (j->c[c].id == id && cnt < 4) { j->c[c].td = (uint8_t)(t >> 4 & 1); j->c[c].ta = (uint8_t)(t & 1); in[cnt++] = (uint8_t)c; } }
				int ss = u8(r), se = u8(r), a = u8(r);
				if (cnt != k || ss > se || se > 63 || (ss && k > 1)) break;
				pscan(j, in, cnt, ss, se, a >> 4, a & 15);
				if (j->bad) break;
				any = true;
				if (!j->mk) m = u8(r);
				continue;
			}
			if (!j->w || k != j->nc) break;
			for (int i = 0; i < k; i++) { int id = u8(r), t = u8(r); for (int c = 0; c < j->nc; c++) if (j->c[c].id == id) { j->c[c].td = (uint8_t)(t >> 4 & 1); j->c[c].ta = (uint8_t)(t & 1); } }
			skip(r, 3);
			ok = jscan(j, o);
			break;
		} else skip(r, (uint32_t)ZMAX(0, n));
		m = u8(r);
	}
	if (prog && any) ok = pend(j, o);                  /* also one that stops too early: what is there */
	for (int c = 0; c < 4; c++) put(j->co[c]);
	put(j);
	return ok;
}

/* ================================================================== WebP: only after zl_ui_use_webp (zl_ui_webp.c) */

bool (*zl_ui_webp_fn)(const uint8_t *p, size_t n, uint8_t fmt, zl_ui_image_dsc *d);

/* ================================================================== BMP */

static bool bmp(rd_t *r, out_t *o)
{
	skip(r, 8);
	uint32_t ofs = le32(r), hs = le32(r), at = 18;
	if (hs < 40) return false;
	int w = (int)le32(r), h = (int)le32(r); le16(r); int bpp = (int)le16(r); uint32_t comp = le32(r); skip(r, 20); at += 36;
	uint32_t mask[4] = { 0xF800, 0x07E0, 0x001F, 0 };
	bool up = h > 0; if (!up) h = -h;
	if (bpp == 32) { mask[0] = 0xFF0000; mask[1] = 0xFF00; mask[2] = 0xFF; }
	else if (bpp == 16 && comp == 0) { mask[0] = 0x7C00; mask[1] = 0x03E0; }
	if (comp == 3) { for (int i = 0; i < 3; i++) mask[i] = le32(r); at += 12; if (hs >= 56) { mask[3] = le32(r); at += 4; } }
	else if (comp) return false;
	uint8_t pal[256][3]; memset(pal, 0, sizeof pal);
	if (at < 14 + hs) { skip(r, 14 + hs - at); at = 14 + hs; }
	if (bpp <= 8) for (int i = 0; i < 1 << bpp && at + 4 <= ofs; i++, at += 4) { pal[i][2] = (uint8_t)u8(r); pal[i][1] = (uint8_t)u8(r); pal[i][0] = (uint8_t)u8(r); u8(r); }
	if (ofs > at) skip(r, ofs - at);
	if (!(bpp == 1 || bpp == 4 || bpp == 8 || bpp == 16 || bpp == 24 || bpp == 32) || w < 1 || !out_new(o, (uint32_t)w, (uint32_t)h, mask[3] != 0)) return false;
	int sh[4], bi[4];
	for (int k = 0; k < 4; k++) { sh[k] = 0; bi[k] = 0; uint32_t m = mask[k]; if (m) { while (!(m & 1)) { m >>= 1; sh[k]++; } while (m & 1) { m >>= 1; bi[k]++; } } }
	uint32_t pad = (4 - (((uint32_t)w * (uint32_t)bpp + 7) / 8 & 3)) & 3;
	for (int j = 0; j < h && !r->end; j++) {
		int y = up ? h - 1 - j : j, b = 0;
		for (int x = 0; x < w; x++) {
			if (bpp <= 8) { int per = 8 / bpp; if (x % per == 0) b = u8(r); int i = b >> (8 - bpp - x % per * bpp) & ((1 << bpp) - 1); out_px(o, x, y, pal[i][0], pal[i][1], pal[i][2], 255); }
			else if (bpp == 24) { unsigned B = (unsigned)u8(r), G_ = (unsigned)u8(r), R = (unsigned)u8(r); out_px(o, x, y, R, G_, B, 255); }
			else {
				uint32_t v = bpp == 16 ? le16(r) : le32(r); unsigned c[4] = { 0, 0, 0, 255 };
				for (int k = 0; k < 4; k++) if (bi[k]) { uint32_t q = (v & mask[k]) >> sh[k], m = (1u << ZMIN(bi[k], 16)) - 1; c[k] = bi[k] == 8 ? q : q * 255 / m; }
				out_px(o, x, y, c[0], c[1], c[2], c[3]);
			}
		}
		skip(r, pad);
	}
	return true;
}

/* ================================================================== GIF */

typedef struct zl_ui_gif {
	rd_t r;
	const uint8_t *data; size_t len; char *path;    /* where it starts again */
	int w, h, npal, bgc;
	uint8_t pal[768], lpal[768];
	uint32_t *px;                                  /* the picture now (ARGB) */
	uint32_t *keep;                                /* for "put back what was there" */
	int dispose, tr, ms, x, y, fw, fh;
	uint16_t *prefix; uint8_t *suffix, *stack;
} gif_t;
static bool rd_open(rd_t *r, const char *path, const uint8_t *data, size_t len)
{
	memset(r, 0, sizeof *r);
	if (!path) { r->p = data; r->e = data + len; return data != NULL; }
	if (!(r->buf = zl_ui_alloc(RD_BUF))) return false;
	if (!(r->f = files->open(path))) { zl_ui_free(r->buf); r->buf = NULL; return false; }
	return true;
}
static void rd_close(rd_t *r) { if (r->f) files->close(r->f); zl_ui_free(r->buf); r->f = NULL; r->buf = NULL; }

static bool gif_head(gif_t *g)
{
	rd_t *r = &g->r;
	if (u8(r) != 'G' || u8(r) != 'I' || u8(r) != 'F') return false;
	skip(r, 3);
	g->w = (int)le16(r); g->h = (int)le16(r);
	int f = u8(r); u8(r); u8(r);
	g->npal = f & 0x80 ? 2 << (f & 7) : 0;
	for (int i = 0; i < g->npal * 3; i++) g->pal[i] = (uint8_t)u8(r);
	g->dispose = 0; g->tr = -1; g->ms = 100;
	return !r->end && g->w && g->h && g->w <= 4096 && g->h <= 4096;
}
static void gif_blocks(rd_t *r) { int n; while ((n = u8(r)) != 0 && !r->end) skip(r, (uint32_t)n); }
/* the next picture of the film: 1 = there it is, 0 = the end, -1 = broken */
static int gif_next(gif_t *g)
{
	rd_t *r = &g->r;
	if (g->dispose == 2) for (int y = g->y; y < g->y + g->fh && y < g->h; y++) for (int x = g->x; x < g->x + g->fw && x < g->w; x++) g->px[y * g->w + x] = 0;
	else if (g->dispose == 3 && g->keep) memcpy(g->px, g->keep, sizeof(uint32_t) * (size_t)g->w * (size_t)g->h);
	g->dispose = 0; g->tr = -1; g->ms = 100;
	for (;;) {
		int b = u8(r);
		if (r->end || b == 0x3B) return r->end ? -1 : 0;
		if (b == 0x21) {
			int e = u8(r);
			if (e == 0xF9) { int n = u8(r), f = u8(r); g->ms = (int)le16(r) * 10; int t = u8(r); g->dispose = f >> 2 & 7; g->tr = f & 1 ? t : -1; skip(r, (uint32_t)ZMAX(0, n - 4)); if (g->ms < 20) g->ms = 100; }
			gif_blocks(r);
			continue;
		}
		if (b != 0x2C) return -1;
		break;
	}
	g->x = (int)le16(r); g->y = (int)le16(r); g->fw = (int)le16(r); g->fh = (int)le16(r);
	int f = u8(r), np = g->npal; const uint8_t *pal = g->pal;
	if (f & 0x80) { np = 2 << (f & 7); for (int i = 0; i < np * 3; i++) g->lpal[i] = (uint8_t)u8(r); pal = g->lpal; }
	if (g->dispose == 3) {
		if (!g->keep) g->keep = get(sizeof(uint32_t) * (size_t)g->w * (size_t)g->h);
		if (g->keep) memcpy(g->keep, g->px, sizeof(uint32_t) * (size_t)g->w * (size_t)g->h);
	}
	int min = u8(r), clear = 1 << min, end = clear + 1, next = end + 1, size = min + 1, old = -1, first = 0, nb = 0, blk = 0, x = 0, y = 0, pass = 0, sp = 0;
	uint32_t bits = 0;
	if (min < 1 || min > 11) return -1;
	static const uint8_t ST[4] = { 0, 4, 2, 1 }, INC[4] = { 8, 8, 4, 2 };
	for (int i = 0; i < clear; i++) { g->prefix[i] = 0; g->suffix[i] = (uint8_t)i; }
	while (!r->end) {
		while (nb < size) { if (!blk) { blk = u8(r); if (!blk) goto done; } bits |= (uint32_t)u8(r) << nb; nb += 8; blk--; if (r->end) return -1; }
		int c = (int)(bits & ((1u << size) - 1)); bits >>= size; nb -= size;
		if (c == clear) { size = min + 1; next = end + 1; old = -1; continue; }
		if (c == end) break;
		int in = c;
		if (old < 0) { if (c >= clear) return -1; first = c; g->stack[sp++] = (uint8_t)c; old = c; }
		else {
			if (c > next) return -1;
			if (c == next) { g->stack[sp++] = (uint8_t)first; c = old; }
			while (c >= clear) { if (sp > 4094) return -1; g->stack[sp++] = g->suffix[c]; c = g->prefix[c]; }
			first = c; g->stack[sp++] = (uint8_t)c;
			if (next < 4096) { g->prefix[next] = (uint16_t)old; g->suffix[next] = (uint8_t)first; next++; if (next == 1 << size && size < 12) size++; }
			old = in;
		}
		while (sp) {
			int v = g->stack[--sp], X = g->x + x, Y = g->y + y;
			if (y < g->fh && X < g->w && Y < g->h && v != g->tr && v < np) g->px[Y * g->w + X] = 0xFF000000u | (uint32_t)pal[v * 3] << 16 | (uint32_t)pal[v * 3 + 1] << 8 | pal[v * 3 + 2];
			if (++x == g->fw) { x = 0; if (!(f & 0x40)) y++; else { y += INC[pass]; while (y >= g->fh && pass < 3) y = ST[++pass]; } }
		}
	}
	gif_blocks(r); if (blk) { skip(r, 0); }
done:
	return r->end ? -1 : 1;
}
static void gif_free(gif_t *g)
{
	if (!g) return;
	rd_close(&g->r);
	zl_ui_free(g->path); put(g->px); put(g->keep); put(g->prefix); put(g);
}
static gif_t *gif_new(const char *path, const uint8_t *data, size_t len)
{
	gif_t *g = get(sizeof *g);
	if (!g) return NULL;
	memset(g, 0, sizeof *g);
	g->data = data; g->len = len;
	if (path) g->path = zl_ui_strdup(path);
	if (!rd_open(&g->r, path, data, len) || !gif_head(g)) { gif_free(g); return NULL; }
	size_t n = sizeof(uint32_t) * (size_t)g->w * (size_t)g->h;
	g->px = get(n); g->prefix = get(4096 * 2 + 4096 + 4096);
	if (!g->px || !g->prefix) { gif_free(g); return NULL; }
	memset(g->px, 0, n);
	g->suffix = (uint8_t *)(g->prefix + 4096); g->stack = g->suffix + 4096;
	return g;
}

/* ================================================================== all of them */

static bool load(rd_t *r, uint8_t fmt, zl_ui_image_dsc *d)
{
	out_t o = { d, fmt, NULL, 0, 0 };
	int a = u8(r), b = u8(r);
	bool ok = false;
	if (a == 0x89 && b == 'P') { skip(r, 2); ok = png(r, &o); }
	else if (a == 0xFF && b == 0xD8) ok = jpeg(r, &o);
	else if (a == 'B' && b == 'M') ok = bmp(r, &o);
	if (!ok) { put(o.px); return false; }
	d->w = (uint16_t)o.w; d->h = (uint16_t)o.h; d->fmt = o.fmt; d->data = o.px;
	return true;
}
static bool gif_one(const char *path, const uint8_t *p, size_t n, uint8_t fmt, zl_ui_image_dsc *d)
{
	gif_t *g = gif_new(path, p, n);
	if (!g) return false;
	out_t o = { d, fmt, NULL, 0, 0 };
	bool ok = gif_next(g) == 1 && out_new(&o, (uint32_t)g->w, (uint32_t)g->h, true);
	if (ok) {
		for (int y = 0; y < g->h; y++) for (int x = 0; x < g->w; x++) { uint32_t c = g->px[y * g->w + x]; out_px(&o, x, y, c >> 16 & 255, c >> 8 & 255, c & 255, c >> 24); }
		d->w = (uint16_t)g->w; d->h = (uint16_t)g->h; d->fmt = o.fmt; d->data = o.px;
	}
	gif_free(g);
	return ok;
}
bool zl_ui_pic_load(const char *path, uint8_t fmt, zl_ui_image_dsc *d)
{
	rd_t r;
	memset(d, 0, sizeof *d);
	if (!rd_open(&r, path, NULL, 0)) return false;
	int c = u8(&r);
	if (c == 'G') { rd_close(&r); return gif_one(path, NULL, 0, fmt, d); }
	if (c == 'R') {                                /* RIFF: the whole file goes into memory */
		size_t n = 0;
		rd_close(&r);
		uint8_t *b = zl_ui_webp_fn ? zl_ui_file_all(path, &n) : NULL;
		bool good = b && zl_ui_webp_fn(b, n, fmt, d);
		put(b);
		return good;
	}
	if (r.p > r.buf) r.p--;
	bool ok = load(&r, fmt, d);
	rd_close(&r);
	return ok;
}
bool zl_ui_pic_decode(const void *data, size_t n, uint8_t fmt, zl_ui_image_dsc *d)
{
	const uint8_t *p = data;
	memset(d, 0, sizeof *d);
	if (n < 8) return false;
	if (p[0] == 'G') return gif_one(NULL, p, n, fmt, d);
	if (p[0] == 'R') return zl_ui_webp_fn && zl_ui_webp_fn(p, n, fmt, d);
	rd_t r = { p, p + n, NULL, NULL, false };
	return load(&r, fmt, d);
}
void zl_ui_pic_free(zl_ui_image_dsc *d) { put((void *)(uintptr_t)d->data); d->data = NULL; }

/* ---- a widget that shows a file, and plays a GIF */

typedef struct { zl_ui_obj o; zl_ui_image_dsc img; gif_t *gif; uint32_t t; bool pause; } file_t;
static void file_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	file_t *f = (file_t *)o;
	if (f->img.data) zl_ui_draw_image(d, (o->a.x0 + o->a.x1 - f->img.w) / 2, (o->a.y0 + o->a.y1 - f->img.h) / 2, &f->img, 0, 255);
}
static void file_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { file_t *f = (file_t *)o; *w = (zl_coord)f->img.w; *h = (zl_coord)f->img.h; }
static void file_step(zl_ui_obj *o, int32_t v)          /* an endless animation is the clock */
{
	file_t *f = (file_t *)o;
	(void)v;
	if (!f->gif || f->pause || G.now - f->t < (uint32_t)f->gif->ms) return;
	int k = gif_next(f->gif);
	if (k != 1) {                                      /* from the start */
		gif_t *g = f->gif;
		rd_close(&g->r);
		if (!rd_open(&g->r, g->path, g->data, g->len) || !gif_head(g)) { f->pause = true; return; }
		memset(g->px, 0, sizeof(uint32_t) * (size_t)g->w * (size_t)g->h);
		if (gif_next(g) != 1) { f->pause = true; return; }
	}
	f->t = G.now;
	zl_ui_invalidate(o);
}
static void file_destroy(zl_ui_obj *o) { file_t *f = (file_t *)o; if (f->gif) gif_free(f->gif); else zl_ui_pic_free(&f->img); }
static const zl_ui_class file_class = { .name = "picture", .keep_size = 1, .size = sizeof(file_t), .draw = file_draw, .content = file_content, .destroy = file_destroy };
static zl_ui_obj *file_new(zl_ui_obj *p, const char *path, const uint8_t *data, size_t n)
{
	zl_ui_obj *o = zl_ui_obj_make(&file_class, zl_ui_or_screen(p));
	if (!o) return NULL;
	file_t *f = (file_t *)o;
	f->gif = gif_new(path, data, n);
	if (f->gif && gif_next(f->gif) == 1) {
		f->img = (zl_ui_image_dsc){ (uint16_t)f->gif->w, (uint16_t)f->gif->h, ZL_UI_IMG_ARGB8888, f->gif->px };
		f->t = G.now;
		zl_ui_anim(o, file_step, 0, 32000, 32000, ZL_UI_EASE_LINEAR, true);
	} else {
		if (f->gif) { gif_free(f->gif); f->gif = NULL; }
		if (path) zl_ui_pic_load(path, ZL_UI_PIC_AUTO, &f->img); else zl_ui_pic_decode(data, n, ZL_UI_PIC_AUTO, &f->img);
	}
	return o;
}
zl_ui_obj *zl_ui_picture_create(zl_ui_obj *p, const char *path) { return file_new(p, path, NULL, 0); }
zl_ui_obj *zl_ui_picture_create_data(zl_ui_obj *p, const void *data, size_t n) { return file_new(p, NULL, data, n); }
bool zl_ui_picture_ok(const zl_ui_obj *o) { return ((const file_t *)o)->img.data != NULL; }
void zl_ui_picture_pause(zl_ui_obj *o, bool on) { ((file_t *)o)->pause = on; }
