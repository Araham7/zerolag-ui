/* w_video.c: plays video from an SD card or flash: Motion JPEG in an .avi file, or .mjpeg (JPEG pictures one after
 * another). zerolag-ui Studio makes such a file from any video. The sound goes to a function of yours.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_int.h"

typedef struct {
	zl_ui_obj o;
	char *path; const uint8_t *data; size_t len, at;
	void *f;
	uint8_t head[256]; size_t hn, hp;                 /* a little read ahead */
	uint8_t *buf; size_t room;
	zl_ui_image_dsc img;
	uint32_t us, t0; int frame, frames, w, h;         /* frame: the next one */
	uint32_t rate; uint8_t ch, bits;
	bool raw, play, loop, ok, end;
	void (*sound)(const void *pcm, size_t n, uint32_t rate, int channels, int bits, void *user); void *user;
} vid_t;

static size_t take(vid_t *v, void *to, size_t n)
{
	uint8_t *o = to; size_t got = 0;
	if (v->data) { got = ZMIN(n, v->len - v->at); if (o) memcpy(o, v->data + v->at, got); v->at += got; return got; }
	while (got < n) {
		if (v->hp == v->hn) {
			if (o && n - got >= sizeof v->head) { size_t k = zl_ui_file_read(v->f, o + got, n - got); if (!k) break; got += k; continue; }
			v->hn = zl_ui_file_read(v->f, v->head, sizeof v->head); v->hp = 0;
			if (!v->hn) break;
		}
		size_t k = ZMIN(n - got, v->hn - v->hp);
		if (o) memcpy(o + got, v->head + v->hp, k);
		v->hp += k; got += k;
	}
	return got;
}
static uint32_t le(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static bool room(vid_t *v, size_t n)
{
	if (n <= v->room) return true;
	size_t want = n + n / 4 + 1024; uint8_t *b = zl_ui_big_get(want);
	if (!b) return false;
	if (v->buf) { memcpy(b, v->buf, v->room); zl_ui_big_put(v->buf); }
	v->buf = b; v->room = want;
	return true;
}
static void shut(vid_t *v) { if (v->f) zl_ui_file_close(v->f); v->f = NULL; }
static bool rewind_(vid_t *v)
{
	uint8_t b[12];
	shut(v); v->at = v->hn = v->hp = 0; v->frame = 0; v->end = false;
	if (!v->data && !(v->f = v->path ? zl_ui_file_open(v->path) : NULL)) return false;
	if (v->data ? v->len < 12 : false) return false;
	if (v->data ? v->data[0] == 0xFF : (v->hn = zl_ui_file_read(v->f, v->head, sizeof v->head), v->hn > 2 && v->head[0] == 0xFF)) { v->raw = true; if (!v->us) v->us = 40000; return true; }
	v->raw = false;
	return take(v, b, 12) == 12 && !memcmp(b, "RIFF", 4) && !memcmp(b + 8, "AVI ", 4);
}
/* the next JPEG into buf: its length, 0 = the end. The parts between tell about the film */
static size_t next(vid_t *v, bool keep)
{
	if (v->raw) {                                      /* from FF D8 to FF D9 */
		size_t n = 0; uint8_t c, was = 0; bool in = false;
		while (take(v, &c, 1) == 1) {
			if (!in) { if (was == 0xFF && c == 0xD8) { in = true; if (!room(v, 2)) return 0; v->buf[0] = 0xFF; v->buf[1] = 0xD8; n = 2; } was = c; continue; }
			if (!room(v, n + 1)) return 0;
			v->buf[n++] = c;
			if (was == 0xFF && c == 0xD9) return n;
			was = c;
		}
		return 0;
	}
	uint8_t b[56];
	while (take(v, b, 8) == 8) {
		uint32_t n = le(b + 4), pad = n + (n & 1);
		if (!memcmp(b, "LIST", 4)) { if (take(v, b, 4) != 4) return 0; continue; }          /* go into it */
		if (n > 32u << 20) return 0;
		if (!memcmp(b, "avih", 4) && n >= 40 && n <= 56) { if (take(v, b, pad) != pad) return 0; v->us = ZCLAMP(le(b), 5000, 10000000); v->frames = (int)le(b + 16); v->w = (int)le(b + 32); v->h = (int)le(b + 36); continue; }
		if (!memcmp(b, "strf", 4) && n >= 14 && n < 40) { if (take(v, b, pad) != pad) return 0; if (b[0] == 1 && !b[1]) { v->ch = b[2]; v->rate = le(b + 4); v->bits = n >= 16 ? b[14] : 16; } continue; }
		bool pic = b[2] == 'd' && (b[3] == 'c' || b[3] == 'b') && b[0] >= '0' && b[0] <= '9', wav = b[2] == 'w' && b[3] == 'b' && v->sound && v->rate;
		if ((pic && keep) || wav) {
			if (!room(v, pad)) { if (take(v, NULL, pad) != pad) return 0; if (pic) return 1; continue; }
			if (take(v, v->buf, pad) != pad) return 0;
			if (pic) return n ? n : 1;
			v->sound(v->buf, n, v->rate, v->ch, v->bits, v->user);
		} else { if (take(v, NULL, pad) != pad) return 0; if (pic) return ZMAX(n, 1u); }
	}
	return 0;
}
static bool show_next(vid_t *v, bool show)
{
	size_t n = next(v, show); zl_ui_image_dsc m;
	if (!n) return false;
	v->frame++;
	if (show && n > 4 && zl_ui_pic_decode(v->buf, n, ZL_UI_IMG_RGB565, &m)) { if (v->img.data) zl_ui_pic_free(&v->img); v->img = m; zl_ui_invalidate(&v->o); }
	return true;
}
static void vid_tick(zl_ui_obj *o, int32_t x)          /* an endless animation is the clock */
{
	vid_t *v = (vid_t *)o;
	(void)x;
	if (!v->ok || !v->play || v->end) return;
	if (!zl_ui_on_show(o)) { v->t0 = G.now - (uint32_t)((uint64_t)v->frame * v->us / 1000); return; }
	int due = (int)((uint64_t)(G.now - v->t0) * 1000 / v->us) + 1;
	if (due > v->frame + 25) { v->t0 = G.now - (uint32_t)((uint64_t)v->frame * v->us / 1000); due = v->frame + 1; }      /* far behind: slower, not one long jump */
	while (v->frame < due) {
		if (show_next(v, v->frame + 1 >= due)) continue;
		if (v->loop && v->frame && rewind_(v)) { v->t0 = G.now; due = 1; continue; }
		v->end = true; v->play = false; zl_ui_send(o, ZL_UI_EV_READY, 0);
		return;
	}
}
static void vid_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	vid_t *v = (vid_t *)o;
	if (!v->img.data) return;
	int w = zl_ui_aw(&o->a), h = zl_ui_ah(&o->a), cx = (o->a.x0 + o->a.x1) / 2, cy = (o->a.y0 + o->a.y1) / 2;
	if (v->img.w == w && v->img.h == h) zl_ui_draw_image(d, o->a.x0, o->a.y0, &v->img, 0, 255);
	else zl_ui_draw_image_turned(d, cx, cy, &v->img, 0, ZMAX(1, ZMIN(w * 256 / v->img.w, h * 256 / v->img.h)), 0, 255);
}
static void vid_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { vid_t *v = (vid_t *)o; *w = (zl_coord)(v->img.w ? v->img.w : 160); *h = (zl_coord)(v->img.h ? v->img.h : 120); }
static void vid_gone(zl_ui_obj *o) { vid_t *v = (vid_t *)o; shut(v); zl_ui_free(v->path); zl_ui_big_put(v->buf); if (v->img.data) zl_ui_pic_free(&v->img); }
static void vid_init(zl_ui_obj *o) { o->flags &= ~ZL_UI_SCROLLABLE; }
static void vid_style(zl_ui_obj *o) { zl_ui_base_style(o); o->st.bg = 0; o->st.bg_opa = 255; o->st.border_w = 0; o->st.radius = 0; o->st.pad = 0; }
static const zl_ui_class vid_class = { .name = "video", .size = sizeof(vid_t), .init = vid_init, .style = vid_style, .draw = vid_draw, .content = vid_content, .destroy = vid_gone };

