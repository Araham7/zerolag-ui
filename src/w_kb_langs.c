/* w_kb_langs.c: keyboards of 77 languages. Made by tools/make-keyboards.py, do not edit.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui.h"

bool zl_ui_kb_ethi(zl_ui_obj *kb, zl_ui_obj *ta, const char *key);
bool zl_ui_kb_hangul(zl_ui_obj *kb, zl_ui_obj *ta, const char *key);
bool zl_ui_kb_kana(zl_ui_obj *kb, zl_ui_obj *ta, const char *key);
bool zl_ui_kb_kanji(zl_ui_obj *kb, zl_ui_obj *ta, const char *key);
bool zl_ui_kb_pinyin(zl_ui_obj *kb, zl_ui_obj *ta, const char *key);
bool zl_ui_kb_viet(zl_ui_obj *kb, zl_ui_obj *ta, const char *key);
const zl_ui_kb_lang zl_ui_kb_en = { "en", "English", "EN",
	"q w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Q W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_es = { "es", "Español", "ES",
	"á é í ó ú ü ñ ¿ ¡\nq w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Á É Í Ó Ú Ü Ñ ¿ ¡\nQ W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_pt = { "pt", "Português", "PT",
	"á â ã à ç é ê í ó ô õ ú\nq w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Á Â Ã À Ç É Ê Í Ó Ô Õ Ú\nQ W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_fr = { "fr", "Français", "FR",
	"é è ê ë à â ç î ï ô û ù\na z e r t y u i o p\nq s d f g h j k l m\nw x c v b n",
	"É È Ê Ë À Â Ç Î Ï Ô Û Ù\nA Z E R T Y U I O P\nQ S D F G H J K L M\nW X C V B N",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_de = { "de", "Deutsch", "DE",
	"q w e r t z u i o p ü\na s d f g h j k l ö ä\ny x c v b n m ß",
	"Q W E R T Z U I O P Ü\nA S D F G H J K L Ö Ä\nY X C V B N M ẞ",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_it = { "it", "Italiano", "IT",
	"à è é ì ò ù\nq w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"À È É Ì Ò Ù\nQ W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_nl = { "nl", "Nederlands", "NL",
	"é ë ï ó ö ü\nq w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"É Ë Ï Ó Ö Ü\nQ W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_tr = { "tr", "Türkçe", "TR",
	"q w e r t y u ı o p ğ ü\na s d f g h j k l ş i\nz x c v b n m ö ç",
	"Q W E R T Y U I O P Ğ Ü\nA S D F G H J K L Ş İ\nZ X C V B N M Ö Ç",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_az = { "az", "Azərbaycan", "AZ",
	"q ü e r t y u i o p ö ğ\na s d f g h j k l ı ə\nz x c v b n m ç ş",
	"Q Ü E R T Y U İ O P Ö Ğ\nA S D F G H J K L I Ə\nZ X C V B N M Ç Ş",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_pl = { "pl", "Polski", "PL",
	"ą ć ę ł ń ó ś ź ż\nq w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Ą Ć Ę Ł Ń Ó Ś Ź Ż\nQ W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_cs = { "cs", "Čeština", "CS",
	"ě š č ř ž ý á í é ú ů ď\nq w e r t z u i o p\na s d f g h j k l\ny x c v b n m ť ň ó",
	"Ě Š Č Ř Ž Ý Á Í É Ú Ů Ď\nQ W E R T Z U I O P\nA S D F G H J K L\nY X C V B N M Ť Ň Ó",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_sk = { "sk", "Slovenčina", "SK",
	"ľ š č ť ž ý á í é ú ä ô\nq w e r t z u i o p\na s d f g h j k l\ny x c v b n m ň ď ó",
	"Ľ Š Č Ť Ž Ý Á Í É Ú Ä Ô\nQ W E R T Z U I O P\nA S D F G H J K L\nY X C V B N M Ň Ď Ó",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_hu = { "hu", "Magyar", "HU",
	"á é í ó ö ő ú ü ű\nq w e r t z u i o p\na s d f g h j k l\ny x c v b n m",
	"Á É Í Ó Ö Ő Ú Ü Ű\nQ W E R T Z U I O P\nA S D F G H J K L\nY X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_ro = { "ro", "Română", "RO",
	"ă â î ș ț\nq w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Ă Â Î Ș Ț\nQ W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_hr = { "hr", "Hrvatski", "HR",
	"č ć đ š ž\nq w e r t z u i o p\na s d f g h j k l\ny x c v b n m",
	"Č Ć Đ Š Ž\nQ W E R T Z U I O P\nA S D F G H J K L\nY X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_sl = { "sl", "Slovenščina", "SL",
	"č š ž\nq w e r t z u i o p\na s d f g h j k l\ny x c v b n m",
	"Č Š Ž\nQ W E R T Z U I O P\nA S D F G H J K L\nY X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_sq = { "sq", "Shqip", "SQ",
	"ë ç\nq w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Ë Ç\nQ W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_sv = { "sv", "Svenska", "SV",
	"q w e r t y u i o p å\na s d f g h j k l ö ä\nz x c v b n m",
	"Q W E R T Y U I O P Å\nA S D F G H J K L Ö Ä\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_fi = { "fi", "Suomi", "FI",
	"q w e r t y u i o p å\na s d f g h j k l ö ä\nz x c v b n m",
	"Q W E R T Y U I O P Å\nA S D F G H J K L Ö Ä\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_no = { "no", "Norsk", "NO",
	"q w e r t y u i o p å\na s d f g h j k l ø æ\nz x c v b n m",
	"Q W E R T Y U I O P Å\nA S D F G H J K L Ø Æ\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_da = { "da", "Dansk", "DA",
	"q w e r t y u i o p å\na s d f g h j k l æ ø\nz x c v b n m",
	"Q W E R T Y U I O P Å\nA S D F G H J K L Æ Ø\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_is = { "is", "Íslenska", "IS",
	"á é í ó ú ý\nq w e r t y u i o p ð\na s d f g h j k l æ ö\nz x c v b n m þ",
	"Á É Í Ó Ú Ý\nQ W E R T Y U I O P Ð\nA S D F G H J K L Æ Ö\nZ X C V B N M Þ",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_et = { "et", "Eesti", "ET",
	"q w e r t y u i o p ü õ\na s d f g h j k l ö ä\nz x c v b n m š ž",
	"Q W E R T Y U I O P Ü Õ\nA S D F G H J K L Ö Ä\nZ X C V B N M Š Ž",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_lv = { "lv", "Latviešu", "LV",
	"ā č ē ģ ī ķ ļ ņ š ū ž\nq w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Ā Č Ē Ģ Ī Ķ Ļ Ņ Š Ū Ž\nQ W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_lt = { "lt", "Lietuvių", "LT",
	"ą č ę ė į š ų ū ž\nq w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Ą Č Ę Ė Į Š Ų Ū Ž\nQ W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_id = { "id", "Indonesia", "ID",
	"q w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Q W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_ms = { "ms", "Melayu", "MS",
	"q w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Q W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_sw = { "sw", "Kiswahili", "SW",
	"q w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Q W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_fil = { "fil", "Filipino", "FIL",
	"ñ\nq w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Ñ\nQ W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_ha = { "ha", "Hausa", "HA",
	"ɓ ɗ ƙ ƴ\nq w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Ɓ Ɗ Ƙ Ƴ\nQ W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_yo = { "yo", "Yorùbá", "YO",
	"ẹ ọ ṣ à á è é ì í ò ó ú\nq w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Ẹ Ọ Ṣ À Á È É Ì Í Ò Ó Ú\nQ W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_vi = { "vi", "Tiếng Việt", "VI",
	"ă â đ ê ô ơ ư ´ ` ? ~ .\nq w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Ă Â Đ Ê Ô Ơ Ư ´ ` ? ~ .\nQ W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, ", .", zl_ui_kb_viet, false };
const zl_ui_kb_lang zl_ui_kb_ru = { "ru", "Русский", "РУ",
	"й ц у к е н г ш щ з х ъ\nф ы в а п р о л д ж э\nя ч с м и т ь б ю ё",
	"Й Ц У К Е Н Г Ш Щ З Х Ъ\nФ Ы В А П Р О Л Д Ж Э\nЯ Ч С М И Т Ь Б Ю Ё",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_uk = { "uk", "Українська", "УК",
	"й ц у к е н г ш щ з х ї\nф і в а п р о л д ж є\nґ я ч с м и т ь б ю",
	"Й Ц У К Е Н Г Ш Щ З Х Ї\nФ І В А П Р О Л Д Ж Є\nҐ Я Ч С М И Т Ь Б Ю",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_be = { "be", "Беларуская", "БЕ",
	"й ц у к е н г ш ў з х\nф ы в а п р о л д ж э\nя ч с м і т ь б ю ё",
	"Й Ц У К Е Н Г Ш Ў З Х\nФ Ы В А П Р О Л Д Ж Э\nЯ Ч С М І Т Ь Б Ю Ё",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_bg = { "bg", "Български", "БГ",
	"я в е р т ъ у и о п ч\nа с д ф г х й к л ш щ\nз ь ц ж б н м ю",
	"Я В Е Р Т Ъ У И О П Ч\nА С Д Ф Г Х Й К Л Ш Щ\nЗ Ь Ц Ж Б Н М Ю",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_sr = { "sr", "Српски", "СР",
	"љ њ е р т з у и о п ш\nа с д ф г х ј к л ч ћ\nџ ц в б н м ђ ж",
	"Љ Њ Е Р Т З У И О П Ш\nА С Д Ф Г Х Ј К Л Ч Ћ\nЏ Ц В Б Н М Ђ Ж",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_mk = { "mk", "Македонски", "МК",
	"љ њ е р т ѕ у и о п ш\nа с д ф г х ј к л ч ќ\nз џ ц в б н м ѓ ж",
	"Љ Њ Е Р Т Ѕ У И О П Ш\nА С Д Ф Г Х Ј К Л Ч Ќ\nЗ Џ Ц В Б Н М Ѓ Ж",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_kk = { "kk", "Қазақша", "ҚЗ",
	"ә і ң ғ ү ұ қ ө һ\nй ц у к е н г ш щ з х ъ\nф ы в а п р о л д ж э\nя ч с м и т ь б ю",
	"Ә І Ң Ғ Ү Ұ Қ Ө Һ\nЙ Ц У К Е Н Г Ш Щ З Х Ъ\nФ Ы В А П Р О Л Д Ж Э\nЯ Ч С М И Т Ь Б Ю",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_ky = { "ky", "Кыргызча", "КЫ",
	"ң ө ү\nй ц у к е н г ш щ з х ъ\nф ы в а п р о л д ж э\nя ч с м и т ь б ю ё",
	"Ң Ө Ү\nЙ Ц У К Е Н Г Ш Щ З Х Ъ\nФ Ы В А П Р О Л Д Ж Э\nЯ Ч С М И Т Ь Б Ю Ё",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_tg = { "tg", "Тоҷикӣ", "ТҶ",
	"ғ ӣ қ ӯ ҳ ҷ\nй ц у к е н г ш щ з х ъ\nф ы в а п р о л д ж э\nя ч с м и т ь б ю ё",
	"Ғ Ӣ Қ Ӯ Ҳ Ҷ\nЙ Ц У К Е Н Г Ш Щ З Х Ъ\nФ Ы В А П Р О Л Д Ж Э\nЯ Ч С М И Т Ь Б Ю Ё",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_mn = { "mn", "Монгол", "МН",
	"ф ц у ж э н г ш ү з к ъ\nй ы б ө а х р о л д п\nя ч ё с м и т ь в ю е щ",
	"Ф Ц У Ж Э Н Г Ш Ү З К Ъ\nЙ Ы Б Ө А Х Р О Л Д П\nЯ Ч Ё С М И Т Ь В Ю Е Щ",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_el = { "el", "Ελληνικά", "ΕΛ",
	"ά έ ή ί ό ύ ώ ϊ ϋ ΐ ΰ\nς ε ρ τ υ θ ι ο π\nα σ δ φ γ η ξ κ λ\nζ χ ψ ω β ν μ",
	"Ά Έ Ή Ί Ό Ύ Ώ Ϊ Ϋ\nΣ Ε Ρ Τ Υ Θ Ι Ο Π\nΑ Σ Δ Φ Γ Η Ξ Κ Λ\nΖ Χ Ψ Ω Β Ν Μ",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_hy = { "hy", "Հայերեն", "ՀԱ",
	"է թ փ ձ ջ և ր չ ճ ժ ծ\nք ո ե ռ տ ը ւ ի օ պ խ\nա ս դ ֆ գ հ յ կ լ շ\nզ ղ ց վ բ ն մ",
	"Է Թ Փ Ձ Ջ ԵՒ Ր Չ Ճ Ժ Ծ\nՔ Ո Ե Ռ Տ Ը Ւ Ի Օ Պ Խ\nԱ Ս Դ Ֆ Գ Հ Յ Կ Լ Շ\nԶ Ղ Ց Վ Բ Ն Մ",
	NULL, ", ։", NULL, false };
const zl_ui_kb_lang zl_ui_kb_ka = { "ka", "ქართული", "ქა",
	"ქ წ ე რ ტ ყ უ ი ო პ\nა ს დ ფ გ ჰ ჯ კ ლ\nზ ხ ც ვ ბ ნ მ",
	"„ “ ჭ ღ თ\nშ ჟ\nძ ჩ",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_hi = { "hi", "हिन्दी", "हि",
	"ौ ै ा ी ू ब ह ग द ज ड ़\nो े ् ि ु प र क त च ट ॉ\nं म न व ल स य ृ",
	"औ ऐ आ ई ऊ भ ङ घ ध झ ढ ञ\nओ ए अ इ उ फ ख थ छ ठ ऑ\nँ ण ळ श ष ऋ ः क्ष ज्ञ",
	"१ २ ३ ४ ५ ६ ७ ८ ९ ०", ", ।", NULL, false };
const zl_ui_kb_lang zl_ui_kb_mr = { "mr", "मराठी", "म",
	"ौ ै ा ी ू ब ह ग द ज ड ़\nो े ् ि ु प र क त च ट ॅ\nं म न व ल स य ृ",
	"औ ऐ आ ई ऊ भ ङ घ ध झ ढ ञ\nओ ए अ इ उ फ ऱ ख थ छ ठ ॲ\nँ ण ळ श ष ऋ ः क्ष ज्ञ",
	"१ २ ३ ४ ५ ६ ७ ८ ९ ०", ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_ne = { "ne", "नेपाली", "ने",
	"ौ ै ा ी ू ब ह ग द ज ड ़\nो े ् ि ु प र क त च ट ॉ\nं म न व ल स य ृ",
	"औ ऐ आ ई ऊ भ ङ घ ध झ ढ ञ\nओ ए अ इ उ फ ख थ छ ठ ऑ\nँ ण श ष ऋ ः क्ष ज्ञ",
	"१ २ ३ ४ ५ ६ ७ ८ ९ ०", ", ।", NULL, false };
const zl_ui_kb_lang zl_ui_kb_sa = { "sa", "संस्कृतम्", "सं",
	"ौ ै ा ी ू ब ह ग द ज ड ़\nो े ् ि ु प र क त च ट ॄ\nं म न व ल स य ृ",
	"औ ऐ आ ई ऊ भ ङ घ ध झ ढ ञ\nओ ए अ इ उ फ ख थ छ ठ ॠ\nँ ण ळ श ष ऋ ः ऽ ॐ",
	"१ २ ३ ४ ५ ६ ७ ८ ९ ०", "॥ ।", NULL, false };
const zl_ui_kb_lang zl_ui_kb_bn = { "bn", "বাংলা", "বা",
	"ৌ ৈ া ী ূ ব হ গ দ জ ড ়\nো ে ্ ি ু প র ক ত চ ট ্য\nং ম ন ল স য ৃ য়",
	"ঔ ঐ আ ঈ ঊ ভ ঙ ঘ ধ ঝ ঢ ঞ\nও এ অ ই উ ফ খ থ ছ ঠ\nঁ ণ শ ষ ঋ ঃ ৎ ড় ঢ় ক্ষ",
	"১ ২ ৩ ৪ ৫ ৬ ৭ ৮ ৯ ০", ", ।", NULL, false };
const zl_ui_kb_lang zl_ui_kb_as = { "as", "অসমীয়া", "অ",
	"ৌ ৈ া ী ূ ব হ গ দ জ ড ়\nো ে ্ ি ু প ৰ ক ত চ ট ্য\nং ম ন ল স য ৃ ৱ",
	"ঔ ঐ আ ঈ ঊ ভ ঙ ঘ ধ ঝ ঢ ঞ\nও এ অ ই উ ফ খ থ ছ ঠ\nঁ ণ শ ষ ঋ ঃ ৎ ড় ঢ় ক্ষ",
	"১ ২ ৩ ৪ ৫ ৬ ৭ ৮ ৯ ০", ", ।", NULL, false };
const zl_ui_kb_lang zl_ui_kb_pa = { "pa", "ਪੰਜਾਬੀ", "ਪੰ",
	"ੌ ੈ ਾ ੀ ੂ ਬ ਹ ਗ ਦ ਜ ਡ ਼\nੋ ੇ ੍ ਿ ੁ ਪ ਰ ਕ ਤ ਚ ਟ\nਮ ਨ ਵ ਲ ਸ ਯ ੰ ੱ",
	"ਔ ਐ ਆ ਈ ਊ ਭ ਙ ਘ ਧ ਝ ਢ ਞ\nਓ ਏ ਅ ਇ ਉ ਫ ਖ ਥ ਛ ਠ\nਁ ਣ ਲ਼ ਸ਼ ਃ ਸ਼ ੜ",
	"੧ ੨ ੩ ੪ ੫ ੬ ੭ ੮ ੯ ੦", ", ।", NULL, false };
const zl_ui_kb_lang zl_ui_kb_gu = { "gu", "ગુજરાતી", "ગુ",
	"ૌ ૈ ા ી ૂ બ હ ગ દ જ ડ ઼\nો ે ્ િ ુ પ ર ક ત ચ ટ ૉ\nં મ ન વ લ સ ય ૃ",
	"ઔ ઐ આ ઈ ઊ ભ ઙ ઘ ધ ઝ ઢ ઞ\nઓ એ અ ઇ ઉ ફ ખ થ છ ઠ ઑ\nઁ ણ ળ શ ષ ઋ ઃ ક્ષ જ્ઞ",
	"૧ ૨ ૩ ૪ ૫ ૬ ૭ ૮ ૯ ૦", ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_or = { "or", "ଓଡ଼ିଆ", "ଓ",
	"ୌ ୈ ା ୀ ୂ ବ ହ ଗ ଦ ଜ ଡ ଼\nୋ େ ୍ ି ୁ ପ ର କ ତ ଚ ଟ\nଂ ମ ନ ଵ ଲ ସ ଯ ୃ ୟ",
	"ଔ ଐ ଆ ଈ ଊ ଭ ଙ ଘ ଧ ଝ ଢ ଞ\nଓ ଏ ଅ ଇ ଉ ଫ ଖ ଥ ଛ ଠ\nଁ ଣ ଳ ଶ ଷ ଋ ଃ ଡ଼ ଢ଼ କ୍ଷ",
	"୧ ୨ ୩ ୪ ୫ ୬ ୭ ୮ ୯ ୦", ", ।", NULL, false };
const zl_ui_kb_lang zl_ui_kb_ta = { "ta", "தமிழ்", "த",
	"ௌ ை ா ீ ூ ஹ ஜ\nோ ே ் ி ு ப ர க த ச ட\nஂ ம ந வ ல ஸ ய ெ ொ ழ ற ன",
	"ஔ ஐ ஆ ஈ ஊ ங ஞ\nஓ ஏ அ இ உ\nண ள ஶ ஷ ஃ எ ஒ க்ஷ ஸ்ரீ",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_te = { "te", "తెలుగు", "తె",
	"ౌ ై ా ీ ూ బ హ గ ద జ డ\nో ే ్ ి ు ప ర క త చ ట\nం మ న వ ల స య ృ ె ొ",
	"ఔ ఐ ఆ ఈ ఊ భ ఙ ఘ ధ ఝ ఢ ఞ\nఓ ఏ అ ఇ ఉ ఫ ఱ ఖ థ ఛ ఠ\nణ ఴ ళ శ ష ఋ ః ఎ ఒ క్ష",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_kn = { "kn", "ಕನ್ನಡ", "ಕ",
	"ೌ ೈ ಾ ೀ ೂ ಬ ಹ ಗ ದ ಜ ಡ ಼\nೋ ೇ ್ ಿ ು ಪ ರ ಕ ತ ಚ ಟ\nಂ ಮ ನ ವ ಲ ಸ ಯ ೃ ೆ ೊ",
	"ಔ ಐ ಆ ಈ ಊ ಭ ಙ ಘ ಧ ಝ ಢ ಞ\nಓ ಏ ಅ ಇ ಉ ಫ ಱ ಖ ಥ ಛ ಠ\nಁ ಣ ಳ ಶ ಷ ಋ ಃ ಎ ಒ ಕ್ಷ ಜ್ಞ",
	"೧ ೨ ೩ ೪ ೫ ೬ ೭ ೮ ೯ ೦", ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_ml = { "ml", "മലയാളം", "മ",
	"ൌ ൈ ാ ീ ൂ ബ ഹ ഗ ദ ജ ഡ ഼\nോ േ ് ി ു പ ര ക ത ച ട\nം മ ന വ ല സ യ ൃ െ ൊ ൽ ൻ",
	"ഔ ഐ ആ ഈ ഊ ഭ ങ ഘ ധ ഝ ഢ ഞ\nഓ ഏ അ ഇ ഉ ഫ റ ഖ ഥ ഛ ഠ\nണ ഴ ള ശ ഷ ഋ ഃ എ ഒ ർ ൾ ൺ",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_ur = { "ur", "اردو", "اُ",
	"ق و ع ر ت ے ء ی ہ پ\nا س د ف گ ح ج ک ل\nز ش چ ط ب ن م",
	"ؤ ّ ٰ ڑ ٹ َ ئ ِ ۃ ُ\nآ ص ڈ ۂ غ ھ ض خ ً\nذ ژ ث ظ ں ۓ ؟",
	"۱ ۲ ۳ ۴ ۵ ۶ ۷ ۸ ۹ ۰", "، ۔", NULL, false };
const zl_ui_kb_lang zl_ui_kb_ar = { "ar", "العربية", "ع",
	"ض ص ث ق ف غ ع ه خ ح ج\nش س ي ب ل ا ت ن م ك ط\nذ ء ؤ ر ى ة و ز ظ د",
	"َ ً ُ ٌ ِ ٍ ْ ّ ـ ؛ ؟\nأ إ آ ئ ٱ پ چ ڤ گ ژ\nلا لأ لإ لآ « »",
	"١ ٢ ٣ ٤ ٥ ٦ ٧ ٨ ٩ ٠", "، .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_fa = { "fa", "فارسی", "فا",
	"ض ص ث ق ف غ ع ه خ ح ج چ\nش س ی ب ل ا ت ن م ک گ\nظ ط ز ر ذ د پ و ژ ئ",
	"َ ِ ُ ً ٍ ٌ ّ ْ ٰ ـ ؛ ؟\nآ أ إ ؤ ة ي ك ء\n« »",
	"۱ ۲ ۳ ۴ ۵ ۶ ۷ ۸ ۹ ۰", "، .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_ps = { "ps", "پښتو", "پښ",
	"ض ص ث ق ف غ ع ه خ ح ج چ\nش س ی ب ل ا ت ن م ک ګ\nئ ې ز ر ذ د ړ و ږ",
	"ځ څ ۍ ټ ډ ڼ ښ پ ژ ظ ط ي\nآ أ ء ؤ َ ِ ُ ّ\n؛ ؟ « »",
	"۱ ۲ ۳ ۴ ۵ ۶ ۷ ۸ ۹ ۰", "، .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_sd = { "sd", "سنڌي", "سن",
	"ا ب ٻ ڀ ت ٿ ٽ ٺ ث پ ج\nڄ ڃ چ ڇ ح خ د ڌ ڏ ڊ\nر ڙ ز س ش ع ف ق ڪ",
	"ڍ ذ ص ض ط ظ غ ڦ ک گ ڳ\nڱ ل م ن ڻ و ھ ه ء ي\nآ ئ ؤ َ ِ ُ",
	"۱ ۲ ۳ ۴ ۵ ۶ ۷ ۸ ۹ ۰", "، .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_ku = { "ku", "کوردی", "کو",
	"ق و ە ر ت ی ئ ۆ پ\nا س د ف گ ه ژ ک ل\nز خ ج ڤ ب ن م",
	"ڕ ێ ط ع ح غ ث ؤ\nآ ش ذ إ ڵ ص ض ي ك\nچ ظ ة ى « » ؟",
	"١ ٢ ٣ ٤ ٥ ٦ ٧ ٨ ٩ ٠", "، .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_he = { "he", "עברית", "אב",
	"ק ר א ט ו ן ם פ\nש ד ג כ ע י ח ל ך ף\nז ס ב ה נ מ צ ת ץ",
	NULL,
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_th = { "th", "ไทย", "ไท",
	"ภ ถ ุ ึ ค ต จ ข ช\nๆ ไ ำ พ ะ ั ี ร น ย บ ล\nฟ ห ก ด เ ้ ่ า ส ว ง ฃ\nผ ป แ อ ิ ื ท ม ใ ฝ",
	"ู ฿ ฎ ฑ ธ ํ ๊ ณ ฯ\nญ ฐ ฤ ฆ ฏ โ ฌ ็ ๋ ษ ศ ซ\nฅ ฉ ฮ ฺ ์ ฒ ฬ ฦ",
	"๑ ๒ ๓ ๔ ๕ ๖ ๗ ๘ ๙ ๐", ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_lo = { "lo", "ລາວ", "ລາ",
	"ຢ ຟ ໂ ຖ ຸ ູ ຄ ຕ ຈ ຂ ຊ ໍ\nົ ໄ ຳ ພ ະ ິ ີ ຮ ນ ຍ ບ ລ\nັ ຫ ກ ດ ເ ້ ່ າ ສ ວ ງ\nຜ ປ ແ ອ ຶ ື ທ ມ ໃ ຝ",
	"ຼ ໌ ໊ ໋ ັ້ ັ່ ົ້ ົ່ ິ້ ີ້ ຶ້ ື້\nຽ ຣ ໜ ໝ ໆ ຯ ₭ ໞ ໟ",
	"໑ ໒ ໓ ໔ ໕ ໖ ໗ ໘ ໙ ໐", ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_km = { "km", "ខ្មែរ", "ខ្",
	"ឆ ឹ េ រ ត យ ុ ិ ោ ផ ៀ ឪ\nា ស ដ ថ ង ហ ្ ក ល ើ ់\nឋ ខ ច វ ប ន ម ុំ ៊",
	"ឈ ឺ ែ ឬ ទ ួ ូ ី ៅ ភ ឿ ឧ\nាំ ៃ ឌ ធ អ ះ ញ គ ឡ ោះ ៉\nឍ ឃ ជ េះ ព ណ ំ ុះ ៈ ៌ ៏\nឥ ឦ ឫ ឭ ឮ ឯ ឰ ឱ ឳ ័ ៍ ៗ",
	"១ ២ ៣ ៤ ៥ ៦ ៧ ៨ ៩ ០", "៖ ។", NULL, false };
const zl_ui_kb_lang zl_ui_kb_my = { "my", "မြန်မာ", "မြ",
	"ဆ တ န မ အ ပ က င သ စ ဟ ဩ\nေ ျ ိ ် ါ ့ ြ ု ူ း ံ\nဖ ထ ခ လ ဘ ည ာ ရ ယ ဝ",
	"ဈ ဣ ၎ ဤ ၌ ဥ ၍ ဿ ဏ ဧ ဪ ၏\nဗ ှ ီ ္ ွ ဲ ဒ ဓ ဂ ဉ ဦ\nဇ ဌ ဃ ဠ ဋ ဍ ဎ",
	"၁ ၂ ၃ ၄ ၅ ၆ ၇ ၈ ၉ ၀", "၊ ။", NULL, false };
const zl_ui_kb_lang zl_ui_kb_si = { "si", "සිංහල", "සිං",
	"් ා ැ ෑ ි ී ු ූ ෙ ේ ො ෝ\nක ග ච ජ ට ඩ ත ද න ප බ ම\nය ර ල ව ස හ ළ ණ ශ ෂ ං",
	"අ ආ ඇ ඈ ඉ ඊ උ ඌ එ ඒ ඔ ඕ\nඛ ඝ ඡ ඣ ඨ ඪ ථ ධ ඵ භ ඓ ඖ\nඟ ඬ ඳ ඹ ඞ ඤ ඥ ෆ ෛ ෞ ෘ ෲ\nඃ ්‍ර ්‍ය ර්‍ ඍ ඎ ෟ",
	NULL, ", .", NULL, false };
const zl_ui_kb_lang zl_ui_kb_bo = { "bo", "བོད་ཡིག", "བོད",
	"ཀ ཁ ག ང ི ུ ེ ོ ཅ ཆ ཇ ཉ\nཏ ཐ ད ན པ ཕ བ མ འ ཡ ར ལ\nཙ ཚ ཛ ཝ ཞ ཟ ཤ ས ཧ ཨ",
	"ྐ ྒ ྔ ྕ ྗ ྙ ཱ ཻ ཽ ཾ ཿ ྃ\nྟ ྡ ྣ ྤ ྥ ྦ ྨ ྱ ྲ ླ ྭ ྷ\nྩ ྫ ྵ ྶ ཊ ཋ ཌ ཎ ཥ ྀ ྄\n༄ ༅ ༔ ༈ ༼ ༽ ྂ ྅ ྚ ྜ ྐྵ",
	"༡ ༢ ༣ ༤ ༥ ༦ ༧ ༨ ༩ ༠", "་ །", NULL, false };
const zl_ui_kb_lang zl_ui_kb_dz = { "dz", "རྫོང་ཁ", "རྫོང",
	"ཀ ཁ ག ང ི ུ ེ ོ ཅ ཆ ཇ ཉ\nཏ ཐ ད ན པ ཕ བ མ འ ཡ ར ལ\nཙ ཚ ཛ ཝ ཞ ཟ ཤ ས ཧ ཨ",
	"ྐ ྒ ྔ ྕ ྗ ྙ ཱ ཻ ཽ ཾ ཿ ྃ\nྟ ྡ ྣ ྤ ྥ ྦ ྨ ྱ ྲ ླ ྭ ྷ\nྩ ྫ ྵ ྶ ཊ ཋ ཌ ཎ ཥ ྀ ྄\n༄ ༅ ༔ ༈ ༼ ༽ ྂ ྅ ྚ ྜ ྐྵ",
	"༡ ༢ ༣ ༤ ༥ ༦ ༧ ༨ ༩ ༠", "་ །", NULL, false };
const zl_ui_kb_lang zl_ui_kb_am = { "am", "አማርኛ", "አ",
	"ሀ ለ ሐ መ ሠ ረ ሰ ሸ ቀ በ ተ\nቸ ኀ ነ ኘ አ ከ ኸ ወ ዐ ዘ ዠ\nየ ደ ጀ ገ ጠ ጨ ጰ ጸ ፀ ፈ ፐ\nኡ ኢ ኣ ኤ እ ኦ",
	NULL,
	NULL, "፣ ።", zl_ui_kb_ethi, false };
const zl_ui_kb_lang zl_ui_kb_ko = { "ko", "한국어", "한",
	"ㅂ ㅈ ㄷ ㄱ ㅅ ㅛ ㅕ ㅑ ㅐ ㅔ\nㅁ ㄴ ㅇ ㄹ ㅎ ㅗ ㅓ ㅏ ㅣ\nㅋ ㅌ ㅊ ㅍ ㅠ ㅜ ㅡ",
	"ㅃ ㅉ ㄸ ㄲ ㅆ ㅛ ㅕ ㅑ ㅒ ㅖ\nㅁ ㄴ ㅇ ㄹ ㅎ ㅗ ㅓ ㅏ ㅣ\nㅋ ㅌ ㅊ ㅍ ㅠ ㅜ ㅡ",
	NULL, ", .", zl_ui_kb_hangul, false };
const zl_ui_kb_lang zl_ui_kb_ja = { "ja", "日本語 (かな)", "あ",
	"あ か さ た な は ま や ら わ\nい き し ち に ひ み ゆ り を\nう く す つ ぬ ふ む よ る ん\nえ け せ て ね へ め ゛ れ ー\nお こ そ と の ほ も ろ",
	"ア カ サ タ ナ ハ マ ヤ ラ ワ\nイ キ シ チ ニ ヒ ミ ユ リ ヲ\nウ ク ス ツ ヌ フ ム ヨ ル ン\nエ ケ セ テ ネ ヘ メ ゛ レ ー\nオ コ ソ ト ノ ホ モ ロ",
	NULL, "、 。", zl_ui_kb_kana, true };
const zl_ui_kb_lang zl_ui_kb_ja_kanji = { "ja_kanji", "日本語 (漢字)", "漢",
	"あ か さ た な は ま や ら わ\nい き し ち に ひ み ゆ り を\nう く す つ ぬ ふ む よ る ん\nえ け せ て ね へ め ゛ れ ー\nお こ そ と の ほ も ろ",
	"ア カ サ タ ナ ハ マ ヤ ラ ワ\nイ キ シ チ ニ ヒ ミ ユ リ ヲ\nウ ク ス ツ ヌ フ ム ヨ ル ン\nエ ケ セ テ ネ ヘ メ ゛ レ ー\nオ コ ソ ト ノ ホ モ ロ",
	NULL, "、 。", zl_ui_kb_kanji, true };
const zl_ui_kb_lang zl_ui_kb_zh = { "zh", "中文 (拼音)", "拼",
	"q w e r t y u i o p\na s d f g h j k l\nz x c v b n m",
	"Q W E R T Y U I O P\nA S D F G H J K L\nZ X C V B N M",
	NULL, "， 。", zl_ui_kb_pinyin, false };
