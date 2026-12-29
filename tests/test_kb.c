/* test_kb.c: the keyboards of all languages: every letter has a picture in its font, letters join
 * (Korean, kana, Vietnamese, Amharic), Pinyin gives words, the keys do what they show.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"
#include "zl_ui_int.h"

#define L(x) &zl_ui_kb_##x
static const zl_ui_kb_lang *const ALL[] = { L(en), L(es), L(pt), L(fr), L(de), L(it), L(nl), L(tr), L(az), L(pl), L(cs), L(sk), L(hu), L(ro), L(hr), L(sl), L(sq), L(sv), L(fi), L(no), L(da), L(is), L(et), L(lv), L(lt), L(id), L(ms), L(sw), L(fil), L(ha), L(yo), L(vi),
	L(ru), L(uk), L(be), L(bg), L(sr), L(mk), L(kk), L(ky), L(tg), L(mn), L(el), L(hy), L(ka), L(hi), L(mr), L(ne), L(sa), L(bn), L(as), L(pa), L(gu), L(or), L(ta), L(te), L(kn), L(ml), L(ur), L(ar), L(fa), L(ps), L(sd), L(ku), L(he), L(th), L(am), L(ko), L(ja), L(zh), L(lo), L(km), L(my), L(si), L(bo), L(dz), L(ja_kanji) };
#define N ((int)(sizeof ALL / sizeof *ALL))
static const zl_ui_font *const FONTS[] = { &zl_ui_font_16, &zl_ui_font_latn_16, &zl_ui_font_deva_16, &zl_ui_font_beng_16, &zl_ui_font_guru_16, &zl_ui_font_gujr_16, &zl_ui_font_orya_16, &zl_ui_font_taml_16, &zl_ui_font_telu_16, &zl_ui_font_knda_16, &zl_ui_font_mlym_16,
	&zl_ui_font_arab_16, &zl_ui_font_hebr_16, &zl_ui_font_thai_16, &zl_ui_font_ethi_16, &zl_ui_font_sinh_16, &zl_ui_font_mymr_16, &zl_ui_font_khmr_16, &zl_ui_font_lao_16, &zl_ui_font_tibt_16, &zl_ui_font_kore_16, &zl_ui_font_jpan_16, &zl_ui_font_hans_16 };

static bool has(uint32_t c) { for (unsigned f = 0; f < sizeof FONTS / sizeof *FONTS; f++) for (int i = 0; i < FONTS[f]->count; i++) if (FONTS[f]->cp[i] == c) return true; return c == 0x200D; }
static void letters(const char *id, const char *s) { while (s && *s) { uint32_t c = zl_ui_utf8_next(&s); if (c > 32) CHECK(has(c), "%s: no picture for U+%04X", id, (unsigned)c); } }

static zl_ui_obj *kb, *ta;
static int key_n(void) { int n = 0; while (*zl_ui_buttons_text(kb, n)) n++; return n; }
/* taps the key that shows this; the row on top only when no other has it */
static bool press(const char *t)
{
	int n = key_n(), top = ALL[zl_ui_keyboard_get_lang(kb)] == &zl_ui_kb_zh ? 9 : ALL[zl_ui_keyboard_get_lang(kb)] == &zl_ui_kb_ja_kanji ? 8 : 0;
	for (int j = 0, i; j < n; j++) if (i = (j + top) % n, !strcmp(zl_ui_buttons_text(kb, i), t)) { zl_ui_send(kb, ZL_UI_EV_VALUE_CHANGED, i); return true; }
	return false;
}
static void type(const char *keys)              /* keys with a space between; "_" = space bar */
{
	char b[200]; snprintf(b, sizeof b, "%s", keys);
	for (char *k = strtok(b, " "); k; k = strtok(NULL, " ")) {
		const char *t = !strcmp(k, "_") ? " " : !strcmp(k, "DEL") ? ZL_UI_SYM_BACKSPACE : !strcmp(k, "UP") ? ZL_UI_SYM_SHIFT : !strcmp(k, "ENTER") ? ZL_UI_SYM_ENTER : k;
		CHECK(press(t), "there is a key %s", k);
	}
}
static void lang(const char *id) { for (int i = 0; i < N; i++) if (!strcmp(ALL[i]->id, id)) zl_ui_keyboard_set_lang(kb, i); zl_ui_textarea_set_text(ta, ""); zl_ui_textarea_set_cursor(ta, 0); }
static void expect(const char *id, const char *keys, const char *want) { lang(id); type(keys); CHECK(!strcmp(zl_ui_textarea_get_text(ta), want), "%s: %s gives \"%s\", not \"%s\"", id, keys, zl_ui_textarea_get_text(ta), want); }

