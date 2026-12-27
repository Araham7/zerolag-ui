# Google Fonts: any font by its name

Give a font's name from [fonts.google.com](https://fonts.google.com) and the sizes you need. `tools/google-font.py` downloads it and writes C files for zerolag-ui. This happens on your PC; the board gets only the C files and never needs the internet or a font library.

| | | |
|---|---|---|
| ![Latin fonts](../screenshots/google-fonts-1-latin.png) | ![Hindi, Bangla, Urdu, Telugu, Kannada fonts](../screenshots/google-fonts-2-scripts.png) | ![Every widget in Poppins](../screenshots/google-fonts-3-widgets.png) |

## Use it

```sh
pip install pillow fonttools freetype-py                 # once, on your PC
tools/google-font.py Poppins 16 20 28                    # font name, then sizes in pixels
```

```c
#include "zl_ui.h"
#include "fonts/font_poppins.h"

zl_ui_set_font(label, &zl_ui_font_poppins_20);           /* one widget */

zl_ui_theme t = *zl_ui_theme_get();                      /* or the whole app */
t.small = t.normal = &zl_ui_font_poppins_16;
t.large = &zl_ui_font_poppins_20;
t.title = t.huge = &zl_ui_font_poppins_28;
zl_ui_set_theme(&t);

zl_ui_font_add(&zl_ui_font_poppins_deva_16);             /* Hindi in Poppins too */
```

The files go to `src/fonts/`, so every build (Make, CMake, ESP-IDF, Arduino) picks them up; only the fonts you use are linked. Symbols such as `ZL_UI_SYM_HOME`, and any other character the font does not have, come from the built-in font of the closest size. A ready theme (`zl_ui_use_theme`) brings its own fonts, so set yours again after it.

| Option | Does |
|---|---|
| `--info` | shows the font's weights, styles and scripts, writes nothing |
| `--weight 700`, `--italic` | another weight or style: `zl_ui_font_poppins_700_16`, `zl_ui_font_poppins_italic_16` |
| `--text app.c` | keeps only the characters your app shows (digits always stay): the smallest result |
| `--script latin,deva` | only these scripts; without it, every script the font has |
| `--name NAME` | another C name |
| `--out DIR` | another folder |

```mermaid
flowchart LR
    N["Font name + sizes"] --> D["Download from<br/>Google Fonts"]
    D --> L["Latin, digits, signs<br/>make-font.py"]
    D --> S["Hindi, Urdu, Thai, CJK ...<br/>make-script-font.py"]
    D --> C["The font's license"]
    L --> H["font_NAME.h<br/>+ C files"]
    S --> H
    H --> B["Your app"]
```

## Flash

Poppins at 16 px: Latin 16 KB; Hindi 79 KB plus 22 KB of rules shared by all sizes. With `--text demos/google_fonts.c`: Latin 5 KB, Hindi 3 KB plus 2 KB. On a microcontroller, use `--text`.

## What works and what does not

- **Scripts**: Latin, Greek, Cyrillic, Devanagari, Bengali, Gurmukhi, Gujarati, Odia, Tamil, Telugu, Kannada, Malayalam, Arabic and Urdu (Naskh and Nastaliq), Hebrew, Thai, Ethiopic, Chinese, Japanese, Korean. Other scripts of a font (Khmer, Lao, Burmese, Sinhala...) are left out, with a note.
- **Checked**: 36 fonts of 12 scripts (Poppins, Mukta, Tiro Bangla, Galada, Amiri, Cairo, Gulzar, Catamaran, Kanit...) shape 1908 of 1909 test words the same as HarfBuzz. Another 36 (Roboto, Inter, Lobster, Noto Sans JP...) were converted and compiled. The rest of Google's catalog is not tried one by one; a font whose rules cannot be converted stops with an error, it is not written wrong.
- **Not possible**: color fonts (Noto Color Emoji, Nabla) and icon fonts (Material Symbols).
- Latin letters have no kerning pairs and no ligatures (for example `=>` in Fira Code stays two signs).
- Fonts are pictures at fixed sizes: run the tool again for another size. Very big sizes (above about 100 px) can be refused.
- Some Nastaliq fonts carry very large rules (all of Gulzar is 2.5 MB; with `--text` 65 KB for the demo's words).

## License of the fonts

Every font keeps its own license (most are SIL Open Font License 1.1). The tool saves it as `LICENSE-FONT.txt` and writes the credit in each C file: ship the license text with your product. Some licenses reserve the font's name; the tool tells you, and `--name` gives your copy another one.

The demo fonts in `demos/fonts/` (made by `demos/fonts/make.sh`) are Poppins and Rozha One (Indian Type Foundry), Pacifico, Bebas Neue (Dharma Type), JetBrains Mono, Tiro Bangla and Tiro Kannada (Tiro Typeworks), Gulzar, and Ramabhadra (Silicon Andhra), all under the SIL Open Font License 1.1, with the full texts next to them.
