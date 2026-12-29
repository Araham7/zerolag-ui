# Pictures and fonts from files

zerolag-ui can read picture files and TrueType fonts on the board, from an SD card, SPIFFS, a Linux file system or from flash. The decoders are its own C code (WebP: simplewebp, BSD license, in `src/webp/`); nothing else is needed, and nothing of it is linked until you use it.

| File | What is read |
|---|---|
| PNG | all colour types, 1 to 16 bit, palettes, transparency, interlaced |
| JPEG | baseline, gray and colour, all subsamplings, restart markers; also progressive (needs more memory, see below) |
| WebP | lossy, lossless, transparent; after `zl_ui_use_webp()`. Not moving ones |
| BMP | 1, 4, 8, 16, 24 and 32 bit |
| GIF | moving, transparent, interlaced |
| TTF, OTF | TrueType and PostScript (CFF) outlines, also letters that are put together (é, ü). No variable .otf, no hinting |

Pictures and fonts that never change are better in flash: they need no RAM and no time ([images.md](images.md), [google-fonts.md](google-fonts.md)).

## A picture

```c
#include "zl_ui.h"

void screen(zl_ui_obj *parent)
{
	zl_ui_obj *p = zl_ui_picture_create(parent, "/sd/photo.jpg");      /* a GIF plays by itself */
	if (!zl_ui_picture_ok(p)) zl_ui_label_create(parent, "No picture");
}
```

`zl_ui_picture_create_data(parent, data, bytes)` shows a file that is in flash. To use a picture in other places (an image that turns, a picture button, the look of a widget), load it yourself:

```c
#include "zl_ui.h"

static zl_ui_image_dsc logo;

void screen(zl_ui_obj *parent)
{
	if (zl_ui_pic_load("/sd/logo.png", ZL_UI_PIC_AUTO, &logo)) zl_ui_image_set_angle(zl_ui_image_create(parent, &logo), 150);
}
```

`zl_ui_pic_free(&logo)` gives the memory back, after the widgets are gone.

## WebP

`zl_ui_use_webp();` once at the start; from then on every function above reads `.webp` too. It is a separate call because the decoder takes about 30 KB of flash.

## A font

```c
#include "zl_ui.h"

void screen(zl_ui_obj *parent)
{
	const zl_ui_font *f = zl_ui_ttf_load("/sd/Poppins-Regular.ttf", 24, NULL);    /* NULL = English and Western Europe */
	zl_ui_obj *l = zl_ui_label_create(parent, "Hello");
	if (f) zl_ui_set_font(l, f);
}
```

Give the letters you need as the last argument (`"0123456789:.°C"`) to save memory. Hindi, Urdu and other scripts whose letters join need shaping rules too: use the ready fonts of [languages.md](languages.md).

## Memory

| | Bytes |
|---|---|
| Finished picture | width x height x 2 (RGB565) or x 4 (when it can be see-through) |
| While a PNG is read | 32 KB and two rows |
| While a JPEG is read | 4 KB and one block row |
| While a progressive JPEG is read | width x height x 2 per colour part (up to x 6) |
| While a WebP is read | about width x height x 8 |
| A GIF, all the time | width x height x 4 and 18 KB |
| 191 letters at 24 px | about 25 KB; while they are made also the whole .ttf file |

Without more they come from zerolag-ui's pool. On an ESP32 with PSRAM:

```
static void *big(size_t n) { return heap_caps_malloc(n, MALLOC_CAP_SPIRAM); }
zl_ui_pic_memory(big, heap_caps_free);
```

## How files are opened

`fopen` works on Linux and in ESP-IDF with a mounted card. For the Arduino SD library give three functions:

```
static void *f_open(const char *p) { File *f = new File(SD.open(p)); if (*f) return f; delete f; return NULL; }
static size_t f_read(void *f, void *b, size_t n) { return ((File *)f)->read((uint8_t *)b, n); }
static void f_close(void *f) { ((File *)f)->close(); delete (File *)f; }
static const zl_ui_files sd = { f_open, f_read, f_close };
zl_ui_files_use(&sd);
```

## Checked

The tests make 32 files of every kind with Pillow, read them back and compare every pixel (PNG, BMP and GIF: the same; JPEG: at most 3 of 255 different, with halved colours 14, because Pillow smooths them). 60 damaged copies of each file, and 40 damaged fonts, are read under a memory checker. Not yet tried with a real SD card on a real board.
