# 06: A zerolag-ui app on ZeroLag OS

On ZeroLag OS, apps talk to **zl-compositor** with the zl-display protocol (from the [zerolag-os](https://github.com/Araham7/zerolag-os) repository, `architecture/compositor/protocol`). The port `ports/zerolag` opens a window, draws into a shared buffer, sends only the changed area to the compositor, and gets touch events back.

**Status:** the port was run on a PC against a small stand-in compositor that speaks the same protocol (`ports/zerolag/host-test.c`): 2 taps, a switch turned on, 17 frames sent, touch to commit about 0.3 ms. It has **not yet run inside the ZeroLag OS QEMU image or on a phone**: zerolag-os's `run-ui-qemu.sh` does not have a zerolag-ui app option yet.

```mermaid
sequenceDiagram
    participant T as Touch screen
    participant C as zl-compositor
    participant A as zerolag-ui app
    T->>C: touch (evdev)
    C->>A: input event (zl-display socket)
    A->>A: zl_ui_pointer(): widget changes, draws only that area
    A->>C: commit(buffer, damage, input time)
    C->>T: next vblank: the new frame is on screen
```

## Step 1: get both repositories

```sh
git clone https://github.com/Araham7/zerolag-os
git clone https://github.com/Araham7/zerolag-ui
```

## Step 2: test on your PC (no ZeroLag kernel needed)

```sh
cd zerolag-ui/ports/zerolag
make host-test ZEROLAG=../../../zerolag-os
```

It starts the stand-in compositor, runs the app, taps the button and the switch, prints the times and saves `zerolag-host-test.png` with what the compositor got.

## Step 3: build for the phone (arm64)

```sh
sudo apt install gcc-aarch64-linux-gnu
make ZEROLAG=../../../zerolag-os         # makes zerolag-ui-example, a static arm64 binary
```

Put `zerolag-ui-example` into the ZeroLag OS image next to the other apps (`/usr/bin`, see `architecture/compositor/qemu/build-ui-initramfs.sh` in zerolag-os) and start it after `zl-compositor --server` is running.

## The code

`ports/zerolag/example.c`:

```c
/* example.c: a zerolag-ui Settings screen as a ZeroLag OS app. */
#include "zl_ui_zerolag.h"
#include <stdio.h>

static uint8_t pool[128 * 1024];

int main(void)
{
	zl_ui_zerolag z;
	if (zl_ui_zerolag_open(&z, 480, 800, pool, sizeof pool)) { fprintf(stderr, "zerolag-ui: no compositor\n"); return 1; }
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 16, 12);
	zl_ui_set_font(zl_ui_label_create(s, "Settings"), zl_ui_theme_get()->title);
	zl_ui_slider_create(s, 0, 100, 50);
	zl_ui_switch_create(s);
	zl_ui_button_create(s, "Tap me");
	zl_ui_zerolag_run(&z);
	printf("zerolag-ui: commits %u\n", z.commits);
	zl_ui_zerolag_close(&z);
	return 0;
}
```

The port's API, `ports/zerolag/zl_ui_zerolag.h`:

```c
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
```

## How the port keeps the latency low

- **Draw on input**: the touch event is drawn at once and committed with the time of that touch (`input_ts`), so the compositor can measure touch to screen.
- **Damage only**: only the changed rectangle is sent; the compositor copies just that.
- **Two compositor buffers**: the port remembers what each buffer missed (`stale[2]`) and repairs only that part when it reuses a buffer.
- **One tick per display frame**: animations and timers run once per display period, not as fast as the CPU can, so an animation costs one commit per frame.
