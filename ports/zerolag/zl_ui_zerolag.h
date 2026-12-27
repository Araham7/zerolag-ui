/* zl_ui_zerolag.h: zerolag-ui on ZeroLag OS. Opens a window on zl-compositor through
 * libzl-display (zerolag-os: architecture/compositor/protocol) and feeds its touch input. */
#ifndef ZL_UI_ZEROLAG_H
#define ZL_UI_ZEROLAG_H
#include "zl_ui.h"
#include "zl/display.h"

typedef struct {
	zl_ui_display disp;
	struct zl_display d;
	struct zl_surface s;
	uint32_t *canvas;                          /* whole window (XRGB8888), kept by the app */
	uint32_t *buf;                             /* zerolag-ui draw buffer */
	zl_ui_area damage, stale[2];               /* this frame / what each compositor buffer misses */
	uint64_t input_ts;                         /* oldest touch not yet answered (for latency) */
	unsigned commits;
} zl_ui_zerolag;

/* w, h = 0: full screen. Returns 0 when connected to the compositor. */
int  zl_ui_zerolag_open(zl_ui_zerolag *z, int w, int h, void *pool, size_t pool_n);
/* Run until the compositor goes away: waits for input or the next timer, then draws. */
int  zl_ui_zerolag_run(zl_ui_zerolag *z);
void zl_ui_zerolag_close(zl_ui_zerolag *z);
#endif
