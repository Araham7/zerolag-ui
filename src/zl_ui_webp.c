/* zl_ui_webp.c: WebP pictures (lossy, lossless, see-through; the first picture of a moving one is not read).
 * Part of zerolag-ui. (c) 2026 Araham Abeddin
 *
 * The decoder is simplewebp by Google Inc., Miku AuahDark and contributors, 3-clause BSD license
 * (src/webp/LICENSE.md). Only a program that calls zl_ui_use_webp() has it: about 30 KB of flash. */
#include "zl_ui_int.h"

#define SIMPLEWEBP_DISABLE_STDIO
#define SIMPLEWEBP_IMPLEMENTATION
#if defined __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpragmas"
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#endif
#include "webp/simplewebp.h"
#if defined __GNUC__
#pragma GCC diagnostic pop
#endif

static void *a_get(void *u, size_t n) { (void)u; return zl_ui_big_get(n); }
static void a_put(void *u, void *p) { (void)u; zl_ui_big_put(p); }

static bool read_webp(const uint8_t *p, size_t n, uint8_t fmt, zl_ui_image_dsc *d)
{
	static const simplewebp_allocator mem = { a_get, a_put, NULL };
	simplewebp *s = NULL;
	size_t w = 0, h = 0;
	uint8_t *px = NULL;
	bool ok = false, alpha = false;
	if (simplewebp_load_from_memory((void *)(uintptr_t)p, n, &mem, &s) != SIMPLEWEBP_NO_ERROR) return false;
	simplewebp_get_dimensions(s, &w, &h);
	if (w && h && w <= 4096 && h <= 4096 && (px = zl_ui_big_get(w * h * 4)) && simplewebp_decode(s, px, NULL) == SIMPLEWEBP_NO_ERROR) {
		size_t k = w * h;
		for (size_t i = 0; i < k && !alpha; i++) alpha = px[i * 4 + 3] < 255;
		if (fmt == ZL_UI_PIC_AUTO) fmt = alpha ? ZL_UI_IMG_ARGB8888 : ZL_UI_IMG_RGB565;
		/* in place: a pixel never gets bigger */
		for (size_t i = 0; i < k; i++) {
			const uint8_t *q = px + i * 4;
			uint32_t v = (uint32_t)q[3] << 24 | (uint32_t)q[0] << 16 | (uint32_t)q[1] << 8 | q[2];
			if (fmt == ZL_UI_IMG_RGB565) { uint16_t c = (uint16_t)((v >> 8 & 0xF800) | (v >> 5 & 0x07E0) | (v >> 3 & 0x001F)); memcpy(px + i * 2, &c, 2); }
			else memcpy(px + i * 4, &v, 4);
		}
		*d = (zl_ui_image_dsc){ (uint16_t)w, (uint16_t)h, fmt == ZL_UI_IMG_RGB565 ? ZL_UI_IMG_RGB565 : ZL_UI_IMG_ARGB8888, px };
		ok = true;
	}
	if (!ok) zl_ui_big_put(px);
	simplewebp_unload(s);
	return ok;
}
void zl_ui_use_webp(void) { zl_ui_webp_fn = read_webp; }
