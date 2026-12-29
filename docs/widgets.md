# Widgets

zerolag-ui has **93 widgets** (counted from the code, the plain container included). All of them are in `src/zl_ui.h`; this page lists them by group with the picture of the gallery page that shows them (`make screens` draws these pictures again).

Want to try a screen layout with the mouse first? Use [zerolag-ui Studio](https://github.com/Araham7/zerolag-ui-studio), the drag and drop designer for these widgets, in the browser.

Every create function takes the parent first. `NULL` as parent means the active screen.

## Things all widgets share

```c
zl_ui_set_size(o, ZL_UI_FILL, ZL_UI_CONTENT);     /* px, ZL_UI_PCT(n), ZL_UI_FILL, ZL_UI_CONTENT */
zl_ui_set_at(o, ZL_UI_AT_BOTTOM_RIGHT, -8, -8);   /* place on its own inside the parent */
zl_ui_set_cb(o, my_cb, my_data);                  /* events: CLICKED, VALUE_CHANGED, LONG_PRESSED... */
zl_ui_set_hidden(o, true);
zl_ui_set_flag(o, ZL_UI_DISABLED, true);
zl_ui_set_bg(o, ZL_UI_RGB(30, 90, 200), 255);     /* style setters: bg, gradient, border, radius, */
zl_ui_set_text_color(o, 0xffffff);                /* pad, text color, font, align, accent, opa, shadow */
zl_ui_obj_del(o);                                 /* also safe inside callbacks */
zl_ui_obj_clean(o);                               /* delete all children, e.g. to rebuild a screen from a timer */
```

Text in every widget (labels, buttons, lists, dropdown, tabs, menus, tables...) can be in any language once its script font is added with `zl_ui_font_add()`: Hindi, Bangla, Urdu (right to left), Tamil, Thai, Russian and more, also mixed in one string. See [languages.md](languages.md). For another look, use [any Google Font](google-fonts.md). The text area and keyboard take such text too, but the cursor moves by characters, not by syllables.

**Text color.** `zl_ui_set_text_color()` works on every widget that has text: labels, buttons, lists, menus, tables, calendar, clock, app bar, machine panels... The widgets inside it use the color too, unless they have their own, so one call on a list colors all its rows, and one on a container all its labels. Small gray texts (`muted`), warnings and selected parts keep the theme's colors. A theme switch puts the theme's color back; `zl_ui_set_color(o, ZL_UI_C_TEXT, c)` stays.

```c
zl_ui_set_text_color(title, 0xff8800);            /* one label */
zl_ui_set_text_color(list, 0x38bdf8);             /* every row of a list */
```

**Colors of the parts.** `zl_ui_set_color()` gives one part of one widget its own color. The widget and everything inside it use it; all other widgets keep the theme.

```c
zl_ui_set_color(slider, ZL_UI_C_PRIMARY, 0xff8800);   /* filled part */
zl_ui_set_color(slider, ZL_UI_C_TRACK,   0x333333);   /* empty part  */
zl_ui_set_color(slider, ZL_UI_C_KNOB,    0xffe0b0);   /* knob        */
zl_ui_set_color(btn,    ZL_UI_C_BACK,    0x8b5cf6);   /* a button's face */
zl_ui_clear_colors(slider);                           /* back to the theme */
```

| Part | What it colors |
|---|---|
| `ZL_UI_C_BACK`, `ZL_UI_C_EDGE`, `ZL_UI_C_TEXT` | the widget's own box, its frame, its text |
| `ZL_UI_C_PRIMARY`, `ZL_UI_C_ON_PRIMARY` | filled, chosen and switched-on parts; text and signs on them |
| `ZL_UI_C_TRACK` | the empty part of a slider, switch, bar, arc, ring |
| `ZL_UI_C_KNOB` | knob of a slider, switch, arc; stick of a joystick; stars of a rating |
| `ZL_UI_C_SURFACE`, `_SURFACE2`, `_BORDER`, `_MUTED`, `_SUCCESS`, `_WARNING`, `_DANGER` | whatever the widget draws in that theme color: header of a table, lines of a list, range of a gauge... |

- It costs 16 bytes of the pool for each color you set (32-bit chips), nothing for other widgets.
- The colors stay when the theme is switched, and go away with the widget. On a container they reach all widgets inside, unless one has its own.
- A few things keep fixed colors: shadows, the color wheel, the LED (its own color), the heat map.
- In [zerolag-ui Studio](https://araham7.github.io/zerolag-ui-studio/) every widget lists its parts by name under **Colours**.

Value widgets (slider, range, bar, arc, knob, progress ring, spinbox, rating, stepper, level, gauge, thermometer, scale...) share `zl_ui_get_value`, `zl_ui_set_value(o, v, anim)` and `zl_ui_set_range`. Choice widgets (dropdown, roller, segmented, tab view) share `zl_ui_get_selected`, `zl_ui_set_selected` and `zl_ui_get_selected_text`.

A callback looks like this:

```c
static void on_change(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_VALUE_CHANGED)
		printf("new value %d\n", (int)zl_ui_get_value(o));
}
```

## A look of its own

![Gradients, shadows, outlines, text](../screenshots/phone-20-looks.png)

Any widget can have its own background, shadow, outline, border, corners, text color and opacity, and another one for a state. What a state does not set stays as in `ZL_UI_STATE_NORMAL`, or as the theme has it.

```c
zl_ui_obj *b = zl_ui_button_create(NULL, "Start");
zl_ui_gradient g = { ZL_UI_GRAD_LINEAR, 2, 45, { 0x4facfe, 0xc471f5 }, { 0, 255 } };   /* 45 degrees, 2 colors */
zl_ui_look_gradient(b, ZL_UI_STATE_NORMAL, &g);
zl_ui_look_shadow(b, ZL_UI_STATE_NORMAL, 0xc471f5, 180, 16, 0, 4);                     /* color, opacity, size, x, y */
zl_ui_look_fill(b, ZL_UI_STATE_PRESSED, 0x22c55e);
zl_ui_look_transition(b, 150);                                                         /* soft, 150 ms */
```

| Function | What it does |
|---|---|
| `zl_ui_look_fill`, `zl_ui_look_gradient` | one color; or 2 to 4 colors, `LINEAR` (any angle), `RADIAL`, `CONIC` |
| `zl_ui_look_image(o, state, &img, tile)` | a picture behind the widget, once in the middle or as tiles |
| `zl_ui_look_shadow(o, state, color, opa, size, dx, dy)` | glow (0, 0), or a shadow to one side |
| `zl_ui_look_outline(o, state, color, width, gap)` | a line around the widget, with a gap |
| `zl_ui_look_border(o, state, color, width, sides)` | `ZL_UI_SIDE_LEFT`, `TOP`, `RIGHT`, `BOTTOM` together with a pipe sign, or `ZL_UI_SIDE_ALL` |
| `zl_ui_look_radius`, `_text`, `_opa` | corners, text color, opacity |
| `zl_ui_look_transition(o, ms)`, `zl_ui_look_clear(o)` | soft change between states; back to the theme |

States: `NORMAL`, then `CHECKED`, `HOVER` (a mouse), `FOCUSED`, `PRESSED`, `DISABLED`, each over the one before. The look is the box behind the widget; what the widget draws on it (a slider's track, a gauge's needle) keeps [its part colors](#things-all-widgets-share). Colors of a look stay when the theme changes. It takes about 100 bytes for each state you set, nothing for other widgets. Gradients at an angle, radial and conic are worked out for every pixel: on a small MCU use them for buttons and cards, not for a whole moving screen.

### One style for many widgets

```c
zl_ui_obj *danger = zl_ui_style_create();                    /* all zl_ui_look_... functions work on it */
zl_ui_look_fill(danger, ZL_UI_STATE_NORMAL, 0xdc2626);
zl_ui_look_radius(danger, ZL_UI_STATE_NORMAL, 20);
zl_ui_obj *stop = zl_ui_button_create(NULL, "Stop"), *off = zl_ui_button_create(NULL, "Off");
zl_ui_add_style(stop, danger); zl_ui_add_style(off, danger);
zl_ui_look_fill(danger, ZL_UI_STATE_NORMAL, 0xb91c1c);       /* later: both change */
```

What a widget has of its own goes over the style. `zl_ui_add_style(stop, NULL)` takes it off; deleting the style takes it off everywhere.

### Effects: turn, zoom, blend, mask, blur, glass

![A turned button and slider, blur, fade, frosted glass, blend, a star mask](../screenshots/effects.png)

On any widget, with all that is in it. A turned slider still works with the finger.

```c
zl_ui_obj *b = zl_ui_button_create(NULL, "Turned");
zl_ui_fx_turn(b, 150);                                       /* tenths of a degree */
zl_ui_anim(b, zl_ui_fx_turn, 0, 3600, 1000, ZL_UI_EASE_IN_OUT, false);
zl_ui_obj *g = zl_ui_obj_create(NULL);
zl_ui_set_bg(g, 0xffffff, 90); zl_ui_fx_glass(g, 14);        /* frosted glass over what is behind it */
```

| Function | What it does |
|---|---|
| `zl_ui_fx_turn(o, angle)`, `zl_ui_fx_zoom(o, 256)`, `zl_ui_fx_pivot(o, 50, 50)` | turned, bigger or smaller, around which point (in %) |
| `zl_ui_fx_blend(o, ZL_UI_BLEND_MULTIPLY)` | with what is behind it: `ADD`, `SUBTRACT`, `MULTIPLY`, `SCREEN`, `DARKEN`, `LIGHTEN`, `DIFFERENCE` |
| `zl_ui_fx_mask(o, &img)`, `zl_ui_fx_fade(o, ZL_UI_SIDE_RIGHT, 40)` | only in the shape of a picture; fades away at an edge |
| `zl_ui_fx_blur(o, 4)`, `zl_ui_fx_glass(o, 14)` | the widget, or what is behind it, out of focus |
| `zl_ui_fx_clear(o)` | none of them, memory free |

The widget is drawn into a picture first: 4 bytes for each of its pixels, 8 for a moment, from `zl_ui_pic_memory`. It is kept until something in the widget changes, so moving it is cheap. With too little memory it is drawn as without effects. With a full GPU renderer blend and glass are left out.

A label can also have `zl_ui_label_set_spacing(l, letter, line)`, `zl_ui_label_set_decor(l, ZL_UI_UNDERLINE | ZL_UI_STRIKE)`, and colored pieces: `zl_ui_label_set_markup(l, true)` with the text `"Speed [#ff8800]1450[/] rpm"`. Scripts whose letters join (Hindi, Urdu, Bangla) keep one color and their own spacing.

## 1. Basic (17)

![Basic widgets](../screenshots/phone-01-basic.png)

| Widget | Create | Notes |
|---|---|---|
| Container | `zl_ui_obj_create(parent)` | plain box; give it a layout, background, border, scrolling |
| Label | `zl_ui_label_create(p, "text")` | `set_text`, `set_textf` (printf style), modes WRAP / CLIP / DOTS / SCROLL |
| Button | `zl_ui_button_create(p, "OK")` | kinds FILLED, OUTLINE, TEXT, DANGER, ROUND; `zl_ui_button_label()` |
| Checkbox | `zl_ui_checkbox_create(p, "Wi-Fi")` | `zl_ui_is_checked`, `zl_ui_set_checked` |
| Radio button | `zl_ui_radio_create(p, "Low")` | one per parent is on |
| Switch | `zl_ui_switch_create(p)` | animated knob |
| LED | `zl_ui_led_create(p, color)` | `zl_ui_led_set(led, brightness)` with glow |
| Divider | `zl_ui_divider_create(p, vertical)` | thin line |
| Badge | `zl_ui_badge_create(p, 3)` | number bubble, `zl_ui_badge_set` |
| Chip | `zl_ui_chip_create(p, "Tag", closable)` | small pill, optional close mark |
| Card | `zl_ui_card_create(p)` | raised box with shadow |
| Image | `zl_ui_image_create(p, &img)` | ARGB8888, RGB565, RGB888, RGB332, gray (L8), palette with 2 to 256 colours (I1, I2, I4, I8), one-colour masks (A8, A1); `zl_ui_image_set_tint`, `zl_ui_image_set_src`, animation with `zl_ui_image_set_frames`. See [images.md](images.md) |
| Picture button | `zl_ui_imgbutton_create(p, &img, &pressed, &checked)` | a picture that is tapped; pressed and checked may be NULL; with a checked picture it stays on |
| Text on a circle | `zl_ui_arctext_create(p, "ZEROLAG", 270, false)` | 270 = the middle of the text is at the top; `true` for text at the bottom; `zl_ui_arctext_set_text`, `zl_ui_arctext_set_angle` (can be animated) |
| Icon | `zl_ui_icon_create(p, ZL_UI_SYM_HOME, font)` | any symbol of the fonts, or one of the [194 icons](icons.md) (`ZL_UI_ICON_*`), or [React icons and SVG files](react-icons.md) made into an icon font |
| Avatar | `zl_ui_avatar_create(p, "AA", color)` | round, with initials |
| Line | `zl_ui_line_create(p, xy, n, width)` | polyline from x,y pairs |

An image can be turned and zoomed, also in an animation: `zl_ui_image_set_angle(im, 450)` (tenths of a degree), `zl_ui_image_set_zoom(im, 384)` (256 = 100 %, 0 = as big as the widget allows). With `zl_ui_image_set_pinch(im, true)` two fingers do both.

```c
zl_ui_obj *fan = zl_ui_image_create(NULL, &fan_picture);
zl_ui_anim(fan, zl_ui_image_set_angle, 0, 3600, 1000, ZL_UI_EASE_LINEAR, true);       /* one turn a second */
```

A line can be dashed: `zl_ui_line_set_dash(line, 10, 6)`.

## 2. Values (14)

![Value widgets](../screenshots/phone-02-values.png)

| Widget | Create | Notes |
|---|---|---|
| Slider | `zl_ui_slider_create(p, min, max, val)` | drag or keys |
| Range slider | `zl_ui_range_create(p, min, max, lo, hi)` | two knobs, `zl_ui_range_get` |
| Bar | `zl_ui_bar_create(p, min, max, val)` | progress bar, animated `set_value(.., true)` |
| Arc | `zl_ui_arc_create(p, min, max, val)` | draggable ring |
| Knob | `zl_ui_knob_create(p, min, max, val)` | rotary knob with marks |
| Progress ring | `zl_ui_progress_ring_create(p, pct)` | ring with the percent inside |
| Spin box | `zl_ui_spinbox_create(p, min, max, val, step)` | − value + |
| Rating | `zl_ui_rating_create(p, stars, val)` | tap a star |
| Segmented | `zl_ui_segmented_create(p, "Day\nWeek\nMonth")` | one of a few |
| Stepper | `zl_ui_stepper_create(p, steps, current)` | steps of a process |
| Color picker | `zl_ui_colorpicker_create(p, hue)` | hue ring, `zl_ui_colorpicker_get` |
| Joystick | `zl_ui_joystick_create(p)` | x, y from −100 to 100, `zl_ui_joystick_get`; 0, 0 at once when it is let go |
| Spinner | `zl_ui_spinner_create(p)` | busy animation |
| Level meter | `zl_ui_level_create(p, segments, val)` | VU meter, green / yellow / red |

## 3. Text input (3)

![Text widgets](../screenshots/phone-03-text.png)

| Widget | Create | Notes |
|---|---|---|
| Text area | `zl_ui_textarea_create(p, "placeholder", one_line)` | cursor, UTF-8, password mode, max length |
| Keyboard | `zl_ui_keyboard_create(p, textarea)` | abc / ABC / symbols / number pad; every key has its own shape (dark themes too) and the space bar shows a space sign ([picture](../screenshots/keyboard-dark.png)) |
| Button grid | `zl_ui_buttons_create(p, "1\n2\n3\n\n4\n5\n6")` | `"\n\n"` = new row; a first byte `\x01`..`\x09` sets a button's width; checkable |

In a text area a tap puts the cursor there; hold a word or double-tap it to select it, then drag to select more. What is typed takes the place of the selection. From code: `zl_ui_textarea_select(ta, from, to)`, `zl_ui_textarea_selection(ta, &from, &to)`, `zl_ui_textarea_copy(ta, cut)`, `zl_ui_textarea_paste(ta)`.

### Keyboards of 77 languages

![Hindi, Bangla, Urdu, Tamil, Arabic, Russian, Chinese Pinyin, Korean, Japanese kana, Thai, Amharic, Vietnamese](../screenshots/keyboards.png)

![Sinhala, Burmese, Khmer, Lao, Tibetan, Japanese with kanji](../screenshots/keyboards-2.png)

```c
static const zl_ui_kb_lang *const langs[] = { &zl_ui_kb_en, &zl_ui_kb_hi, &zl_ui_kb_bn, &zl_ui_kb_ur };
zl_ui_font_add(&zl_ui_font_deva_16); zl_ui_font_add(&zl_ui_font_beng_16); zl_ui_font_add(&zl_ui_font_arab_16);
zl_ui_keyboard_set_langs(kb, langs, 4);          /* the blue key goes to the next one */
```

| Script (font) | Keyboards `zl_ui_kb_...` |
|---|---|
| Latin (built in; `latn` where marked *) | en es pt fr* de* it nl tr* az* pl* cs* sk* hu* ro* hr* sl* sq* sv fi no da is et* lv* lt* id ms sw fil ha* yo* vi* |
| Cyrillic, Greek, Armenian, Georgian (`latn`) | ru uk be bg sr mk kk ky tg mn, el, hy, ka |
| India (`deva` `beng` `guru` `gujr` `orya` `taml` `telu` `knda` `mlym`) | hi mr ne sa, bn as, pa, gu, or, ta, te, kn, ml: InScript, the layout of the Indian government, the same place for the same sound in every script |
| Arabic (`arab`), Hebrew (`hebr`) | ur ar fa ps sd ku, he |
| Southeast Asia, Sri Lanka, Tibet | th (`thai`), lo (`lao`), km (`khmr`), my (`mymr`), si (`sinh`), bo dz (`tibt`) |
| Others | am (`ethi`), ko (`kore`), ja ja_kanji (`jpan`), zh (`hans`) |

- **Korean** joins its letters to syllables. **Vietnamese** tone keys and **Amharic** vowel keys change the letter before.
- **Chinese** is Pinyin: type `nihao`, tap 你好 in the row on top, or the space bar for the first one. 3,000 common words and the characters of `zl_ui_font_hans_16`; 75 KB of tables, linked only with `zl_ui_kb_zh`.
- **Japanese**: `ja` is kana only and small; the ゛ key makes か to が, つ to っ. `ja_kanji` also changes them to kanji: type `わたし`, tap 私 in the row on top, or the space bar for the first one; Enter keeps the kana. 7,000 common words and the 2,945 kanji of `zl_ui_font_jpan_16`; 185 KB of tables, linked only with it. One word at a time: it does not split a whole sentence by grammar as a phone does.
- **Burmese**, **Khmer** and **Tibetan** signs are typed in the order they are said; the font puts them in their places.
- A layout of your own: fill a `zl_ui_kb_lang`. The ones here are made by `tools/make-keyboards.py`.
- A text area with Urdu, Arabic or Hebrew runs from the right, with its cursor and selection.

## 4. Lists and choices (5)

![Lists](../screenshots/phone-04-lists.png)

| Widget | Create | Notes |
|---|---|---|
| List | `zl_ui_list_create(p)` | `zl_ui_list_add(l, icon, text, detail)`, `zl_ui_list_section` |
| Dropdown | `zl_ui_dropdown_create(p, "A\nB\nC", sel)` | opens a list above everything |
| Roller | `zl_ui_roller_create(p, "A\nB\nC", sel, rows)` | wheel that snaps to a row |
| Accordion | `zl_ui_accordion_create(p, "Title", open)` | `zl_ui_accordion_content()` for the inside |
| Tooltip | `zl_ui_tooltip_create(anchor, "Help")` | bubble with an arrow above (or below) the anchor; delete it to hide |

## 5. Pages and navigation (5)

![Tabs](../screenshots/phone-05-tabs.png)

| Widget | Create | Notes |
|---|---|---|
| Tab view | `zl_ui_tabview_create(p)` | `zl_ui_tabview_add(tv, "Name")` returns the page; swipe or tap |
| Tile view | `zl_ui_tileview_create(p)` | `zl_ui_tileview_add(tv)`; swipe between full screen tiles (no gallery picture yet) |
| Page dots | `zl_ui_dots_create(p, count, current)` | |
| Status bar | `zl_ui_statusbar_create(p)` | `zl_ui_statusbar_set(sb, "12:45", wifi_bars, battery)` |
| Menu | `zl_ui_menu_create(p, "Settings")` | pages with back button: `zl_ui_menu_page`, `zl_ui_menu_link`, `zl_ui_menu_root` |

![Menu and window](../screenshots/phone-06-menu-window.png)

## 6. Windows and popups (3)

![Popups](../screenshots/phone-07-popups.png)

| Widget | Create | Notes |
|---|---|---|
| Window | `zl_ui_window_create(p, "Title", back_button)` | header + `zl_ui_window_content()` |
| Message box | `zl_ui_msgbox_create("Title", "Text", "Cancel\nOK")` | modal, dims the screen; event param = button index |
| Toast | `zl_ui_toast_show("Saved", 2000)` | goes away by itself |

## 7. Charts and data (6)

![Charts](../screenshots/phone-08-charts.png)

| Widget | Create | Notes |
|---|---|---|
| Chart | `zl_ui_chart_create(p, ZL_UI_CHART_LINE, points)` | LINE, AREA, BAR; up to 4 series; `chart_push` shifts in a new point |
| Sparkline | `zl_ui_sparkline_create(p, points)` | tiny line chart |
| Pie / donut | `zl_ui_pie_create(p, donut)` | `zl_ui_pie_add(pie, value, color)` |
| Heatmap | `zl_ui_heatmap_create(p, cols, rows, cells)` | cells 0..255, blue to red |
| Table | `zl_ui_table_create(p, rows, cols)` | `zl_ui_table_set(t, r, c, "text")`, scrolls |
| Calendar | `zl_ui_calendar_create(p, y, m, d)` | month grid, tap a day, `zl_ui_calendar_get` |

![Table and calendar](../screenshots/phone-10-table-calendar.png)

![Curve, stacked bars, table cells, calendar marks](../screenshots/phone-21-more.png)

- **Chart kinds**: `ZL_UI_CHART_LINE`, `BAR`, `AREA`, `CURVE` (smooth), `STACKED` (bars on top of each other), `SCATTER` (dots: `zl_ui_chart_set_xy(ch, series, i, x, y)`, `zl_ui_chart_range_x`).
- **Cursor**: after `zl_ui_chart_set_cursor(ch, true)` a finger on the chart shows a line and the values there; the chart sends `ZL_UI_EVENT_VALUE_CHANGED` with the point's number. `zl_ui_chart_show_cursor(ch, i)` puts it by code (-1 = none), `zl_ui_chart_get_cursor(ch)` reads it.
- **Table**: `zl_ui_table_merge(t, row, col, 3)` makes one cell over three columns, `zl_ui_table_cell_color(t, row, col, bg, text)`, `zl_ui_table_col_width(t, 0, 2)` (twice as wide as the others). `zl_ui_table_set_clickable(t, true)`: a tap marks a cell and sends `VALUE_CHANGED`, `zl_ui_table_selected(t)` = row * columns + column.
- **Calendar**: `zl_ui_calendar_mark(c, 2026, 12, 25, 0xdd3b3b)` puts a dot below a day (year 0 = every year, up to three dots on a day); `zl_ui_calendar_set_names(c, names)` takes 12 months and 7 days in your language.

## 8. Gauges and indicators (9)

![Gauges](../screenshots/phone-09-gauges.png)

| Widget | Create | Notes |
|---|---|---|
| Gauge | `zl_ui_gauge_create(p, min, max, val, "km/h")` | needle and number |
| Scale | `zl_ui_scale_create(p, min, max, major, minor, vertical)` | ruler with numbers |
| Analog clock | `zl_ui_clock_create(p, h, m, s)` | `zl_ui_clock_set` |
| 7-segment display | `zl_ui_segment_display_create(p, "12:45", digit_h)` | digits, colon, point, minus |
| Battery | `zl_ui_battery_create(p, pct, charging)` | colour by level |
| Signal bars | `zl_ui_signal_create(p, bars)` | 0 to 4 |
| Thermometer | `zl_ui_thermometer_create(p, min, max, val)` | |
| Compass | `zl_ui_compass_create(p, heading)` | |
| Canvas | `zl_ui_canvas_create(p, w, h, px)` | your own XRGB8888 pixels (no gallery picture yet) |

## 9. Readings and notices (4)

![Marquee, big number, alert banners, scroll bar](../screenshots/phone-12-notices.png)

| Widget | Create | Notes |
|---|---|---|
| Marquee | `zl_ui_marquee_create(p, "Long news...")` | scrolls only when the text is wider than the widget, rests 1.2 s at the start of each round; Urdu and Arabic run the other way; `zl_ui_marquee_set_text`, `zl_ui_marquee_set_speed(m, px_per_s)` (-1 = from the theme, 0 = stand still) |
| Big number | `zl_ui_bignum_create(p, 235, 1, "°C")` | shows 23.5 °C; `zl_ui_set_value` redraws only the digits that changed, `zl_ui_bignum_set_unit`; size with `zl_ui_set_font`, up to `&zl_ui_font_num_64` |
| Scroll bar | `zl_ui_scrollbar_create(p, vertical)` | drag, tap or keys; `zl_ui_scrollbar_attach(sb, list)` or your own numbers with `zl_ui_scrollbar_set(sb, total, visible, pos)`; hidden while everything fits |
| Alert banner | `zl_ui_alert_create(p, ZL_UI_ALERT_WARNING, "Text", closable)` | INFO, SUCCESS, WARNING, ERROR, each with its own sign; `zl_ui_alert_set(a, kind, text)`, `zl_ui_alert_set_blink(a, true)` for alarms |

The same screen at 240x320, moving:

![Marquee moving in English, Hindi and Urdu](../screenshots/notices.gif)

A list with a scroll bar beside it, and an alarm that the user can close:

```c
zl_ui_obj *row = zl_ui_obj_create(NULL);
zl_ui_set_size(row, ZL_UI_FILL, 200);
zl_ui_set_layout(row, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
zl_ui_obj *list = zl_ui_list_create(row);
zl_ui_set_size(list, 0, ZL_UI_FILL);
zl_ui_set_grow(list, 1);                              /* the list takes the free width */
zl_ui_scrollbar_attach(zl_ui_scrollbar_create(row, true), list);

static void on_alarm(zl_ui_obj *a, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_CANCEL) alarm_seen();     /* closed: it deletes itself after this */
}
zl_ui_obj *a = zl_ui_alert_create(NULL, ZL_UI_ALERT_ERROR, "Motor too hot", true);
zl_ui_alert_set_blink(a, true);
zl_ui_set_cb(a, on_alarm, NULL);
```

A moving marquee and a blinking alert use one animation slot each (`ZL_UI_MAX_ANIMS`, 24). When all slots are taken, the text stands still until one is free and the layout runs again. Scripts that need shaping are limited to 256 characters per marquee (`ZL_UI_SHAPE_MAX`).

## 10. App shell (5)

![App bar, settings rows, tiles, bottom navigation](../screenshots/phone-13-app-shell.png)

| Widget | Create | Notes |
|---|---|---|
| App bar | `zl_ui_appbar_create(p, ZL_UI_SYM_ARROW_L, "Title")` | the icon on the left sends CANCEL (go back, open a menu); `zl_ui_appbar_action(bar, icon)` adds a button on the right, `zl_ui_appbar_set_title` |
| Bottom navigation | `zl_ui_bottomnav_create(p)` | `zl_ui_bottomnav_add(nav, icon, "Home")`, 2 to 5 places; event VALUE_CHANGED; `zl_ui_bottomnav_badge(nav, i, 4)` number, -1 = a dot |
| Settings row | `zl_ui_settings_row_create(list, icon, "Title", "Detail")` | `zl_ui_settings_row_switch(row, on)` gives a switch that a tap anywhere on the row flips; `zl_ui_settings_row_value(row, "Auto")` text and arrow; any other widget you create in the row goes to its right end |
| Quick settings tile | `zl_ui_tile_create(p, icon, "Wi-Fi", on)` | `zl_ui_is_checked`, event VALUE_CHANGED, `zl_ui_tile_set_detail`; LONG_PRESSED to open its page |
| Notification shade | `zl_ui_shade_create()` | above every screen; pull it down from the top edge, push it up or ESC; `zl_ui_shade_tiles(shade)` holds tiles, `zl_ui_shade_notify(shade, icon, title, text, time)` adds a note (swipe sideways to remove it), `zl_ui_shade_open`, `zl_ui_shade_clear`, `zl_ui_shade_set_texts` for other languages |

![Notification shade](../screenshots/phone-14-shade.png)

A screen with all of it:

```c
zl_ui_obj *s = zl_ui_screen();
zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
zl_ui_appbar_create(s, ZL_UI_SYM_ARROW_L, "Settings");
zl_ui_obj *list = zl_ui_list_create(s);
zl_ui_set_size(list, ZL_UI_FILL, 0);
zl_ui_set_grow(list, 1);                              /* the list takes the free height */
zl_ui_obj *row = zl_ui_settings_row_create(list, ZL_UI_SYM_BOLT, "Fast mode", "Uses more power");
zl_ui_set_cb(zl_ui_settings_row_switch(row, true), on_fast_mode, NULL);
zl_ui_obj *nav = zl_ui_bottomnav_create(s);
zl_ui_bottomnav_add(nav, ZL_UI_SYM_HOME, "Home");
zl_ui_bottomnav_add(nav, ZL_UI_SYM_SETTINGS, "Settings");

zl_ui_obj *shade = zl_ui_shade_create();              /* once, for the whole app */
zl_ui_shade_notify(shade, ZL_UI_SYM_WARNING, "Filter 90% full", "Change it this week.", "11:40");
```

What the shade does with a finger:

```mermaid
stateDiagram-v2
    Closed --> Following: finger on the top edge
    Open --> Following: finger on the lower edge
    Following --> Open: flick down, or past half way
    Following --> Closed: flick up, or before half way
    Open --> Closed: ESC, or tap on the handle
```

While the shade is closed, a strip of half a touch target at the top edge belongs to it (14 px on small screens, 20 or 24 px on bigger ones), so don't put small buttons there.

## 11. Machine and door panels (5)

![Tanks, alarm list, log view](../screenshots/phone-16-machine.png)

| Widget | Create | Notes |
|---|---|---|
| PIN entry | `zl_ui_pin_create(p, 4)` | 1 to 12 digits, touch or number keys; event READY when the ✓ button (or Enter) is pressed, `zl_ui_pin_get`, then `zl_ui_pin_result(pin, ok)` (wrong = red and shakes; both empty it). `zl_ui_pin_set_ok(pin, false)`: no ✓ button, READY comes by itself after the last digit |
| Swipe to unlock | `zl_ui_swipe_create(p, "Swipe to unlock")` | READY only when the knob is dragged to the end, otherwise it goes back; `zl_ui_swipe_reset`. Good for steps nobody should start by a wrong tap |
| Tank | `zl_ui_tank_create(p, 0, 1000, 640, "L")` | `zl_ui_set_value` redraws only the band that changed; `zl_ui_tank_set_limits(tank, 100, 900)` marks the limits and changes the color outside them |
| Alarm list | `zl_ui_alarms_create(p)` | `zl_ui_alarms_raise(list, id, ZL_UI_ALARM_ERROR, "Motor too hot", "10:47")`, `zl_ui_alarms_gone(list, id)`, tap or `zl_ui_alarms_ack(list, id)` = seen, `zl_ui_alarms_count(list, not_seen)` |
| Log view | `zl_ui_log_create(p, 40, 60)` | the last 40 lines of up to 60 bytes in one block, no memory per line; `zl_ui_log_add(log, ZL_UI_LOG_WARN, "text")`, `zl_ui_log_addf` with a format; follows the newest line, drag to look back; letters of one width (DejaVu Sans Mono, 5 KB per size, linked only with this widget) |

![PIN entry and swipe to unlock](../screenshots/phone-15-lock.png)

```c
static void on_pin(zl_ui_obj *pin, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_READY) zl_ui_pin_result(pin, check_pin(zl_ui_pin_get(pin)));   /* check_pin is yours */
}
```

An alarm leaves the list only when it is over **and** somebody has seen it, so a short fault at night is still there in the morning:

```mermaid
stateDiagram-v2
    [*] --> New: raise
    New --> Seen: tap or ack
    New --> Over: gone
    Seen --> [*]: gone
    Over --> [*]: tap or ack
    Over --> New: raise again
```

New: full mark, blinks. Seen: full mark, quiet. Over but not seen: ring, blinks.

## 12. Live signals and motor drives (2)

![Scope and strip chart](../screenshots/phone-17-scope.png)

| Widget | Create | Notes |
|---|---|---|
| Strip chart / scope | `zl_ui_scope_create(p, ZL_UI_SCOPE_SWEEP, 200, -120, 120)` | up to 4 traces of `int16_t`; `zl_ui_scope_add_trace(sc, "U")`, then `zl_ui_scope_add(sc, values)` for each sample; `zl_ui_scope_trigger`, `zl_ui_scope_note(sc, "5 ms/div")`; tap = hold |
| Drive panel (CiA 402) | `zl_ui_drive_create(p, "Conveyor", 0, 3000, "rpm")` | state, actual and target value, Start, Stop, Reset, Quick stop; see below |

`ZL_UI_SCOPE_ROLL` moves like paper and draws the whole plot for each new sample. `ZL_UI_SCOPE_SWEEP` works like an oscilloscope: a gap runs over the old picture and only a few columns are drawn, so take this one on slow SPI displays. About as many points as the plot has pixels (or fewer) is best. RAM: points x 2 bytes for each trace.

![Drive panel](../screenshots/phone-18-drive.png)

The drive panel speaks the CiA 402 profile, which many CANopen and EtherCAT drives use. It does not know your bus: give it what the drive sent, and send the drive what it asks for.

```c
/* every bus cycle, for example every 10 ms */
zl_ui_drive_update(dr, statusword, actual_speed);     /* objects 0x6041 and 0x606C */
send(0x6040, zl_ui_drive_control(dr));                /* controlword */
send(0x60FF, zl_ui_get_value(dr));                    /* target from the slider */
```

```mermaid
stateDiagram-v2
    [*] --> Off
    Off --> Ready: 0x06
    Ready --> On: 0x07
    On --> Running: 0x0F
    Running --> On: Stop, 0x07
    On --> Ready: 0x06
    Ready --> Off: 0x00
    Running --> QuickStop: Quick stop, 0x02
    QuickStop --> Off: motor stands
    Running --> Fault
    Fault --> Off: Reset, 0x80
```

After a fault, a lost connection (no update for 1 second, `zl_ui_drive_set_timeout`) or a drive that switched itself off, the motor does not start again by itself: somebody has to press Start. Without a widget, `zl_ui_402_state(statusword)` and `zl_ui_402_control(state, want)` give you the same logic.

> **This is an operating panel, not a safety function.** The Quick stop button is a command over the bus. An emergency stop needs its own hardware (a safety relay or the drive's STO input). The logic is tested against a pretend drive on the PC, not yet with a real one.

## 13. Codes to scan (2)

![QR code and barcodes](../screenshots/phone-19-codes.png)

| Widget | Create | Notes |
|---|---|---|
| QR code | `zl_ui_qrcode_create(p, "https://...")` | any text, Hindi too; `zl_ui_qrcode_set(q, text)` (false = too long), `zl_ui_qrcode_set_level(q, ZL_UI_QR_HIGH)`: how much of it may be dirty or covered (7, 15, 25 or 30 %) |
| Barcode | `zl_ui_barcode_create(p, ZL_UI_BARCODE_EAN13, "890123456789")` | `ZL_UI_BARCODE_128` (any ASCII), `EAN13`, `EAN8` (the check digit is added when it is missing), `39`; `zl_ui_barcode_set` (false = this text is no such code), `zl_ui_barcode_show_text(b, false)` |

```c
zl_ui_obj *q = zl_ui_qrcode_create(NULL, "WIFI:T:WPA;S:Workshop;P:secret;;");   /* a phone joins the Wi-Fi */
zl_ui_set_size(q, 200, 200);
```

Codes are dark on light in every theme, because scanners want it so. Bars and squares are always whole pixels, so a code is a little smaller than its widget; when the widget is too small for one pixel per square, make it bigger or the text shorter. The biggest QR code holds 2953 bytes and needs 12 KB of the pool for a moment while it is made; `ZL_UI_QR_MAX_VERSION` in `zl_ui_conf.h` makes the limit smaller. The tests read 32 codes back with a real reader (zxing); not yet scanned with a phone from a real LCD.

## 14. Widgets that hold other widgets (8)

![Drawer, bottom sheet, group box, split view, carousel, steps and side tabs](../screenshots/holders.png)

Every object can be a parent, a button on a chart too. These eight are made for it. They have **pages**: plain objects without a layout, `zl_ui_hold_page(o, 0)` is the first.

| Widget | Create | What it does |
|---|---|---|
| Group box | `zl_ui_groupbox_create(p, "Motor")` | a frame with a title |
| Grid box | `zl_ui_gridbox_create(p, 3, 8)` | 3 columns of the same width, 8 px between; add the widgets to the box itself, they fill it in their order |
| Split view | `zl_ui_split_create(p, on_top, 50)` | two pages and a divider you drag; `on_top`: one above the other |
| Drawer | `zl_ui_drawer_create(p, ZL_UI_EDGE_LEFT, open)` | slides in over the screen from `_LEFT`, `_RIGHT`, `_TOP` or `_BOTTOM` (a bottom sheet). Give it the place and size it has when open |
| Popup | `zl_ui_popup_create(p, "Title", open)` | a box over the screen with a title and a cross |
| Carousel | `zl_ui_carousel_create(p, 4000)` | pages to swipe, with dots; goes on every 4000 ms, 0 = only by hand |
| Step by step | `zl_ui_wizard_create(p, "Back", "Next", "Done")` | steps with a progress line; `ZL_UI_EV_READY` when Done is tapped. `NULL` = the English words |
| Side tabs | `zl_ui_sidetabs_create(p)` | tabs with icons at the left |

Carousel, steps and side tabs get their pages with `zl_ui_hold_add(o, icon, name)` (up to 8); it returns the page.

```c
zl_ui_obj *menu = zl_ui_drawer_create(NULL, ZL_UI_EDGE_LEFT, false);
zl_ui_set_size(menu, 200, 320);
zl_ui_obj *in = zl_ui_hold_page(menu, 0);
zl_ui_set_layout(in, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
zl_ui_button_create(in, "Home");
/* in the event of a button */
zl_ui_hold_show(menu, 1, true);                    /* 0 closes it */
```

`zl_ui_get_value(o)` is the page that is shown, 1 / 0 for an open or closed drawer or popup, the place of the divider in percent (10 to 90). `ZL_UI_EV_VALUE_CHANGED` comes when the user changes it. A drawer closes with a swipe or a drag to its edge, a tap beside it or ESC; a popup with its cross, a tap beside it or ESC. `zl_ui_hold_room(o, page, &area)` tells where a page lies.

## 15. Drawing pad (1)

![Drawing pad with its tool bar](../screenshots/paint.png)

```c
static uint16_t sheet[240 * 200], undo[240 * 200];           /* 2 bytes for each pixel; undo may be NULL */
zl_ui_obj *pad = zl_ui_paint_create(scr, 240, 200, sheet, undo);
zl_ui_set_size(pad, 240, 200 + zl_ui_paint_bar_height());
zl_ui_paint_clear(pad);                                      /* the paper: once */
```

Pen, spray, eraser, bucket, line, box, circle, five sizes, undo, clear and ten colors in the bar; `zl_ui_paint_set_bar(pad, false)` hides it, then set the tool, color and size from your code (`zl_ui_paint_set_tool`, `_color`, `_size`, `_back`). `ZL_UI_EV_VALUE_CHANGED` comes after each stroke. The pixels are yours: they stay when the widget is gone. `zl_ui_paint_image(pad)` is the drawing as a picture, `zl_ui_snapshot` takes it with the bar.

## 16. SVG, Lottie, video, 3D (4)

![Box, sphere, cylinder, cone, pyramid, ring](../screenshots/shapes-3d.png)

| Widget | Create | Notes |
|---|---|---|
| SVG | `zl_ui_svg_create(p, "/sd/logo.svg")`, `zl_ui_svg_create_data(p, text, 0)` | sharp at every size; `currentColor` takes the text color or `zl_ui_svg_set_color` |
| Lottie | `zl_ui_lottie_create(p, "/sd/ok.json")`, `_create_data` | play, loop, speed (also backwards), `zl_ui_lottie_set_frame`; READY at the end without loop |
| Video | `zl_ui_video_create(p, "/sd/film.avi")`, `_create_data` | Motion JPEG in .avi or .mjpeg; the sound goes to `zl_ui_video_on_sound` |
| 3D | `zl_ui_3d_create(p, &mesh)`, `zl_ui_3d_shape(o, ZL_UI_3D_SPHERE)`, `zl_ui_3d_load(o, "/sd/part.stl")` | the finger turns it, `zl_ui_3d_spin` turns it by itself; own meshes, .obj, .stl or six ready shapes |

What they need, and what they leave out:

| | Flash | Memory | Not in it |
|---|---|---|---|
| SVG | 21 KB | 4 bytes for each pixel of the widget; it is drawn once | text, filters, clip paths, patterns |
| Lottie | 26 KB | 4 bytes for each pixel, 24 for each value in the file; more while masks are drawn | text, effects, expressions, pictures beside the file |
| Video | 2 KB and the JPEG reader | two pictures of the film (2 bytes for a pixel) | H.264 and other films with pictures that need the one before |
| 3D | 7 KB | 4 bytes for each pixel, 10 for each point | textures, more than one thing in one widget |

The memory comes from `zl_ui_pic_memory` (PSRAM on an ESP32). All four use `float`, so a chip with an FPU is much faster. SVG and Lottie share 8 KB of the flash.

Make a film that a board can play, with ffmpeg (Studio does it too): `ffmpeg -i in.mp4 -vf scale=240:-2,fps=12 -c:v mjpeg -q:v 6 -c:a pcm_s16le -ar 16000 -ac 1 film.avi`

## Dark theme

The same widgets in dark colors (`zl_ui_theme_auto(&t, w, h, true)`):

![Dark theme](../screenshots/phone-11-dark-theme.png)

## Small screens

The same pages on a 240x320 ESP32 style screen, with the small size class picked by the theme: `screenshots/esp32-*.png`.

![ESP32 screen basic](../screenshots/esp32-01-basic.png)

## Count

| Group | Widgets |
|---|---|
| Basic | 17 |
| Values | 14 |
| Text input | 3 |
| Lists and choices | 5 |
| Pages and navigation | 5 |
| Windows and popups | 3 |
| Charts and data | 6 |
| Gauges and indicators | 9 |
| Readings and notices | 4 |
| App shell | 5 |
| Machine and door panels | 5 |
| Live signals and motor drives | 2 |
| Codes to scan | 2 |
| Widgets that hold others | 8 |
| Drawing | 1 |
| SVG, Lottie, video, 3D | 4 |
| **Total** | **93** |

The lite edition for Uno / Nano / Mega has its own 51 widgets and 259 icons: see [lite.md](lite.md).
