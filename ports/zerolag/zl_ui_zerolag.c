/* zl_ui_zerolag.c: see zl_ui_zerolag.h. Render-on-input: a touch is drawn and committed
 * in the same loop turn, with its timestamp, so the compositor can measure touch -> flip. */
#define _GNU_SOURCE
#include "zl_ui_zerolag.h"

#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define ROWS 64

static uint32_t now_ms(void)
{
	struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
	return (uint32_t)(t.tv_sec * 1000u + t.tv_nsec / 1000000u);
}

static void grow(zl_ui_area *u, const zl_ui_area *a)
{
	if (u->x1 <= u->x0) { *u = *a; return; }
	if (a->x0 < u->x0) u->x0 = a->x0;
	if (a->y0 < u->y0) u->y0 = a->y0;
	if (a->x1 > u->x1) u->x1 = a->x1;
	if (a->y1 > u->y1) u->y1 = a->y1;
}

static void flush(zl_ui_display *d, const zl_ui_area *a, const void *px)
{
	zl_ui_zerolag *z = d->user;
	int w = a->x1 - a->x0;
	for (int y = a->y0; y < a->y1; y++)
		memcpy(z->canvas + (size_t)y * d->w + a->x0, (const uint32_t *)px + (size_t)(y - a->y0) * w, (size_t)w * 4);
	grow(&z->damage, a);
}

/* After a refresh: bring a free compositor buffer up to date and commit the changed part. */
static void frame(zl_ui_display *d)
{
	zl_ui_zerolag *z = d->user;
	if (z->damage.x1 <= z->damage.x0) return;
	grow(&z->stale[0], &z->damage); grow(&z->stale[1], &z->damage);
	z->damage = (zl_ui_area){ 0, 0, 0, 0 };
	int b;
	uint32_t *px = zl_surface_buffer(&z->s, &b);
	if (!px) return;                           /* both buffers busy: stays stale, next frame */
	zl_ui_area u = z->stale[b];
	for (int y = u.y0; y < u.y1; y++)
		memcpy(px + (size_t)y * (z->s.stride / 4) + u.x0, z->canvas + (size_t)y * d->w + u.x0, (size_t)(u.x1 - u.x0) * 4);
	z->stale[b] = (zl_ui_area){ 0, 0, 0, 0 };
	zl_surface_commit(&z->d, &z->s, b, u.x0, u.y0, (uint32_t)(u.x1 - u.x0), (uint32_t)(u.y1 - u.y0), z->input_ts);
	z->input_ts = 0;
	z->commits++;
}

static void on_input(void *ctx, int x, int y, int down, uint64_t ts)
{
	zl_ui_zerolag *z = ctx;
	if (!z->input_ts) z->input_ts = ts;
	zl_ui_pointer((zl_coord)x, (zl_coord)y, down != 0);   /* draws now; frame() commits */
}

int zl_ui_zerolag_open(zl_ui_zerolag *z, int w, int h, void *pool, size_t n)
{
	memset(z, 0, sizeof *z);
	if (zl_display_connect(&z->d, NULL)) return -1;
	if (w <= 0 || w > (int)z->d.screen_w) w = (int)z->d.screen_w;
	if (h <= 0 || h > (int)z->d.screen_h) h = (int)z->d.screen_h;
	z->canvas = calloc((size_t)w * h, 4);
	z->buf = malloc((size_t)w * ROWS * 4);
	if (!z->canvas || !z->buf) return -1;
	if (zl_surface_create(&z->d, &z->s, ((int)z->d.screen_w - w) / 2, ((int)z->d.screen_h - h) / 2, (uint32_t)w, (uint32_t)h)) return -1;
	z->disp.w = (zl_coord)w; z->disp.h = (zl_coord)h; z->disp.fmt = ZL_UI_FMT_XRGB8888;
	z->disp.buf = z->buf; z->disp.buf_px = (uint32_t)(w * ROWS);
	z->disp.flush = flush; z->disp.frame = frame; z->disp.user = z;
	return zl_ui_init(&z->disp, pool, n);
}

int zl_ui_zerolag_run(zl_ui_zerolag *z)
{
	struct zl_display_events ev = { .input = on_input, .ctx = z };
	/* Input is drawn at once (in on_input). Animations and timers move once per screen
	 * refresh, so an animation never draws faster than the display can show it. */
	uint32_t period = z->d.period_ns ? (uint32_t)(z->d.period_ns / 1000000u) : 16, next = now_ms();
	if (!period) period = 1;
	for (;;) {
		uint32_t now = now_ms();
		int wait = (int32_t)(next - now) > 0 ? (int)(next - now) : 0;
		struct pollfd p = { z->d.fd, POLLIN, 0 };
		poll(&p, 1, wait);
		if (zl_display_dispatch(&z->d, &z->s, &ev) < 0) return 0;
		now = now_ms();
		if ((int32_t)(now - next) >= 0) { zl_ui_tick(now); next = now + period; }
	}
}

void zl_ui_zerolag_close(zl_ui_zerolag *z)
{
	zl_display_close(&z->d, &z->s);
	free(z->canvas); free(z->buf);
}
