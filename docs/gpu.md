# GPU and 2D engines

zerolag-ui can hand its drawing to a GPU or a 2D engine. The CPU renderer always stays: a backend says for each call "I drew it" or "not me", and then the CPU draws it. So a backend can never leave something undrawn, and you can start with one function and add more later.

![OpenGL ES 2 renderer: values page](../screenshots/gpu-02-values.png)

*This picture was drawn by the OpenGL ES 2 renderer (Mesa llvmpipe on a PC). It matches the CPU picture: 0.000% of pixels differ by more than a tiny amount, the biggest difference of a color channel is 3 of 255.*

## Backends

| Backend | Where | What the engine draws | Status |
|---|---|---|---|
| **OpenGL ES 2** (`ports/gles2`) | Raspberry Pi, Linux with a GPU, ZeroLag OS phones (Adreno, Mali), PC | **everything**: boxes, rounded corners, gradients, borders, shadows, arcs, lines, text, images | Runs on a PC with Mesa llvmpipe (a GPU made in software). All 11 gallery pages match the CPU. Not yet run on a real GPU. |
| **STM32 DMA2D** (`ports/stm32-hal/zl_ui_dma2d.c`) | STM32F429, F469, F7, H7, L4R/L4S, U5 | big plain fills (opaque and see-through), images ARGB8888 / RGB565 / A8 | Checked on a PC against a DMA2D model that follows the reference manual: 8 pages in 16-bit and 32-bit match the CPU. Not yet run on a board. |
| **ESP32-P4 PPA** (`ports/esp-idf/ppa`) | ESP32-P4 (ESP-IDF 5.3 or newer) | big opaque fills, images ARGB8888 / RGB565 / A8 | Compiled on a PC against the real ESP-IDF 5.4 PPA headers. Not built in an ESP-IDF project and not run on a P4 yet. |
| CPU (always there) | every chip | everything | The normal renderer, see [design.md](design.md#drawing) |

ESP32, ESP32-S3, RP2040, AVR and other chips without a 2D engine use the CPU renderer as before; nothing changes for them and nothing extra is linked.

## How it fits together

```mermaid
flowchart TD
    W["Widget draw code<br/>zl_ui_draw_rect / border / arc / line / text / image"] --> Q{"display.gpu set,<br/>and this call supported?"}
    Q -- "yes, the GPU drew it" --> G["GPU or 2D engine"]
    Q -- "no (NULL or returned false)" --> C["CPU renderer<br/>(always works)"]
    G --> T1["Full renderer (OpenGL ES 2):<br/>its own frame texture"]
    G --> T2["2D engine (DMA2D, PPA):<br/>the normal draw buffer"]
    C --> T2
    T1 --> S["Screen"]
    T2 --> F["flush()"] --> S
```

There are two kinds of backends:

- **2D engines** (DMA2D, PPA) work on the normal draw buffer. They take the big jobs: the inside of a box (the straight rows between the rounded corners), plain fills and images. The CPU still draws the corners, the antialiased edges and the text into the same buffer. Every engine call waits until the engine is done, so the CPU and the engine never touch the same pixels at the same time.
- **Full renderers** (OpenGL ES 2) draw every call themselves into their own target (an FBO texture). The draw buffer is not used. `full = true` tells the core to draw each dirty area in one pass instead of strips. On a shaped screen (`zl_ui_display.visible`) a full renderer gets the dirty areas cut to the visible box, and its row fills stop at the edge of the glass; the 2D engines may fill a little outside, which the glass doesn't show.

## The interface

```c
typedef struct zl_ui_gpu {
	const char *name;
	bool full;            /* draws everything into its own target */
	uint32_t min_px;      /* smaller fills stay on the CPU (setup cost) */
	void (*begin)(...);   /* before a buffer / area is drawn */
	void (*end)(...);     /* after it, before flush: finish the GPU work */
	bool (*fill)(...);    /* plain block in one color */
	bool (*rect)(...);    /* box with rounded corners and gradient */
	bool (*border)(...); bool (*shadow)(...); bool (*arc)(...); bool (*line)(...);
	bool (*glyph)(...);   /* one 4-bit glyph of a font */
	bool (*image)(...);
	void *user;
} zl_ui_gpu;
```

Every function is optional. Return `true` when it drew, `false` to let the CPU draw. The opacity you get is already multiplied with the parent's opacity, and you must keep to `d->clip`. Set it on the display before `zl_ui_init()`:

```c
disp.gpu = zl_ui_dma2d_gpu();        /* or zl_ui_ppa_gpu(bytes), zl_ui_gles2_gpu(g) */
```

The full prototypes are in `src/zl_ui.h` (section "GPU").

## OpenGL ES 2 renderer

How it is fast:

- **Every call is one quad** (two triangles), already cut to the clip box, so the GPU only shades pixels that can change.
- **One shader for everything.** The fragment shader has the same signed distance math as the CPU renderer for rounded boxes, borders, shadows, arcs (with round ends) and lines, so both renderers give the same picture.
- **Batching.** Quads are collected and sent with one `glDrawArrays`. A normal page is **one draw call** per frame (the chart page is 4). The batch is only cut when an image texture changes.
- **Glyph atlas.** Each glyph is put into one 2048x2048 alpha texture the first time it is drawn, then reused. Script fonts (Hindi, Urdu...) store packed glyphs; `zl_ui_glyph_alpha(font, glyph, out)` gives any glyph as 8-bit alpha, so your own GPU code never has to read the font format. `make test-gpu` also draws the 5 language pages and compares them with the CPU.
- **Single pixels** (`zl_ui_draw_px`, used by the color wheel and the area chart) are collected on the CPU and sent as one texture, instead of one quad per pixel. This cut the chart page from 80,558 quads to 137.
- **Partial redraw still works**: the frame lives in an FBO texture, only dirty areas are drawn again, and `zl_ui_gles2_present()` shows it.

```c
#include "zl_ui_gles2.h"
/* your EGL setup made an OpenGL ES 2 context current (GBM/DRM, Wayland, X11, or zl_ui_egl.h) */
zl_ui_gles2 *g = zl_ui_gles2_create(W, H);
static uint32_t line[W];                 /* the CPU buffer is not used, one line is enough */
zl_ui_display disp = { .w = W, .h = H, .fmt = ZL_UI_FMT_XRGB8888, .buf = line, .buf_px = W,
                       .flush = zl_ui_gles2_flush, .frame = my_frame, .gpu = zl_ui_gles2_gpu(g) };
zl_ui_init(&disp, pool, sizeof pool);

static void my_frame(zl_ui_display *d) { zl_ui_gles2_present(g, W, H); eglSwapBuffers(dpy, surface); }
```

`ports/gles2/zl_ui_egl.c` makes a context with no window (Mesa "surfaceless"), for tests and screenshots. For a real screen use your own EGL setup; showing it on DRM/KMS (Raspberry Pi without a desktop, ZeroLag OS) with GBM is the next step and is not written yet.

Test it: `make test-gpu` (needs EGL and OpenGL ES 2 headers, on Ubuntu `libegl-dev libgles-dev` and Mesa).

## STM32 DMA2D

```c
#include "zl_ui_dma2d.h"
__HAL_RCC_DMA2D_CLK_ENABLE();
disp.gpu = zl_ui_dma2d_gpu();
```

- Plain fills: register to memory mode. See-through fills: blend mode with a fixed color.
- Images: memory to memory (RGB565 onto RGB565), with format change (RGB565 onto 32-bit), or blend (ARGB8888, A8 with a tint, see-through RGB565).
- The small image formats (RGB888, RGB332, L8, I1 to I8, A1) are drawn by the CPU; OpenGL ES 2 turns every format into a texture.
- Blocks smaller than 64 pixels stay on the CPU (`ZL_UI_DMA2D_MIN_PX`).
- F7 / H7 with data cache: define `ZL_UI_DMA2D_CACHE_CLEAN(addr, bytes)`.
- `ZL_UI_FMT_RGB565_SWAP` buffers stay on the CPU, because most DMA2D blocks cannot swap bytes.

`tests/test_dma2d.c` runs the backend against a DMA2D model on the PC (`make test`). The model is our reading of the reference manual, so it checks our register programming, not the silicon.

## ESP32-P4 PPA

```c
#include "zl_ui_ppa.h"
size_t bytes = (W * ROWS * 2 + 63) & ~63u;
disp.buf = heap_caps_aligned_calloc(64, 1, bytes, MALLOC_CAP_DMA | MALLOC_CAP_SPIRAM);
disp.gpu = zl_ui_ppa_gpu(bytes);
```

PPA wants the buffer aligned to 64 bytes and its size a multiple of 64. Fills of 256 pixels and more and images go to the PPA.

## Speed: what we measured and what we did not

`make test-gpu` draws every gallery page (480x800, 32-bit) on both renderers. On this PC the "GPU" is **Mesa llvmpipe, which is a GPU made in software running on the same 4 CPU cores**. So these times say nothing about a real GPU:

| All 11 pages, full redraw each | Time |
|---|---|
| zerolag-ui CPU renderer | 6.1 ms |
| zerolag-ui OpenGL ES 2 on llvmpipe (software) | 11.4 ms |

On llvmpipe the GPU path is slower, as expected: the same CPU does the work, plus the GL overhead. What the test does show is that the GPU path draws the same picture with **1 draw call for a normal page** and a few hundred quads. The real speed on a Raspberry Pi (VideoCore) or a phone GPU (Adreno 630 on the Poco F1) must still be measured; it will go into [benchmark.md](benchmark.md) when it is measured.

LVGL also has GPU support (several draw units). We have not compared GPU against GPU, so we do not claim to be faster there.
