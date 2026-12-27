# React icons and SVG files as icons

`tools/svg-icons.py` turns any icon of [React Icons](https://react-icons.github.io) (about 50,000 icons of 31 packs: Font Awesome, Material Design, Lucide, Tabler, Bootstrap...), or your own SVG file, into a C file that zerolag-ui draws. It runs on your PC and needs only Python 3. The board gets a small table of pixels; there is no React, no JavaScript and no SVG code on it.

![Icons made from SVG files in the app bar, list, tiles, button, text and bottom navigation](../screenshots/phone-svg-icons.png)

The icons in this picture are our own drawings (`demos/svg/*.svg`), made with the same tool. **Icons of other packs are not in this repository.** You convert the ones you want on your own PC.

```mermaid
flowchart LR
    N["React icon name<br/>LuHouse"] --> P["react-icons package<br/>downloaded once, checked"]
    F["Your file<br/>logo.svg"] --> D
    P --> D["svg-icons.py draws it<br/>at 16, 24... px"]
    D --> A["app_icons.c + .h<br/>icon font, any theme color"]
    D --> B["--color<br/>color pictures"]
    D --> C["--lite<br/>1-bit pictures for the Uno"]
```

## Use it

1. Find a name on the [React Icons site](https://react-icons.github.io), or here:

   ```sh
   tools/svg-icons.py --find wifi
   ```

2. Make a set with a name, the sizes and the icons:

   ```sh
   tools/svg-icons.py app_icons 16,24 LuHouse MdWifi fa6/FaGear logo.svg
   ```

3. Put `app_icons.c` and `app_icons.h` in your project:

   ```c
   #include "app_icons.h"

   zl_ui_icons_add(&app_icons_16);                       /* once, after zl_ui_init() */
   zl_ui_icons_add(&app_icons_24);

   zl_ui_bottomnav_add(nav, APP_ICONS_LU_HOUSE, "Home"); /* every widget with an icon */
   zl_ui_button_create(p, APP_ICONS_MD_WIFI "  Connect"); /* and every text */
   zl_ui_icon_create(p, APP_ICONS_FA_GEAR, &app_icons_24);
   ```

An icon takes the color of its text, so all 20 themes work. When you add several sizes, each widget takes the one closest to its font.

![The same page in all 20 themes](../screenshots/svg-icons-themes.png)

`FaGear` alone gives an error when two packs have that name; the message shows what to write (`fa/...` or `fa6/...`).

| Option | What it does |
|---|---|
| `--out DIR` | write there instead of this folder |
| `--color` | keep the colors: `zl_ui_image_create(p, &app_icons_fc_calendar_48)`; 4 bytes per pixel (48 px: 9 KB) |
| `--lite` | 1-bit pictures for [zerolag-ui-lite](lite.md): `zll_icon(&o, 0, 0, APP_ICONS_LU_HOUSE_16)`; 16 px: 32 bytes |
| `--start F100` | first code point. Two sets in one app need different ones; the default is F000 |
| `--license "..."` | the license of your SVG files, written into the C file |
| `--package FILE` | a react-icons `.tgz` you already have, no download |

Flash: about 100 bytes for a 16 px icon, 200 for 24 px and 300 for 32 px. All icons of a set are linked together, so put only the ones you use in it.

## Licenses

Each pack has its own license. The tool prints it and writes it at the top of the `.c` file; follow it when you ship the icons. In short: MIT, ISC and Apache packs want their license text kept, CC BY packs (Font Awesome, Game Icons) want the maker named in your product, and Typicons is CC BY-SA. Company logos (Simple Icons, many `Fa` and `Gr` icons) are also trademarks of those companies.

The package is [react-icons](https://github.com/react-icons/react-icons) 5.7.0 (MIT) from the npm registry, 23 MB, kept in `~/.cache/zerolag-ui`. The tool checks its SHA-512 and only reads the icon data in it; none of its code runs. The SVG reader and the drawing code are zerolag-ui's own.

## What works, and how it was checked

- Paths with every command, rectangles, circles, ellipses, lines, polygons, groups, `<use>`, fills (nonzero, evenodd), strokes with every cap and join, opacity, transforms, clip paths and masks.
- All 50,939 icons of the package were drawn at 16 px. 61 come out empty (60 that the package marks as "no fill", and `VscBlank`, which is meant to be empty); Chromium shows nothing for them either, and the tool says so.
- 927 icons from all packs were compared with Chromium at 48 px: half of them differ by less than 0.4% on average over the pixels, the worst by 1.3% (the edges are smoothed a little differently).
- `tests/svg-icons-test.py` (tool) and `tests/test_svg_icons.c` (icons in widgets) run with `make test`.

Limits: a gradient becomes one color; filters (blur, shadow), text, pictures inside the SVG, dashes and CSS `<style>` blocks are left out, with a warning. An icon with several colors becomes one flat shape unless you use `--color`. Sizes go from 8 to 128 px. Below 16 px, thin outline icons get pale; filled ones read better.

The demo page is `demos/svg_icons.c`; `demos/svg/make.sh` makes its icon files again.
