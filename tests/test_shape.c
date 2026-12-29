/* test_shape.c: zerolag-ui's own text shaper and bidi, against golden results.
 * The golden lines were made with tools/shape-dump and are the same as HarfBuzz
 * gives on the same fonts (checked with tools/shape-check.py). */
#include "zl_ui_int.h"
#include "fonts/font_gulzar.h"
#include "fonts/font_ramabhadra.h"
#include "fonts/font_rozhaone.h"
#include "fonts/font_tirobangla.h"
#include "fonts/font_tirokannada.h"
#include <stdio.h>
#include <string.h>

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static const struct { const char *sc, *text, *want; } gold[] = {
	{ "deva", "क्षत्रिय", "2153 247:0:0:0 675:729:0:18 337:994:0:9 47:1560:0:21" },
	{ "deva", "राष्ट्र", "1282 48:0:0:0 62:419:0:3 632:684:0:6" },
	{ "deva", "प्रधानमंत्री", "3488 342:0:0:0 39:582:0:9 62:1211:0:12 40:1477:0:15 46:2045:0:18 2:2657:0:21 337:2657:0:24 64:3223:0:33" },
	{ "deva", "सर्वश्रेष्ठ", "2589 56:0:0:0 53:692:0:9 249:1262:0:3 352:1262:0:12 71:1986:0:21 633:1986:0:24" },
	{ "deva", "ज़िंदगी", "2399 691:0:0:6 91:265:0:0 720:1025:0:9 38:1025:0:12 23:1558:0:15 64:2134:0:18" },
	{ "deva", "हिन्दी", "1923 675:0:0:3 57:265:0:0 270:809:0:6 38:1125:0:12 721:1658:0:15" },
	{ "beng", "ক্ষমা", "1850 128:0:0:0 40:941:0:9 50:1578:0:12" },
	{ "beng", "রবীন্দ্রনাথ", "3962 42:0:0:0 38:610:0:3 52:1221:0:6 371:1493:0:9 35:2410:0:24 50:3029:0:27 32:3301:0:30" },
	{ "beng", "বিশ্ববিদ্যালয়", "5004 51:0:0:3 38:272:0:0 272:883:0:6 51:1581:0:18 38:1853:0:15 33:2464:0:21 201:3081:0:24 50:3342:0:30 43:3615:0:33 66:4363:0:36" },
	{ "arab", "پاکستان", "2942 370:2591:0:0 345:2332:0:2 601:1907:0:4 507:1228:0:6 380:859:0:8 345:600:0:10 67:0:0:12" },
	{ "beng", "ভালোবাসি", "4239 39:0:0:0 50:738:0:3 57:1011:0:9 43:1365:0:6 50:2114:0:9 38:2386:0:12 50:2996:0:15 51:3269:0:21 46:3541:0:18" },
	{ "mymr", "မင်္ဂလာပါ", "3961 25:0:0:0 2:692:0:12 241:1372:0:3 28:1376:0:15 44:2529:0:18 21:2995:0:21 43:3687:0:24" },
	{ "mymr", "ကျေးဇူးတင်ပါတယ်", "8542 49:0:0:6 0:633:0:0 59:1784:0:3 56:2047:0:9 7:2401:0:12 48:3083:0:15 56:3102:0:18 16:3456:0:21 4:4607:0:24 58:5265:0:27 21:5273:0:30 43:5965:0:33 16:6238:0:36 26:7389:0:39 58:8533:0:42" },
	{ "mymr", "ကျွန်တော်", "4248 0:0:0:0 416:1151:0:3 20:1414:0:9 58:2042:0:12 49:1998:0:18 16:2631:0:15 44:3782:0:21 58:4211:0:24" },
	{ "khmr", "ខ្មែរ", "1240 66:0:0:9 1:295:0:0 214:968:-27:3 26:945:0:12" },
	{ "khmr", "ព្រះរាជាណាចក្រ", "6054 218:0:0:3 22:294:0:0 71:944:0:9 290:1339:0:12 248:1969:0:18 264:2914:0:24 5:4479:0:30 218:5109:0:36 0:5403:0:33" },
	{ "khmr", "ស្ត្រី", "1244 218:0:0:9 31:294:0:0 202:1258:-27:3 56:1211:-30:15" },
	{ "lao", "ນ້ຳ", "961 21:0:0:0 116:287:0:6 44:629:0:6" },
	{ "lao", "ເຄື່ອງຈັກ", "3138 56:0:0:0 2:288:0:3 49:321:0:6 102:634:0:9 39:916:0:12 4:1551:0:15 5:1929:0:18 43:2095:0:21 0:2509:0:24" },
	{ "sinh", "ශ්‍රී", "937 56:0:0:0 139:51:0:3 118:171:0:12" },
	{ "sinh", "ධර්‍මය", "2686 43:0:0:0 50:904:0:12 133:1068:231:3 52:1788:0:15" },
	{ "sinh", "ක්‍ෂේත්‍රය", "3963 71:0:0:12 95:646:0:0 62:1795:0:12 40:2104:0:15 136:2257:0:18 52:3065:0:27" },
	{ "tibt", "བཀྲ་ཤིས་བདེ་ལེགས།", "6870 45:0:0:0 201:656:0:3 4:1377:0:9 57:1521:0:12 63:1539:0:15 59:2168:0:18 4:2859:0:21 45:3074:0:24 41:3730:0:27 65:3728:0:30 4:4323:0:33 56:4508:0:36 65:4617:0:39 29:5231:0:42 59:5951:0:45 6:6643:0:48" },
	{ "tibt", "ཧཱུྃ།", "803 624:0:0:0 73:52:0:9 6:575:0:12" },
	{ "tibt", "སྒྲིག་འཛུགས", "4278 567:0:0:0 63:62:0:9 29:691:0:12 4:1412:0:15 53:1596:0:18 423:2242:0:21 29:2866:0:27 59:3587:0:30" },
	{ "arab", "بِسْمِ", "1501 367:1220:0:0 77:1284:-239:2 507:541:0:4 79:840:17:6 679:0:0:8 77:268:-96:10" },
	{ "arab", "الرَّحْمٰنِ", "2548 36:2304:0:0 654:2087:0:2 489:1673:0:4 932:1811:98:8 444:1022:0:10 79:1261:130:12 680:599:0:14 109:802:126:16 682:0:0:18 77:195:-330:20" },
	{ "nast", "پاکستان", "3503 384:3201:0:0 938:3201:0:0 215:3295:-212:0 361:2895:0:2 802:2509:462:4 938:2509:0:4 686:1780:186:6 464:1439:0:8 211:1678:-529:8 331:1102:0:10 334:0:0:12 217:508:-1:12" },
	{ "nast", "شکریہ", "2213 469:1436:436:0 938:1436:0:0 212:1859:-9:0 796:1190:481:2 432:673:0:4 419:294:-44:6 939:294:0:6 214:488:-241:6 379:0:0:8" },
	{ "nast", "بِسْمِ", "1731 411:1412:1030:0 938:1412:0:0 213:1464:773:0 69:1464:499:2 589:561:733:4 71:1165:312:6 382:0:0:8 69:388:-291:10" },
	{ "rozha", "राष्ट्र", "2503 12:0:0:0 17:764:0:3 39:1378:0:6" },
	{ "rozha", "श्रेष्ठ", "2390 35:0:0:0 20:1249:0:9 37:1249:0:12" },
	{ "ramabhadra", "నమస్కారం,", "6574 4:0:0:0 5:1034:0:3 19:2509:0:6 20:4100:0:12 7:4737:0:18 0:5659:0:21" },
	{ "ramabhadra", "ధన్యవాదాలు", "7280 3:0:0:0 4:1015:0:3 21:2049:0:9 18:2608:0:12 17:4206:0:18 22:5795:0:24" },
	{ "tirobangla", "বাংলা,", "3752 4:0:0:0 12:959:0:3 0:1398:0:6 8:2093:0:9 21:3319:0:12" },
	{ "tirobangla", "সোনার", "4654 22:0:0:3 10:710:0:0 12:1792:0:3 3:2231:0:6 12:3256:0:9 7:3695:0:12" },
	{ "tirokannada", "ನಮಸ್ಕಾರ,", "6709 2:0:0:0 3:1249:0:3 11:3285:0:6 12:5383:0:9 4:5562:0:18" },
	{ "tirokannada", "ಕನ್ನಡ", "3976 0:0:0:0 2:1127:0:3 13:2376:0:6 1:2493:0:12" },
	{ "a-gulzar", "زندہ", "2276 5:1548:0:0 39:1871:914:0 17:1222:242:2 39:1150:690:2 19:502:0:4 12:0:0:6" },
	{ "a-gulzar", "شکریہ", "2822 28:1865:767:0 42:2081:1358:0 24:1443:776:2 26:729:0:4 32:534:242:6 38:301:-564:6 20:0:0:8" },
};

