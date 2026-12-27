# 05: Raspberry Pi and any Linux board (framebuffer)

The `ports/linux-fb` port draws straight into `/dev/fb0` and reads touch or mouse from `/dev/input/eventN`. No X11, no Wayland, no SDL, no library. It works on Raspberry Pi (any model with Raspberry Pi OS), BeagleBone, Orange Pi, i.MX and Allwinner boards, and a PC in a text console.

**Status:** run on a PC with a plain file as the framebuffer (picture checked); **not yet run on a Raspberry Pi.**

## Step 1: what you need

- Raspberry Pi OS (Bookworm or newer) or any Linux with a framebuffer device. With the normal KMS driver, `/dev/fb0` exists for HDMI and the official DSI screen.
- A screen: HDMI monitor, the official 7" DSI touch screen, or an SPI screen with a kernel driver (it then shows up as `/dev/fb1`).
- Build tools: `sudo apt install build-essential git`.

## Step 2: build on the Pi

```sh
git clone https://github.com/Araham7/zerolag-ui
cd zerolag-ui/ports/linux-fb
make
```

Cross build from a PC: `make CC=aarch64-linux-gnu-gcc` (64-bit OS) or `make CC=arm-linux-gnueabihf-gcc` (32-bit OS), then copy `zerolag-ui-fb` to the Pi.

## Step 3: find the touch device

```sh
cat /proc/bus/input/devices      # look for your touch screen or mouse, note its "event" number
```

## Step 4: run

The desktop draws over the framebuffer, so stop it or switch to a text console first (`Ctrl+Alt+F2`, or `sudo systemctl stop lightdm`).

```sh
sudo usermod -aG video,input $USER     # once, then log in again (or run with sudo)
ZL_UI_INPUT=/dev/input/event0 ./zerolag-ui-fb
```

Settings by environment:

| Variable | Meaning | Default |
|---|---|---|
| `ZL_UI_FB` | framebuffer device | `/dev/fb0` |
| `ZL_UI_INPUT` | evdev device (touch, mouse) | none |
| `ZL_UI_FB_SIZE` | for a test with a plain file: `480x320x16` | from the device |

Stop with `Ctrl+C`.

## Step 5: test on a PC without any screen

```sh
truncate -s $((480*320*2)) /tmp/fb.raw
ZL_UI_FB=/tmp/fb.raw ZL_UI_FB_SIZE=480x320x16 timeout -s INT 1 ./zerolag-ui-fb
```

`/tmp/fb.raw` then holds the picture as raw RGB565.

## The code

`ports/linux-fb/example.c`:

```c
/* example.c: Settings screen on a Linux framebuffer (Raspberry Pi with a DSI/SPI/HDMI screen).
 *   ZL_UI_INPUT=/dev/input/event0 ./zerolag-ui-fb */
#include "zl_ui_linux_fb.h"
#include <signal.h>
#include <stdio.h>

static uint8_t pool[256 * 1024];
static volatile int stop;
static void on_sig(int s) { (void)s; stop = 1; }

int main(void)
{
	zl_ui_linux_fb fb;
	if (zl_ui_linux_fb_open(&fb, NULL, NULL, pool, sizeof pool)) return 1;
	signal(SIGINT, on_sig); signal(SIGTERM, on_sig);
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 16, 12);
	zl_ui_set_font(zl_ui_label_create(s, "Raspberry Pi"), zl_ui_theme_get()->title);
	zl_ui_slider_create(s, 0, 100, 40);
	zl_ui_switch_create(s);
	zl_ui_gauge_create(s, 0, 100, 63, "%");
	zl_ui_linux_fb_run(&fb, &stop);
	zl_ui_linux_fb_close(&fb);
	return 0;
}
```

The port (`zl_ui_linux_fb.c`) opens the framebuffer with `mmap`, picks `ZL_UI_FMT_RGB565` or `ZL_UI_FMT_XRGB8888` from the bits per pixel, copies each flushed strip into the mapped memory, and reads `EV_ABS` (touch, also multi-touch slot 0) and `EV_REL` (mouse) events. The loop waits with `poll()` on the input device, with a timeout of one frame (16 ms) for timers and animations. Its API:

```c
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
```

## With the GPU (OpenGL ES 2)

The Pi's GPU can draw the whole UI: `ports/gles2/zl_ui_gles2.c` is a full OpenGL ES 2 renderer. Install the headers (`sudo apt install libegl-dev libgles-dev`) and try it first without a screen: `make test-gpu` draws every gallery page on the GPU and checks it against the CPU. To show it on a screen you need an EGL window (Wayland, X11, or DRM/KMS with GBM); the DRM/KMS part is not written yet. See [docs/gpu.md](../docs/gpu.md).

## A bigger screen

The theme picks sizes from the screen size by itself: on an 800x480 DSI screen you get the medium size class (16 px text, 40 px touch targets), on a 1920x1080 HDMI monitor the big one. To build your own app, copy `example.c`, change the widgets and add it to the Makefile line.
