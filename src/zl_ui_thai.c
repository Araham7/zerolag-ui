/* zl_ui_thai.c: Thai lines break between words. Thai has no spaces between words, so the
 * words are found with a word list (src/zl_ui_thai_words.c, made from ICU's list): the line
 * is cut into the fewest known words, and letters that are no known word are kept in their
 * clusters. Linked only when the app calls zl_ui_use_thai_words(). Own code. */
#include "zl_ui_int.h"
#include <string.h>

extern const uint16_t zl_ui_thai_nwords, zl_ui_thai_nblocks;
extern const uint32_t zl_ui_thai_block[];
extern const uint8_t zl_ui_thai_dict[];

/* compare word a (n letters) with key k (m letters): <0, 0, >0 like memcmp, shorter first */
static int cmpw(const uint8_t *a, int n, const uint8_t *k, int m)
{
	int l = n < m ? n : m;
	int c = memcmp(a, k, (size_t)l);
	return c ? c : n - m;
}

/* the first word >= key: copies it to out and returns its length (-1: none) */
static int lower_bound(const uint8_t *k, int m, uint8_t *out)
{
	int lo = 0, hi = zl_ui_thai_nblocks - 1, blk = 0;
	while (lo <= hi) {                                 /* last block whose first word <= key */
		int mid = (lo + hi) / 2;
		const uint8_t *p = zl_ui_thai_dict + zl_ui_thai_block[mid];
		if (cmpw(p + 1, p[0], k, m) <= 0) { blk = mid; lo = mid + 1; } else hi = mid - 1;
	}
	for (; blk < zl_ui_thai_nblocks; blk++) {
		const uint8_t *p = zl_ui_thai_dict + zl_ui_thai_block[blk];
		const uint8_t *e = blk + 1 < zl_ui_thai_nblocks ? zl_ui_thai_dict + zl_ui_thai_block[blk + 1] : NULL;
		int n = *p++;
		memcpy(out, p, (size_t)n); p += n;
		for (int w = 0;; w++) {
			if (cmpw(out, n, k, m) >= 0) return n;
			if ((e && p >= e) || w == 15 || (blk * 16 + w + 1) >= zl_ui_thai_nwords) break;
			int keep = *p++, add = *p++;
			memcpy(out + keep, p, (size_t)add); p += add; n = keep + add;
		}
	}
	return -1;
}

/* Thai letters that start no cluster (vowels after the consonant, tone marks, ...) */
static bool no_start(uint32_t c) { return c == 0x0E2F || (c >= 0x0E30 && c <= 0x0E3A) || (c >= 0x0E45 && c <= 0x0E4E); }
static bool lead_vowel(uint32_t c) { return c >= 0x0E40 && c <= 0x0E44; }
static bool cluster_edge(const uint32_t *cp, int n, int i) { return i <= 0 || i >= n || (!no_start(cp[i]) && !lead_vowel(cp[i - 1])); }

/* brk[i] = 1 where a line may break before cp[i], inside the Thai run cp[0..n) */
static void segment(const uint32_t *cp, int n, uint8_t *brk)
{
	enum { MAXW = 40 };
	static uint16_t cost[ZL_UI_SHAPE_MAX + 1];
	static int16_t from[ZL_UI_SHAPE_MAX + 1];
	if (n <= 0) return;
	if (n > ZL_UI_SHAPE_MAX) n = ZL_UI_SHAPE_MAX;
	for (int i = 1; i <= n; i++) cost[i] = 0xFFFF;
	cost[0] = 0;
	uint8_t key[MAXW], w[64];
	for (int i = 0; i < n; i++) {
		if (cost[i] == 0xFFFF) continue;
		int m = 0;
		for (int j = i; j < n && m < MAXW && cp[j] >= 0x0E01 && cp[j] <= 0x0E7F; j++) {
			key[m++] = (uint8_t)(cp[j] - 0x0E00);
			int l = lower_bound(key, m, w);
			if (l < m || memcmp(w, key, (size_t)m)) break;    /* no word starts like this */
			if (l == m && cluster_edge(cp, n, j + 1)) {     /* a whole word ends here */
				unsigned c = cost[i] + 1u;
				if (c < cost[j + 1]) { cost[j + 1] = (uint16_t)c; from[j + 1] = (int16_t)i; }
			}
		}
		int j = i + 1;                                    /* or one cluster that is no word */
		while (j < n && !cluster_edge(cp, n, j)) j++;
		unsigned c = cost[i] + 100u;
		if (c < cost[j]) { cost[j] = (uint16_t)(c > 0xFFFE ? 0xFFFE : c); from[j] = (int16_t)i; }
	}
	memset(brk, 0, (size_t)n);
	for (int j = n; j > 0; j = from[j]) brk[j < n ? j : 0] |= j < n;
	/* keep runs of unknown clusters together (a name, a word not in the list) */
	for (int j = n; j > 0;) {
		int i = from[j];
		if (cost[j] - cost[i] >= 100 && i > 0 && cost[i] - cost[from[i]] >= 100) brk[i] = 0;
		j = i;
	}
}

void zl_ui_use_thai_words(void) { zl_ui_thai_seg_fn = segment; }