static const zl_ui_font *font_of(const char *sc)
{
	if (!strcmp(sc, "deva")) return &zl_ui_font_deva_16;
	if (!strcmp(sc, "beng")) return &zl_ui_font_beng_16;
	if (!strcmp(sc, "mymr")) return &zl_ui_font_mymr_16;
	if (!strcmp(sc, "khmr")) return &zl_ui_font_khmr_16;
	if (!strcmp(sc, "lao")) return &zl_ui_font_lao_16;
	if (!strcmp(sc, "sinh")) return &zl_ui_font_sinh_16;
	if (!strcmp(sc, "tibt")) return &zl_ui_font_tibt_16;
	if (!strcmp(sc, "nast")) return &zl_ui_font_nast_20;      /* Urdu Nastaliq: cursive attachment */
	/* fonts from Google Fonts (tools/google-font.py), each needs another kind of rule */
	if (!strcmp(sc, "rozha")) return &zl_ui_font_rozhaone_deva_32;      /* first generation Hindi rules */
	if (!strcmp(sc, "ramabhadra")) return &zl_ui_font_ramabhadra_telu_28;     /* the same, Telugu */
	if (!strcmp(sc, "tirobangla")) return &zl_ui_font_tirobangla_beng_28;     /* word end forms (rclt) */
	if (!strcmp(sc, "tirokannada")) return &zl_ui_font_tirokannada_knda_28;   /* below forms in context rules */
	if (!strcmp(sc, "a-gulzar")) return &zl_ui_font_gulzar_arab_28;           /* reverse chaining */
	return &zl_ui_font_arab_16;
}

