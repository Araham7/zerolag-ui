# How zerolag-ui works

This page explains the inside of the core, so you know what each setting costs and why the toolkit is fast. Everything here is in `src/zl_ui_core.c`, `src/zl_ui_draw.c`, `src/zl_ui_text.c`, `src/zl_ui_mem.c` and `src/zl_ui_theme.c` (about 1,600 lines together). The widgets are in the `src/w_*.c` files.

## The big picture

```mermaid
flowchart TD
    IN["Input from the port<br/>zl_ui_pointer / zl_ui_key"] --> HIT["Find the object under the finger<br/>(or the focused one for keys)"]
    HIT --> EV["Widget event code<br/>+ your callback"]
    EV --> CH["Widget changes<br/>(value, text, checked...)"]
    CH --> INV["zl_ui_invalidate(): add its box to the dirty list"]
    TICK["zl_ui_tick(now_ms)"] --> TA["Long press, timers, animations"] --> INV
    INV --> REF["zl_ui_refresh()"]
    REF --> LAY["Layout again, only if something asked for it"]
    LAY --> STRIP["For each dirty area: cut it into strips<br/>that fit the draw buffer"]
    STRIP --> DRAW["Draw every object that touches the strip,<br/>clipped to it"]
    DRAW --> FL["flush(area, pixels) to the port"]
    FL --> STRIP
```

**Render on input.** By default `zl_ui_pointer()` and `zl_ui_key()` call `zl_ui_refresh()` at the end, so a touch reaches the screen at once instead of waiting for the next tick (most toolkits wait for a timer, often 5 to 33 ms). Turn it off with `zl_ui_set_render_on_input(false)` if your port wants to draw only at its own frame times (the ZeroLag OS port keeps it on and gives the frame to the compositor).

## Objects

Every widget is a `zl_ui_obj` with a class (`zl_ui_class`). The class gives the size of the struct and the functions `init`, `style`, `draw`, `draw_post`, `event`, `content` (how big it wants to be), `layout` (place its parts), `destroy`. A widget struct starts with `zl_ui_obj`, so a pointer to a slider is also a pointer to an object.

Objects form a tree: `parent`, first `child`, `next` sibling. Children are drawn in order, so the last child is on top. Two roots exist: the active screen and the top layer (popups, toasts, dropdown lists, message boxes).

Deleting inside a callback is safe: in an event, a timer or an animation, `zl_ui_obj_del()` and `zl_ui_obj_clean()` only mark the objects as dying and hide them; they are freed when the outermost callback returns. So a "Close" button can delete its own window, and a timer can clear the screen and build a new one in the same call. Dying objects stay in the tree until then (code around the callback may still walk it), but `zl_ui_child()` and `zl_ui_child_count()` skip them, so right after a `clean` the parent counts only the new children. A table of 16 entries (`ZL_UI_MAX_DEFERRED`) remembers which subtrees hold dying objects; when it is full the entries fold into their screens, so any number of objects can wait. Nothing is allocated for it.

```mermaid
flowchart LR
    CB["your callback<br/>(event, timer, animation)"] --> D["zl_ui_obj_del / zl_ui_obj_clean"]
    D --> M["mark dying + hide<br/>(stays in the tree)"]
    M --> Q["remember the subtree<br/>(16 entries, fold into screens)"]
    CB --> R["callback returns<br/>(outermost)"]
    R --> F["free every dying object<br/>(DELETE event, destroy, pool)"]
```

## Memory

`zl_ui_init(&disp, pool, size)` gets one block of memory from you. A small first-fit allocator in `zl_ui_mem.c` takes objects and copies of texts from it, with an 8-byte header per block, and joins free neighbours again. `zl_ui_mem_get()` tells you how much is used and the most that was ever used, so you can size the pool. Nothing calls `malloc` unless you build with `ZL_UI_USE_MALLOC 1` and pass a NULL pool.

Timers (12) and animations (24) live in fixed arrays; change the counts in `zl_ui_conf.h`.

Typical pool use: 6.6 KB for the 240x320 benchmark screen (7 widgets + 26 labels), 14 KB for a 480x800 one.

