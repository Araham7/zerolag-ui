/* test_ttf.c <font.ttf>: letters made on the board, snapshot, timeline, curves, monitor, two
 * displays. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"
#include <stdlib.h>
static uint8_t p1[8 << 20], p2[1 << 20];
static int32_t va, vb;
static void seta(zl_ui_obj *o, int32_t v) { (void)o; va = v; }
static void setb(zl_ui_obj *o, int32_t v) { (void)o; vb = v; }
int main(int argc, char **argv)
{
	(void)on_ev; (void)pool;
	zl_ui_sim s1, s2; zl_ui_mem_info m0, m1;
	zl_ui_sim_open(&s1, 320, 240, ZL_UI_FMT_RGB565, 20, p1, sizeof p1); zl_ui_sim_wait(20); zl_ui_mem_get(&m0);
	if (argc > 1) {
		zl_ui_pic_memory(malloc, free);
		const zl_ui_font *f = zl_ui_ttf_load(argv[1], 24, NULL); CHECK(f != NULL, "font read");
		if (f) {
			zl_ui_obj *l = zl_ui_label_create(NULL, "Speed 1450 \xC3\xA9\xC3\xBC&@g"); zl_ui_set_font(l, f); zl_ui_set_pos(l, 10, 10); zl_ui_sim_wait(20);
			CHECK(f->count > 150 && l->a.x1 - l->a.x0 > 150 && l->a.x1 - l->a.x0 < 260 && f->line_h >= 24 && f->line_h < 36, "%d letters, %d wide, line %d", f->count, l->a.x1 - l->a.x0, f->line_h); CHECK(same_as_full(&s1), "picture");
			if (argc > 2) zl_ui_sim_png(&s1, argv[2]);
			zl_ui_obj_del(l); zl_ui_ttf_free(f);
		}
		f = zl_ui_ttf_load(argv[1], 16, "\xE2\x82\xAC" "BAAC"); CHECK(f && f->count == 4 && f->cp[0] == 'A' && f->cp[3] == 0x20AC, "only some letters, each once"); zl_ui_ttf_free(f);
		static uint8_t a[4 << 20], b[4 << 20]; FILE *fp = fopen(argv[1], "rb"); size_t n = fp ? fread(a, 1, sizeof a, fp) : 0; if (fp) fclose(fp);
		unsigned r = 7; for (int k = 0; k < 40 && n; k++) { memcpy(b, a, n); for (int q = 0; q < 200; q++) { r = r * 1103515245 + 12345; b[(r >> 4) % (k & 1 ? 3000 : n)] = (uint8_t)(r >> 21); } zl_ui_ttf_free(zl_ui_ttf_make(b, k % 5 ? n : n / 3, 20, NULL)); }   /* broken fonts must not crash */
	}
	zl_ui_pic_memory(NULL, NULL);
	CHECK(!zl_ui_ttf_load("/no/font.ttf", 16, NULL), "no file"); zl_ui_sim_wait(20); zl_ui_mem_get(&m1); CHECK(m0.used == m1.used, "pool %u %u", (unsigned)m0.used, (unsigned)m1.used);

	zl_ui_obj *b = zl_ui_button_create(NULL, "Hello"); zl_ui_set_pos(b, 40, 50); zl_ui_look_shadow(b, 0, 0, 0, 0, 0, 0); zl_ui_look_radius(b, 0, 0); zl_ui_sim_wait(20);
	static uint16_t px[320 * 240]; int w = b->a.x1 - b->a.x0, h = b->a.y1 - b->a.y0, bad = 0; CHECK(!zl_ui_snapshot(b, ZL_UI_FMT_RGB565, px, 10), "too small"); CHECK(zl_ui_snapshot(b, ZL_UI_FMT_RGB565, px, sizeof px), "snapshot");
	for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { uint32_t q = s1.fb[(b->a.y0 + y) * 320 + b->a.x0 + x]; bad += px[y * w + x] != (uint16_t)((q >> 19 & 31) << 11 | (q >> 10 & 63) << 5 | (q >> 3 & 31)); } CHECK(!bad, "%d pixels differ", bad);

	const zl_ui_step st[] = { { b, seta, 0, 100, 0, 100, ZL_UI_EASE_LINEAR }, { b, setb, 10, 20, 100, 100, ZL_UI_EASE_LINEAR }, { b, seta, 100, 0, 200, 100, ZL_UI_EASE_LINEAR } };
	zl_ui_timeline tl = { st, 3, 0 }; CHECK(zl_ui_timeline_length(&tl) == 300, "long"); zl_ui_timeline_seek(&tl, 50); CHECK(va >= 49 && va <= 51 && vb == 10, "%d %d", (int)va, (int)vb); zl_ui_timeline_seek(&tl, 150); CHECK(va == 100 && vb >= 14 && vb <= 16, "%d %d", (int)va, (int)vb); zl_ui_timeline_seek(&tl, 275); CHECK(va >= 23 && va <= 27 && vb == 20, "%d", (int)va);
	zl_ui_timeline_seek(&tl, 0); zl_ui_timeline_play(&tl, false, false); zl_ui_sim_wait(700); CHECK(va == 0 && vb == 20 && tl.pos == 300, "played"); zl_ui_timeline_play(&tl, true, false); zl_ui_sim_wait(700); CHECK(tl.pos == 0 && vb == 10, "back"); zl_ui_timeline_stop(&tl);
	uint8_t e = zl_ui_ease_curve(0, .42f, 0, .58f, 1); zl_ui_anim(b, seta, 0, 1000, 100, e, false); zl_ui_sim_wait(200); CHECK(va == 1000, "curve ends");
	e = zl_ui_ease_curve(1, 0, 0, 1, 1); zl_ui_step one = { b, seta, 0, 1000, 0, 100, e }; tl = (zl_ui_timeline){ &one, 1, 0 }; zl_ui_timeline_seek(&tl, 50); CHECK(va > 490 && va < 510, "straight %d", (int)va); one.ease = zl_ui_ease_curve(1, .42f, 0, 1, 1); zl_ui_timeline_seek(&tl, 50); CHECK(va > 290 && va < 340, "ease-in is 0.315 at half: %d", (int)va);

	zl_ui_monitor(true); zl_ui_sim_wait(600); CHECK(zl_ui_child(zl_ui_top_layer(), 0) != NULL, "monitor"); zl_ui_set_pos(b, 0, 200); zl_ui_set_size(b, 320, 40); zl_ui_set_cb(b, on_ev, NULL); zl_ui_sim_wait(20); zl_ui_pointer(310, 235, true); CHECK(b->flags & ZL_UI_PRESSED, "touch goes through it"); zl_ui_pointer(310, 235, false); zl_ui_monitor(false); zl_ui_sim_wait(20); CHECK(!zl_ui_child(zl_ui_top_layer(), 0), "gone");

	void *a = malloc(zl_ui_context_size()), *c = malloc(zl_ui_context_size());
	zl_ui_context(a, NULL); zl_ui_sim_open(&s2, 128, 64, ZL_UI_FMT_XRGB8888, 8, p2, sizeof p2); zl_ui_use_theme(ZL_UI_THEME_DARK); zl_ui_obj *l2 = zl_ui_label_create(NULL, "second"); zl_ui_sim_wait(50); CHECK(l2->a.x1 > 20 && s2.fb[0] != s1.fb[0], "two at once");
	uint32_t keep = s2.fb[0]; zl_ui_context(c, a); CHECK(zl_ui_child(zl_ui_screen(), 0) == b, "back on the first"); zl_ui_obj_del(b); zl_ui_tick(100000); CHECK(s2.fb[0] == keep, "the second stays"); zl_ui_context(a, c); zl_ui_label_set_text(l2, "2"); zl_ui_tick(100000); CHECK(!strcmp(zl_ui_label_get_text(l2), "2"), "and works"); zl_ui_context(c, a); zl_ui_mem_get(&m1); CHECK(m1.used == m0.used, "pool of the first %u %u", (unsigned)m0.used, (unsigned)m1.used); free(a); free(c);
	printf("test_ttf: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
