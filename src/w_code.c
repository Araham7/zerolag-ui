/* w_code.c: QR code and barcode widgets. Part of zerolag-ui. (c) 2026 Araham Abeddin
 *
 * Written from the standards: QR code ISO/IEC 18004 (model 2, versions 1 to 40, all four
 * error levels, numeric / alphanumeric / byte), Code 128 (ISO/IEC 15417, sets B and C),
 * EAN-13 / EAN-8 (ISO/IEC 15420) and Code 39 (ISO/IEC 16388).
 * The code is worked out once when the text changes; drawing only reads bits. */
#include "zl_ui_int.h"

/* ================================================================== QR code */

typedef struct { zl_ui_obj o; char *text; uint8_t *bits; uint8_t n, ecc; } qr_t;     /* n x n modules, 0 = none */

/* error correction codewords per block, and blocks: [level][version - 1] */
static const uint8_t EC_LEN[4][40] = {
	{ 7, 10, 15, 20, 26, 18, 20, 24, 30, 18, 20, 24, 26, 30, 22, 24, 28, 30, 28, 28, 28, 28, 30, 30, 26, 28, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30 },
	{ 10, 16, 26, 18, 24, 16, 18, 22, 22, 26, 30, 22, 22, 24, 24, 28, 28, 26, 26, 26, 26, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28 },
	{ 13, 22, 18, 26, 18, 24, 18, 22, 20, 24, 28, 26, 24, 20, 30, 24, 28, 28, 26, 30, 28, 30, 30, 30, 30, 28, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30 },
	{ 17, 28, 22, 16, 22, 28, 26, 26, 24, 28, 24, 28, 22, 24, 24, 30, 28, 28, 26, 28, 30, 24, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30 } };
static const uint8_t EC_BLOCKS[4][40] = {
	{ 1, 1, 1, 1, 1, 2, 2, 2, 2, 4, 4, 4, 4, 4, 6, 6, 6, 6, 7, 8, 8, 9, 9, 10, 12, 12, 12, 13, 14, 15, 16, 17, 18, 19, 19, 20, 21, 22, 24, 25 },
	{ 1, 1, 1, 2, 2, 4, 4, 4, 5, 5, 5, 8, 9, 9, 10, 10, 11, 13, 14, 16, 17, 17, 18, 20, 21, 23, 25, 26, 28, 29, 31, 33, 35, 37, 38, 40, 43, 45, 47, 49 },
	{ 1, 1, 2, 2, 4, 4, 6, 6, 8, 8, 8, 10, 12, 16, 12, 17, 16, 18, 21, 20, 23, 23, 25, 27, 29, 34, 34, 35, 38, 40, 43, 45, 48, 51, 53, 56, 59, 62, 65, 68 },
	{ 1, 1, 2, 4, 4, 4, 5, 6, 8, 8, 11, 11, 16, 16, 18, 16, 19, 21, 25, 25, 25, 34, 30, 32, 35, 37, 40, 42, 45, 48, 51, 54, 57, 60, 63, 66, 70, 74, 77, 81 } };

/* modules for data and error codewords, without the patterns */
static int raw_modules(int v)
{
	int r = (16 * v + 128) * v + 64;
	if (v >= 2) { int a = v / 7 + 2; r -= (25 * a - 10) * a - 55; if (v >= 7) r -= 36; }
	return r;
}
static int data_words(int v, int e) { return raw_modules(v) / 8 - EC_LEN[e][v - 1] * EC_BLOCKS[e][v - 1]; }

static uint8_t gf_mul(uint8_t a, uint8_t b)
{
	unsigned z = 0;
	for (int i = 7; i >= 0; i--) { z = (z << 1) ^ ((z >> 7) * 0x11D); z ^= (unsigned)((b >> i) & 1) * a; }
	return (uint8_t)z;
}

