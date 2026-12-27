# Icons

zerolag-ui has its own icon set: **194 icons at 16 and 24 px**, drawn for this project on its own 24 x 24 grid. No icon, SVG or path of another set is inside.

![All icons, 24 px and 16 px](../screenshots/icons-all.png)

The style: lines 2 px wide with round ends (1.3 px at 16 px), and a light fill of the same color inside closed shapes. An icon takes the color of its text, so it fits every theme.

## Use

```c
zl_ui_icons_add(&zl_ui_icons_16);                /* once at start; or _24, or both */

zl_ui_icon_create(p, ZL_UI_ICON_PUMP, NULL);     /* alone */
zl_ui_button_create(p, ZL_UI_ICON_SAVE " Save"); /* inside a text */
zl_ui_tile_create(p, ZL_UI_ICON_FAN, "Fan", on); /* in every widget that takes an icon */
```

The icons are plain font data (4 bits per pixel, code points U+E000 and up), so they need no image code, no extra RAM, and every GPU backend draws them. With both sizes added, each text takes the one closest to its font. `zl_ui_icons_add()` does not link the text shaper, unlike `zl_ui_font_add()`; both can be used together.

![Icons in an app](../screenshots/phone-icons-in-use.png)

## Flash

| | 16 px | 24 px |
|---|---|---|
| All 194 icons | 24 KB | 39 KB |

They are linked only when you name the font. For a small chip, make a font with only your icons:

```
python3 tools/draw-icons.py --only home,wifi,bell,pump --name my_icons -o my_icons.c
```

Add `my_icons.c` to your project, then:

```c
extern const zl_ui_font zl_ui_my_icons_16;       /* and zl_ui_my_icons_24 */
zl_ui_icons_add(&zl_ui_my_icons_16);
```

The `ZL_UI_ICON_*` names stay the same. 12 icons take 3.7 KB in both sizes together.

## How an icon is made

```mermaid
flowchart LR
    T["tools/icon-set.txt<br/>one line of drawing steps per icon"] --> D["tools/draw-icons.py"]
    D --> A["24 px: one grid step = one pixel"]
    D --> B["16 px: points move to whole pixels,<br/>equal on both sides"]
    A --> F["src/fonts/icons_24.c"]
    B --> G["src/fonts/icons_16.c"]
    D --> H["src/zl_ui_icons.h<br/>ZL_UI_ICON_* names"]
    B --> L["lite/tools/icons.py<br/>one bit per pixel, for lite"]
```

To add your own icon, write a line at the end of `tools/icon-set.txt` (the steps are explained at its top) and run `python3 tools/draw-icons.py`. Put new icons at the end: the code points follow the order of the file. Then run `python3 lite/tools/icons.py` if lite should have it too.

`ZL_UI_ICON_LIST(X)` in `src/zl_ui_icons.h` names every icon with its group, for an icon picker.

## All names

`ZL_UI_ICON_` and the name in capital letters.

| Group | Icons |
|---|---|
| Navigation (17) | `home`, `menu`, `more`, `grid`, `back`, `forward`, `arrow_up`, `arrow_down`, `chev_left`, `chev_right`, `chev_up`, `chev_down`, `expand`, `shrink`, `swap`, `exit`, `external` |
| Actions (23) | `plus`, `minus`, `check`, `close`, `search`, `zoom_in`, `zoom_out`, `edit`, `trash`, `save`, `copy`, `paste`, `undo`, `redo`, `refresh`, `rotate`, `share`, `filter`, `sort`, `download`, `upload`, `link`, `print` |
| Status (20) | `info`, `help`, `ok`, `warning`, `error`, `bell`, `bell_off`, `lock`, `unlock`, `eye`, `eye_off`, `star`, `heart`, `thumbs_up`, `flag`, `bookmark`, `smile`, `sad`, `shield`, `target` |
| Files, people, time (18) | `file`, `folder`, `image`, `camera`, `mail`, `chat`, `phone`, `user`, `users`, `id_card`, `calendar`, `clock`, `alarm`, `timer`, `hourglass`, `book`, `globe`, `calculator` |
| Media (15) | `play`, `pause`, `stop`, `record`, `next`, `prev`, `fast`, `rewind`, `volume`, `mute`, `mic`, `mic_off`, `music`, `headphones`, `video` |
| Devices and connections (21) | `wifi`, `wifi_off`, `bluetooth`, `signal`, `antenna`, `usb`, `ethernet`, `sd_card`, `battery`, `battery_low`, `charging`, `power`, `plug`, `chip`, `display`, `keyboard`, `terminal`, `code`, `database`, `cursor`, `qr` |
| House (16) | `bulb`, `lamp`, `fan`, `door`, `window`, `blinds`, `bed`, `sofa`, `tv`, `fridge`, `washer`, `oven`, `shower`, `tap`, `key`, `garage` |
| Weather and nature (18) | `sun`, `moon`, `cloud`, `rain`, `storm`, `snow`, `fog`, `wind`, `snowflake`, `sunrise`, `umbrella`, `thermometer`, `humidity`, `leaf`, `sprout`, `tree`, `flame`, `waves` |
| Machines and measuring (26) | `gear`, `sliders`, `toggle`, `knob`, `gauge`, `motor`, `pump`, `valve`, `pipe`, `tank`, `conveyor`, `robot`, `robot_arm`, `sensor`, `contact`, `estop`, `factory`, `wrench`, `flask`, `sine`, `square_wave`, `pulse`, `chart_line`, `chart_bar`, `chart_pie`, `layers` |
| Transport and daily life (20) | `car`, `truck`, `bus`, `bike`, `train`, `plane`, `ship`, `rocket`, `map`, `location`, `compass`, `cart`, `card`, `rupee`, `gift`, `cup`, `pill`, `first_aid`, `trophy`, `gamepad` |

The symbols that the text fonts carry (`ZL_UI_SYM_*`) stay as they are; they come from DejaVu Sans. The `bluetooth` icon shows a mark that belongs to the Bluetooth SIG: use it only for Bluetooth.
