/* zl_ui_sim.h: host simulator port. Draws into a framebuffer in memory and saves it
 * as PNG (own small writer, no library). For tests, screenshots and trying the UI on a PC. */
#ifndef ZL_UI_SIM_H
#define ZL_UI_SIM_H
#include "zl_ui.h"

typedef struct {
	zl_ui_display disp;
	uint32_t *fb;              /* whole screen, XRGB8888 (what the "panel" shows) */
	void *buf;                 /* zerolag-ui draw buffer (small, like on an MCU) */
	unsigned flushes;
} zl_ui_sim;

/* fmt: ZL_UI_FMT_RGB565 or ZL_UI_FMT_XRGB8888; buf_rows: lines in the draw buffer. */
int  zl_ui_sim_open(zl_ui_sim *s, int w, int h, int fmt, int buf_rows, void *pool, size_t pool_n);
int  zl_ui_sim_png(const zl_ui_sim *s, const char *path);
void zl_ui_sim_close(zl_ui_sim *s);
/* Helpers for scripted touch: move time forward and tap / drag. */
void zl_ui_sim_wait(uint32_t ms);
void zl_ui_sim_tap(int x, int y);
void zl_ui_sim_drag(int x0, int y0, int x1, int y1, int steps);
uint32_t zl_ui_sim_us(void);
#endif
