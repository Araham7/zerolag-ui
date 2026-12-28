/* zl_ui_dma2d.c: STM32 DMA2D backend for zerolag-ui (see zl_ui_dma2d.h).
 * Register level (CMSIS names), so it works with or without the HAL DMA2D driver.
 * Written from the reference manual's register description; the draw buffer is the
 * output and the background of every operation. Each operation waits until DMA2D is
 * done, so the CPU and DMA2D never draw the same pixels at the same time.
 * Status: checked on the PC against a DMA2D model in tests/test_dma2d.c; not yet run
 * on a board. */
#ifndef ZL_UI_DMA2D_MOCK
#include "main.h"                 /* CubeMX: device header with DMA2D */
#endif
#include "zl_ui_dma2d.h"

#ifndef ZL_UI_DMA2D_REGS
#define ZL_UI_DMA2D_REGS DMA2D
#endif
#ifndef ZL_UI_DMA2D_KICK
#define ZL_UI_DMA2D_KICK() ((void)0)     /* the model in the test runs the operation here */
#endif
#ifndef ZL_UI_DMA2D_CACHE_CLEAN
#define ZL_UI_DMA2D_CACHE_CLEAN(addr, bytes) ((void)0)
#endif
#ifndef ZL_UI_DMA2D_ADDR
#define ZL_UI_DMA2D_ADDR uint32_t        /* type of an address register (32 bits on STM32) */
#endif
#ifndef ZL_UI_DMA2D_MIN_PX
#define ZL_UI_DMA2D_MIN_PX 64            /* smaller blocks are faster on the CPU */
#endif

#define R ZL_UI_DMA2D_REGS
enum { MODE_M2M = 0u << 16, MODE_PFC = 1u << 16, MODE_BLEND = 2u << 16, MODE_R2M = 3u << 16 };
enum { CM_ARGB8888 = 0, CM_RGB565 = 2, CM_A8 = 9 };
enum { AM_KEEP = 0u << 16, AM_REPLACE = 1u << 16, AM_MULT = 2u << 16 };

static uint32_t out_cm(uint8_t fmt) { return fmt == ZL_UI_FMT_XRGB8888 ? CM_ARGB8888 : CM_RGB565; }
static int bpp(uint8_t fmt) { return fmt == ZL_UI_FMT_XRGB8888 ? 4 : 2; }

static void run(zl_ui_draw *d, uint32_t mode, int w, int h)
{
	(void)d;
	ZL_UI_DMA2D_CACHE_CLEAN(d->buf, (size_t)(d->buf_a.x1 - d->buf_a.x0) * (d->buf_a.y1 - d->buf_a.y0) * bpp(d->fmt));
	R->NLR = (uint32_t)w << 16 | (uint32_t)h;
	R->CR = mode | 1u;                                     /* START */
	ZL_UI_DMA2D_KICK();
	while (R->CR & 1u) {}
}

/* Address and line offset of screen point (x, y) in the draw buffer. */
static ZL_UI_DMA2D_ADDR at(const zl_ui_draw *d, int x, int y)
{
	int bw = d->buf_a.x1 - d->buf_a.x0;
	return (ZL_UI_DMA2D_ADDR)(uintptr_t)((uint8_t *)d->buf + ((size_t)(y - d->buf_a.y0) * bw + (x - d->buf_a.x0)) * bpp(d->fmt));
}