static bool bit(const uint8_t *b, int n, int x, int y) { int k = y * n + x; return b[k >> 3] >> (k & 7) & 1; }
static void put(uint8_t *b, int n, int x, int y, bool on) { int k = y * n + x; if (on) b[k >> 3] |= (uint8_t)(1 << (k & 7)); else b[k >> 3] &= (uint8_t)~(1 << (k & 7)); }

typedef struct { uint8_t *m, *f; int n; } grid_t;                  /* modules, and which ones are patterns */
static void fixed(grid_t *g, int x, int y, bool on) { if (x >= 0 && y >= 0 && x < g->n && y < g->n) { put(g->m, g->n, x, y, on); put(g->f, g->n, x, y, true); } }

static void format_bits(grid_t *g, int ecc, int mask)
{
	static const uint8_t L[4] = { 1, 0, 3, 2 };
	int data = L[ecc] << 3 | mask, rem = data, n = g->n;
	for (int i = 0; i < 10; i++) rem = rem << 1 ^ (rem >> 9) * 0x537;
	int b = (data << 10 | rem) ^ 0x5412;
#define B(i) (b >> (i) & 1)
	for (int i = 0; i <= 5; i++) fixed(g, 8, i, B(i));
	fixed(g, 8, 7, B(6)); fixed(g, 8, 8, B(7)); fixed(g, 7, 8, B(8));
	for (int i = 9; i < 15; i++) fixed(g, 14 - i, 8, B(i));
	for (int i = 0; i < 8; i++) fixed(g, n - 1 - i, 8, B(i));
	for (int i = 8; i < 15; i++) fixed(g, 8, n - 15 + i, B(i));
	fixed(g, 8, n - 8, true);
#undef B
}

static void patterns(grid_t *g, int v, int ecc)
{
	int n = g->n;
	for (int i = 0; i < n; i++) { fixed(g, 6, i, i % 2 == 0); fixed(g, i, 6, i % 2 == 0); }
	static const uint8_t C[3][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 } };
	for (int k = 0; k < 3; k++)
		for (int dy = -4; dy <= 4; dy++)
			for (int dx = -4; dx <= 4; dx++) {
				int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, d = ZMAX(ax, ay);
				fixed(g, (C[k][0] ? n - 4 : 3) + dx, (C[k][1] ? n - 4 : 3) + dy, d != 2 && d != 4);
			}
	if (v >= 2) {
		uint8_t p[7];
		int a = v / 7 + 2, step = v == 32 ? 26 : (v * 4 + a * 2 + 1) / (a * 2 - 2) * 2;
		p[0] = 6;
		for (int i = a - 1, pos = n - 7; i >= 1; i--, pos -= step) p[i] = (uint8_t)pos;
		for (int i = 0; i < a; i++)
			for (int j = 0; j < a; j++) {
				if ((!i && !j) || (!i && j == a - 1) || (i == a - 1 && !j)) continue;
				for (int dy = -2; dy <= 2; dy++)
					for (int dx = -2; dx <= 2; dx++) fixed(g, p[i] + dx, p[j] + dy, ZMAX(dx < 0 ? -dx : dx, dy < 0 ? -dy : dy) != 1);
			}
	}
	format_bits(g, ecc, 0);
	if (v >= 7) {
		int rem = v;
		for (int i = 0; i < 12; i++) rem = rem << 1 ^ (rem >> 11) * 0x1F25;
		long b = (long)v << 12 | rem;
		for (int i = 0; i < 18; i++) { int x = n - 11 + i % 3, y = i / 3; fixed(g, x, y, b >> i & 1); fixed(g, y, x, b >> i & 1); }
	}
}

static bool masked(int k, int x, int y)
{
	switch (k) {
	case 0: return (x + y) % 2 == 0;
	case 1: return y % 2 == 0;
	case 2: return x % 3 == 0;
	case 3: return (x + y) % 3 == 0;
	case 4: return (x / 3 + y / 2) % 2 == 0;
	case 5: return x * y % 2 + x * y % 3 == 0;
	case 6: return (x * y % 2 + x * y % 3) % 2 == 0;
	default: return ((x + y) % 2 + x * y % 3) % 2 == 0;
	}
}
static void mask(grid_t *g, int k)
{
	for (int y = 0; y < g->n; y++)
		for (int x = 0; x < g->n; x++) if (!bit(g->f, g->n, x, y) && masked(k, x, y)) put(g->m, g->n, x, y, !bit(g->m, g->n, x, y));
}

