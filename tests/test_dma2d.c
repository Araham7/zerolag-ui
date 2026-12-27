/* test_dma2d.c: runs the STM32 DMA2D backend against a small DMA2D model (written from
 * the reference manual's description of R2M, M2M, M2M_PFC and M2M_BLEND) and checks that
 * every gallery page and some images look the same as with the CPU alone.
 * This checks our register programming; it does not replace a real STM32. */
#define main gallery_main
#include "../demos/gallery.c"
#undef main
#include <string.h>

typedef struct {
	volatile uintptr_t CR, ISR, IFCR, FGMAR, FGOR, BGMAR, BGOR, FGPFCCR, FGCOLR, BGPFCCR, BGCOLR,
	                   FGCMAR, BGCMAR, OPFCCR, OCOLR, OMAR, OOR, NLR, LWR, AMTCR;
} dma2d_model;
static dma2d_model M;
static unsigned ops[4];

/* read pixel i of a buffer in color mode cm as ARGB8888 */
static uint32_t rd(uintptr_t base, unsigned cm, size_t i)
{
	if (cm == 0) return ((const uint32_t *)base)[i];
	if (cm == 2) {
		uint16_t p = ((const uint16_t *)base)[i];
		unsigned r = (p >> 11) & 31, g = (p >> 5) & 63, b = p & 31;
		return 0xff000000u | (r << 3 | r >> 2) << 16 | (g << 2 | g >> 4) << 8 | (b << 3 | b >> 2);
	}
	if (cm == 9) return (uint32_t)((const uint8_t *)base)[i] << 24;   /* A8: color from FGCOLR */
	return 0;
}
static void wr(uintptr_t base, unsigned cm, size_t i, uint32_t c)
{
	if (cm == 0) ((uint32_t *)base)[i] = c;
	else ((uint16_t *)base)[i] = (uint16_t)(((c >> 8) & 0xf800) | ((c >> 5) & 0x07e0) | ((c >> 3) & 0x001f));
}
static uint32_t layer(uintptr_t pfc, uint32_t c, uint32_t fixed)
{
	unsigned cm = pfc & 15, am = (pfc >> 16) & 3, al = (unsigned)(pfc >> 24) & 255, a = c >> 24;
	if (cm == 9) c = (c & 0xff000000u) | (fixed & 0xffffff);
	if (am == 1) a = al; else if (am == 2) a = a * al / 255;
	return (c & 0xffffff) | (uint32_t)a << 24;
}
static void model_run(void)
{
	unsigned mode = (unsigned)(M.CR >> 16) & 3, w = (unsigned)(M.NLR >> 16), h = (unsigned)(M.NLR & 0xffff);
	unsigned ocm = (unsigned)M.OPFCCR & 7;
	ops[mode]++;
	for (unsigned y = 0; y < h; y++)
		for (unsigned x = 0; x < w; x++) {
			size_t oi = y * (w + M.OOR) + x;
			if (mode == 3) {                                 /* R2M */
				if (ocm == 0) ((uint32_t *)M.OMAR)[oi] = (uint32_t)M.OCOLR;
				else ((uint16_t *)M.OMAR)[oi] = (uint16_t)M.OCOLR;
				continue;
			}
			unsigned fcm = (unsigned)M.FGPFCCR & 15;
			uint32_t f = layer(M.FGPFCCR, rd(M.FGMAR, fcm, y * (w + M.FGOR) + x), (uint32_t)M.FGCOLR);
			if (mode == 0 || mode == 1) { wr(M.OMAR, ocm, oi, f); continue; }
			uint32_t b = layer(M.BGPFCCR, rd(M.BGMAR, (unsigned)M.BGPFCCR & 15, y * (w + M.BGOR) + x), 0);
			unsigned af = f >> 24, ab = b >> 24, am = af * ab / 255, ao = af + ab - am;
			uint32_t o = 0;
			for (int s = 0; s < 24; s += 8) {
				unsigned cf = f >> s & 255, cb = b >> s & 255;
				unsigned v = ao ? (cf * af + cb * ab - cb * am) / ao : 0;
				o |= (v > 255 ? 255 : v) << s;
			}
			wr(M.OMAR, ocm, oi, o | (uint32_t)ao << 24);
		}
	M.CR &= ~(uintptr_t)1;
}

