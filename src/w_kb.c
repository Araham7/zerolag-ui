/* w_kb.c: how some keyboards put letters together: Korean, Japanese kana, Vietnamese, Amharic.
 * Each function: key NULL = the language starts; true = it has done the key.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_int.h"

static void utf8(uint32_t c, char *o)
{
	int n = 0;
	if (c < 0x80) o[n++] = (char)c;
	else if (c < 0x800) { o[n++] = (char)(0xC0 | c >> 6); o[n++] = (char)(0x80 | (c & 63)); }
	else { o[n++] = (char)(0xE0 | c >> 12); o[n++] = (char)(0x80 | (c >> 6 & 63)); o[n++] = (char)(0x80 | (c & 63)); }
	o[n] = 0;
}
static uint32_t cp(const char *k) { return zl_ui_utf8_next(&k); }
/* a, then b (0 = none) in the place of the last n characters; the last of them is still being made */
static bool out(zl_ui_obj *kb, zl_ui_obj *ta, int n, uint32_t a, uint32_t b)
{
	char t[8];
	utf8(a, t);
	if (b) utf8(b, t + strlen(t));
	zl_ui_ta_swap(ta, n, t);
	*zl_ui_kb_comp(kb) = b ? b : a;
	return true;
}
static int at(const uint16_t *l, int n, uint32_t c) { for (int i = 0; i < n; i++) if (l[i] == c) return i; return -1; }
#define AT(l, c) at(l, (int)(sizeof l / sizeof *l), c)

/* ---- Korean: consonant, vowel, consonant make one character: 0xAC00 + (L * 21 + V) * 28 + T */
static const uint16_t LEAD[19] = { 0x3131, 0x3132, 0x3134, 0x3137, 0x3138, 0x3139, 0x3141, 0x3142, 0x3143, 0x3145, 0x3146, 0x3147, 0x3148, 0x3149, 0x314A, 0x314B, 0x314C, 0x314D, 0x314E };
static const uint16_t TAIL[28] = { 0, 0x3131, 0x3132, 0x3133, 0x3134, 0x3135, 0x3136, 0x3137, 0x3139, 0x313A, 0x313B, 0x313C, 0x313D, 0x313E, 0x313F, 0x3140, 0x3141, 0x3142, 0x3144, 0x3145, 0x3146, 0x3147, 0x3148, 0x314A, 0x314B, 0x314C, 0x314D, 0x314E };
static const uint16_t PAIRS[][3] = {    /* two letters that become one */
	{ 0x3157, 0x314F, 0x3158 }, { 0x3157, 0x3150, 0x3159 }, { 0x3157, 0x3163, 0x315A }, { 0x315C, 0x3153, 0x315D }, { 0x315C, 0x3154, 0x315E }, { 0x315C, 0x3163, 0x315F }, { 0x3161, 0x3163, 0x3162 },
	{ 0x3131, 0x3145, 0x3133 }, { 0x3134, 0x3148, 0x3135 }, { 0x3134, 0x314E, 0x3136 }, { 0x3139, 0x3131, 0x313A }, { 0x3139, 0x3141, 0x313B }, { 0x3139, 0x3142, 0x313C }, { 0x3139, 0x3145, 0x313D }, { 0x3139, 0x314C, 0x313E }, { 0x3139, 0x314D, 0x313F }, { 0x3139, 0x314E, 0x3140 }, { 0x3142, 0x3145, 0x3144 } };
static uint32_t two(uint32_t a, uint32_t b) { for (unsigned i = 0; i < sizeof PAIRS / sizeof *PAIRS; i++) if (PAIRS[i][0] == a && PAIRS[i][1] == b) return PAIRS[i][2]; return 0; }
static const uint16_t *parts(uint32_t c) { for (unsigned i = 0; i < sizeof PAIRS / sizeof *PAIRS; i++) if (PAIRS[i][2] == c) return PAIRS[i]; return NULL; }
static bool vowel(uint32_t c) { return c >= 0x314F && c <= 0x3163; }
static uint32_t syl(int l, int v, int t) { return (uint32_t)(0xAC00 + (l * 21 + v) * 28 + t); }

