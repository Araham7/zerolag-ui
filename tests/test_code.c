/* test_code.c: QR codes and barcodes (tests/codes-test.py reads the pictures with a real
 * reader), screen movements, double click, repeat and swipe.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"

static int n[32], par;
static void count(zl_ui_obj *o, zl_ui_event *e) { (void)o; if (e->code < 32) n[e->code]++; if (e->code == ZL_UI_EV_SWIPE) par = (int)e->param; }
static zl_ui_obj *go;
static void to_new(zl_ui_obj *o, zl_ui_event *e) { (void)o; if (e->code == ZL_UI_EV_CLICKED) zl_ui_screen_load_anim(go, ZL_UI_SCR_MOVE_LEFT, 200, true); }

int main(int argc, char **argv)
{
	zl_ui_sim sim;
	const char *dir = argc > 1 ? argv[1] : NULL;
	char f[300], big[3000];
	zl_ui_sim_open(&sim, 480, 480, ZL_UI_FMT_RGB565, 24, pool, sizeof pool);
	zl_ui_mem_info m0, m1;
	zl_ui_use_theme(ZL_UI_THEME_DARK); zl_ui_sim_wait(50); zl_ui_mem_get(&m0);

	memset(big, 'z', sizeof big); big[1200] = 0;
	const char *qr[] = { "https://araham7.github.io/zerolag-ui/", "0123456789012345", "HELLO WORLD $%*+-./:", "WIFI:T:WPA;S:Ghar;P:secret 12;;", "\xE0\xA4\xA8\xE0\xA4\xAE\xE0\xA4\xB8\xE0\xA5\x8D\xE0\xA4\xA4\xE0\xA5\x87", "A", big };
	for (int i = 0; i < 7; i++)
		for (int l = 0; l < 4; l += i == 6 ? 4 : 1) {
			zl_ui_obj *q = zl_ui_qrcode_create(NULL, qr[i]);
			zl_ui_qrcode_set_level(q, (uint8_t)l); zl_ui_set_size(q, 480, 480); zl_ui_sim_wait(30);
			CHECK(zl_ui_qrcode_set(q, qr[i]), "code %d", i); zl_ui_sim_wait(30);
			if (dir) { snprintf(f, sizeof f, "%s/qr-%d-%d.png", dir, i, l); zl_ui_sim_png(&sim, f); }
			zl_ui_obj_del(q);
		}
	zl_ui_obj *q = zl_ui_qrcode_create(NULL, "");
	memset(big, 'z', sizeof big - 1); big[2999] = 0;
	CHECK(!zl_ui_qrcode_set(q, big), "too long is said"); zl_ui_sim_wait(30);
	zl_ui_obj_del(q);
	static const struct { uint8_t k; const char *t; bool ok; } bc[] = { { ZL_UI_BARCODE_128, "Zerolag-UI 42", true }, { ZL_UI_BARCODE_128, "12345678", true }, { ZL_UI_BARCODE_128, "AB123456x", true },
		{ ZL_UI_BARCODE_EAN13, "890123456789", true }, { ZL_UI_BARCODE_EAN8, "9638507", true }, { ZL_UI_BARCODE_39, "PUMP-12", true }, { ZL_UI_BARCODE_128, "12345", true },
		{ ZL_UI_BARCODE_EAN13, "8901234567891", false }, { ZL_UI_BARCODE_EAN13, "12", false }, { ZL_UI_BARCODE_39, "a*b", false } };
	for (int i = 0; i < 10; i++) {
		zl_ui_obj *b = zl_ui_barcode_create(NULL, bc[i].k, "");
		zl_ui_set_size(b, 480, 160); zl_ui_set_pos(b, 0, 100);
		CHECK(zl_ui_barcode_set(b, bc[i].t) == bc[i].ok, "barcode %d", i); zl_ui_sim_wait(30);
		if (dir && bc[i].ok) { snprintf(f, sizeof f, "%s/bc-%d.png", dir, i); zl_ui_sim_png(&sim, f); }
		zl_ui_obj_del(b);
	}
	zl_ui_sim_wait(30); zl_ui_mem_get(&m1); CHECK(m0.used == m1.used, "pool %u %u", (unsigned)m0.used, (unsigned)m1.used);

	/* clicks, repeat, swipe */
	zl_ui_obj *box = zl_ui_obj_create(NULL); zl_ui_set_size(box, 400, 300); zl_ui_set_cb(box, count, NULL);
	zl_ui_obj *b = zl_ui_button_create(box, "x"); zl_ui_set_size(b, 300, 100); zl_ui_set_cb(b, count, NULL); zl_ui_sim_wait(400);
	zl_ui_sim_tap(100, 50); zl_ui_sim_tap(100, 50); CHECK(n[ZL_UI_EV_CLICKED] == 2 && n[ZL_UI_EV_DOUBLE_CLICKED] == 1, "%d %d", n[ZL_UI_EV_CLICKED], n[ZL_UI_EV_DOUBLE_CLICKED]);
	zl_ui_sim_tap(100, 50); CHECK(n[ZL_UI_EV_TRIPLE_CLICKED] == 1, "triple");
	zl_ui_sim_wait(600); zl_ui_sim_tap(100, 50); CHECK(n[ZL_UI_EV_DOUBLE_CLICKED] == 1, "a later one is single");
	zl_ui_pointer(100, 50, true); zl_ui_sim_wait(1010); zl_ui_pointer(100, 50, false);
	CHECK(n[ZL_UI_EV_LONG_PRESSED] == 1 && n[ZL_UI_EV_LONG_REPEAT] >= 4 && n[ZL_UI_EV_CLICKED] == 4, "repeat %d", n[ZL_UI_EV_LONG_REPEAT]);
	zl_ui_sim_drag(250, 50, 120, 55, 6); CHECK(n[ZL_UI_EV_SWIPE] == 2 && par == ZL_UI_SWIPE_LEFT && n[ZL_UI_EV_CLICKED] == 4, "swipe reaches the button and its box: %d %d, no click", n[ZL_UI_EV_SWIPE], par);
	zl_ui_sim_drag(200, 150, 205, 260, 6); CHECK(n[ZL_UI_EV_SWIPE] == 3 && par == ZL_UI_SWIPE_DOWN, "swipe down on the box");
	zl_ui_obj *sl = zl_ui_slider_create(box, 0, 100, 50); zl_ui_set_pos(sl, 0, 200); zl_ui_set_size(sl, 300, 30); zl_ui_sim_wait(30);
	zl_ui_sim_drag(150, 215, 20, 215, 6); CHECK(n[ZL_UI_EV_SWIPE] == 3, "a slider is no swipe");

	/* screens: every movement ends with exactly the new screen */
	static uint32_t want[480 * 480];
	for (int a = 0; a <= ZL_UI_SCR_AWAY_DOWN; a++) {
		zl_ui_obj *s = zl_ui_screen_create(); zl_ui_obj *l = zl_ui_button_create(s, "new screen"); zl_ui_set_pos(l, 40 + a, 60);
		memset(n, 0, sizeof n); zl_ui_set_cb(s, count, NULL);
		zl_ui_screen_load_anim(s, (uint8_t)a, 200, true); zl_ui_sim_wait(90);
		CHECK(zl_ui_screen_moving() == (a != 0), "moving %d", a);
		zl_ui_sim_tap(50 + a, 70); zl_ui_sim_wait(300);
		CHECK(!zl_ui_screen_moving() && zl_ui_screen() == s && n[ZL_UI_EV_SCREEN_LOADED] == 1 && l->a.x0 == 40 + a, "done %d", a);
		CHECK(same_as_full(&sim), "anim %d", a);
		if (a == 1) memcpy(want, sim.fb, sizeof want);
	}
	/* from inside a click of the screen that goes away */
	go = zl_ui_screen_create(); zl_ui_label_create(go, "there");
	zl_ui_obj *k = zl_ui_button_create(NULL, "go"); zl_ui_set_at(k, ZL_UI_AT_BOTTOM_RIGHT, 0, 0); zl_ui_set_cb(k, to_new, NULL); zl_ui_sim_wait(30);
	zl_ui_sim_tap(cx(k), cy(k)); zl_ui_sim_wait(400); CHECK(zl_ui_screen() == go && same_as_full(&sim), "from a callback");
	zl_ui_screen_load(zl_ui_screen_create()); zl_ui_obj_del(go); zl_ui_sim_wait(30); zl_ui_mem_get(&m1);
	CHECK(m1.used == m0.used, "pool after the screens %u %u", (unsigned)m0.used, (unsigned)m1.used);
	printf("test_code: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