/* how hard the pattern is to read (the standard's four rules) */
static long penalty(const grid_t *g)
{
	long s = 0;
	int n = g->n, dark = 0;
	for (int dir = 0; dir < 2; dir++)
		for (int a = 0; a < n; a++) {
			int run = 0; bool last = false; unsigned hist = 0;
			for (int b = 0; b < n; b++) {
				bool v = dir ? bit(g->m, n, a, b) : bit(g->m, n, b, a);
				if (b && v == last) { run++; if (run == 5) s += 3; else if (run > 5) s++; } else { run = 1; last = v; }
				hist = (hist << 1 | v) & 0x7FF;
				if (b >= 10 && (hist == 0x05D || hist == 0x5D0)) s += 40;
				if (!dir) dark += v;
			}
		}
	for (int y = 0; y < n - 1; y++)
		for (int x = 0; x < n - 1; x++) {
			bool v = bit(g->m, n, x, y);
			if (v == bit(g->m, n, x + 1, y) && v == bit(g->m, n, x, y + 1) && v == bit(g->m, n, x + 1, y + 1)) s += 3;
		}
	long tot = (long)n * n, k = (dark * 20L - tot * 10L); if (k < 0) k = -k;
	return s + (k + tot - 1) / tot * 10 - 10 * (k > 0);
}

typedef struct { uint8_t *b; int n; } bits_t;
static void add(bits_t *b, unsigned v, int len) { for (int i = len - 1; i >= 0; i--, b->n++) if (v >> i & 1) b->b[b->n >> 3] |= (uint8_t)(0x80 >> (b->n & 7)); }

