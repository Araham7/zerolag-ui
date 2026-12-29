/* test_pic.c: reads the picture files given as arguments and writes their pixels as raw ARGB
 * (tests/pics-test.py makes the files and compares); alone: broken data must not crash.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"
#include <stdlib.h>
static uint8_t big[64 << 20];
int main(int argc, char **argv)
{
	(void)on_ev; (void)pool;
	zl_ui_sim sim;
	zl_ui_sim_open(&sim, 320, 240, ZL_UI_FMT_RGB565, 20, big, sizeof big);
	zl_ui_use_webp();
	if (argc > 1) zl_ui_pic_memory(malloc, free);          /* so that a sanitizer sees every block */
	for (int i = 1; i + 1 < argc; i += 2) {
		zl_ui_image_dsc d;
		if (!zl_ui_pic_load(argv[i], ZL_UI_IMG_ARGB8888, &d)) { printf("not read %s\n", argv[i]); continue; }
		FILE *f = fopen(argv[i + 1], "wb"); if (!f) return 1;
		uint32_t wh[2] = { d.w, d.h }; fwrite(wh, 4, 2, f); fwrite(d.data, 4, (size_t)d.w * d.h, f); fclose(f);
		zl_ui_pic_free(&d);
		/* cut and damaged copies: false or a picture, never a crash */
		FILE *g = fopen(argv[i], "rb"); if (!g) return 1;
		static uint8_t a[1 << 20], b[1 << 20]; size_t n = fread(a, 1, sizeof a, g); fclose(g);
		unsigned r = 1;
		for (int k = 0; k < 60; k++) { memcpy(b, a, n); size_t m = n; if (k % 3 == 0) m = n * (size_t)k / 60; else for (int q = 0; q < k; q++) { r = r * 1103515245 + 12345; b[(r >> 8) % n] = (uint8_t)(r >> 20); } if (zl_ui_pic_decode(b, m, ZL_UI_PIC_AUTO, &d)) zl_ui_pic_free(&d); }
	}
	if (argc > 1) return 0;
	zl_ui_mem_info m0, m1; zl_ui_sim_wait(20); zl_ui_mem_get(&m0);
	static const uint8_t gif[] = { 'G', 'I', 'F', '8', '9', 'a', 2, 0, 1, 0, 0x80, 0, 0, 255, 0, 0, 0, 0, 255, 0x21, 0xF9, 4, 0, 5, 0, 0, 0, 0x2C, 0, 0, 0, 0, 2, 0, 1, 0, 0, 2, 2, 0x04, 0x0A, 0,
		0x21, 0xF9, 4, 0, 5, 0, 0, 0, 0x2C, 0, 0, 0, 0, 2, 0, 1, 0, 0, 2, 2, 0x4C, 0x0A, 0, 0x3B };
	zl_ui_obj *o = zl_ui_picture_create_data(NULL, gif, sizeof gif); CHECK(zl_ui_picture_ok(o), "gif opened"); zl_ui_sim_wait(20); uint32_t a = sim.fb[0] & 0xffffff; int turns = 0;
	for (int i = 0; i < 20; i++) { zl_ui_sim_wait(25); uint32_t b = sim.fb[0] & 0xffffff; turns += a != b; a = b; } CHECK(turns >= 6, "it moves: %d", turns);
	zl_ui_picture_pause(o, true); zl_ui_sim_wait(60); a = sim.fb[0]; zl_ui_sim_wait(200); CHECK(sim.fb[0] == a, "paused"); zl_ui_obj_del(o); zl_ui_sim_wait(20); zl_ui_mem_get(&m1); CHECK(m0.used == m1.used, "pool");
	o = zl_ui_picture_create(NULL, "/no/such/file.png"); CHECK(o && !zl_ui_picture_ok(o), "no file"); zl_ui_obj_del(o);
	printf("test_pic: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
