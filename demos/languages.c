/* languages: zerolag-ui text in many languages (Hindi, Bangla, Urdu and more), saved as PNG. */
#include "zl_ui_sim.h"
#include <stdio.h>

static uint8_t pool[512 * 1024];

static zl_ui_obj *page(const char *title)
{
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj_clean(s);
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, zl_ui_theme_get()->pad, zl_ui_theme_get()->gap);
	zl_ui_obj *t = zl_ui_label_create(s, title);
	zl_ui_set_font(t, zl_ui_theme_get()->title);
	return s;
}
static zl_ui_obj *row(zl_ui_obj *p)
{
	zl_ui_obj *r = zl_ui_obj_create(p);
	zl_ui_set_size(r, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_set_layout(r, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_START, ZL_UI_PLACE_CENTER, true);
	return r;
}
static zl_ui_obj *text(zl_ui_obj *p, const char *s, const zl_ui_font *f)
{
	zl_ui_obj *l = zl_ui_label_create(p, s);
	if (f) zl_ui_set_font(l, f);
	return l;
}

static void hindi(void)
{
	zl_ui_obj *s = page("हिन्दी (Hindi)");
	text(s, "नमस्ते! ज़ीरोलैग यूआई में आपका स्वागत है।", &zl_ui_font_20);
	text(s, "संयुक्ताक्षर: क्षत्रिय, ज्ञान, श्री, द्वार, स्थिति, राष्ट्र, प्रधानमंत्री, सर्वश्रेष्ठ, उद्देश्य, महत्त्वपूर्ण", NULL);
	text(s, "मात्राएँ: कि की कु कू कृ के कै को कौ कं कँ कः   नुक़्ता: क़लम ज़िंदगी फ़िल्म", NULL);
	text(s, "14px: हिन्दी भाषा बहुत सुंदर है", &zl_ui_font_14);
	text(s, "28px: भारत", &zl_ui_font_28);
	zl_ui_obj *r = row(s);
	zl_ui_button_create(r, "ठीक है");
	zl_ui_button_set_kind(zl_ui_button_create(r, "रद्द करें"), ZL_UI_BTN_OUTLINE);
	zl_ui_set_checked(zl_ui_checkbox_create(r, "याद रखें"), true);
	zl_ui_obj *l = zl_ui_list_create(s);
	zl_ui_set_size(l, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_list_add(l, ZL_UI_SYM_HOME, "मुख्य पृष्ठ", "घर");
	zl_ui_list_add(l, ZL_UI_SYM_SETTINGS, "सेटिंग्स", "भाषा: हिन्दी");
	zl_ui_list_add(l, ZL_UI_SYM_BOLT, "वाई-फ़ाई", "जुड़ा हुआ");
	zl_ui_dropdown_create(s, "हिन्दी\nবাংলা\nاردو\nEnglish", 0);
}

static void bangla(void)
{
	zl_ui_obj *s = page("বাংলা (Bangla)");
	text(s, "নমস্কার! জিরোল্যাগ ইউআই-তে আপনাকে স্বাগতম।", &zl_ui_font_20);
	text(s, "যুক্তাক্ষর: ক্ষমা, জ্ঞান, স্বাধীনতা, রবীন্দ্রনাথ, শ্রী, বিশ্ববিদ্যালয়, সন্ধ্যা, ব্যবসা", NULL);
	text(s, "কার: কি কী কু কূ কৃ কে কৈ কো কৌ কং কঁ কঃ   ৎ: উৎসব, মহৎ", NULL);
	text(s, "আমার সোনার বাংলা, আমি তোমায় ভালোবাসি।", &zl_ui_font_14);
	text(s, "২৮px: বাংলাদেশ", &zl_ui_font_28);
	zl_ui_obj *r = row(s);
	zl_ui_button_create(r, "ঠিক আছে");
	zl_ui_button_set_kind(zl_ui_button_create(r, "বাতিল"), ZL_UI_BTN_OUTLINE);
	zl_ui_set_checked(zl_ui_checkbox_create(r, "মনে রাখুন"), true);
	zl_ui_obj *l = zl_ui_list_create(s);
	zl_ui_set_size(l, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_list_add(l, ZL_UI_SYM_HOME, "প্রধান পাতা", "বাড়ি");
	zl_ui_list_add(l, ZL_UI_SYM_SETTINGS, "সেটিংস", "ভাষা: বাংলা");
}

static void urdu(void)
{
	zl_ui_obj *s = page("اردو (Urdu)");
	text(s, "السلام علیکم! زیرو لیگ یو آئی میں خوش آمدید۔", &zl_ui_font_20);
	text(s, "اردو دائیں سے بائیں لکھی جاتی ہے، اور حروف آپس میں جڑتے ہیں۔", NULL);
	text(s, "پاکستان، ہندوستان، لاہور، کراچی، محبت، شکریہ، زندگی", NULL);
	text(s, "سال 2026 میں 3 کتابیں (English words بھی) ساتھ ساتھ", NULL);
	text(s, "العربية: مرحبا، كيف حالك؟ بِسْمِ اللَّهِ", NULL);
	text(s, "اردو", &zl_ui_font_28);
	zl_ui_obj *r = row(s);
	zl_ui_button_create(r, "ٹھیک ہے");
	zl_ui_button_set_kind(zl_ui_button_create(r, "منسوخ"), ZL_UI_BTN_OUTLINE);
	zl_ui_set_checked(zl_ui_checkbox_create(r, "یاد رکھیں"), true);
	zl_ui_obj *l = zl_ui_list_create(s);
	zl_ui_set_size(l, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_list_add(l, ZL_UI_SYM_HOME, "صفحہ اول", "گھر");
	zl_ui_list_add(l, ZL_UI_SYM_SETTINGS, "ترتیبات", "زبان: اردو");
}

static void nastaliq(void)
{
	const zl_ui_font *n = &zl_ui_font_nast_20;
	zl_ui_obj *s = page("Urdu: Nastaliq");
	text(s, "اردو نستعلیق", n);
	text(s, "السلام علیکم! زیرو لیگ یو آئی میں خوش آمدید۔", n);
	text(s, "اردو دائیں سے بائیں لکھی جاتی ہے، اور حروف آپس میں جڑتے ہیں۔", n);
	text(s, "پاکستان، ہندوستان، لاہور، کراچی، محبت، شکریہ، زندگی", n);
	text(s, "سال 2026 میں 3 کتابیں (English بھی)", n);
	text(s, "شُکْرِیَہ، بِسْمِ اللّٰہِ", n);
	zl_ui_obj *r = row(s);
	zl_ui_obj *b = zl_ui_button_create(r, "ٹھیک ہے");
	zl_ui_set_font(zl_ui_button_label(b), n);
	b = zl_ui_button_create(r, "منسوخ");
	zl_ui_button_set_kind(b, ZL_UI_BTN_OUTLINE);
	zl_ui_set_font(zl_ui_button_label(b), n);
	text(s, "Naskh (same text): السلام علیکم! زیرو لیگ یو آئی میں خوش آمدید۔", &zl_ui_font_20);
}

static void cjk(void)
{
	const zl_ui_font *sc = &zl_ui_font_hans_demo_16, *jp = &zl_ui_font_jpan_demo_16, *kr = &zl_ui_font_kore_demo_16;
	static bool added;
	if (!added) {                 /* the CJK fonts for this page (made from this file's text) */
		const zl_ui_font *f[] = { sc, jp, kr, &zl_ui_font_hans_demo_20, &zl_ui_font_jpan_demo_20, &zl_ui_font_kore_demo_20 };
		for (unsigned i = 0; i < 6; i++) zl_ui_font_add(f[i]);
		added = true;
	}
	zl_ui_obj *s = page("中文 / 日本語 / 한국어");
	text(s, "中文: 你好！欢迎使用 zerolag-ui。", &zl_ui_font_hans_demo_20);
	text(s, "这是一个用 C 语言写的界面库，可以在手机、树莓派和单片机上运行，中文句子会自动换行。", sc);
	text(s, "日本語: こんにちは！ゼロラグ UI へようこそ。", &zl_ui_font_jpan_demo_20);
	text(s, "ひらがな、カタカナ、漢字が一緒に使えます。長い文も自動で折り返します。", jp);
	text(s, "한국어: 안녕하세요! 제로랙 UI에 오신 것을 환영합니다.", &zl_ui_font_kore_demo_20);
	text(s, "한글은 띄어쓰기에서 줄을 바꿉니다. 긴 문장도 자동으로 줄이 바뀝니다.", kr);
	zl_ui_obj *r = row(s);
	zl_ui_set_font(zl_ui_button_label(zl_ui_button_create(r, "确定")), sc);
	zl_ui_obj *b = zl_ui_button_create(r, "キャンセル");
	zl_ui_button_set_kind(b, ZL_UI_BTN_OUTLINE);
	zl_ui_set_font(zl_ui_button_label(b), jp);
	zl_ui_set_font(zl_ui_button_label(zl_ui_button_create(r, "저장")), kr);
}

static void thai(void)
{
	zl_ui_obj *s = page("ไทย (Thai)");
	text(s, "สวัสดีครับ ยินดีต้อนรับสู่ zerolag-ui", &zl_ui_font_20);
	text(s, "ภาษาไทยไม่เว้นวรรคระหว่างคำ โปรแกรมจึงต้องหาว่าคำแต่ละคำเริ่มและจบที่ไหน แล้วตัดบรรทัดระหว่างคำเท่านั้น ไม่ตัดกลางคำ", NULL);
	text(s, "ประเทศไทยมีอาหารอร่อยมากมายและผู้คนก็ใจดีเสมอ", NULL);
	text(s, "Narrow box, one sentence with no spaces, broken between words:", &zl_ui_font_14);
	zl_ui_obj *n = text(row(s), "ประเทศไทยมีอาหารอร่อยมากมายและผู้คนก็ใจดีเสมอ", &zl_ui_font_20);
	zl_ui_set_size(n, 200, ZL_UI_CONTENT);
	zl_ui_set_bg(n, zl_ui_theme_get()->surface, 255);
	zl_ui_obj *r = row(s);
	zl_ui_button_create(r, "ตกลง");
	zl_ui_button_set_kind(zl_ui_button_create(r, "ยกเลิก"), ZL_UI_BTN_OUTLINE);
	zl_ui_set_checked(zl_ui_checkbox_create(r, "จำฉันไว้"), true);
}

static void southeast(void)
{
	zl_ui_obj *s = page("Sinhala, Burmese, Khmer, Lao, Tibetan");
	static const char *const lines[] = {
		"සිංහල: ආයුබෝවන්, ශ්‍රී ලංකාව",
		"မြန်မာ: မင်္ဂလာပါ၊ ကျေးဇူးတင်ပါတယ်",
		"ខ្មែរ: សួស្តី អរគុណ ព្រះរាជាណាចក្រកម្ពុជា",
		"ລາວ: ສະບາຍດີ ຂອບໃຈຫຼາຍໆ",
		"བོད་ཡིག: བཀྲ་ཤིས་བདེ་ལེགས། སྒྲིག་འཛུགས།",
		"རྫོང་ཁ: འབྲུག་ཡུལ་ལུ་བྱོན་པ་ལེགས་སོ།",
	};
	for (unsigned i = 0; i < sizeof lines / sizeof lines[0]; i++) text(s, lines[i], NULL);
	text(s, "Narrow boxes, text with no spaces:", &zl_ui_font_14);
	static const char *const box[] = { "မြန်မာဘာသာစကားသည်မြန်မာနိုင်ငံ၏ရုံးသုံးဘာသာစကားဖြစ်သည်။", "ພາສາລາວເປັນພາສາທາງການຂອງສາທາລະນະລັດ", "བོད་ཡིག་ནི་བོད་ཀྱི་སྐད་ཡིག་རེད།" };
	for (int i = 0; i < 3; i++) { zl_ui_obj *n = text(row(s), box[i], NULL); zl_ui_set_size(n, 210, ZL_UI_CONTENT); zl_ui_set_bg(n, zl_ui_theme_get()->surface, 255); }
	zl_ui_obj *r = row(s);
	zl_ui_button_create(r, "ආරම්භ කරන්න"); zl_ui_button_create(r, "စတင်ရန်"); zl_ui_button_create(r, "ចាប់ផ្តើម"); zl_ui_button_create(r, "ເລີ່ມ");
}

static void world(void)
{
	zl_ui_obj *s = page("Languages / भाषाएँ");
	static const char *const lines[] = {
		"English: Hello, how are you?",
		"हिन्दी: नमस्ते, आप कैसे हैं?",
		"বাংলা: নমস্কার, আপনি কেমন আছেন?",
		"اردو: السلام علیکم، آپ کیسے ہیں؟",
		"العربية: مرحبا، كيف حالك؟",
		"עברית: שלום, מה שלומך?",
		"தமிழ்: வணக்கம், எப்படி இருக்கிறீர்கள்?",
		"తెలుగు: నమస్కారం, మీరు ఎలా ఉన్నారు?",
		"ಕನ್ನಡ: ನಮಸ್ಕಾರ, ಹೇಗಿದ್ದೀರಾ?",
		"മലയാളം: നമസ്കാരം, സുഖമാണോ?",
		"ગુજરાતી: નમસ્તે, તમે કેમ છો?",
		"ਪੰਜਾਬੀ: ਸਤਿ ਸ੍ਰੀ ਅਕਾਲ, ਤੁਸੀਂ ਕਿਵੇਂ ਹੋ?",
		"ଓଡ଼ିଆ: ନମସ୍କାର, ଆପଣ କେମିତି ଅଛନ୍ତି?",
		"ไทย: สวัสดี คุณสบายดีไหม",
		"Русский: Привет, как дела?",
		"Ελληνικά: Γεια σου, τι κάνεις;",
		"Tiếng Việt: Xin chào, bạn khỏe không?",
		"Türkçe: Merhaba, nasılsın?  Polski: Cześć!",
		"Հայերեն: Բարեւ   ქართული: გამარჯობა",
		"አማርኛ: ሰላም፣ እንዴት ነህ?",
	};
	for (unsigned i = 0; i < sizeof lines / sizeof lines[0]; i++) text(s, lines[i], NULL);
}

int main(int argc, char **argv)
{
	const char *out = argc > 1 ? argv[1] : "screenshots";
	zl_ui_sim sim;
	if (zl_ui_sim_open(&sim, 480, 800, ZL_UI_FMT_XRGB8888, 40, pool, sizeof pool)) return 1;
	zl_ui_font_add_world();
	static void (*const pg[])(void) = { hindi, bangla, urdu, world, nastaliq, cjk, thai, southeast };
	static const char *nm[] = { "lang-01-hindi", "lang-02-bangla", "lang-03-urdu", "lang-04-world", "lang-05-nastaliq", "lang-06-cjk", "lang-07-thai", "lang-08-southeast" };
	char p[256];
	for (int i = 0; i < 8; i++) {
		zl_ui_obj_clean(zl_ui_top_layer());
		pg[i](); zl_ui_sim_wait(400);
		uint32_t t = zl_ui_sim_us();
		zl_ui_invalidate_area(&zl_ui_screen()->a); zl_ui_refresh();
		t = zl_ui_sim_us() - t;
		snprintf(p, sizeof p, "%s/%s.png", out, nm[i]);
		zl_ui_sim_png(&sim, p);
		printf("%s: full redraw %u us\n", nm[i], t);
	}
	zl_ui_mem_info m; zl_ui_mem_get(&m);
	printf("pool max %zu\n", m.max_used);
	zl_ui_sim_close(&sim);
	return 0;
}