bool zl_ui_kb_hangul(zl_ui_obj *kb, zl_ui_obj *ta, const char *key)
{
	if (!key) return true;
	uint32_t k = cp(key), last = *zl_ui_kb_comp(kb), x;
	if (!last || zl_ui_ta_last(ta) != last) last = 0;
	bool full = last >= 0xAC00 && last <= 0xD7A3;
	int s = full ? (int)(last - 0xAC00) : 0, l = s / 588, v = s / 28 % 21, t = s % 28;
	const uint16_t *p;
	if (!strcmp(key, ZL_UI_SYM_BACKSPACE)) {
		if (!last) return false;
		if (full && t) { p = parts(TAIL[t]); return out(kb, ta, 1, syl(l, v, p ? AT(TAIL, p[0]) : 0), 0); }
		if (full) { p = parts(0x314F + (uint32_t)v); return out(kb, ta, 1, p ? syl(l, p[0] - 0x314F, 0) : LEAD[l], 0); }
		return false;
	}
	if (k < 0x3131 || k > 0x3163) return false;
	if (vowel(k)) {
		if (full && !t && (x = two(0x314F + (uint32_t)v, k))) return out(kb, ta, 1, syl(l, (int)(x - 0x314F), 0), 0);
		if (full && t) {                               /* its last consonant starts the next one */
			p = parts(TAIL[t]);
			uint32_t c = p ? p[1] : TAIL[t];
			return out(kb, ta, 1, syl(l, v, p ? AT(TAIL, p[0]) : 0), syl(AT(LEAD, c), (int)(k - 0x314F), 0));
		}
		if (!full && last && !vowel(last) && AT(LEAD, last) >= 0) return out(kb, ta, 1, syl(AT(LEAD, last), (int)(k - 0x314F), 0), 0);
		if (!full && last && (x = two(last, k))) return out(kb, ta, 1, x, 0);
	} else if (full) {
		if (!t && AT(TAIL, k) > 0) return out(kb, ta, 1, syl(l, v, AT(TAIL, k)), 0);
		if (t && (x = two(TAIL[t], k))) return out(kb, ta, 1, syl(l, v, AT(TAIL, x)), 0);
	}
	return out(kb, ta, 0, k, 0);
}

/* ---- Japanese kana: the key with the two dots goes through the forms of the letter before */
uint32_t zl_ui_kb_kana_next(uint32_t c)
{
	static const uint16_t RING[][4] = {
		{ 0x3042, 0x3041 }, { 0x3044, 0x3043 }, { 0x3046, 0x3045, 0x3094 }, { 0x3048, 0x3047 }, { 0x304A, 0x3049 }, { 0x3064, 0x3063, 0x3065 }, { 0x3084, 0x3083 }, { 0x3086, 0x3085 }, { 0x3088, 0x3087 }, { 0x308F, 0x308E },
		{ 0x306F, 0x3070, 0x3071 }, { 0x3072, 0x3073, 0x3074 }, { 0x3075, 0x3076, 0x3077 }, { 0x3078, 0x3079, 0x307A }, { 0x307B, 0x307C, 0x307D },
		{ 0x304B, 0x304C }, { 0x304D, 0x304E }, { 0x304F, 0x3050 }, { 0x3051, 0x3052 }, { 0x3053, 0x3054 }, { 0x3055, 0x3056 }, { 0x3057, 0x3058 }, { 0x3059, 0x305A }, { 0x305B, 0x305C }, { 0x305D, 0x305E },
		{ 0x305F, 0x3060 }, { 0x3061, 0x3062 }, { 0x3066, 0x3067 }, { 0x3068, 0x3069 } };
	uint32_t up = c >= 0x30A1 && c <= 0x30F4 ? 0x60 : 0;
	for (unsigned i = 0; i < sizeof RING / sizeof *RING; i++)
		for (int j = 0; j < 4 && RING[i][j]; j++)
			if (RING[i][j] == c - up) return (j < 3 && RING[i][j + 1] ? RING[i][j + 1] : RING[i][0]) + up;
	return c;
}
bool zl_ui_kb_kana(zl_ui_obj *kb, zl_ui_obj *ta, const char *key)
{
	if (!key || cp(key) != 0x309B) return false;
	uint32_t c = zl_ui_ta_last(ta), n = zl_ui_kb_kana_next(c);
	return n == c ? true : out(kb, ta, 1, n, 0);
}

