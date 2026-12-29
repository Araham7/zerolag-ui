#!/usr/bin/env python3
"""Keyboards of the languages -> src/w_kb_langs.c, and a list for zerolag-ui Studio.
Part of zerolag-ui. (c) 2026 Araham Abeddin
Run: tools/make-keyboards.py [studio-list.js]
A layout: rows of keys, keys with a space between them. up: with shift; None = capital letters."""
import sys, os, json, unicodedata as U
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
Q = 'q w e r t y u i o p\na s d f g h j k l\nz x c v b n m'
QZ = Q.replace('y', '@').replace('z', 'y').replace('@', 'z')
AZ = 'a z e r t y u i o p\nq s d f g h j k l m\nw x c v b n'
RU = 'й ц у к е н г ш щ з х ъ\nф ы в а п р о л д ж э\nя ч с м и т ь б ю'
def acc(row, base=Q): return row + '\n' + base
L = []                       # id, name, key, script, low, up, digits, punct, kind
def add(id, name, key, script, low, up=None, digits='', punct=', .', kind='', lock=False):
    digits = ' '.join(digits.split()[1:] + digits.split()[:1])          # 1 to 9, then 0
    if up is None:
        up = '\n'.join(' '.join(('İ' if id in ('tr', 'az') and k == 'i' else 'ẞ' if k == 'ß' else k.upper()) for k in r.split(' ')) for r in low.split('\n'))
    L.append(dict(id=id, name=name, key=key, script=script, low=low, up=up, digits=digits, punct=punct, kind=kind, lock=lock))
