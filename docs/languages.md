# Languages: Hindi, Urdu, Bangla, English and the world

zerolag-ui draws text in many languages and scripts with **its own code**: no HarfBuzz, no FreeType, no ICU, no font library at run time. A label, button, list or any other widget takes text in any of these languages, and one line may mix them.

| | |
|---|---|
| ![Hindi](../screenshots/lang-01-hindi.png) | ![Urdu](../screenshots/lang-03-urdu.png) |
| ![Bangla](../screenshots/lang-02-bangla.png) | ![20 languages](../screenshots/lang-04-world.png) |
| ![Urdu Nastaliq](../screenshots/lang-05-nastaliq.png) | ![Chinese, Japanese, Korean](../screenshots/lang-06-cjk.png) |
| ![Thai](../screenshots/lang-07-thai.png) | ![Sinhala, Burmese, Khmer, Lao, Tibetan](../screenshots/lang-08-southeast.png) |

## Use it

```c
#include "zl_ui.h"

zl_ui_init(&disp, pool, sizeof pool);
zl_ui_font_add(&zl_ui_font_deva_16);   /* Hindi, Marathi, Nepali, Sanskrit */
zl_ui_font_add(&zl_ui_font_beng_16);   /* Bangla, Assamese */
zl_ui_font_add(&zl_ui_font_arab_16);   /* Urdu, Arabic, Persian (right to left) */

zl_ui_obj *scr = zl_ui_screen();
zl_ui_label_create(scr, "नमस्ते! आपका स्वागत है। English भी चलेगी");
zl_ui_button_create(scr, "ठीक है");
zl_ui_label_create(scr, "اردو دائیں سے بائیں لکھی جاتی ہے");
zl_ui_label_create(scr, "আমার সোনার বাংলা");
```

That is all. Nothing else changes in your app:

- Each character takes the **added font that has it**, with the size closest to the widget's own font. So a 16 px label uses `deva_16`, a 28 px title uses `deva_28`.
- English and digits stay in the widget's normal font.
- Hindi conjuncts (क्ष, त्र, ज्ञ, श्री, द्ध), half forms, reph (र्), matras (कि, की, कु, कृ, कै, कौ), nukta (क़, ज़), anusvara and chandrabindu (कं, कँ) are formed by the font's own rules, like a phone or a browser does.
- Urdu and Arabic letters join (isolated, start, middle, end forms), harakat sit on the letters, and the line goes **right to left**. A right-to-left paragraph is right aligned by itself, and numbers and English words inside it stay left to right (Unicode bidi).
- Lines wrap at spaces. Chinese and Japanese also wrap between characters, but never before 。、，！？ or small kana and never after an opening bracket; Korean wraps at spaces, as Korean books do. **Thai** writes no spaces between words: call `zl_ui_use_thai_words();` once and Thai lines break between words, found with a word list of 26,383 Thai words (from ICU). Without it, Thai lines still never break inside a letter cluster (before a vowel sign or tone mark).
- **Urdu in Nastaliq** (the usual calligraphic style): use `zl_ui_font_nast_20` for Urdu text, for example `zl_ui_set_font(label, &zl_ui_font_nast_20);`, or add it with `zl_ui_font_add()` instead of the Naskh font. English words and numbers in that text come from the theme's normal fonts by themselves.
- **Chinese, Japanese, Korean**: `zl_ui_font_add(&zl_ui_font_hans_16);` and so on. The repo has `zl_ui_font_hans_16` (simplified Chinese, the 3755 common characters of GB 2312 level 1), `zl_ui_font_jpan_16` (kana and the 2965 kanji of JIS X 0208 level 1) and `zl_ui_font_kore_16` (the 2350 Hangul syllables of KS X 1001), made from Noto Sans CJK. Add the one your language needs: the same Han character is drawn a bit differently in Chinese and Japanese, and the first added font wins. Or make a small font from your app's text (`--text`, below): the demo's CJK fonts hold about 50 to 90 characters each, 5 to 11 KB per size.
- Want every language at once (a phone or Linux app)? `zl_ui_font_add_world();` adds all 30 fonts below.

Before the first `zl_ui_font_add()` nothing of this runs or is linked, and plain English text is drawn exactly as before (same pixels, same speed).

## Scripts and fonts that come with zerolag-ui