/* ---- Vietnamese: the tone keys change the vowel before; the same tone again takes it away */
bool zl_ui_kb_viet(zl_ui_obj *kb, zl_ui_obj *ta, const char *key)
{
	/* without, acute, grave, hook, tilde, dot; big letters are one less (Unicode has them in pairs) */
	static const uint16_t V[12][6] = {
		{ 'a', 0xE1, 0xE0, 0x1EA3, 0xE3, 0x1EA1 }, { 0x103, 0x1EAF, 0x1EB1, 0x1EB3, 0x1EB5, 0x1EB7 }, { 0xE2, 0x1EA5, 0x1EA7, 0x1EA9, 0x1EAB, 0x1EAD },
		{ 'e', 0xE9, 0xE8, 0x1EBB, 0x1EBD, 0x1EB9 }, { 0xEA, 0x1EBF, 0x1EC1, 0x1EC3, 0x1EC5, 0x1EC7 }, { 'i', 0xED, 0xEC, 0x1EC9, 0x129, 0x1ECB },
		{ 'o', 0xF3, 0xF2, 0x1ECF, 0xF5, 0x1ECD }, { 0xF4, 0x1ED1, 0x1ED3, 0x1ED5, 0x1ED7, 0x1ED9 }, { 0x1A1, 0x1EDB, 0x1EDD, 0x1EDF, 0x1EE1, 0x1EE3 },
		{ 'u', 0xFA, 0xF9, 0x1EE7, 0x169, 0x1EE5 }, { 0x1B0, 0x1EE9, 0x1EEB, 0x1EED, 0x1EEF, 0x1EF1 }, { 'y', 0xFD, 0x1EF3, 0x1EF7, 0x1EF9, 0x1EF5 } };
	static const char *const TONE[] = { "\xC2\xB4", "`", "?", "~", "." };
	if (!key) return false;
	int t = 0;
	for (int i = 0; i < 5; i++) if (!strcmp(key, TONE[i])) t = i + 1;
	if (!t) return false;
	uint32_t c = zl_ui_ta_last(ta);
	for (int i = 0; i < 12; i++) for (int j = 0; j < 6; j++) {
		uint32_t lo = V[i][j], hi = lo < 0x100 ? lo - 32 : lo - 1;
		if (c != lo && c != hi) continue;
		uint32_t n = V[i][j == t ? 0 : t];
		if (c != lo) n = n < 0x100 ? n - 32 : n - 1;
		return out(kb, ta, 1, n, 0);
	}
	return t == 1;                                         /* the others are signs too */
}

/* ---- Amharic: a vowel key gives the letter before its form; the forms stand in a row in Unicode */
bool zl_ui_kb_ethi(zl_ui_obj *kb, zl_ui_obj *ta, const char *key)
{
	uint32_t k = key ? cp(key) : 0, c;
	if (k < 0x12A1 || k > 0x12A6 || !*zl_ui_kb_comp(kb)) {
		if (k >= 0x1200 && k < 0x1360 && !(k & 7)) return out(kb, ta, 0, k, 0);
		return false;
	}
	c = zl_ui_ta_last(ta);
	if (c != *zl_ui_kb_comp(kb)) return false;
	return out(kb, ta, 1, (c & ~7u) + (k - 0x12A0), 0);
}