static zl_ui_obj *make(zl_ui_obj *parent, const char *path, const uint8_t *data, size_t n)
{
	zl_ui_obj *o = zl_ui_obj_make(&vid_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	vid_t *v = (vid_t *)o;
	v->path = path ? zl_ui_strdup(path) : NULL; v->data = data; v->len = n; v->play = true; v->loop = true;
	v->ok = rewind_(v) && show_next(v, true) && v->img.data;          /* the first picture is there at once */
	v->t0 = G.now;
	zl_ui_anim(o, vid_tick, 0, 32000, 32000, ZL_UI_EASE_LINEAR, true);
	return o;
}
zl_ui_obj *zl_ui_video_create(zl_ui_obj *parent, const char *path) { return make(parent, path, NULL, 0); }
zl_ui_obj *zl_ui_video_create_data(zl_ui_obj *parent, const void *data, size_t bytes) { return make(parent, NULL, data, bytes); }
bool zl_ui_video_ok(const zl_ui_obj *o) { return ((const vid_t *)o)->ok; }
void zl_ui_video_play(zl_ui_obj *o, bool on)
{
	vid_t *v = (vid_t *)o;
	if (!v->ok || on == v->play) return;
	if (on && v->end && !(rewind_(v) && show_next(v, true))) return;
	v->play = on;
	if (on) v->t0 = G.now - (uint32_t)((uint64_t)ZMAX(0, v->frame - 1) * v->us / 1000);
}
void zl_ui_video_loop(zl_ui_obj *o, bool on) { ((vid_t *)o)->loop = on; }
void zl_ui_video_restart(zl_ui_obj *o) { vid_t *v = (vid_t *)o; if (v->ok && rewind_(v)) { show_next(v, true); v->t0 = G.now; } }
int zl_ui_video_frames(const zl_ui_obj *o) { return ((const vid_t *)o)->frames; }
int zl_ui_video_frame(const zl_ui_obj *o) { return ZMAX(0, ((const vid_t *)o)->frame - 1); }
void zl_ui_video_on_sound(zl_ui_obj *o, void (*fn)(const void *pcm, size_t n, uint32_t rate, int channels, int bits, void *user), void *user) { vid_t *v = (vid_t *)o; v->sound = fn; v->user = user; }