| Script | Languages | Font (C name) | Sizes |
|---|---|---|---|
| Devanagari | Hindi, Marathi, Nepali, Sanskrit, Konkani, Maithili | `zl_ui_font_deva_*` (Noto Sans Devanagari) | 14, 16, 20, 28 |
| Bengali | Bangla, Assamese, Manipuri | `zl_ui_font_beng_*` (Noto Sans Bengali) | 14, 16, 20, 28 |
| Arabic (Naskh) | Urdu, Arabic, Persian, Pashto, Sindhi, Kashmiri | `zl_ui_font_arab_*` (Noto Naskh Arabic) | 14, 16, 20, 28 |
| Arabic (Nastaliq) | Urdu | `zl_ui_font_nast_20` (Noto Nastaliq Urdu) | 20 |
| Latin extended, Greek, Cyrillic, Armenian, Georgian | Vietnamese, Turkish, Polish, Russian, Ukrainian, Greek, Armenian, Georgian... | `zl_ui_font_latn_*` (DejaVu Sans) | 14, 16, 20 |
| Gurmukhi | Punjabi | `zl_ui_font_guru_16` | 16 |
| Gujarati | Gujarati | `zl_ui_font_gujr_16` | 16 |
| Odia | Odia | `zl_ui_font_orya_16` | 16 |
| Tamil | Tamil | `zl_ui_font_taml_16` | 16 |
| Telugu | Telugu | `zl_ui_font_telu_16` | 16 |
| Kannada | Kannada | `zl_ui_font_knda_16` | 16 |
| Malayalam | Malayalam | `zl_ui_font_mlym_16` | 16 |
| Hebrew | Hebrew, Yiddish | `zl_ui_font_hebr_16` | 16 |
| Thai | Thai | `zl_ui_font_thai_*` | 16, 20, 28 |
| Lao | Lao | `zl_ui_font_lao_16` | 16 |
| Khmer | Khmer (Cambodian) | `zl_ui_font_khmr_16` | 16 |
| Myanmar | Burmese, Mon, Shan, Karen | `zl_ui_font_mymr_16` | 16 |
| Sinhala | Sinhala | `zl_ui_font_sinh_16` | 16 |
| Tibetan | Tibetan, Dzongkha | `zl_ui_font_tibt_16` (Noto Serif Tibetan): all letter stacks of Tibetan and Dzongkha spelling and common Sanskrit ones, not the thousands of old texts | 16 |
| Ethiopic | Amharic, Tigrinya | `zl_ui_font_ethi_16` | 16 |
| Chinese, Japanese, Korean | Mandarin (simplified), Japanese, Korean | `zl_ui_font_hans_16`, `zl_ui_font_jpan_16`, `zl_ui_font_kore_16` (Noto Sans CJK); small `*_demo_16` / `*_demo_20` fonts with only the demo's text | 16 (any with the tool) |

English and basic Latin are in the normal fonts (`zl_ui_font_12` ... `zl_ui_font_40`).

### Any other font, size or script

**A Google Font?** `tools/google-font.py "Hind Siliguri" 16` downloads it by name and does everything below for you: [google-fonts.md](google-fonts.md).

`tools/make-fonts.sh` makes every font in `src/fonts/` again from the Noto and DejaVu `.ttf` files. Make one yourself from any `.ttf` / `.otf` font (needs Python with `fonttools` and `freetype-py`, only on your PC):

```sh
tools/make-script-font.py NotoSansDevanagari-Regular.ttf deva deva 24          # adds src/fonts/script_deva_24.c
tools/make-script-font.py NotoSansCJK-Regular.ttc#2 hans hans 16               # font 2 of a collection
```

Arguments: the font file, the script (`deva beng guru gujr orya taml telu knda mlym arab hebr thai lao khmr mymr sinh tibt ethi latn hans hant jpan kore`), a name, and one or more pixel sizes; `--out DIR` writes somewhere else than `src/fonts`, `--text FILE` keeps only the text of your app (below). The tool writes the glyph pictures (4-bit, antialiased, packed) and the font's own shaping rules (OpenType GSUB, GPOS and GDEF) into zerolag-ui's own compact table format. The shaper in `src/zl_ui_shape.c` reads those tables at run time. A font for a script that the list above does not have works when its rules use the same OpenType steps (simple scripts like Greek, Cyrillic or Hebrew always do).

## How it works

```mermaid
flowchart LR
    T["UTF-8 text"] --> P["Pick a font<br/>per character"]
    P --> B["Bidi levels<br/>(right to left)"]
    B --> R["Runs: same font,<br/>same direction"]
    R --> S{"Script"}
    S -- "Hindi, Bangla,<br/>Tamil ..." --> I["Indic syllables,<br/>reph, matra order"]
    S -- "Urdu, Arabic" --> A["Joining forms<br/>isol / init / medi / fina<br/>Nastaliq: cursive chain"]
    S -- "Burmese, Khmer,<br/>Sinhala, Tibetan" --> K["Clusters, left vowels,<br/>stacked letters"]
    S -- "others" --> O["Marks in order"]
    I --> G["Font rules<br/>GSUB: conjuncts, ligatures<br/>GPOS: kerning, marks"]
    A --> G
    K --> G
    O --> G
    G --> V["Visual order"] --> D["Draw glyphs<br/>(CPU or GPU)"]
```