static int alnum(char c)
{
	static const char A[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ $%*+-./:";
	const char *p = c ? strchr(A, c) : NULL;
	return p ? (int)(p - A) : -1;
}

static void qr_build(qr_t *q)
{
	zl_ui_free(q->bits); q->bits = NULL; q->n = 0;
	const char *t = q->text ? q->text : "";
	int len = (int)strlen(t), mode = 1;                            /* 1 numbers, 2 capitals and signs, 4 bytes */
	if (!len) return;
	for (int i = 0; i < len; i++) { if (t[i] < '0' || t[i] > '9') mode = ZMAX(mode, 2); if (alnum(t[i]) < 0) { mode = 4; break; } }
	int body = mode == 1 ? len / 3 * 10 + (len % 3 == 1 ? 4 : len % 3 ? 7 : 0) : mode == 2 ? len / 2 * 11 + len % 2 * 6 : len * 8;
	int v = 1, cnt = 0, ecc = q->ecc;
	for (; v <= ZL_UI_QR_MAX_VERSION; v++) {
		int k = v < 10 ? 0 : v < 27 ? 1 : 2;
		cnt = mode == 1 ? 10 + 2 * k : mode == 2 ? 9 + 2 * k : k ? 16 : 8;
		if (4 + cnt + body <= data_words(v, ecc) * 8) break;
	}
	if (v > ZL_UI_QR_MAX_VERSION) return;                          /* too long */
	while (ecc < 3 && 4 + cnt + body <= data_words(v, ecc + 1) * 8) ecc++;    /* more safety for free */

	int n = 17 + 4 * v, raw = raw_modules(v) / 8, nd = data_words(v, ecc), el = EC_LEN[ecc][v - 1], nb = EC_BLOCKS[ecc][v - 1], sz = (n * n + 7) / 8;
	uint8_t *w = zl_ui_alloc((size_t)(nd + raw + sz));             /* data, all codewords, pattern map */
	uint8_t *m = zl_ui_alloc((size_t)sz);
	if (!w || !m) { zl_ui_free(w); zl_ui_free(m); return; }
	memset(w, 0, (size_t)(nd + raw + sz)); memset(m, 0, (size_t)sz);

	bits_t b = { w, 0 };
	add(&b, (unsigned)mode, 4); add(&b, (unsigned)len, cnt);
	if (mode == 1) for (int i = 0; i < len; i += 3) { int k = ZMIN(3, len - i), x = 0; for (int j = 0; j < k; j++) x = x * 10 + t[i + j] - '0'; add(&b, (unsigned)x, k * 3 + 1); }
	else if (mode == 2) for (int i = 0; i < len; i += 2) { if (i + 1 < len) add(&b, (unsigned)(alnum(t[i]) * 45 + alnum(t[i + 1])), 11); else add(&b, (unsigned)alnum(t[i]), 6); }
	else for (int i = 0; i < len; i++) add(&b, (uint8_t)t[i], 8);
	b.n += ZMIN(4, nd * 8 - b.n);
	b.n = (b.n + 7) & ~7;
	for (unsigned p = 0xEC; b.n < nd * 8; p ^= 0xEC ^ 0x11) add(&b, p, 8);

	/* split into blocks, add the error codewords, mix */
	uint8_t *all = w + nd, div[30] = { 0 }, rem[30];
	uint8_t root = 1;
	div[el - 1] = 1;
	for (int i = 0; i < el; i++) {
		for (int j = 0; j < el; j++) { div[j] = gf_mul(div[j], root); if (j + 1 < el) div[j] ^= div[j + 1]; }
		root = gf_mul(root, 2);
	}
	int nshort = nb - raw % nb, slen = raw / nb - el;              /* the first blocks have one data word less */
	for (int k = 0, off = 0; k < nb; k++) {
		int dl = slen + (k >= nshort);
		memset(rem, 0, sizeof rem);
		for (int i = 0; i < dl; i++) {
			uint8_t f = w[off + i] ^ rem[0];
			memmove(rem, rem + 1, (size_t)(el - 1)); rem[el - 1] = 0;
			for (int j = 0; j < el; j++) rem[j] ^= gf_mul(div[j], f);
			all[i < slen ? i * nb + k : slen * nb + k - nshort] = w[off + i];
		}
		for (int j = 0; j < el; j++) all[nd + j * nb + k] = rem[j];
		off += dl;
	}

	grid_t g = { m, w + nd + raw, n };
	patterns(&g, v, ecc);
	int i = 0;
	for (int r = n - 1; r >= 1; r -= 2) {                         /* two columns at a time, up and down */
		if (r == 6) r = 5;
		for (int vert = 0; vert < n; vert++)
			for (int j = 0; j < 2; j++) {
				int x = r - j, y = ((r + 1) & 2) == 0 ? n - 1 - vert : vert;
				if (!bit(g.f, n, x, y) && i < raw * 8) { put(m, n, x, y, all[i >> 3] >> (7 - (i & 7)) & 1); i++; }
			}
	}
	long best = 0; int bk = 0;
	for (int k = 0; k < 8; k++) {
		mask(&g, k); format_bits(&g, ecc, k);
		long s = penalty(&g);
		if (!k || s < best) { best = s; bk = k; }
		mask(&g, k);
	}
	mask(&g, bk); format_bits(&g, ecc, bk);
	zl_ui_free(w);
	q->bits = m; q->n = (uint8_t)n;
}

/* dark on light, whatever the theme: scanners want it so */
static void code_style(zl_ui_obj *o) { o->st.bg = 0xffffff; o->st.bg_opa = 255; o->st.text = 0x000000; o->st.font = G.theme.small; }

static void qr_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const qr_t *q = (const qr_t *)o;
	int w = zl_ui_aw(&o->a), h = zl_ui_ah(&o->a);
	if (!q->n) { zl_ui_draw_text(d, &o->a, q->text && *q->text ? "Too long" : "QR", o->st.font, o->st.text, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER); return; }
	int s = ZMAX(1, ZMIN(w, h) / (q->n + 8));                      /* 4 modules of light around it */
	if (ZMIN(w, h) / (q->n + 4) > s) s = ZMIN(w, h) / (q->n + 4);   /* small box: 2 are enough for most readers */
	int x0 = o->a.x0 + (w - q->n * s) / 2, y0 = o->a.y0 + (h - q->n * s) / 2;
	for (int y = ZMAX(0, (d->clip.y0 - y0) / s); y < q->n && y0 + y * s < d->clip.y1; y++)
		for (int x = 0, e; x < q->n; x = e) {
			e = x + 1;
			if (!bit(q->bits, q->n, x, y)) continue;
			while (e < q->n && bit(q->bits, q->n, e, y)) e++;
			zl_ui_draw_rect(d, &(zl_ui_area){ (zl_coord)(x0 + x * s), (zl_coord)(y0 + y * s), (zl_coord)(x0 + e * s), (zl_coord)(y0 + y * s + s) }, o->st.text, 255, 0);
		}
}
static void qr_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { const qr_t *q = (const qr_t *)o; *w = *h = (zl_coord)((q->n ? q->n + 8 : 29) * 3); }
static void qr_destroy(zl_ui_obj *o) { qr_t *q = (qr_t *)o; zl_ui_free(q->text); zl_ui_free(q->bits); }
static const zl_ui_class qr_class = { .name = "qrcode", .size = sizeof(qr_t), .keep_size = 1, .style = code_style, .draw = qr_draw, .content = qr_content, .destroy = qr_destroy };

