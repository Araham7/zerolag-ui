# Questions and answers

## The screen stays black, or the colors are wrong

Go through the [checklist in the porting guide](porting.md#checklist-when-the-screen-stays-black-or-looks-wrong). The usual reasons: a wrong pin, `ZL_UI_FMT_RGB565` instead of `ZL_UI_FMT_RGB565_SWAP` (colors look like noise), `bgr` (red and blue swapped) or `invert` (a negative picture).

## A create function returns NULL

The pool is full. Make it bigger, and look at `zl_ui_mem_get()`: `max_used` is the most your app ever needed.

## Hindi, Urdu or an icon shows as a box

The font for it is not added. Languages: `zl_ui_font_add(&zl_ui_font_deva_16)` and so on, see [languages.md](languages.md). Icons (`ZL_UI_ICON_...`): `zl_ui_icons_add(&zl_ui_icons_16)`, see [icons.md](icons.md).

## My program got much bigger

Usually it is fonts. Link with `-Wl,--gc-sections` and turn off sizes you don't use in `src/zl_ui_conf.h`. A font made from your app's texts only is 5 to 10 times smaller: [languages.md](languages.md#a-font-with-only-your-apps-text-the-big-saving).

## Can I use it from two threads or tasks?

Yes, in one of two ways. **Leave a job**: `zl_ui_async(show_value, &value)` from any task; the function runs in the next `zl_ui_tick()`, where every zerolag-ui call is allowed. **Or take turns**: give a lock once, and every other task holds it while it uses zerolag-ui.

```
static SemaphoreHandle_t m;                      /* m = xSemaphoreCreateRecursiveMutex(); */
static void lock(bool take) { if (take) xSemaphoreTakeRecursive(m, portMAX_DELAY); else xSemaphoreGiveRecursive(m); }
zl_ui_set_lock(lock);                            /* zl_ui_tick() holds it while it works */

zl_ui_lock(); zl_ui_label_set_text(l, "25 C"); zl_ui_unlock();      /* in another task */
```

The lock must be recursive (the same task may take it twice). Without `zl_ui_set_lock` everything has to be in one task. Up to 16 jobs can wait; `zl_ui_async` gives false when the list is full. Give a lock too when jobs come from more than one task. Neither is for an interrupt: set a flag there.

## Does it run on an Arduino Uno?

The full edition does not (2 KB RAM is too little). [zerolag-ui-lite](lite.md) is made for it: 51 widgets on a 128x64 OLED.

## Is it faster than LVGL?

On a PC, yes, in every test of our benchmark. On simulated microcontrollers the small updates (touch, slider) need less work, a full redraw is about the same on a Cortex-M4, and on an ESP32 LVGL needs 12% less for it. zerolag-ui uses about 3 times less memory for the same screen. All numbers and the method: [benchmark.md](benchmark.md).

## Has it been tested on real boards?

Not yet. It is checked on a PC and on simulated boards (Uno, ESP32, Cortex-M4). If you try it on hardware, please [tell us what you see](https://github.com/Araham7/zerolag-ui/issues); [this guide](../tutorials/09-measure-on-your-board.md) says how to measure.

## Can I design screens without writing C?

Yes, with [zerolag-ui Studio](https://github.com/Araham7/zerolag-ui-studio) in the browser. It exports the C code.

## What is the license?

The **Apache License 2.0** ([LICENSE](../LICENSE)). You may use, change and sell products with zerolag-ui, also closed ones, for free.

## What do I have to do in my product?

Give the user the text of the [LICENSE](../LICENSE) and the [NOTICE](../NOTICE), which names Araham Abeddin as the author. The manual, the documentation or an "About" screen is enough. If you changed zerolag-ui's own files and pass them on, say so in those files. Your own code stays yours. The fonts keep their own free licenses (DejaVu, Noto); add their texts from `src/fonts/` when you use them.