## Layout

Each object has a wanted position and size: pixels, a percent of the parent (`ZL_UI_PCT(50)`), `ZL_UI_FILL` (100%) or `ZL_UI_CONTENT` (as big as its text or children). A parent can place its children itself:

- `zl_ui_set_layout(o, ZL_UI_LAYOUT_ROW or COLUMN, place, cross, wrap)`
  - `place` along the line: START, CENTER, END, BETWEEN, EVENLY
  - `cross` across it: START, CENTER, END, STRETCH
  - `wrap`: start a new line when full
- `zl_ui_set_grow(child, n)`: share the free space between children in the ratio of their grow values
- `min_w`, `max_w` limit a width
- `zl_ui_set_at(child, ZL_UI_AT_CENTER, dx, dy)`: place one child on its own (corner, edge middle or center of the parent), outside the row or column

Layout runs only when something marked it dirty (a size, text, child list or font change), and before the next draw.

Fixed-size widgets (switch, LED, knob, gauge...) have `keep_size` in their class, so a parent with `STRETCH` does not pull them out of shape.

## Redraw: dirty areas and strips

When something changes, its box (plus its shadow and focus ring) goes into a list of up to 16 dirty areas (`ZL_UI_MAX_DIRTY`). A new area is joined with one it touches when the joined box is not much bigger than both together. When the list is full, the new area is joined with the one that grows the least. So moving a slider knob redraws only the knob's old and new places, not the whole screen.

A widget can also redraw only a part of itself. A class with a `changed` function gets called when `zl_ui_set_value()` sets a new value, and marks just what differs: the big number only the digits that changed, the scroll bar only the thumb's old and new places. The others redraw their whole box.

At refresh, each dirty area is drawn in **strips**: as many full rows of the area as fit the draw buffer (`buf_px` pixels). For each strip, every object that touches it draws itself, clipped to the strip, and then `flush()` sends the strip. A 240x320 screen needs only one line of buffer (480 bytes) to work; 16 to 32 rows is a good size.

**Shaped screens.** With `zl_ui_display.visible` (x0, x1 per row) a dirty area is first cut to the box of its visible part. Strips then take rows only while the box around their visible parts stays tight (at most 1/16 of it outside the glass), rows with nothing visible are skipped, and the CPU fills stop at each row's x0 and x1. Details in [porting.md](porting.md#round-and-shaped-screens).

**Two buffers (DMA).** Give `buf2` and a `wait()` function: zerolag-ui draws the next strip into one buffer while the DMA still sends the other. `wait(d, buf)` must block until that buffer is free again.

**Frame callback.** `frame()` is called once after the last strip of a refresh. Ports that show whole frames (ZeroLag OS, Linux framebuffer with page flip) commit there.

## Drawing

All drawing goes into the strip buffer in the screen's own format:

- `ZL_UI_FMT_RGB565`: 16-bit, little endian
- `ZL_UI_FMT_RGB565_SWAP`: 16-bit with the two bytes swapped, the order SPI panels want, so the flush can send the buffer as it is (no swap loop on the MCU)
- `ZL_UI_FMT_XRGB8888`: 32-bit, for Linux and ZeroLag OS

Shapes are antialiased with a distance function: for each pixel near an edge the coverage is worked out from the distance to the shape. Inside rows are filled as whole spans with 32-bit and 64-bit stores, which is where most of the speed comes from. Arcs use the squared distance (no square root inside the ring) and cross products for the end caps (no `atan2`).

**GPU.** If the display has a `gpu` (OpenGL ES 2, STM32 DMA2D, ESP32-P4 PPA), each drawing call first asks it; when it says no, the CPU code below draws. A 2D engine gets the straight inside rows of a box as one block, while the CPU draws the rounded corners around it. See [gpu.md](gpu.md).

Supported: rectangles with rounded corners, vertical gradients, borders, soft shadows, circles, arcs with round ends, lines of any width, images (ARGB8888, RGB565, A8 alpha mask with a tint) and text.

## Text