zl_ui_obj *zl_ui_qrcode_create(zl_ui_obj *p, const char *text)
{
	zl_ui_obj *o = zl_ui_obj_make(&qr_class, zl_ui_or_screen(p));
	if (o) { ((qr_t *)o)->ecc = ZL_UI_QR_MEDIUM; zl_ui_qrcode_set(o, text); }
	return o;
}
bool zl_ui_qrcode_set(zl_ui_obj *o, const char *text)
{
	qr_t *q = (qr_t *)o;
	char *n = zl_ui_strdup(text ? text : "");
	if (!n) return false;
	zl_ui_free(q->text); q->text = n;
	qr_build(q);
	G.layout_dirty = true;
	zl_ui_invalidate(o);
	return q->n > 0;
}
void zl_ui_qrcode_set_level(zl_ui_obj *o, uint8_t level) { qr_t *q = (qr_t *)o; q->ecc = ZMIN(level, 3); qr_build(q); G.layout_dirty = true; zl_ui_invalidate(o); }

/* ================================================================== barcode */

typedef struct { zl_ui_obj o; char *text; uint8_t *bits; uint16_t n; uint8_t kind, show; char ean[14]; } bc_t;

/* Code 128: 11 modules each, as widths of 6 bars and gaps */
static const char C128[107][7] = {
	"212222", "222122", "222221", "121223", "121322", "131222", "122213", "122312", "132212", "221213", "221312", "231212", "112232", "122132", "122231", "113222",
	"123122", "123221", "223211", "221132", "221231", "213212", "223112", "312131", "311222", "321122", "321221", "312212", "322112", "322211", "212123", "212321",
	"232121", "111323", "131123", "131321", "112313", "132113", "132311", "211313", "231113", "231311", "112133", "112331", "132131", "113123", "113321", "133121",
	"313121", "211331", "231131", "213113", "213311", "213131", "311123", "311321", "331121", "312113", "312311", "332111", "314111", "221411", "431111", "111224",
	"111422", "121124", "121421", "141122", "141221", "112214", "112412", "122114", "122411", "142112", "142211", "241211", "221114", "413111", "241112", "134111",
	"111242", "121142", "121241", "114212", "124112", "124211", "411212", "421112", "421211", "212141", "214121", "412121", "111143", "111341", "131141", "114113",
	"114311", "411113", "411311", "113141", "114131", "311141", "411131", "211412", "211214", "211232", "233111" };

