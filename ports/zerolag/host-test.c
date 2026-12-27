/* host-test.c: runs the ZeroLag port against a small stand-in for zl-compositor on a
 * normal Linux PC (same zl-display protocol, same libzl-display), so the port can be
 * tested without the ZeroLag kernel. It taps a button and a switch, measures
 * touch -> commit time and saves what the "compositor" received as PNG.
 *   make -C ports/zerolag host-test ZEROLAG=/path/to/zerolag-os */
#define _GNU_SOURCE
#include "zl_ui_zerolag.h"
#include "display-protocol.h"
#include "zl_ui_sim.h"

#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define SW 480
#define SH 800

static uint64_t ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000000u + t.tv_nsec; }

/* ---------------- app side (child) ---------------- */
static uint8_t pool[128 * 1024];
static int clicks;
static void on_click(zl_ui_obj *o, zl_ui_event *e) { (void)o; if (e->code == ZL_UI_EV_CLICKED) clicks++; }
static void on_switch(zl_ui_obj *o, zl_ui_event *e) { if (e->code == ZL_UI_EV_VALUE_CHANGED) printf("app: switch %s\n", zl_ui_is_checked(o) ? "on" : "off"); }

static int app(void)
{
	zl_ui_zerolag z;
	if (zl_ui_zerolag_open(&z, 0, 0, pool, sizeof pool)) return 2;
	zl_ui_obj *t = zl_ui_label_create(NULL, "zerolag-ui on ZeroLag");
	zl_ui_set_font(t, zl_ui_theme_get()->title); zl_ui_set_pos(t, 24, 24);
	zl_ui_obj *b = zl_ui_button_create(NULL, "Tap me");
	zl_ui_set_pos(b, 40, 120); zl_ui_set_size(b, 200, 64); zl_ui_set_cb(b, on_click, NULL);
	zl_ui_obj *sw = zl_ui_switch_create(NULL);
	zl_ui_set_pos(sw, 40, 220); zl_ui_set_cb(sw, on_switch, NULL);
	zl_ui_slider_create(NULL, 0, 100, 30)->y = 320;
	zl_ui_relayout();
	zl_ui_zerolag_run(&z);
	printf("app: clicks %d, commits %u, frames %u, flushes %u\n", clicks, z.commits, zl_ui_stats_get()->frames, zl_ui_stats_get()->flushes);
	fflush(stdout);
	zl_ui_zerolag_close(&z);
	return clicks == 2 ? 0 : 1;
}

/* ---------------- compositor side (parent) ---------------- */
static int cfd;
static uint32_t *buf[2], frame_px[SW * SH];
static unsigned commits;
static uint64_t lat_sum, lat_max; static unsigned lat_n;

static int recv_msg(void *m, size_t n, int *fd_out)
{
	char cbuf[CMSG_SPACE(sizeof(int))];
	struct iovec io = { m, n };
	struct msghdr h = { .msg_iov = &io, .msg_iovlen = 1, .msg_control = cbuf, .msg_controllen = sizeof cbuf };
	ssize_t r = recvmsg(cfd, &h, 0);
	if (r <= 0) return -1;
	struct cmsghdr *c = CMSG_FIRSTHDR(&h);
	if (fd_out) *fd_out = (c && c->cmsg_type == SCM_RIGHTS) ? *(int *)CMSG_DATA(c) : -1;
	return (int)r;
}

