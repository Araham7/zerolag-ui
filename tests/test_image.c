/* test_image.c: every image format, tint and clipping, and animated images.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"

#define W 13
#define H 5
static uint32_t src[W * H];
static uint8_t buf[W * H * 4 + 1100];

static void bits(uint8_t *o, int bpp, unsigned (*v)(int))
{
	int row = (W * bpp + 7) >> 3;
	memset(o, 0, (size_t)row * H);
	for (int y = 0; y < H; y++)
		for (int x = 0; x < W; x++) o[y * row + (x * bpp >> 3)] |= (uint8_t)(v(y * W + x) << (8 - bpp - (x * bpp & 7)));
}
static unsigned mask;
static unsigned idx(int k) { return (unsigned)k * 7 & mask; }
static unsigned one(int k) { return k % 3 == 0; }

/* fills buf in format fmt; returns the color each pixel must have (0 alpha = nothing drawn) */
static uint32_t want(int fmt, int k)
{
	uint32_t p = src[k];
	unsigned r = p >> 16 & 255, g = p >> 8 & 255, b = p & 255;
	switch (fmt) {
	case ZL_UI_IMG_RGB332: r >>= 5; g >>= 5; b >>= 6; return 0xff000000u | (r << 5 | r << 2 | r >> 1) << 16 | (g << 5 | g << 2 | g >> 1) << 8 | b * 85;
	case ZL_UI_IMG_L8: return 0xff000000u | g * 0x10101u;
	case ZL_UI_IMG_I1: case ZL_UI_IMG_I2: case ZL_UI_IMG_I4: case ZL_UI_IMG_I8: return 0xff000000u | idx(k) * 0x010305u;
	case ZL_UI_IMG_A1: return one(k) ? 0xff00ff80u : 0;
	default: return p;
	}
}
static void fill(int fmt)
{
	for (int k = 0; k < W * H; k++) src[k] = 0xff000000u | (uint32_t)(k * 0x030507);
	for (int k = 0; k < W * H; k++) {
		uint8_t r = (uint8_t)(src[k] >> 16), g = (uint8_t)(src[k] >> 8), b = (uint8_t)src[k];
		if (fmt == ZL_UI_IMG_RGB888) { buf[k * 3] = r; buf[k * 3 + 1] = g; buf[k * 3 + 2] = b; }
		if (fmt == ZL_UI_IMG_RGB332) buf[k] = (uint8_t)((r & 0xe0) | (g >> 5 << 2) | b >> 6);
		if (fmt == ZL_UI_IMG_L8) buf[k] = g;
	}
	if (fmt == ZL_UI_IMG_A1) bits(buf, 1, one);
	if (fmt >= ZL_UI_IMG_I1 && fmt <= ZL_UI_IMG_I8) {
		int bpp = 1 << (fmt - ZL_UI_IMG_I1);
		mask = (1u << bpp) - 1;
		for (unsigned i = 0; i <= mask; i++) { uint32_t c = i * 0x010305u; buf[i * 4] = (uint8_t)c; buf[i * 4 + 1] = (uint8_t)(c >> 8); buf[i * 4 + 2] = (uint8_t)(c >> 16); buf[i * 4 + 3] = 255; }
		bits(buf + (mask + 1) * 4, bpp, idx);
	}
}

int main(void)
{
	zl_ui_sim sim;
	zl_ui_sim_open(&sim, 120, 80, ZL_UI_FMT_XRGB8888, 20, pool, sizeof pool);
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_image_dsc d = { W, H, 0, buf };
	zl_ui_obj *im = zl_ui_image_create(s, &d);
	zl_ui_set_pos(im, 10, 10); zl_ui_set_size(im, W, H);
	zl_ui_image_set_tint(im, 0);
	zl_ui_tick(0);
	(void)on_ev;
	uint32_t bg = sim.fb[0] & 0xffffff;
	for (int fmt = ZL_UI_IMG_RGB888; fmt <= ZL_UI_IMG_A1; fmt++) {
		d.fmt = (uint8_t)fmt;
		fill(fmt);
		zl_ui_image_set_tint(im, fmt == ZL_UI_IMG_A1 ? 0x00ff80 : 0);
		zl_ui_tick(10);
		int bad = 0;
		for (int k = 0; k < W * H; k++) {
			uint32_t w = want(fmt, k), got = sim.fb[(10 + k / W) * 120 + 10 + k % W] & 0xffffff;
			bad += got != (w >> 24 ? w & 0xffffff : bg);
			bad += (zl_ui_image_pixel(&d, k % W, k / W) >> 24) != w >> 24;
		}
		CHECK(!bad, "format %d: %d pixels wrong", fmt, bad);
		zl_ui_area a = { 13, 11, 16, 13 };
		zl_ui_invalidate_area(&a);
		CHECK(same_as_full(&sim), "format %d: a part drawn alone is the same", fmt);
	}

	/* animation: 3 frames of 100, 50 and 200 ms */
	static const uint16_t px[3][4] = { { 0xf800, 0xf800, 0xf800, 0xf800 }, { 0x07e0, 0x07e0, 0x07e0, 0x07e0 }, { 0x001f, 0x001f, 0x001f, 0x001f } };
	static const zl_ui_image_dsc fr[3] = { { 2, 2, ZL_UI_IMG_RGB565, px[0] }, { 2, 2, ZL_UI_IMG_RGB565, px[1] }, { 2, 2, ZL_UI_IMG_RGB565, px[2] } };
	static const uint16_t ms[3] = { 100, 50, 200 };
	zl_ui_obj *g = zl_ui_image_create(s, NULL);
	zl_ui_set_pos(g, 60, 40); zl_ui_set_size(g, 2, 2);
	zl_ui_tick(1000);
	zl_ui_image_set_frames(g, fr, ms, 3, true);
#define AT(t, c) zl_ui_tick(1000 + (t)); CHECK((sim.fb[40 * 120 + 60] & 0xffffff) == (c), "frame at %d ms: %06x", t, (unsigned)sim.fb[40 * 120 + 60])
	AT(10, 0xff0000u); AT(90, 0xff0000u); AT(120, 0x00ff00u); AT(180, 0x0000ffu); AT(340, 0x0000ffu); AT(360, 0x0000ffu); AT(370, 0xff0000u);
	uint32_t n = drawn();
	AT(400, 0xff0000u);
	CHECK(drawn() - n == 0, "the same frame is not drawn again");
	zl_ui_image_set_src(g, &fr[1]);
	AT(600, 0x00ff00u); AT(900, 0x00ff00u);
	zl_ui_image_set_frames(g, fr, NULL, 2, false);
	AT(1300, 0x00ff00u);
	zl_ui_obj_del(g);
	zl_ui_tick(3000);
	CHECK(same_as_full(&sim), "partial redraw is the same as a full one");
	zl_ui_sim_close(&sim);
	printf("test_image: %d checks, %d failed\n", checks, fails);
	return fails != 0;
}