static void bars(bc_t *b, const char *widths, bool on) { for (; *widths; widths++, on = !on) for (int k = *widths - '0'; k--; b->n++) if (on) b->bits[b->n >> 3] |= (uint8_t)(1 << (b->n & 7)); }
static bool digits(const char *s, int n) { for (int i = 0; i < n; i++) if (s[i] < '0' || s[i] > '9') return false; return true; }

static bool c128_build(bc_t *b, const char *t, int len)
{
	for (int i = 0; i < len; i++) if (t[i] < 32 || t[i] > 126) return false;
	bool c = len >= 2 && digits(t, len >= 4 ? 4 : 2) && (len >= 4 || len == 2);
	int sum = c ? 105 : 104, k = 1;
	bars(b, C128[sum], true);
	for (int i = 0; i < len; ) {
		int run = 0;
		while (t[i + run] >= '0' && t[i + run] <= '9') run++;
		int v;
		if (c && run < 2) { v = 100; c = false; }                    /* back to letters */
		else if (!c && run >= 4 && (run % 2 == 0) && (run >= 6 || i + run == len)) { v = 99; c = true; }
		else if (c) { v = (t[i] - '0') * 10 + t[i + 1] - '0'; i += 2; }
		else v = t[i++] - 32;
		bars(b, C128[v], true);
		sum += v * k++;
	}
	bars(b, C128[sum % 103], true);
	bars(b, C128[106], true); bars(b, "2", true);
	return true;
}

static bool ean_build(bc_t *b, const char *t, int len)
{
	static const char L[10][5] = { "3211", "2221", "2122", "1411", "1132", "1231", "1114", "1312", "1213", "3112" };
	static const uint8_t P[10] = { 0, 0x0B, 0x0D, 0x0E, 0x13, 0x19, 0x1C, 0x15, 0x16, 0x1A };     /* which left digits are of set G */
	int full = b->kind == ZL_UI_BARCODE_EAN8 ? 8 : 13, sum = 0;
	if ((len != full && len != full - 1) || !digits(t, len)) return false;
	memcpy(b->ean, t, (size_t)(full - 1));
	for (int i = 0; i < full - 1; i++) sum += (t[i] - '0') * ((full - i) % 2 ? 1 : 3);
	int chk = (10 - sum % 10) % 10;
	if (len == full && t[full - 1] - '0' != chk) return false;       /* the last digit does not fit */
	b->ean[full - 1] = (char)('0' + chk); b->ean[full] = 0;
	const char *e = b->ean;
	int half = full == 13 ? 6 : 4, first = full == 13 ? 1 : 0, set = first ? P[e[0] - '0'] : 0;
	bars(b, "111", true);
	for (int i = 0; i < half; i++) {
		const char *w = L[e[first + i] - '0'];
		if (set >> (half - 1 - i) & 1) { char r[5] = { w[3], w[2], w[1], w[0], 0 }; bars(b, r, false); } else bars(b, w, false);
	}
	bars(b, "11111", false);
	for (int i = 0; i < half; i++) bars(b, L[e[first + half + i] - '0'], true);
	bars(b, "111", true);
	return true;
}