static void pump(int ms)
{
	uint64_t end = ns() + (uint64_t)ms * 1000000;
	while (ns() < end) {
		struct pollfd p = { cfd, POLLIN, 0 };
		if (poll(&p, 1, 2) <= 0) continue;
		uint8_t m[ZL_DP_MAX_MSG]; int fd = -1;
		if (recv_msg(m, sizeof m, &fd) < 0) return;
		struct zl_dp_hdr *h = (struct zl_dp_hdr *)m;
		if (h->type == ZL_DP_BUFFER_ATTACH) {
			struct zl_dp_buffer_attach *a = (void *)m;
			buf[a->buffer] = mmap(NULL, (size_t)a->stride * SH, PROT_READ, MAP_SHARED, fd, 0);
			close(fd);
		} else if (h->type == ZL_DP_COMMIT) {
			struct zl_dp_commit *c = (void *)m;
			for (uint32_t y = 0; y < c->dh; y++)
				memcpy(frame_px + (size_t)(c->dy + y) * SW + c->dx, buf[c->buffer] + (size_t)(c->dy + y) * SW + c->dx, c->dw * 4);
			if (c->input_ts_ns) { uint64_t l = ns() - c->input_ts_ns; lat_sum += l; lat_n++; if (l > lat_max) lat_max = l; }
			struct zl_dp_release r = { { ZL_DP_RELEASE, sizeof r }, c->surface, c->buffer };
			send(cfd, &r, sizeof r, 0);
			struct zl_dp_frame_done f = { { ZL_DP_FRAME_DONE, sizeof f }, c->surface, commits, ns() };
			send(cfd, &f, sizeof f, 0);
			commits++;
		} else if (h->type == ZL_DP_HELLO) {
			struct zl_dp_welcome w = { { ZL_DP_WELCOME, sizeof w }, ZL_DP_VERSION, SW, SH, 16666667 };
			send(cfd, &w, sizeof w, 0);
		} else if (h->type == ZL_DP_SURFACE_CREATE) {
			struct zl_dp_surface_created sc = { { ZL_DP_SURFACE_CREATED, sizeof sc }, 1 };
			send(cfd, &sc, sizeof sc, 0);
		}
	}
}

static void touch(int x, int y, int down)
{
	struct zl_dp_input in = { { ZL_DP_INPUT, sizeof in }, 1, x, y, (uint32_t)down, ns() };
	send(cfd, &in, sizeof in, 0);
	pump(30);
}

int main(int argc, char **argv)
{
	const char *png = argc > 1 ? argv[1] : "zerolag-host-test.png";
	char path[108]; snprintf(path, sizeof path, "/tmp/zl-ui-test-%d.sock", (int)getpid());
	int lfd = socket(AF_UNIX, SOCK_SEQPACKET, 0);
	struct sockaddr_un a = { .sun_family = AF_UNIX };
	snprintf(a.sun_path, sizeof a.sun_path, "%s", path);
	unlink(path);
	if (bind(lfd, (struct sockaddr *)&a, sizeof a) || listen(lfd, 1)) { perror("bind"); return 1; }
	setenv("ZL_DISPLAY_SOCKET", path, 1);
	pid_t pid = fork();
	if (pid == 0) { close(lfd); _exit(app()); }
	cfd = accept(lfd, NULL, NULL);
	pump(300);                                       /* first frame */
	touch(140, 152, 1); touch(140, 152, 0);         /* tap the button twice */
	touch(140, 152, 1); touch(140, 152, 0);
	if (!getenv("NO_SWITCH")) { touch(70, 240, 1); touch(70, 240, 0); }   /* tap the switch */
	pump(300);                                       /* let the switch animation finish */
	close(cfd); close(lfd); unlink(path);
	int st; waitpid(pid, &st, 0);
	zl_ui_sim fake = { .disp = { .w = SW, .h = SH }, .fb = frame_px };
	zl_ui_sim_png(&fake, png);
	printf("compositor: %u commits, touch->commit avg %.1f us, max %.1f us (%u touches answered)\n",
	       commits, lat_n ? lat_sum / 1000.0 / lat_n : 0, lat_max / 1000.0, lat_n);
	int ok = WIFEXITED(st) && WEXITSTATUS(st) == 0 && commits > 2;
	printf("host-test: %s\n", ok ? "PASS" : "FAIL");
	return ok ? 0 : 1;
}