Fonts are 4-bit antialiased bitmaps, proportional, made by `tools/make-font.py` from DejaVu Sans: 12, 14, 16 and 20 px with Latin-1 (accents, °, µ, ä, é...), 28 and 40 px with ASCII, 64 px with only digits and number signs (`zl_ui_font_num_64`), and 12 and 14 px of DejaVu Sans Mono for the log view (`zl_ui_font_mono_12`, `zl_ui_font_mono_14`), plus about 30 symbols used as icons (`ZL_UI_SYM_*`: check, arrows, home, settings, Wi-Fi style, battery bolt...). The 12 to 40 px fonts also have ₹, €, the dashes – and —, and the quotes ‘ ’ “ ”. A missing character is looked up in the font's fallback, then drawn as `?`. Icons made by `tools/svg-icons.py` from React icons or SVG files are the same kind of font, in the private use code points from U+F000 ([react-icons.md](react-icons.md)).

Text is UTF-8. Labels can wrap at words, clip, end with dots, or scroll sideways. For a news line that rests, loops and also runs right to left, use the marquee widget.

Other languages: `zl_ui_font_add()` adds script fonts (Hindi, Bangla, Urdu, Tamil, Thai, Hebrew, Cyrillic...). Then each character takes the added font that has it, closest in size to the widget's font. A line with a character beyond plain Latin goes through `src/zl_ui_shape.c`: Unicode bidi levels, runs per font and direction, the script's own steps (Indic syllables and reph, Arabic joining, mark order) and the font's OpenType GSUB/GPOS rules, then visual order. Right-to-left paragraphs are right aligned. Lines wrap at spaces, between Chinese and Japanese characters (with the usual punctuation rules), and between Thai words when the Thai word list is on (`src/zl_ui_thai.c`). The rules come from each font (written into C by `tools/make-script-font.py`), so the C code has no list of conjuncts. With no fonts added, this code is never called. `zl_ui_icons_add()` adds a font that needs no shaping (icons): the shaper is then not linked. Details: [languages.md](languages.md). `tools/google-font.py` makes both kinds from a Google Font's name: [google-fonts.md](google-fonts.md).

## Input

- **Touch / mouse**: `zl_ui_pointer(x, y, down)`. Press, pressing, release, click, long press (500 ms), press lost. A drag of more than 8 px (`ZL_UI_SCROLL_THRESHOLD`) on a scrollable parent turns into a scroll, with momentum after release and optional snap to pages (`ZL_UI_SNAP`).
- **Keys / encoder**: `zl_ui_key(key)`. `ZL_UI_KEY_NEXT` / `PREV` move the focus between focusable widgets, `LEFT` / `RIGHT` change values, `ENTER` clicks, `ESC` cancels. Text widgets take printable Unicode keys. A rotary encoder is NEXT / PREV + ENTER.

Events go to the widget's class code first, then to your callback (`zl_ui_set_cb`). With the `ZL_UI_BUBBLE` flag an event goes on to the parent too, so one callback on a list can handle all its rows.

## Themes

`zl_ui_theme_auto(&t, w, h, dark)` picks sizes from the smaller side of the screen:

| Screen (smaller side) | Padding | Corner radius | Normal font | Touch target |
|---|---|---|---|---|
| up to 240 px (MCU screens) | 6 | 6 | 14 | 28 px |
| up to 480 px | 12 | 10 | 16 | 40 px |
| bigger (phones, tablets) | 16 | 14 | 20 | 48 px |

and light or dark colors. On top of that come 20 ready color themes (`zl_ui_use_theme(id)`, see [themes.md](themes.md)). `zl_ui_set_theme(&t)` re-styles every object that exists. You can change any color or font in the theme before you set it, or change one object with the style setters (`zl_ui_set_bg`, `zl_ui_set_text_color`, `zl_ui_set_font`...).

## Make your own widget

Make a struct that starts with `zl_ui_obj`, a `zl_ui_class` with your functions, and a create function that calls `zl_ui_obj_make(&my_class, parent)`. Draw with the public `zl_ui_draw_*` functions inside `draw`. The 76 built-in widgets are made the same way; `src/w_basic.c` is the simplest file to read first.