static bool fill(const zl_ui_gpu *g, zl_ui_draw *d, const zl_ui_area *a, zl_color c, uint8_t opa)
{
	(void)g;
	if (d->fmt == ZL_UI_FMT_RGB565_SWAP) return false;
	int w = a->x1 - a->x0, h = a->y1 - a->y0, bw = d->buf_a.x1 - d->buf_a.x0;
	ZL_UI_DMA2D_ADDR o = at(d, a->x0, a->y0), off = (uint32_t)(bw - w);
	R->OPFCCR = out_cm(d->fmt);
	R->OMAR = o; R->OOR = off;
	if (opa >= 254) {                                      /* register to memory: plain fill */
		R->OCOLR = d->fmt == ZL_UI_FMT_XRGB8888 ? (0xff000000u | c)
		         : (((c >> 8) & 0xf800) | ((c >> 5) & 0x07e0) | ((c >> 3) & 0x001f));
		run(d, MODE_R2M, w, h);
		return true;
	}
	/* blend one color over the buffer: the foreground is "A8" with its alpha replaced by
	 * opa, so its memory is read but not used (we point it at the buffer itself). */
	R->FGMAR = o; R->FGOR = 0;
	R->FGCOLR = c & 0xffffff;
	R->FGPFCCR = CM_A8 | AM_REPLACE | (uint32_t)opa << 24;
	R->BGMAR = o; R->BGOR = off;
	R->BGPFCCR = out_cm(d->fmt) | AM_REPLACE | 0xffu << 24;   /* XRGB: the buffer's alpha byte means nothing */
	run(d, MODE_BLEND, w, h);
	return true;
}

static bool image(const zl_ui_gpu *g, zl_ui_draw *d, int x, int y, const zl_ui_image_dsc *img, zl_color tint, uint8_t opa)
{
	(void)g;
	if (d->fmt == ZL_UI_FMT_RGB565_SWAP) return false;
	if (img->fmt > ZL_UI_IMG_A8 || (img->fmt == ZL_UI_IMG_ARGB8888 && tint)) return false;      /* tinted color images and the small formats: CPU */
	zl_ui_area a = { (zl_coord)x, (zl_coord)y, (zl_coord)(x + img->w), (zl_coord)(y + img->h) }, cl;
	if (!zl_ui_area_clip(&cl, &a, &d->clip)) return true;
	int w = cl.x1 - cl.x0, h = cl.y1 - cl.y0, bw = d->buf_a.x1 - d->buf_a.x0;
	if ((uint32_t)(w * h) < ZL_UI_DMA2D_MIN_PX) return false;
	int ib = img->fmt == ZL_UI_IMG_ARGB8888 ? 4 : img->fmt == ZL_UI_IMG_RGB565 ? 2 : 1;
	const uint8_t *src = (const uint8_t *)img->data + ((size_t)(cl.y0 - y) * img->w + (cl.x0 - x)) * ib;
	ZL_UI_DMA2D_ADDR o = at(d, cl.x0, cl.y0), off = (uint32_t)(bw - w);
	R->FGMAR = (ZL_UI_DMA2D_ADDR)(uintptr_t)src; R->FGOR = (uint32_t)(img->w - w);
	R->OPFCCR = out_cm(d->fmt); R->OMAR = o; R->OOR = off;
	uint32_t cm = img->fmt == ZL_UI_IMG_ARGB8888 ? CM_ARGB8888 : img->fmt == ZL_UI_IMG_RGB565 ? CM_RGB565 : CM_A8;
	if (img->fmt == ZL_UI_IMG_RGB565 && opa >= 254) {      /* opaque copy (with format change if needed) */
		R->FGPFCCR = cm;
		run(d, out_cm(d->fmt) == CM_RGB565 ? MODE_M2M : MODE_PFC, w, h);
		return true;
	}
	R->FGCOLR = tint & 0xffffff;
	R->FGPFCCR = cm | (img->fmt == ZL_UI_IMG_RGB565 ? AM_REPLACE : AM_MULT) | (uint32_t)opa << 24;
	R->BGMAR = o; R->BGOR = off; R->BGPFCCR = out_cm(d->fmt) | AM_REPLACE | 0xffu << 24;
	run(d, MODE_BLEND, w, h);
	return true;
}

static const zl_ui_gpu dma2d = { .name = "STM32 DMA2D", .min_px = ZL_UI_DMA2D_MIN_PX, .fill = fill, .image = image };
const zl_ui_gpu *zl_ui_dma2d_gpu(void) { return &dma2d; }