# ---- Latin
add('en', 'English', 'EN', '', Q)
add('es', 'Español', 'ES', '', 'á é í ó ú ü ñ ¿ ¡\n' + Q)
add('pt', 'Português', 'PT', '', 'á â ã à ç é ê í ó ô õ ú\n' + Q)
add('fr', 'Français', 'FR', 'latn', 'é è ê ë à â ç î ï ô û ù\n' + AZ)
add('de', 'Deutsch', 'DE', 'latn', 'q w e r t z u i o p ü\na s d f g h j k l ö ä\ny x c v b n m ß')
add('it', 'Italiano', 'IT', '', acc('à è é ì ò ù'))
add('nl', 'Nederlands', 'NL', '', acc('é ë ï ó ö ü'))
add('tr', 'Türkçe', 'TR', 'latn', 'q w e r t y u ı o p ğ ü\na s d f g h j k l ş i\nz x c v b n m ö ç')
add('az', 'Azərbaycan', 'AZ', 'latn', 'q ü e r t y u i o p ö ğ\na s d f g h j k l ı ə\nz x c v b n m ç ş')
add('pl', 'Polski', 'PL', 'latn', acc('ą ć ę ł ń ó ś ź ż'))
add('cs', 'Čeština', 'CS', 'latn', acc('ě š č ř ž ý á í é ú ů ď', QZ).replace('y x c v b n m', 'y x c v b n m ť ň ó'))
add('sk', 'Slovenčina', 'SK', 'latn', acc('ľ š č ť ž ý á í é ú ä ô', QZ).replace('y x c v b n m', 'y x c v b n m ň ď ó'))
add('hu', 'Magyar', 'HU', 'latn', acc('á é í ó ö ő ú ü ű', QZ))
add('ro', 'Română', 'RO', 'latn', acc('ă â î ș ț'))
add('hr', 'Hrvatski', 'HR', 'latn', acc('č ć đ š ž', QZ))
add('sl', 'Slovenščina', 'SL', 'latn', acc('č š ž', QZ))
add('sq', 'Shqip', 'SQ', 'latn', acc('ë ç'))
add('sv', 'Svenska', 'SV', '', 'q w e r t y u i o p å\na s d f g h j k l ö ä\nz x c v b n m')
add('fi', 'Suomi', 'FI', '', 'q w e r t y u i o p å\na s d f g h j k l ö ä\nz x c v b n m')
add('no', 'Norsk', 'NO', '', 'q w e r t y u i o p å\na s d f g h j k l ø æ\nz x c v b n m')
add('da', 'Dansk', 'DA', '', 'q w e r t y u i o p å\na s d f g h j k l æ ø\nz x c v b n m')
add('is', 'Íslenska', 'IS', '', 'á é í ó ú ý\nq w e r t y u i o p ð\na s d f g h j k l æ ö\nz x c v b n m þ')
add('et', 'Eesti', 'ET', 'latn', 'q w e r t y u i o p ü õ\na s d f g h j k l ö ä\nz x c v b n m š ž')
add('lv', 'Latviešu', 'LV', 'latn', acc('ā č ē ģ ī ķ ļ ņ š ū ž'))
add('lt', 'Lietuvių', 'LT', 'latn', acc('ą č ę ė į š ų ū ž'))
add('id', 'Indonesia', 'ID', '', Q)
add('ms', 'Melayu', 'MS', '', Q)
add('sw', 'Kiswahili', 'SW', '', Q)
add('fil', 'Filipino', 'FIL', '', acc('ñ'))
add('ha', 'Hausa', 'HA', 'latn', acc('ɓ ɗ ƙ ƴ'))
add('yo', 'Yorùbá', 'YO', 'latn', acc('ẹ ọ ṣ à á è é ì í ò ó ú'))
add('vi', 'Tiếng Việt', 'VI', 'latn', 'ă â đ ê ô ơ ư ´ ` ? ~ .\n' + Q, 'Ă Â Đ Ê Ô Ơ Ư ´ ` ? ~ .\n' + Q.upper(), kind='viet')
# ---- Cyrillic, Greek, Armenian, Georgian
add('ru', 'Русский', 'РУ', 'latn', RU + ' ё')
add('uk', 'Українська', 'УК', 'latn', 'й ц у к е н г ш щ з х ї\nф і в а п р о л д ж є\nґ я ч с м и т ь б ю')
add('be', 'Беларуская', 'БЕ', 'latn', 'й ц у к е н г ш ў з х\nф ы в а п р о л д ж э\nя ч с м і т ь б ю ё')
add('bg', 'Български', 'БГ', 'latn', 'я в е р т ъ у и о п ч\nа с д ф г х й к л ш щ\nз ь ц ж б н м ю')
add('sr', 'Српски', 'СР', 'latn', 'љ њ е р т з у и о п ш\nа с д ф г х ј к л ч ћ\nѕ џ ц в б н м ђ ж'.replace('ѕ ', ''))
add('mk', 'Македонски', 'МК', 'latn', 'љ њ е р т ѕ у и о п ш\nа с д ф г х ј к л ч ќ\nз џ ц в б н м ѓ ж')
add('kk', 'Қазақша', 'ҚЗ', 'latn', 'ә і ң ғ ү ұ қ ө һ\n' + RU)
add('ky', 'Кыргызча', 'КЫ', 'latn', 'ң ө ү\n' + RU + ' ё')
add('tg', 'Тоҷикӣ', 'ТҶ', 'latn', 'ғ ӣ қ ӯ ҳ ҷ\n' + RU + ' ё')
add('mn', 'Монгол', 'МН', 'latn', 'ф ц у ж э н г ш ү з к ъ\nй ы б ө а х р о л д п\nя ч ё с м и т ь в ю е щ')
add('el', 'Ελληνικά', 'ΕΛ', 'latn', 'ά έ ή ί ό ύ ώ ϊ ϋ ΐ ΰ\nς ε ρ τ υ θ ι ο π\nα σ δ φ γ η ξ κ λ\nζ χ ψ ω β ν μ', 'Ά Έ Ή Ί Ό Ύ Ώ Ϊ Ϋ\nΣ Ε Ρ Τ Υ Θ Ι Ο Π\nΑ Σ Δ Φ Γ Η Ξ Κ Λ\nΖ Χ Ψ Ω Β Ν Μ')
add('hy', 'Հայերեն', 'ՀԱ', 'latn', 'է թ փ ձ ջ և ր չ ճ ժ ծ\nք ո ե ռ տ ը ւ ի օ պ խ\nա ս դ ֆ գ հ յ կ լ շ\nզ ղ ց վ բ ն մ', punct=', ։')
add('ka', 'ქართული', 'ქა', 'latn', 'ქ წ ე რ ტ ყ უ ი ო პ\nა ს დ ფ გ ჰ ჯ კ ლ\nზ ხ ც ვ ბ ნ მ', '„ “ ჭ ღ თ\nშ ჟ № §\nძ ჩ'.replace(' № §', ''))
# ---- scripts of India: InScript, the layout of the Indian government, the same places in every script
LOW = ['ौ ै ा ी ू ब ह ग द ज ड ़', 'ो े ् ि ु प र क त च ट ॉ', 'ं म न व ल स य ृ']
UP = ['औ ऐ आ ई ऊ भ ङ घ ध झ ढ ञ', 'ओ ए अ इ उ फ ऱ ख थ छ ठ ऑ', 'ँ ण ऴ ळ श ष ऋ ः']
def indic(id, name, key, script, base, digits=True, punct=', .', low3='', up3='', drop='', sub={}):
    def conv(rows):
        out = []
        for r in rows:
            o = []
            for k in r.split():
                c = sub.get(k) or chr(ord(k) - 0x900 + base)
                if len(c) == 1 and U.category(c) == 'Cn': continue
                if c in drop: continue
                o.append(c)
            out.append(o)
        return out
    a, b = conv(LOW), conv(UP)
    a[2] += low3.split(); b[2] += up3.split()
    b[2] = [k for i, k in enumerate(b[2]) if k not in b[2][:i] and k not in b[0] + b[1]]; a[2] = [k for i, k in enumerate(a[2]) if k not in a[2][:i]]
    for r in b: r[:] = [k for k in r if k not in a[0] + a[1] + a[2]]
    j = lambda x: '\n'.join(' '.join(r) for r in x)
    add(id, name, key, script, j(a), j(b), ' '.join(chr(base + 0x66 + i) for i in range(10)) if digits else '', punct)
