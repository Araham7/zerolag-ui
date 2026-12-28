# Themes

zerolag-ui comes with **20 ready themes**, and you can switch between them while the app runs, with one call. Each theme also keeps the automatic sizes for the screen (small MCU screen, medium, phone).

![All 20 themes](../screenshots/themes-all.png)

*The same screen in every theme, switched while the app runs (`demos/themes.c`, 240x320 RGB565).*

## Use a theme

```c
zl_ui_use_theme(ZL_UI_THEME_OCEAN);          /* switch now: every widget is re-styled */
```

## Let the user pick

The names come in the same order as the ids, so a dropdown or roller is a whole theme picker:

```c
static void on_pick(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_VALUE_CHANGED) zl_ui_use_theme((uint8_t)zl_ui_get_selected(o));
}
...
zl_ui_obj *dd = zl_ui_dropdown_create(NULL, zl_ui_theme_names(), ZL_UI_THEME_LIGHT);
zl_ui_set_cb(dd, on_pick, NULL);
```

Save the id (one byte) in flash, EEPROM or NVS and call `zl_ui_use_theme(saved)` after `zl_ui_init` to keep the user's choice.

## Change a ready theme, or make your own

```c
zl_ui_theme t;
zl_ui_theme_preset(&t, 240, 320, ZL_UI_THEME_DARK);   /* sizes for this screen + Dark colors */
t.primary = ZL_UI_RGB(255, 120, 0);                    /* your brand color */
t.radius  = 0;                                          /* square corners */
zl_ui_set_theme(&t);
```

`zl_ui_theme` holds: `bg`, `surface`, `surface2`, `primary`, `on_primary` (text on primary), `text`, `muted`, `border`, `success`, `warning`, `danger`, `shadow`, the sizes `radius`, `pad`, `gap`, `border_w`, `shadow_size`, `touch` (smallest touch target), the fonts `small`, `normal`, `large`, `title`, `huge`, and `dark`. The fonts can be [any Google Font](google-fonts.md).

Colors you give a widget yourself with `zl_ui_set_bg`, `zl_ui_set_text_color`... are replaced at a theme switch. Those of `zl_ui_set_color()` stay ([colors of the parts](widgets.md#things-all-widgets-share)). For chart series use `ZL_UI_COLOR_PRIMARY` to follow the theme.

**Cost:** the 20 themes are about 1.6 KB of flash (a table of colors, Cortex-M4). `zl_ui_theme_names()` keeps its text in a 320-byte RAM buffer, only if you call it. A switch re-styles every object and redraws the screen once.

## The 20 themes

| # | Theme | Id | | # | Theme | Id |
|---|---|---|---|---|---|---|
| 0 | Light | `ZL_UI_THEME_LIGHT` | | 10 | Ember | `ZL_UI_THEME_EMBER` |
| 1 | Dark | `ZL_UI_THEME_DARK` | | 11 | Arctic | `ZL_UI_THEME_ARCTIC` |
| 2 | AMOLED black | `ZL_UI_THEME_AMOLED` | | 12 | Paper | `ZL_UI_THEME_PAPER` |
| 3 | High contrast | `ZL_UI_THEME_HIGH_CONTRAST` | | 13 | Retro terminal | `ZL_UI_THEME_RETRO` |
| 4 | ZeroLag | `ZL_UI_THEME_ZEROLAG` | | 14 | Mono | `ZL_UI_THEME_MONO` |
| 5 | Ocean | `ZL_UI_THEME_OCEAN` | | 15 | Rose | `ZL_UI_THEME_ROSE` |
| 6 | Deep sea | `ZL_UI_THEME_DEEP_SEA` | | 16 | Lavender | `ZL_UI_THEME_LAVENDER` |
| 7 | Forest | `ZL_UI_THEME_FOREST` | | 17 | Grape night | `ZL_UI_THEME_GRAPE_NIGHT` |
| 8 | Night forest | `ZL_UI_THEME_NIGHT_FOREST` | | 18 | Coffee | `ZL_UI_THEME_COFFEE` |
| 9 | Sunset | `ZL_UI_THEME_SUNSET` | | 19 | Mint | `ZL_UI_THEME_MINT` |

## Each theme

| | | | |
|---|---|---|---|
| ![Light](../screenshots/theme-00.png) | ![Dark](../screenshots/theme-01.png) | ![AMOLED black](../screenshots/theme-02.png) | ![High contrast](../screenshots/theme-03.png) |
| 0: Light | 1: Dark | 2: AMOLED black | 3: High contrast |
| ![ZeroLag](../screenshots/theme-04.png) | ![Ocean](../screenshots/theme-05.png) | ![Deep sea](../screenshots/theme-06.png) | ![Forest](../screenshots/theme-07.png) |
| 4: ZeroLag | 5: Ocean | 6: Deep sea | 7: Forest |
| ![Night forest](../screenshots/theme-08.png) | ![Sunset](../screenshots/theme-09.png) | ![Ember](../screenshots/theme-10.png) | ![Arctic](../screenshots/theme-11.png) |
| 8: Night forest | 9: Sunset | 10: Ember | 11: Arctic |
| ![Paper](../screenshots/theme-12.png) | ![Retro terminal](../screenshots/theme-13.png) | ![Mono](../screenshots/theme-14.png) | ![Rose](../screenshots/theme-15.png) |
| 12: Paper | 13: Retro terminal | 14: Mono | 15: Rose |
| ![Lavender](../screenshots/theme-16.png) | ![Grape night](../screenshots/theme-17.png) | ![Coffee](../screenshots/theme-18.png) | ![Mint](../screenshots/theme-19.png) |
| 16: Lavender | 17: Grape night | 18: Coffee | 19: Mint |

## Alerts, big numbers and scroll bars in every theme

The alert banners mix their color (`primary`, `success`, `warning`, `danger`) into the theme's `surface`, and a blinking one picks black or white text, whichever reads better on the full color.

![Alert banners, big number and scroll bar in all 20 themes](../screenshots/notices-themes.png)

## The app shell in every theme

![App bar, settings rows and bottom navigation in all 20 themes](../screenshots/shell-themes.png)

## Tanks, alarms and the log in every theme

A tank takes `primary`, `danger` below the low limit and `warning` above the high one. The log mixes `success`, `warning` and `danger` a little with the text color, so that thin letters stay readable on every surface.

![Tanks, alarm list and log view in all 20 themes](../screenshots/panel-themes.png)

## Your own icons in every theme

Icons made from React icons or SVG files take the color of the text around them ([react-icons.md](react-icons.md)).

![Icons from SVG files in all 20 themes](../screenshots/svg-icons-themes.png)

## Drive panel and strip chart in every theme

The four traces of a scope take `primary`, `warning`, `success` and `danger`; give a trace its own color with `zl_ui_scope_trace_color`.

![Drive panel and strip chart in all 20 themes](../screenshots/drive-themes.png)

## The lite edition (1-bit OLED)

A 1-bit screen has only two colors, so the lite edition has its own small style options instead (inverted screen and the OLED contrast). See [lite.md](lite.md).

## Icons in every theme

The [icon set](icons.md) has no colors of its own: an icon takes the text or accent color of its widget, and the light fill inside it is the same color at 28%. So it fits all 20 themes.

![Icons in the 20 themes](../screenshots/icons-themes.png)