static zl_ui_pg out[300];

int main(void)
{
	char got[4096];
	for (unsigned i = 0; i < sizeof gold / sizeof gold[0]; i++) {
		const zl_ui_font *f = font_of(gold[i].sc);
		zl_ui_font_clear();
		zl_ui_font_add(f);
		int32_t w; bool rtl;
		int n = zl_ui_layout_fn(gold[i].text, (int)strlen(gold[i].text), f, out, 300, &w, &rtl);
		int p = snprintf(got, sizeof got, "%d", (int)w);
		for (int k = 0; k < n && p < (int)sizeof got - 32; k++)
			p += snprintf(got + p, sizeof got - p, " %d:%d:%d:%d", out[k].f == f ? out[k].g : -1, (int)out[k].x, (int)out[k].y, out[k].cl);
		CHECK(!strcmp(got, gold[i].want), "%s %s\n  got  %s\n  want %s", gold[i].sc, gold[i].text, got, gold[i].want);
		CHECK(rtl == (gold[i].sc[0] == 'a' || gold[i].sc[0] == 'n'), "%s: rtl flag %d", gold[i].text, rtl);
	}

	/* mixed Urdu + English in one line: Unicode bidi gives this visual order (byte offsets) */
	zl_ui_font_clear();
	zl_ui_font_add_world();
	const char *mix = "کتابیں (English words بھی) ساتھ";
	static const int vis[] = { 36, 38, 40, 42, 35, 34, 28, 30, 32, 27, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 13, 12, 0, 2, 4, 6, 8, 10 };
	int32_t w; bool rtl;
	int n = zl_ui_layout_fn(mix, (int)strlen(mix), &zl_ui_font_16, out, 300, &w, &rtl);
	int u = 0, ok = rtl;
	for (int k = 0; k < n; k++) {
		if (k && out[k].cl == out[k - 1].cl) continue;
		if (u >= (int)(sizeof vis / sizeof vis[0]) || out[k].cl != vis[u]) ok = 0;
		u++;
	}
	CHECK(ok && u == (int)(sizeof vis / sizeof vis[0]), "bidi order of mixed Urdu/English line (%d clusters)", u);

	/* the font for a character is found by itself, close to the widget font's size */
	int idx;
	CHECK(zl_ui_font_for(&zl_ui_font_16, 0x0915, &idx) == &zl_ui_font_deva_16, "Hindi KA -> deva 16");
	CHECK(zl_ui_font_for(&zl_ui_font_28, 0x0995, &idx) == &zl_ui_font_beng_28, "Bangla KA -> beng 28");
	CHECK(zl_ui_font_for(&zl_ui_font_16, 'A', &idx) == &zl_ui_font_16, "Latin A stays in the widget font");
	CHECK(zl_ui_font_for(&zl_ui_font_16, 0x0416, &idx) == &zl_ui_font_latn_16, "Cyrillic ZHE -> latn 16");

	/* sizes: a 16 px widget takes the 16 px script font, not a smaller one */
	CHECK(zl_ui_font_for(&zl_ui_font_16, 0x0627, &idx) == &zl_ui_font_arab_16, "Arabic ALEF -> arab 16");

	/* Chinese: a CJK font holds no rules, it is picked like any other */
	zl_ui_font_add(&zl_ui_font_hans_demo_16);
	CHECK(zl_ui_font_for(&zl_ui_font_16, 0x4F60, &idx) == &zl_ui_font_hans_demo_16, "Chinese NI -> hans 16");
	CHECK(zl_ui_font_for(&zl_ui_font_hans_16, 0x56FD, &idx) == &zl_ui_font_hans_16 && zl_ui_font_hans_16.count > 3755, "full Chinese font");
	CHECK(zl_ui_font_for(&zl_ui_font_kore_16, 0xD55C, &idx) == &zl_ui_font_kore_16 && zl_ui_font_kore_16.count >= 2350, "full Korean font");
	CHECK(zl_ui_font_for(&zl_ui_font_jpan_16, 0x3042, &idx) == &zl_ui_font_jpan_16 && zl_ui_font_jpan_16.count > 2965, "full Japanese font");

	/* Thai words: "sawasdee khrap" + "yin dee ton rap" are cut where the words end */
	zl_ui_use_thai_words();
	{
		const char *th = "สวัสดีครับยินดีต้อนรับ";
		uint32_t cp[64]; uint8_t brk[64]; int n = 0;
		for (const char *t = th; *t;) cp[n++] = zl_ui_utf8_next(&t);
		zl_ui_thai_seg_fn(cp, n, brk);
		char got[80]; int g = 0;
		for (int i = 0; i < n; i++) { if (brk[i]) got[g++] = '|'; got[g++] = 'x'; }
		got[g] = 0;
		/* สวัสดี (6) | ครับ (4) | ยินดี (5) | ต้อนรับ (7) */
		CHECK(!strcmp(got, "xxxxxx|xxxx|xxxxx|xxxxxxx"), "Thai words %s", got);
	}

	/* with no fonts added, plain text takes the old fast path */
	zl_ui_font_clear();
	CHECK(zl_ui_layout_fn == NULL, "no shaper without added fonts");

	printf("test_shape: %d checks, %d failed\n", checks, fails);
	return fails != 0;
}