indic('hi', 'हिन्दी', 'हि', 'deva', 0x900, punct=', ।', drop='ऴऱ', up3='क्ष ज्ञ')
indic('mr', 'मराठी', 'म', 'deva', 0x900, drop='ऴ', up3='क्ष ज्ञ', sub={'ॉ': 'ॅ', 'ऑ': 'ॲ'})
indic('ne', 'नेपाली', 'ने', 'deva', 0x900, punct=', ।', drop='ऴऱळ', up3='क्ष ज्ञ')
indic('sa', 'संस्कृतम्', 'सं', 'deva', 0x900, punct='॥ ।', drop='ऴऱ', up3='ऽ ॐ', sub={'ॉ': 'ॄ', 'ऑ': 'ॠ'})
indic('bn', 'বাংলা', 'বা', 'beng', 0x980, punct=', ।', low3='য়', up3='ৎ ড় ঢ় ক্ষ', sub={'ॉ': '্য'})
indic('as', 'অসমীয়া', 'অ', 'beng', 0x980, punct=', ।', low3='ৱ', up3='ৎ ড় ঢ় ক্ষ', sub={'र': 'ৰ', 'ॉ': '্য'})
indic('pa', 'ਪੰਜਾਬੀ', 'ਪੰ', 'guru', 0xA00, punct=', ।', low3='ੰ ੱ', up3='ਸ਼ ੜ', drop='ਂ')
indic('gu', 'ગુજરાતી', 'ગુ', 'gujr', 0xA80, up3='ક્ષ જ્ઞ')
indic('or', 'ଓଡ଼ିଆ', 'ଓ', 'orya', 0xB00, punct=', ।', low3='ୟ', up3='ଡ଼ ଢ଼ କ୍ଷ')
indic('ta', 'தமிழ்', 'த', 'taml', 0xB80, digits=False, low3='ெ ொ ழ ற ன', up3='எ ஒ ஃ க்ஷ ஸ்ரீ', drop='ௗ')
indic('te', 'తెలుగు', 'తె', 'telu', 0xC00, digits=False, low3='ె ొ', up3='ఎ ఒ ఱ క్ష', drop='ఁ\u0c3c')
indic('kn', 'ಕನ್ನಡ', 'ಕ', 'knda', 0xC80, low3='ೆ ೊ', up3='ಎ ಒ ಕ್ಷ ಜ್ಞ')
indic('ml', 'മലയാളം', 'മ', 'mlym', 0xD00, digits=False, low3='െ ൊ ൽ ൻ', up3='എ ഒ ർ ൾ ൺ', sub={'ऱ': 'റ'}, drop='ഁ')
# ---- Arabic script (right to left)
AR = '٠ ١ ٢ ٣ ٤ ٥ ٦ ٧ ٨ ٩'; FA = '۰ ۱ ۲ ۳ ۴ ۵ ۶ ۷ ۸ ۹'
add('ur', 'اردو', 'اُ', 'arab', 'ق و ع ر ت ے ء ی ہ پ\nا س د ف گ ح ج ک ل\nز ش چ ط ب ن م', 'ؤ ّ ٰ ڑ ٹ َ ئ ِ ۃ ُ\nآ ص ڈ ۂ غ ھ ض خ ً\nذ ژ ث ظ ں ۓ ؟', FA, '، ۔')
add('ar', 'العربية', 'ع', 'arab', 'ض ص ث ق ف غ ع ه خ ح ج\nش س ي ب ل ا ت ن م ك ط\nذ ء ؤ ر ى ة و ز ظ د', 'َ ً ُ ٌ ِ ٍ ْ ّ ـ ؛ ؟\nأ إ آ ئ ٱ پ چ ڤ گ ژ\nلا لأ لإ لآ « »', AR, '، .')
add('fa', 'فارسی', 'فا', 'arab', 'ض ص ث ق ف غ ع ه خ ح ج چ\nش س ی ب ل ا ت ن م ک گ\nظ ط ز ر ذ د پ و ژ ئ', 'َ ِ ُ ً ٍ ٌ ّ ْ ٰ ـ ؛ ؟\nآ أ إ ؤ ة ي ك ء\n« »', FA, '، .')
add('ps', 'پښتو', 'پښ', 'arab', 'ض ص ث ق ف غ ع ه خ ح ج چ\nش س ی ب ل ا ت ن م ک ګ\nئ ې ز ر ذ د ړ و ږ', 'ځ څ ۍ ټ ډ ڼ ښ پ ژ ظ ط ي\nآ أ ء ؤ َ ِ ُ ّ\n؛ ؟ « »', FA, '، .')
add('sd', 'سنڌي', 'سن', 'arab', 'ا ب ٻ ڀ ت ٿ ٽ ٺ ث پ ج\nڄ ڃ چ ڇ ح خ د ڌ ڏ ڊ\nر ڙ ز س ش ع ف ق ڪ', 'ڍ ذ ص ض ط ظ غ ڦ ک گ ڳ\nڱ ل م ن ڻ و ھ ه ء ي\nآ ئ ؤ َ ِ ُ', FA, '، .')
add('ku', 'کوردی', 'کو', 'arab', 'ق و ە ر ت ی ئ ۆ پ\nا س د ف گ ه ژ ک ل\nز خ ج ڤ ب ن م', 'ڕ ێ ۊ ط ع ح غ ث ؤ\nآ ش ذ إ ڵ ص ض ي ك\nچ ظ ة ى « » ؟'.replace('ۊ ', ''), AR, '، .')
add('he', 'עברית', 'אב', 'hebr', "ק ר א ט ו ן ם פ\nש ד ג כ ע י ח ל ך ף\nז ס ב ה נ מ צ ת ץ", '')
# ---- others
add('th', 'ไทย', 'ไท', 'thai', 'ภ ถ ุ ึ ค ต จ ข ช\nๆ ไ ำ พ ะ ั ี ร น ย บ ล\nฟ ห ก ด เ ้ ่ า ส ว ง ฃ\nผ ป แ อ ิ ื ท ม ใ ฝ', 'ู ฿ ฎ ฑ ธ ํ ๊ ณ ฯ\nญ ฐ ฤ ฆ ฏ โ ฌ ็ ๋ ษ ศ ซ\nฅ ฉ ฮ ฺ ์ ฒ ฬ ฦ', '๐ ๑ ๒ ๓ ๔ ๕ ๖ ๗ ๘ ๙')
add('lo', 'ລາວ', 'ລາ', 'lao', 'ຢ ຟ ໂ ຖ ຸ ູ ຄ ຕ ຈ ຂ ຊ ໍ\nົ ໄ ຳ ພ ະ ິ ີ ຮ ນ ຍ ບ ລ\nັ ຫ ກ ດ ເ ້ ່ າ ສ ວ ງ\nຜ ປ ແ ອ ຶ ື ທ ມ ໃ ຝ', 'ຼ ໌ ໊ ໋ ັ້ ັ່ ົ້ ົ່ ິ້ ີ້ ຶ້ ື້\nຽ ຣ ໜ ໝ ໆ ຯ ₭ ໞ ໟ', '໐ ໑ ໒ ໓ ໔ ໕ ໖ ໗ ໘ ໙')
add('km', 'ខ្មែរ', 'ខ្', 'khmr', 'ឆ ឹ េ រ ត យ ុ ិ ោ ផ ៀ ឪ\nា ស ដ ថ ង ហ ្ ក ល ើ ់\nឋ ខ ច វ ប ន ម ុំ ៊', 'ឈ ឺ ែ ឬ ទ ួ ូ ី ៅ ភ ឿ ឧ\nាំ ៃ ឌ ធ អ ះ ញ គ ឡ ោះ ៉\nឍ ឃ ជ េះ ព ណ ំ ុះ ៈ ៌ ៏\nឥ ឦ ឫ ឭ ឮ ឯ ឰ ឱ ឳ ័ ៍ ៗ', '០ ១ ២ ៣ ៤ ៥ ៦ ៧ ៨ ៩', punct='៖ ។')
add('my', 'မြန်မာ', 'မြ', 'mymr', 'ဆ တ န မ အ ပ က င သ စ ဟ ဩ\nေ ျ ိ ် ါ ့ ြ ု ူ း ံ\nဖ ထ ခ လ ဘ ည ာ ရ ယ ဝ', 'ဈ ဣ ၎ ဤ ၌ ဥ ၍ ဿ ဏ ဧ ဪ ၏\nဗ ှ ီ ္ ွ ဲ ဒ ဓ ဂ ဉ ဦ\nဇ ဌ ဃ ဠ ဋ ဍ ဎ', '၀ ၁ ၂ ၃ ၄ ၅ ၆ ၇ ၈ ၉', punct='၊ ။')
SI = ('් ා ැ ෑ ි ී ු ූ ෙ ේ ො ෝ\nක ග ච ජ ට ඩ ත ද න ප බ ම\nය ර ල ව ස හ ළ ණ ශ ෂ ං', 'අ ආ ඇ ඈ ඉ ඊ උ ඌ එ ඒ ඔ ඕ\nඛ ඝ ඡ ඣ ඨ ඪ ථ ධ ඵ භ ඓ ඖ\nඟ ඬ ඳ ඹ ඞ ඤ ඥ ෆ ෛ ෞ ෘ ෲ\nඃ ්‍ර ්‍ය ර්‍ ඍ ඎ ෟ')
add('si', 'සිංහල', 'සිං', 'sinh', *SI)
BO = ('ཀ ཁ ག ང ི ུ ེ ོ ཅ ཆ ཇ ཉ\nཏ ཐ ད ན པ ཕ བ མ འ ཡ ར ལ\nཙ ཚ ཛ ཝ ཞ ཟ ཤ ས ཧ ཨ', 'ྐ ྒ ྔ ྕ ྗ ྙ ཱ ཻ ཽ ཾ ཿ ྃ\nྟ ྡ ྣ ྤ ྥ ྦ ྨ ྱ ྲ ླ ྭ ྷ\nྩ ྫ ྵ ྶ ཊ ཋ ཌ ཎ ཥ ྀ ྄\n༄ ༅ ༔ ༈ ༼ ༽ ྂ ྅ ྚ ྜ ྐྵ', '༠ ༡ ༢ ༣ ༤ ༥ ༦ ༧ ༨ ༩')
add('bo', 'བོད་ཡིག', 'བོད', 'tibt', *BO, punct='་ །')
add('dz', 'རྫོང་ཁ', 'རྫོང', 'tibt', *BO, punct='་ །')
add('am', 'አማርኛ', 'አ', 'ethi', 'ሀ ለ ሐ መ ሠ ረ ሰ ሸ ቀ በ ተ\nቸ ኀ ነ ኘ አ ከ ኸ ወ ዐ ዘ ዠ\nየ ደ ጀ ገ ጠ ጨ ጰ ጸ ፀ ፈ ፐ\nኡ ኢ ኣ ኤ እ ኦ', '', punct='፣ ።', kind='ethi')
add('ko', '한국어', '한', 'kore', 'ㅂ ㅈ ㄷ ㄱ ㅅ ㅛ ㅕ ㅑ ㅐ ㅔ\nㅁ ㄴ ㅇ ㄹ ㅎ ㅗ ㅓ ㅏ ㅣ\nㅋ ㅌ ㅊ ㅍ ㅠ ㅜ ㅡ', 'ㅃ ㅉ ㄸ ㄲ ㅆ ㅛ ㅕ ㅑ ㅒ ㅖ\nㅁ ㄴ ㅇ ㄹ ㅎ ㅗ ㅓ ㅏ ㅣ\nㅋ ㅌ ㅊ ㅍ ㅠ ㅜ ㅡ', kind='hangul')
HI = 'あ か さ た な は ま や ら わ\nい き し ち に ひ み ゆ り を\nう く す つ ぬ ふ む よ る ん\nえ け せ て ね へ め ゛ れ ー\nお こ そ と の ほ も ろ'
add('ja', '日本語 (かな)', 'あ', 'jpan', HI, ''.join(chr(ord(c) + 0x60) if 0x3041 <= ord(c) <= 0x3096 else c for c in HI), punct='、 。', kind='kana', lock=True)
add('ja_kanji', '日本語 (漢字)', '漢', 'jpan', HI, ''.join(chr(ord(c) + 0x60) if 0x3041 <= ord(c) <= 0x3096 else c for c in HI), punct='、 。', kind='kanji', lock=True)
add('zh', '中文 (拼音)', '拼', 'hans', Q, punct='， 。', kind='pinyin')