1. **Font per character**: the widget's font first, then the added fonts.
2. **Bidi**: a subset of the Unicode bidi algorithm (rules W1 to W7, N1, N2, I1, I2, L1, L2 and mirrored brackets) gives each character a level, so right-to-left and left-to-right parts are put in the right visual order.
3. **Script steps**: for Indic scripts the text is split into syllables, the base consonant, reph and pre-base matra are found and moved as the OpenType Indic specification says; for Arabic each letter gets its joining form; marks are put in canonical order.
4. **Font rules**: the font's GSUB lookups (types 1 to 6 and 8) and GPOS lookups (types 1 to 8, with cursive attachment for Nastaliq, where each letter hangs on the next one and the word steps down diagonally) are applied, feature by feature, in the font's own order.
5. **Draw**: the glyphs go to the same glyph drawer as normal text, so they work with the CPU renderer and the GPU renderers ([docs/gpu.md](gpu.md)).

The library has no list of conjuncts or words of its own: all of it comes from the font's rules plus the Unicode tables in `src/zl_ui_unidata.c` (made from the Unicode Character Database by `tools/make-unidata.py`). So it is not tied to one font or one language.

## How it is checked

`tools/shape-check.py` shapes word lists (`tests/text/*.txt`) with zerolag-ui and with HarfBuzz and compares glyph by glyph (positions within 1 px). **HarfBuzz is used only in this test tool, never in zerolag-ui.** Results at 16 px on the Noto fonts:

| Script | Real words, same as HarfBuzz | Random syllables, same as HarfBuzz |
|---|---|---|
| Hindi (Devanagari) | **102 / 102** | 400 / 400 (1907 / 2000 on very unusual strings) |
| Bangla | **83 / 83** | 399 / 400 |
| Urdu and Arabic (with harakat), Naskh | **70 / 70** | |
| Urdu Nastaliq (20 px) | **70 / 70** | |
| Hebrew | 10 / 10 | |
| Tamil, Telugu, Kannada, Malayalam, Gujarati, Punjabi, Odia | 15 to 18 each, all same | Punjabi, Gujarati, Malayalam 600 / 600; Telugu 575, Odia 512, Kannada 431, Tamil 389 of 600 |
| Thai | 15 / 15 | |
| Lao | 3000 / 3000 words of a dictionary | |
| Khmer | 2997 / 3000 (the other three are misspelled) | |
| Burmese | 2992 / 2995 (the other three are misspelled) | |
| Sinhala | **71 / 71** | 1500 / 1500 |
| Tibetan, Dzongkha | **43 / 43** | |

The random strings that differ are rare mark orders (two different vowel signs or candrabindu after other marks, Tamil anusvara spacing, two Kannada length marks), not normal words.

`tests/test_shape.c` (run by `make test`) keeps a set of these results and the bidi order of a mixed Urdu and English line, so a change that breaks them fails the tests.

Speed on a PC (x86, -O2), whole 480x800 screen with the text pages above: Hindi 2.7 ms, Bangla 2.0 ms, Urdu 1.0 ms, 20 languages 1.6 ms, Urdu Nastaliq 9.3 ms (Nastaliq has about 200 rules, many more than Naskh). When you change one label, only that label is drawn and shaped again.

The same check on 36 fonts from Google Fonts (12 scripts, also fonts with only the first generation of Indic rules, such as Rozha One and Ramabhadra): 1908 of 1909 words the same.

## Flash size

A script font has two parts: `script_deva.c` holds its code points and shaping rules, and is **shared by all sizes**; `script_deva_16.c` holds the 16 px glyph pictures, **packed** (runs of empty and full pixels are stored as one byte, which saves 15 to 30 %). The drawing code unpacks one glyph row at a time, so it needs no extra RAM. Sizes of the data (x86 -Os; about the same on any CPU):