int main(int argc, char **argv)
{
	zl_ui_sim sim;
	zl_ui_sim_open(&sim, 480, 320, ZL_UI_FMT_XRGB8888, 40, pool, sizeof pool);
	for (int i = 0; i < N; i++) {
		letters(ALL[i]->id, ALL[i]->low); letters(ALL[i]->id, ALL[i]->up); letters(ALL[i]->id, ALL[i]->digits); letters(ALL[i]->id, ALL[i]->punct); letters(ALL[i]->id, ALL[i]->key);
		for (int u = 0; u < 2; u++) for (const char *s = u ? ALL[i]->up : ALL[i]->low; s && *s; s++) { int n = 1; for (; *s && *s != '\n'; s++) n += *s == ' '; CHECK(n <= 14, "%s: %d keys in a row", ALL[i]->id, n); if (!*s) break; }
	}
	for (unsigned f = 1; f < sizeof FONTS / sizeof *FONTS; f++) zl_ui_font_add(FONTS[f]);
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_NONE, 0, 0, false); zl_ui_set_pad(s, 0, 0);
	ta = zl_ui_textarea_create(s, "", true); zl_ui_set_size(ta, 480, 48);
	zl_ui_set_cb(ta, on_ev, NULL);
	kb = zl_ui_keyboard_create(s, ta); zl_ui_set_pos(kb, 0, 60); zl_ui_set_size(kb, 480, 260);
	zl_ui_keyboard_set_langs(kb, ALL, N);

	expect("en", "h UP I _ a DEL 1# 7 EN x", "hI 7x");
	expect("hi", "न म स ् त े", "नमस्ते"); expect("hi", "UP आ प", "आप"); lang("hi"); type("1#"); type("१२३ ४ 123 4 हि ।"); CHECK(!strcmp(zl_ui_textarea_get_text(ta), "४4।"), "digits %s", zl_ui_textarea_get_text(ta));
	expect("bn", "ব া ং ল া", "বাংলা"); expect("ur", "ا ر د و ۔", "اردو۔"); expect("ta", "த ம ி ழ ்", "தமிழ்"); expect("ar", "UP لا م", "لام"); expect("el", "γ ε ι ά", "γειά"); expect("tr", "ı UP İ", "ıİ");
	expect("ko", "ㅎ ㅏ ㄴ ㄱ ㅡ ㄹ", "한글"); expect("ko", "ㅇ ㅏ ㄴ ㄴ ㅕ ㅇ _ ㄱ ㅏ ㅂ ㅅ ㅣ", "안녕 갑시"); expect("ko", "ㄷ ㅏ ㄹ ㄱ DEL", "달"); expect("ko", "ㄷ ㅏ ㄹ ㄱ ㅣ", "달기"); expect("ko", "ㅇ ㅗ ㅏ DEL DEL", "ㅇ"); expect("ko", "UP ㄲ ㅏ ㅎ DEL DEL DEL", "");
	expect("ja", "か ゛ は ゛ ゛ つ ゛ や ゛", "がぱっゃ"); expect("ja", "UP カ タ カ ゛", "カタガ");
	expect("vi", "a ? ~ .", "ạ"); expect("vi", "v i ê . t", "việt"); expect("vi", "a ´ ´ UP Ơ ` .", "aỢ"); expect("am", "ሰ ኣ ለ ኣ መ እ", "ሳላም");
	expect("zh", "n i h a o _", "你好"); expect("zh", "z h o n g g u o 中国", "中国"); expect("zh", "w o _ ， h i ENTER", "我，hi"); expect("zh", "n i DEL DEL a DEL", "");
	expect("zh", "n i ▶ 溺", "溺"); lang("zh"); type("n i z a i _ _"); CHECK(!strcmp(zl_ui_textarea_get_text(ta), "你在"), "one after another: %s", zl_ui_textarea_get_text(ta));
	expect("he", "ש ל ו ם", "שלום"); lang("ur"); type("س ل ا م"); zl_ui_sim_wait(20); zl_ui_sim_tap(470, 24); CHECK(zl_ui_ta_last(ta) == 0, "the start of Urdu text is at the right"); zl_ui_sim_wait(600); zl_ui_sim_tap(5, 24); CHECK(zl_ui_ta_last(ta) == 0x645, "its end at the left");
	expect("ja_kanji", "お ん と ゛ _", "温度"); expect("ja_kanji", "わ た し _ は _ に ほ ん こ ゛ _", "私は日本語"); expect("ja_kanji", "か ん し ゛ か _ か ENTER", "漢字かか"); expect("ja_kanji", "て い し 停止 。", "停止。");
	expect("ja_kanji", "て れ ひ ゛ テレビ", "テレビ"); expect("ja_kanji", "き か い DEL DEL DEL DEL あ ENTER", "あ"); expect("ja_kanji", "せ つ ゛ DEL て い UP ア", "せていア"); expect("ja_kanji", "か ゛ つ ゛ こ う _", "学校");
	expect("si", "ශ ් ර ී", "ශ්රී"); expect("km", "ខ ្ ម UP ែ រ", "ខ្មែរ"); expect("my", "မ ြ န ် မ ာ", "မြန်မာ"); expect("lo", "ລ າ ວ", "ລາວ"); expect("bo", "བ ོ ད ་", "བོད་"); lang("my"); type("1#"); type("၁၂၃ ၄ ENTER");
	/* the key that goes to the next language, and how it looks */
	zl_ui_keyboard_set_lang(kb, 0); type("ES"); CHECK(zl_ui_keyboard_get_lang(kb) == 1, "next language");
	for (int i = 0; i < N; i++) {
		zl_ui_keyboard_set_lang(kb, i); zl_ui_textarea_set_text(ta, ALL[i]->name); zl_ui_sim_wait(20);
		if (!strcmp(ALL[i]->id, "zh")) type("n i");
		if (!strcmp(ALL[i]->id, "ja_kanji")) type("か ん し ゛");
		if (argc > 1) for (int u = 0; u < 2; u++) { char f[200]; zl_ui_keyboard_set_mode(kb, u ? ZL_UI_KB_UPPER : ZL_UI_KB_LOWER); zl_ui_sim_wait(20); snprintf(f, sizeof f, "%s/kb-%02d-%s%s.png", argv[1], i, ALL[i]->id, u ? "-up" : ""); zl_ui_sim_png(&sim, f); }
	}
	CHECK(same_as_full(&sim), "redraw");
	/* one language: no key for others; the old keyboard is as it was */
	zl_ui_keyboard_set_langs(kb, ALL + 45, 1); CHECK(!press("EN"), "no language key"); int n1 = key_n(); zl_ui_keyboard_set_langs(kb, ALL + 45, 2); CHECK(key_n() == n1 + 1, "one key more");
	zl_ui_keyboard_set_langs(kb, NULL, 0); CHECK(press("1#") && press("abc"), "plain keyboard");
	ready = 0; type("ENTER"); CHECK(ready == 1, "Enter is READY");
	zl_ui_obj_del(kb);
	printf("test_kb: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