def cs(s): return '"' + s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n') + '"'
if __name__ == '__main__':
    out = ['/* w_kb_langs.c: keyboards of %d languages. Made by tools/make-keyboards.py, do not edit.' % len(L), ' * Part of zerolag-ui. (c) 2026 Araham Abeddin */', '#include "zl_ui.h"', '']
    for k in sorted({l['kind'] for l in L if l['kind']}): out.append('bool zl_ui_kb_%s(zl_ui_obj *kb, zl_ui_obj *ta, const char *key);' % k)
    for l in L:
        out.append('const zl_ui_kb_lang zl_ui_kb_%s = { "%s", %s, %s,\n\t%s,\n\t%s,\n\t%s, %s, %s, %s };' % (l['id'], l['id'], cs(l['name']), cs(l['key']), cs(l['low']), cs(l['up']) if l['up'] else 'NULL', cs(l['digits']) if l['digits'] else 'NULL', cs(l['punct']), 'zl_ui_kb_' + l['kind'] if l['kind'] else 'NULL', 'true' if l['lock'] else 'false'))
    open(os.path.join(ROOT, 'src/w_kb_langs.c'), 'w').write('\n'.join(out) + '\n')
    if len(sys.argv) > 1:
        open(sys.argv[1], 'w').write('/* © 2026 Araham Abeddin. Licensed under the Apache License 2.0. */\n/* Keyboards of zerolag-ui (tools/make-keyboards.py there): id, name, script font, all their letters. */\nexport const KB_LANGS = ' + json.dumps([[l['id'], l['name'], l['script'], ''.join(dict.fromkeys((l['key'] + l['low'] + l['up'] + l['digits'] + l['punct']).replace(' ', '').replace('\n', '')))] for l in L], ensure_ascii=False, separators=(',', ':')).replace('],[', '],\n\t[') + ';\n')
    print(len(L), 'keyboards:', ' '.join(l['id'] for l in L))