#define ZL_UI_DMA2D_MOCK
#define ZL_UI_DMA2D_REGS (&M)
#define ZL_UI_DMA2D_ADDR uintptr_t
#define ZL_UI_DMA2D_KICK() model_run()
#include "../ports/stm32-hal/zl_ui_dma2d.c"

static uint32_t argb_img[40 * 40];
static uint16_t rgb_img[40 * 40];
static uint8_t a8_img[40 * 40];

static void image_page(void)
{
	zl_ui_obj *s = page("Images");
	for (int y = 0; y < 40; y++)
		for (int x = 0; x < 40; x++) {
			int i = y * 40 + x;
			argb_img[i] = (uint32_t)(x * 6) << 24 | (uint32_t)(y * 6) << 16 | 0x40c0u;
			rgb_img[i] = (uint16_t)((x / 2) << 11 | y << 5 | 12);
			a8_img[i] = (uint8_t)((x + y) * 3);
		}
	static zl_ui_image_dsc a = { 40, 40, ZL_UI_IMG_ARGB8888, argb_img }, b = { 40, 40, ZL_UI_IMG_RGB565, rgb_img }, c = { 40, 40, ZL_UI_IMG_A8, a8_img };
	zl_ui_obj *r = row(s);
	zl_ui_image_create(r, &a); zl_ui_image_create(r, &b); zl_ui_image_create(r, &c);
	zl_ui_obj *half = zl_ui_image_create(r, &b); zl_ui_set_opa(half, 128);
}

static int compare(const uint32_t *x, const uint32_t *y, int n, int *maxd)
{
	int bad = 0; *maxd = 0;
	for (int p = 0; p < n; p++)
		for (int s = 0; s < 24; s += 8) {
			int a = (int)(x[p] >> s & 255), b = (int)(y[p] >> s & 255), e = a > b ? a - b : b - a;
			if (e > *maxd) *maxd = e;
			if (e > 8) { bad++; break; }
		}
	return bad;
}

int main(void)
{
	int fails = 0;
	static const int fmts[2] = { ZL_UI_FMT_XRGB8888, ZL_UI_FMT_RGB565 };
	for (int f = 0; f < 2; f++) {
		zl_ui_sim sim;
		if (zl_ui_sim_open(&sim, 320, 480, fmts[f], 24, pool, sizeof pool)) return 1;
		static void (*const pg[])(void) = { basic, values, text_page, list_page, chart_page, gauge_page, dark_page, image_page };
		uint32_t *cpu = malloc(320 * 480 * 4);
		unsigned total = 0;
		for (int i = 0; i < 8; i++) {
			sim.disp.gpu = NULL;
			zl_ui_obj_clean(zl_ui_top_layer());
			pg[i](); zl_ui_sim_wait(400);
			zl_ui_invalidate_area(&zl_ui_screen()->a); zl_ui_refresh();
			memcpy(cpu, sim.fb, 320 * 480 * 4);
			memset(ops, 0, sizeof ops);
			sim.disp.gpu = zl_ui_dma2d_gpu();
			zl_ui_invalidate_area(&zl_ui_screen()->a); zl_ui_refresh();
			int maxd, bad = compare(cpu, sim.fb, 320 * 480, &maxd);
			unsigned n = ops[0] + ops[1] + ops[2] + ops[3];
			total += n;
			if (bad > 320 * 480 / 1000 || !n) { fails++; printf("FAIL page %d fmt %d: %d pixels differ (max %d), %u DMA2D ops\n", i, f, bad, maxd, n); }
		}
		printf("dma2d %s: 8 pages, %u DMA2D operations, same picture as CPU\n", f ? "RGB565" : "XRGB8888", total);
		free(cpu);
		zl_ui_sim_close(&sim);
	}
	printf("test_dma2d: %s\n", fails ? "FAIL" : "PASS");
	return fails ? 1 : 0;
}
