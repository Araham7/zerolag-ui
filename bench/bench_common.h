/* bench_common.h: same screen, same timing for both toolkits.
 * On a simulated board (sim-boards/) BENCH_BOARD is set and the board gives the time. */
#define _POSIX_C_SOURCE 199309L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef BENCH_BOARD
#include <time.h>
#endif
#ifndef W
#define W 240
#endif
#ifndef H
#define H 320
#endif
#ifndef DEPTH
#define DEPTH 16
#endif
#define BUF_PX (W * H / 10)           /* draw buffer: 1/10 of the screen, both toolkits */
static uint8_t drawbuf[BUF_PX * (DEPTH / 8)];
static unsigned flushes;
#ifdef BENCH_BOARD
uint64_t board_ns(void);
static uint64_t ns(void) { return board_ns(); }
#else
static uint64_t ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000000u + t.tv_nsec; }
#endif
static int cmp(const void *a, const void *b) { uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b; return x < y ? -1 : x > y; }
static double median_us(uint64_t *v, int n) { qsort(v, n, sizeof *v, cmp); return v[n / 2] / 1000.0; }
static void report(const char *lib, double full, double slider, double touch, long ram, double fps)
{
	printf("%s %dx%d %d-bit: full_redraw_us=%.1f slider_update_us=%.1f touch_to_flush_us=%.1f ui_ram_bytes=%ld scroll_fps=%.0f\n",
	       lib, W, H, DEPTH, full, slider, touch, ram, fps);
}