static bool c39_build(bc_t *b, const char *t, int len)
{
	static const char A[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-. $/+%*";
	static const uint16_t W[] = { 0x034, 0x121, 0x061, 0x160, 0x031, 0x130, 0x070, 0x025, 0x124, 0x064, 0x109, 0x049, 0x148, 0x019, 0x118, 0x058, 0x00D, 0x10C, 0x04C, 0x01C,
		0x103, 0x043, 0x142, 0x013, 0x112, 0x052, 0x007, 0x106, 0x046, 0x016, 0x181, 0x0C1, 0x1C0, 0x091, 0x190, 0x0D0, 0x085, 0x184, 0x0C4, 0x0A8, 0x0A2, 0x08A, 0x02A, 0x094 };
	for (int i = -1; i <= len; i++) {
		char c = i < 0 || i == len ? '*' : t[i];
		if (c >= 'a' && c <= 'z') c = (char)(c - 32);
		const char *p = strchr(A, c);
		if (!p || (c == '*' && i >= 0 && i < len)) return false;
		char w[11]; for (int k = 0; k < 9; k++) w[k] = W[p - A] >> (8 - k) & 1 ? '3' : '1';
		w[9] = '1'; w[10] = 0;
		if (i == len) w[9] = 0;
		bars(b, w, true);
	}
	return true;
}

static void bc_build(bc_t *b)
{
	zl_ui_free(b->bits); b->bits = NULL; b->n = 0;
	const char *t = b->text ? b->text : "";
	int len = (int)strlen(t);
	if (!len || len > 80) return;
	size_t sz = (size_t)((len + 4) * 16 + 7) / 8 + 16;
	if (!(b->bits = zl_ui_alloc(sz))) return;
	memset(b->bits, 0, sz);
	b->ean[0] = 0;
	bool ok = b->kind == ZL_UI_BARCODE_128 ? c128_build(b, t, len) : b->kind == ZL_UI_BARCODE_39 ? c39_build(b, t, len) : ean_build(b, t, len);
	if (!ok) { zl_ui_free(b->bits); b->bits = NULL; b->n = 0; }
}

static void bc_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const bc_t *b = (const bc_t *)o;
	int w = zl_ui_aw(&o->a), lh = b->show ? o->st.font->line_h : 0;
	if (!b->n) { zl_ui_draw_text(d, &o->a, "Not a code", o->st.font, o->st.text, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER); return; }
	int s = ZMAX(1, w / (b->n + 20)), x0 = o->a.x0 + (w - b->n * s) / 2, y0 = o->a.y0 + 4, y1 = o->a.y1 - 4 - lh;
	for (int x = 0, e; x < b->n; x = e) {
		bool on = b->bits[x >> 3] >> (x & 7) & 1;
		for (e = x + 1; e < b->n && (b->bits[e >> 3] >> (e & 7) & 1) == on; ) e++;
		if (on) zl_ui_draw_rect(d, &(zl_ui_area){ (zl_coord)(x0 + x * s), (zl_coord)y0, (zl_coord)(x0 + e * s), (zl_coord)y1 }, o->st.text, 255, 0);
	}
	if (lh) zl_ui_draw_text(d, &(zl_ui_area){ o->a.x0, (zl_coord)(y1 + 1), o->a.x1, o->a.y1 }, b->ean[0] ? b->ean : b->text, o->st.font, o->st.text, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_DOTS);
}
static void bc_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { const bc_t *b = (const bc_t *)o; *w = (zl_coord)((b->n ? b->n + 20 : 100) * 2); *h = (zl_coord)(G.theme.touch * 2); }
static void bc_destroy(zl_ui_obj *o) { bc_t *b = (bc_t *)o; zl_ui_free(b->text); zl_ui_free(b->bits); }
static const zl_ui_class bc_class = { .name = "barcode", .size = sizeof(bc_t), .keep_size = 1, .style = code_style, .draw = bc_draw, .content = bc_content, .destroy = bc_destroy };

zl_ui_obj *zl_ui_barcode_create(zl_ui_obj *p, uint8_t kind, const char *text)
{
	zl_ui_obj *o = zl_ui_obj_make(&bc_class, zl_ui_or_screen(p));
	if (o) { ((bc_t *)o)->kind = kind; ((bc_t *)o)->show = 1; zl_ui_barcode_set(o, text); }
	return o;
}
bool zl_ui_barcode_set(zl_ui_obj *o, const char *text)
{
	bc_t *b = (bc_t *)o;
	char *n = zl_ui_strdup(text ? text : "");
	if (!n) return false;
	zl_ui_free(b->text); b->text = n;
	bc_build(b);
	G.layout_dirty = true;
	zl_ui_invalidate(o);
	return b->n > 0;
}
void zl_ui_barcode_show_text(zl_ui_obj *o, bool on) { ((bc_t *)o)->show = on; zl_ui_invalidate(o); }
