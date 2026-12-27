/* zl_ui_linux_fb.c: see zl_ui_linux_fb.h. */
#define _GNU_SOURCE
#include "zl_ui_linux_fb.h"

#include <fcntl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define ROWS 40

static uint32_t now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint32_t)(t.tv_sec * 1000u + t.tv_nsec / 1000000u); }

static void flush(zl_ui_display *d, const zl_ui_area *a, const void *px)
{
	zl_ui_linux_fb *p = d->user;
	int w = a->x1 - a->x0, bpp = p->bpp / 8;
	for (int y = a->y0; y < a->y1; y++)
		memcpy(p->fb + (size_t)y * p->line + (size_t)a->x0 * bpp, (const uint8_t *)px + (size_t)(y - a->y0) * w * bpp, (size_t)w * bpp);
}

int zl_ui_linux_fb_open(zl_ui_linux_fb *p, const char *fb, const char *input, void *pool, size_t pool_n)
{
	memset(p, 0, sizeof *p);
	p->in_fd = -1;
	p->period_ms = 16;
	if (!fb) fb = getenv("ZL_UI_FB");
	if (!fb) fb = "/dev/fb0";
	if (!input) input = getenv("ZL_UI_INPUT");
	p->fb_fd = open(fb, O_RDWR | O_CLOEXEC);
	if (p->fb_fd < 0) { perror(fb); return -1; }
	int w, h;
	struct fb_var_screeninfo v;
	struct fb_fix_screeninfo f;
	const char *sz = getenv("ZL_UI_FB_SIZE");
	if (!ioctl(p->fb_fd, FBIOGET_VSCREENINFO, &v) && !ioctl(p->fb_fd, FBIOGET_FSCREENINFO, &f)) {
		w = (int)v.xres; h = (int)v.yres; p->bpp = (int)v.bits_per_pixel; p->line = (int)f.line_length;
		p->fb_size = f.smem_len;
	} else if (sz && sscanf(sz, "%dx%dx%d", &w, &h, &p->bpp) == 3) {     /* plain file for tests */
		p->line = w * p->bpp / 8;
		p->fb_size = (size_t)p->line * h;
		if (ftruncate(p->fb_fd, (off_t)p->fb_size)) return -1;
	} else { fprintf(stderr, "zerolag-ui: %s is not a framebuffer\n", fb); return -1; }
	if (p->bpp != 16 && p->bpp != 32) { fprintf(stderr, "zerolag-ui: %d bpp not supported (16 or 32)\n", p->bpp); return -1; }
	p->fb = mmap(NULL, p->fb_size, PROT_READ | PROT_WRITE, MAP_SHARED, p->fb_fd, 0);
	if (p->fb == MAP_FAILED) { perror("mmap"); return -1; }
	p->buf = malloc((size_t)w * ROWS * (p->bpp / 8));
	if (!p->buf) return -1;
	if (input) {
		p->in_fd = open(input, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
		if (p->in_fd < 0) perror(input);
		struct input_absinfo ai;
		for (int k = 0; k < 2 && p->in_fd >= 0; k++) {
			p->abs_min[k] = 0; p->abs_max[k] = k ? h - 1 : w - 1;
			if (!ioctl(p->in_fd, EVIOCGABS(k ? ABS_Y : ABS_X), &ai) && ai.maximum > ai.minimum) { p->abs_min[k] = ai.minimum; p->abs_max[k] = ai.maximum; }
		}
	}
	p->disp.w = (zl_coord)w; p->disp.h = (zl_coord)h;
	p->disp.fmt = p->bpp == 16 ? ZL_UI_FMT_RGB565 : ZL_UI_FMT_XRGB8888;
	p->disp.buf = p->buf; p->disp.buf_px = (uint32_t)(w * ROWS);
	p->disp.flush = flush; p->disp.user = p;
	return zl_ui_init(&p->disp, pool, pool_n);
}

static int scale(zl_ui_linux_fb *p, int k, int v, int size)
{
	int lo = p->abs_min[k], hi = p->abs_max[k];
	return hi > lo ? (v - lo) * (size - 1) / (hi - lo) : v;
}

/* evdev: single touch (ABS_X/Y + BTN_TOUCH), multi touch slot 0, or a mouse (REL + BTN_LEFT). */
static void read_input(zl_ui_linux_fb *p)
{
	struct input_event e[32];
	ssize_t n;
	while ((n = read(p->in_fd, e, sizeof e)) > 0)
		for (int i = 0; i < (int)(n / (ssize_t)sizeof e[0]); i++) {
			if (e[i].type == EV_ABS) {
				if (e[i].code == ABS_X || e[i].code == ABS_MT_POSITION_X) p->x = scale(p, 0, e[i].value, p->disp.w);
				if (e[i].code == ABS_Y || e[i].code == ABS_MT_POSITION_Y) p->y = scale(p, 1, e[i].value, p->disp.h);
				if (e[i].code == ABS_MT_TRACKING_ID) { p->mt = 1; p->down = e[i].value >= 0; }
			} else if (e[i].type == EV_REL) {
				if (e[i].code == REL_X) p->x += e[i].value;
				if (e[i].code == REL_Y) p->y += e[i].value;
				p->x = p->x < 0 ? 0 : p->x >= p->disp.w ? p->disp.w - 1 : p->x;
				p->y = p->y < 0 ? 0 : p->y >= p->disp.h ? p->disp.h - 1 : p->y;
			} else if (e[i].type == EV_KEY && (e[i].code == BTN_TOUCH || e[i].code == BTN_LEFT)) {
				if (!p->mt) p->down = e[i].value != 0;
			} else if (e[i].type == EV_SYN && e[i].code == SYN_REPORT) {
				zl_ui_pointer((zl_coord)p->x, (zl_coord)p->y, p->down);   /* draws right away */
			}
		}
}

void zl_ui_linux_fb_run(zl_ui_linux_fb *p, volatile int *stop)
{
	uint32_t next = now_ms();
	while (!stop || !*stop) {
		uint32_t now = now_ms();
		int wait = (int32_t)(next - now) > 0 ? (int)(next - now) : 0;
		struct pollfd pf = { p->in_fd, POLLIN, 0 };
		poll(&pf, p->in_fd >= 0 ? 1 : 0, wait);
		if (p->in_fd >= 0) read_input(p);
		now = now_ms();
		if ((int32_t)(now - next) >= 0) { zl_ui_tick(now); next = now + p->period_ms; }
	}
}

void zl_ui_linux_fb_close(zl_ui_linux_fb *p)
{
	if (p->fb && p->fb != MAP_FAILED) munmap(p->fb, p->fb_size);
	if (p->fb_fd >= 0) close(p->fb_fd);
	if (p->in_fd >= 0) close(p->in_fd);
	free(p->buf);
}
