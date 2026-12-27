/* zl_ui_linux_fb.h: zerolag-ui on any Linux with a framebuffer (/dev/fb0) and an evdev
 * touch screen or mouse (/dev/input/eventN): Raspberry Pi, BeagleBone, i.MX, Allwinner,
 * PCs in a text console. No X11, no Wayland, no library. */
#ifndef ZL_UI_LINUX_FB_H
#define ZL_UI_LINUX_FB_H
#include "zl_ui.h"

typedef struct {
	zl_ui_display disp;
	int fb_fd, in_fd;
	uint8_t *fb;                 /* mmap of the framebuffer */
	size_t fb_size;
	int line, bpp;               /* bytes per line, bits per pixel (16 or 32) */
	void *buf;
	int abs_min[2], abs_max[2];  /* touch range from the device */
	int x, y, down, mt;
	uint32_t period_ms;
} zl_ui_linux_fb;

/* fb = "/dev/fb0" (NULL = env ZL_UI_FB or /dev/fb0), input = "/dev/input/event0"
 * (NULL = env ZL_UI_INPUT; no input if not set). For a test you can point ZL_UI_FB at a
 * plain file and give its size with ZL_UI_FB_SIZE=480x320x16. */
int  zl_ui_linux_fb_open(zl_ui_linux_fb *p, const char *fb, const char *input, void *pool, size_t pool_n);
/* Main loop; stops when *stop becomes non-zero (stop may be NULL = forever). */
void zl_ui_linux_fb_run(zl_ui_linux_fb *p, volatile int *stop);
void zl_ui_linux_fb_close(zl_ui_linux_fb *p);
#endif