| Part | Flash |
|---|---|
| Shaper + bidi + Unicode tables (`zl_ui_shape.c`, `zl_ui_unidata.c`) | about 32 KB |
| Hindi: rules + 14 / 16 / 20 / 28 px | 63 KB + 48 / 58 / 84 / 129 KB |
| Bangla: rules + 14 / 16 / 20 / 28 px | 22 KB + 40 / 48 / 69 / 108 KB |
| Urdu/Arabic Naskh: rules + 14 / 16 / 20 / 28 px | 31 KB + 46 / 52 / 67 / 103 KB |
| Urdu Nastaliq: rules + 20 px | 399 KB + 74 KB |
| Thai, Hebrew 16 px with rules | 11, 11 KB |
| Lao, Sinhala, Khmer, Burmese 16 px with rules | 12, 32, 52, 105 KB |
| Tibetan 16 px with rules | 405 KB (a font with only your text is far smaller) |
| Chinese / Japanese / Korean 16 px, common sets | 495 / 411 / 271 KB |
| Thai word list (`zl_ui_use_thai_words()`, linked only if you call it) | 135 KB |
| All fonts (`zl_ui_font_add_world()` and Nastaliq) | about 2.3 MB |

### A font with only your app's text (the big saving)

A product shows a known set of words. Give the font tool your source file (or any text file) and it keeps only what that text needs:

```sh
tools/make-script-font.py NotoSansDevanagari-Regular.ttf deva app_deva 16 20 --text src/screens.c
```

It shapes every string of the file (and each word alone, because a label may wrap at any space) with zerolag-ui's own shaper on the whole font, notes **every glyph the rules use on the way**, and keeps only those glyphs and the rules between them. Then it shapes the same text again with the new font and **checks that the result is exactly the same**; if not, it stops with an error instead of writing a wrong font. Use the new font like any other: `zl_ui_font_add(&zl_ui_font_app_deva_16);`.

With the strings of `demos/languages.c` (5 pages of text):

| Font | Whole font | Only the app's text |
|---|---|---|
| Hindi, rules + 14, 16, 20, 28 px | 382 KB | **39 KB** |
| Bangla, rules + 16, 20 px | 139 KB | **16 KB** |
| Urdu Nastaliq, rules + 20 px | 473 KB | **97 KB** |

A character that is not in the text then shows as missing, so make the font again when the text changes (a line in your build can do it).

So on an ESP32 or STM32: use `--text` fonts for the product, or add only the one or two whole scripts that the product needs. On a phone, a Raspberry Pi or ZeroLag OS, add them all. The lite edition for Arduino Uno does not have this (2 KB RAM).

## What does not work yet

Honest list, so you know before you build on it:

- **Chinese, Japanese, Korean** fonts come at 16 px only (270 to 500 KB of flash each); other sizes with the tool. Only the common characters are in them (GB 2312, JIS X 0208, KS X 1001 level 1); rare characters need `--text` or a bigger set. Traditional Chinese (script `hant`, the common characters of Big5) does not come ready in the repo; make it with the tool. No vertical text.
- **Thai** words that are not in the word list (new words, names) are kept whole and break only at their letter clusters. Lao, Khmer and Burmese (also written without spaces) have no word list: Burmese breaks between syllables, Lao and Khmer between letter clusters, which can be inside a word.
- **Bidi**: no explicit embedding or isolate characters (U+202A to U+202E, U+2066 to U+2069). Normal mixed text works.
- One line is shaped up to 256 characters (`ZL_UI_SHAPE_MAX` in `src/zl_ui_conf.h`).
- Text editing (text area, keyboard) moves the cursor by characters, not by syllables, for complex scripts.
- Fonts are pictures at fixed sizes: for another size, make another font with the tool.
- Not yet tried on a real board or a real GPU (like the rest, see the README).

## Fonts and credit

The script fonts are made from fonts by other people and keep their own licenses:

- **Noto Sans CJK** (Chinese, Japanese, Korean) by Adobe and Google: SIL Open Font License 1.1 (same license file).
- **Noto** fonts (Noto Sans Devanagari, Bengali, Gurmukhi, Gujarati, Oriya, Tamil, Telugu, Kannada, Malayalam, Sinhala, Myanmar, Khmer, Lao, Hebrew, Thai, Ethiopic, Noto Serif Tibetan, Noto Naskh Arabic and Noto Nastaliq Urdu) by Google and the Noto project: SIL Open Font License 1.1, [src/fonts/LICENSE-Noto-OFL.txt](../src/fonts/LICENSE-Noto-OFL.txt).
- **DejaVu Sans** (Latin extended, Greek, Cyrillic, Armenian, Georgian): Bitstream Vera license, [src/fonts/LICENSE-DejaVu.txt](../src/fonts/LICENSE-DejaVu.txt).

The Unicode tables come from the Unicode Character Database, and the Thai word list (`src/zl_ui_thai_words.c`, made by `tools/make-thai-words.py`) from ICU's `thaidict.txt` (Copyright Unicode, Inc. and others; IBM, Apple and others): both Unicode License V3, [src/LICENSE-Unicode.txt](../src/LICENSE-Unicode.txt). The shaper, the table format and the tools are zerolag-ui's own code, written from the OpenType and Unicode specifications.
