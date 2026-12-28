/* zl_ui_time.c: a film of several animations, curves of your own, and the speed monitor.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_int.h"
#include <stdio.h>

/* ================================================================== timeline */

void zl_ui_timeline_seek(zl_ui_timeline *t, int32_t ms)
{
	t->pos = ms;
	for (int i = 0; i < t->n; i++) {
		const zl_ui_step *s = &t->steps[i];
		if (ms < s->at) {                              /* not yet: it waits at its start, unless an earlier step moves the same */
			bool other = false;
			for (int k = 0; k < i; k++) if (t->steps[k].o == s->o && t->steps[k].cb == s->cb) other = true;
			if (!other) s->cb(s->o, s->from);
			continue;
		}
		bool later = false;                            /* a later step of the same has begun */
		for (int k = i + 1; k < t->n; k++) if (t->steps[k].o == s->o && t->steps[k].cb == s->cb && ms >= t->steps[k].at) later = true;
		if (later) continue;
		int32_t x = s->ms ? ZMIN(1024, (int32_t)((int64_t)(ms - s->at) * 1024 / s->ms)) : 1024;
		s->cb(s->o, s->from + (int32_t)((int64_t)(s->to - s->from) * zl_ui_ease(s->ease, x) / 1024));
	}
}
static void run(zl_ui_obj *o, int32_t ms) { zl_ui_timeline_seek((zl_ui_timeline *)(void *)o, ms); }
int32_t zl_ui_timeline_length(const zl_ui_timeline *t) { int32_t e = 0; for (int i = 0; i < t->n; i++) e = ZMAX(e, t->steps[i].at + t->steps[i].ms); return e; }
/* the timeline itself stands in for the object of the animation: only its address is used */
void zl_ui_timeline_play(zl_ui_timeline *t, bool back, bool repeat)
{
	int32_t e = zl_ui_timeline_length(t), a = repeat ? (back ? e : 0) : t->pos, z = back ? 0 : e;
	if (!back && a >= e) a = 0;
	if (back && a <= 0) a = e;
	zl_ui_anim((zl_ui_obj *)(void *)t, run, a, z, (uint32_t)(z > a ? z - a : a - z), ZL_UI_EASE_LINEAR, repeat);
}
void zl_ui_timeline_stop(zl_ui_timeline *t) { zl_ui_anim_stop((zl_ui_obj *)(void *)t, run); }

/* ================================================================== curves */

static struct { int16_t x1, y1, x2, y2; } bez[ZL_UI_CURVES];
static int32_t cubic(int32_t a, int32_t b, int32_t t)     /* 0, a, b, 1024 at t */
{
	int64_t u = 1024 - t;
	return (int32_t)((3 * u * u * t * a / 1024 + 3 * u * t * t * b / 1024 + (int64_t)t * t * t) / 1024 / 1024);
}
static int32_t curve(uint8_t e, int32_t x)
{
	int i = e - ZL_UI_EASE_CURVE, lo = 0, hi = 1024;
	if (i < 0 || i >= ZL_UI_CURVES) return x;
	while (hi - lo > 1) { int m = (lo + hi) / 2; if (cubic(bez[i].x1, bez[i].x2, m) < x) lo = m; else hi = m; }
	return x <= 0 ? 0 : x >= 1024 ? 1024 : cubic(bez[i].y1, bez[i].y2, hi);
}
uint8_t zl_ui_ease_curve(int slot, float x1, float y1, float x2, float y2)
{
	slot = ZCLAMP(slot, 0, ZL_UI_CURVES - 1);
	bez[slot].x1 = (int16_t)(ZCLAMP(x1, 0, 1) * 1024); bez[slot].x2 = (int16_t)(ZCLAMP(x2, 0, 1) * 1024);
	bez[slot].y1 = (int16_t)(ZCLAMP(y1, -8, 8) * 1024); bez[slot].y2 = (int16_t)(ZCLAMP(y2, -8, 8) * 1024);
	G.curve_fn = curve;
	return (uint8_t)(ZL_UI_EASE_CURVE + slot);
}

/* ================================================================== speed monitor */

typedef struct { zl_ui_obj o; char t[48]; uint32_t frames, px, t0; int timer; } mon_t;
static void mon_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	zl_ui_draw_rect(d, &o->a, 0x000000, 170, 0);
	zl_ui_draw_text(d, &o->a, ((mon_t *)o)->t, G.theme.small, 0xffffff, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
}
static void mon_tick(void *u)
{
	mon_t *m = u;
	const zl_ui_stats *s = zl_ui_stats_get();
	zl_ui_mem_info i;
	uint32_t ms = ZMAX(1, G.now - m->t0), fr = s->frames - m->frames, px = (s->px_drawn - m->px) / 1000;
	zl_ui_mem_get(&i);
	if (fr) fr--;                                      /* without the monitor's own picture */
	int n = snprintf(m->t, sizeof m->t, "%lu fps  %lu kpx/s", (unsigned long)(fr * 1000 / ms), (unsigned long)((uint64_t)px * 1000 / ms));
	if (G.clock_us && n > 0 && n < (int)sizeof m->t) n += snprintf(m->t + n, sizeof m->t - (size_t)n, "  %lu.%lu ms", (unsigned long)(s->last_render_us / 1000), (unsigned long)(s->last_render_us % 1000 / 100));
	if (n > 0 && n < (int)sizeof m->t) snprintf(m->t + n, sizeof m->t - (size_t)n, "  %lu KB", (unsigned long)(i.used / 1024));
	m->frames = s->frames; m->px = s->px_drawn; m->t0 = G.now;
	zl_ui_invalidate(&m->o);
}
static void mon_destroy(zl_ui_obj *o) { zl_ui_timer_del(((mon_t *)o)->timer); }
static const zl_ui_class mon_class = { .name = "monitor", .size = sizeof(mon_t), .ghost = 1, .draw = mon_draw, .destroy = mon_destroy };
void zl_ui_monitor(bool on)
{
	for (zl_ui_obj *c = G.top->child; c; c = c->next) if (c->cls == &mon_class && !c->dying) { if (!on) zl_ui_obj_del(c); return; }
	if (!on) return;
	zl_ui_obj *o = zl_ui_obj_make(&mon_class, G.top);
	if (!o) return;
	zl_ui_set_size(o, (zl_coord)ZMIN(G.disp->w, zl_ui_text_width("999 fps  99999 kpx/s  99.9 ms  9999 KB", G.theme.small, -1) + 8), (zl_coord)(G.theme.small->line_h + 2));
	zl_ui_set_at(o, ZL_UI_AT_BOTTOM_RIGHT, 0, 0);
	zl_ui_set_flag(o, ZL_UI_FLOATING, true);
	((mon_t *)o)->timer = zl_ui_timer_add(500, mon_tick, o);
	mon_tick(o);
}
