/* test_media.c: SVG, Lottie, video and 3D.   test_media DIR: also writes pictures.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "check.h"
#include "zl_ui_int.h"
#include "tiny_jpg.h"

static uint8_t mem[24 << 20];
static uint32_t at(zl_ui_sim *s, int x, int y) { return ((uint32_t *)s->fb)[y * s->disp.w + x] & 0xffffff; }
static bool like(uint32_t a, uint32_t b, int t) { for (int k = 0; k < 24; k += 8) { int d = (int)(a >> k & 255) - (int)(b >> k & 255); if (d > t || d < -t) return false; } return true; }
static const char SVG[] = "<?xml version='1.0'?><svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 100 100'><style>.r{fill:#f00}</style><defs><linearGradient id='g'><stop offset='0' stop-color='#000'/><stop offset='1' stop-color='#fff'/></linearGradient>"
	"<rect id='b' width='20' height='20'/></defs><rect class='r' x='0' y='0' width='50' height='50'/><circle cx='75' cy='25' r='20' fill='currentColor'/><rect y='60' width='100' height='20' fill='url(#g)'/>"
	"<g transform='translate(0 80)' opacity='.5'><use href='#b' fill='blue'/><use href='#b' fill='blue' x='10'/></g><path d='M50 90h40' stroke='green' stroke-width='10' stroke-dasharray='10 10'/></svg>";
static const char LOT[] = "{\"w\":100,\"h\":100,\"fr\":10,\"ip\":0,\"op\":20,\"layers\":[{\"ind\":1,\"ty\":4,\"ip\":0,\"op\":20,\"st\":0,\"ks\":{\"o\":{\"k\":100},\"p\":{\"a\":1,\"k\":[{\"t\":0,\"s\":[20,50],\"o\":{\"x\":0,\"y\":0},\"i\":{\"x\":1,\"y\":1}},{\"t\":10,\"s\":[80,50]}]},\"a\":{\"k\":[0,0]},\"s\":{\"k\":[100,100]},\"r\":{\"k\":0}},"
	"\"shapes\":[{\"ty\":\"gr\",\"it\":[{\"ty\":\"rc\",\"p\":{\"k\":[0,0]},\"s\":{\"k\":[20,20]},\"r\":{\"k\":0}},{\"ty\":\"fl\",\"c\":{\"k\":[1,0,0,1]},\"o\":{\"k\":100}},{\"ty\":\"tr\",\"p\":{\"k\":[0,0]},\"o\":{\"k\":100}}]}]}]}";
static uint8_t film[8000]; static size_t len;
static void raw(const void *p, size_t n) { memcpy(film + len, p, n); len += n; }
static void u32(uint32_t v) { uint8_t b[4] = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24) }; raw(b, 4); }
static void chunk(const char *id, const void *p, uint32_t n) { raw(id, 4); u32(n); raw(p, n); if (n & 1) raw("", 1); }
static int heard;
static void sound(const void *pcm, size_t n, uint32_t rate, int ch, int bits, void *user) { (void)pcm; (void)user; if (rate == 8000 && ch == 1 && bits == 16) heard += (int)n; }
static int32_t yaw_; static int ends;
static void cb(zl_ui_obj *o, zl_ui_event *e) { (void)o; (void)on_ev; (void)pool; if (e->code == ZL_UI_EV_VALUE_CHANGED) yaw_ = e->param; if (e->code == ZL_UI_EV_READY) ends++; }

int main(int argc, char **argv)
{
	zl_ui_sim sim;
	zl_ui_sim_open(&sim, 480, 320, ZL_UI_FMT_XRGB8888, 40, mem, sizeof mem);
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_NONE, 0, 0, false); zl_ui_set_pad(s, 0, 0); zl_ui_set_bg(s, 0xffffff, 255);
	/* SVG */
	zl_ui_obj *o = zl_ui_svg_create_data(s, SVG, 0); zl_ui_set_pos(o, 10, 10); zl_ui_set_size(o, 200, 200); zl_ui_svg_set_color(o, 0x00aa00); zl_ui_sim_wait(20);
	CHECK(zl_ui_svg_ok(o) && at(&sim, 60, 60) == 0xff0000 && at(&sim, 160, 60) == 0x00aa00, "style sheet, currentColor: %06x %06x", (unsigned)at(&sim, 60, 60), (unsigned)at(&sim, 160, 60));
	CHECK(like(at(&sim, 110, 150), 0x808080, 4), "gradient %06x", (unsigned)at(&sim, 110, 150)); CHECK(like(at(&sim, 20, 190), 0x7f7fff, 3) && like(at(&sim, 40, 190), 0x7f7fff, 3), "a half see-through group is one thing: %06x", (unsigned)at(&sim, 40, 190));
	CHECK(at(&sim, 120, 190) == 0x008000 && at(&sim, 140, 190) == 0xffffff, "dashes"); CHECK(same_as_full(&sim), "svg redraw");
	int w, h; CHECK(zl_ui_svg_size("<svg width='3cm' height='40'/>", 30, &w, &h) && w == 113 && h == 40, "size %d %d", w, h); CHECK(!zl_ui_svg_size("<html>", 6, &w, &h), "no svg"); zl_ui_obj_del(o);
	/* Lottie: a box goes from left to right in one second, then stands */
	o = zl_ui_lottie_create_data(s, LOT, 0); zl_ui_set_pos(o, 0, 0); zl_ui_set_size(o, 100, 100); CHECK(zl_ui_lottie_ok(o) && zl_ui_lottie_frames(o) == 20, "opened"); zl_ui_lottie_play(o, false);
	zl_ui_lottie_set_frame(o, 5); zl_ui_sim_wait(20); CHECK(at(&sim, 50, 50) == 0xff0000 && at(&sim, 20, 50) == 0xffffff, "in the middle"); zl_ui_lottie_set_frame(o, 15); zl_ui_sim_wait(20); CHECK(at(&sim, 80, 50) == 0xff0000, "at the end"); CHECK(same_as_full(&sim), "lottie redraw");
	zl_ui_set_cb(o, cb, NULL); zl_ui_lottie_loop(o, false); zl_ui_lottie_set_frame(o, 0); zl_ui_lottie_play(o, true); zl_ui_sim_wait(1000); int f = zl_ui_lottie_get_frame(o); CHECK(f >= 9 && f <= 10, "frame %d after a second", f); zl_ui_sim_wait(1200); CHECK(ends == 1, "READY once: %d", ends); zl_ui_obj_del(o);
	o = zl_ui_lottie_create_data(s, "{\"a\":[1,2", 0); CHECK(!zl_ui_lottie_ok(o), "broken file"); zl_ui_obj_del(o);
	/* video: red, green, 5 pictures in a second, with sound */
	uint8_t avih[56] = { 0 }, wav[16] = { 1, 0, 1, 0, 0x40, 0x1f, 0, 0, 0x80, 0x3e, 0, 0, 2, 0, 16, 0 }, pcm[100] = { 0 }; uint32_t us = 200000; memcpy(avih, &us, 4); avih[16] = 4; avih[32] = 32; avih[36] = 24;
	raw("RIFF", 4); u32(0); raw("AVI ", 4); raw("LIST", 4); u32(4 + 64 + 12 + 24); raw("hdrl", 4); chunk("avih", avih, 56); raw("LIST", 4); u32(4 + 24); raw("strl", 4); chunk("strf", wav, 16);
	raw("LIST", 4); u32(0); raw("movi", 4); for (int i = 0; i < 4; i++) { chunk("01wb", pcm, 100); chunk("00dc", i & 1 ? GREEN : RED, i & 1 ? sizeof GREEN : sizeof RED); }
	ends = 0; o = zl_ui_video_create_data(s, film, len); zl_ui_set_pos(o, 0, 0); zl_ui_set_size(o, 64, 48); zl_ui_set_cb(o, cb, NULL); zl_ui_video_on_sound(o, sound, NULL); zl_ui_video_loop(o, false); CHECK(zl_ui_video_ok(o) && zl_ui_video_frames(o) == 4, "film");
	zl_ui_sim_wait(20); CHECK(like(at(&sim, 32, 24), 0xdc1e1e, 8), "red, twice as big: %06x", (unsigned)at(&sim, 32, 24)); zl_ui_sim_wait(250); CHECK(like(at(&sim, 32, 24), 0x1eb43c, 8), "green"); CHECK(same_as_full(&sim), "video redraw");
	zl_ui_video_play(o, false); zl_ui_sim_wait(500); CHECK(zl_ui_video_frame(o) == 1, "stopped at %d", zl_ui_video_frame(o)); zl_ui_video_play(o, true); zl_ui_sim_wait(1000); CHECK(ends == 1 && heard == 300, "the end, %d bytes of sound", heard);
	zl_ui_video_loop(o, true); zl_ui_video_play(o, true); zl_ui_sim_wait(1700); CHECK(ends == 1, "again and again"); zl_ui_obj_del(o);
	len = 0; raw(RED, sizeof RED); raw(GREEN, sizeof GREEN); o = zl_ui_video_create_data(s, film, len); CHECK(zl_ui_video_ok(o), "pictures one after another"); zl_ui_obj_del(o); o = zl_ui_video_create(s, "/no/such.avi"); CHECK(!zl_ui_video_ok(o), "no file"); zl_ui_sim_wait(50); zl_ui_obj_del(o);
	/* 3D */
	o = zl_ui_3d_create(s, NULL); zl_ui_set_pos(o, 0, 0); zl_ui_set_size(o, 200, 200); zl_ui_3d_color(o, 0x4080ff); zl_ui_set_cb(o, cb, NULL);
	for (int k = 0; k < 6; k++) { zl_ui_3d_shape(o, (uint8_t)k); zl_ui_3d_turn(o, 300, 200, 0); zl_ui_sim_wait(20); CHECK((at(&sim, 100, 100) != 0xffffff) == (k != ZL_UI_3D_RING) && at(&sim, 3, 3) == 0xffffff, "shape %d", k); CHECK(same_as_full(&sim), "3d redraw %d", k); }
	zl_ui_3d_shape(o, ZL_UI_3D_BOX); zl_ui_3d_turn(o, 0, 0, 0); zl_ui_sim_wait(20); uint32_t front = at(&sim, 100, 100); zl_ui_3d_turn(o, 0, 450, 0); zl_ui_sim_wait(20); CHECK(!like(at(&sim, 100, 70), at(&sim, 100, 130), 20), "light: top %06x front %06x", (unsigned)at(&sim, 100, 70), (unsigned)at(&sim, 100, 130));
	zl_ui_3d_turn(o, 0, 0, 0); zl_ui_sim_drag(100, 100, 150, 100, 5); int y, p; zl_ui_3d_get(o, &y, &p); CHECK(y > 300 && y < 600 && p == 0 && yaw_ == y, "turned by the finger: %d %d", y, p); zl_ui_3d_spin(o, 900); zl_ui_sim_wait(1000); int z; zl_ui_3d_get(o, &z, &p); CHECK(z - y > 800 && z - y < 1000, "turns by itself: %d", z - y); zl_ui_3d_spin(o, 0);
	static const char OBJ[] = "# box\nv 0 0 0\nv 2 0 0\nv 2 2 0\nv 0 2 0\nv 0 0 2\nv 2 0 2\nv 2 2 2\nv 0 2 2\nf 5/1/1 6/2/1 7/3/1 8/4/1\nf 2 1 4 3\nf 6 2 3 7\nf 1 5 8 4\nf 8 7 3 4\nf 1 2 6 5\n";
	CHECK(zl_ui_3d_load_data(o, OBJ, sizeof OBJ - 1), "obj"); zl_ui_3d_turn(o, 0, 0, 0); zl_ui_sim_wait(20); CHECK(like(at(&sim, 100, 100), front, 40), "a box too: %06x", (unsigned)at(&sim, 100, 100)); CHECK(!zl_ui_3d_load_data(o, "nothing", 7), "no mesh"); zl_ui_sim_wait(20);
	static const char STL[] = "solid a\nfacet normal 0 0 1\nouter loop\nvertex 0 0 0\nvertex 1e0 0 0\nvertex 0 1 0\nendloop\nendfacet\nendsolid\n"; CHECK(zl_ui_3d_load_data(o, STL, sizeof STL - 1), "stl"); zl_ui_obj_del(o);
	if (argc > 1) {
		zl_ui_set_bg(s, zl_ui_theme_get()->bg, 255); static const uint32_t C[6] = { 0x3b82f6, 0xf97316, 0x22c55e, 0xa855f7, 0xeab308, 0xef4444 };
		for (int k = 0; k < 6; k++) { o = zl_ui_3d_create(s, NULL); zl_ui_3d_shape(o, (uint8_t)k); zl_ui_3d_color(o, C[k]); zl_ui_set_pos(o, 5 + (k % 3) * 158, 5 + k / 3 * 158); zl_ui_set_size(o, 150, 150); }
		zl_ui_sim_wait(50); char b[200]; snprintf(b, sizeof b, "%s/shapes-3d.png", argv[1]); zl_ui_sim_png(&sim, b);
	}
	zl_ui_obj_clean(s);
	printf("test_media: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
