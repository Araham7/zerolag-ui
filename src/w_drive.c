/* w_drive.c: CiA 402 motor drive: state of a statusword, controlword, and a faceplate.
 * Written from the state machine of the CiA 402 profile (IEC 61800-7-201).
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_int.h"

#include <stdio.h>

/* ================================================================== the profile, without a widget */

uint8_t zl_ui_402_state(uint16_t sw)
{
	switch (sw & 0x4F) {                                   /* bit 5 (quick stop) does not matter here */
	case 0x00: return ZL_UI_402_NOT_READY;
	case 0x40: return ZL_UI_402_DISABLED;
	case 0x0F: return ZL_UI_402_FAULT_REACTION;
	case 0x08: return ZL_UI_402_FAULT;
	}
	switch (sw & 0x6F) {
	case 0x21: return ZL_UI_402_READY;
	case 0x23: return ZL_UI_402_SWITCHED_ON;
	case 0x27: return ZL_UI_402_ENABLED;
	case 0x07: return ZL_UI_402_QUICK_STOP;
	}
	return ZL_UI_402_NOT_READY;
}

enum { CW_DISABLE_VOLTAGE = 0x00, CW_QUICK_STOP = 0x02, CW_SHUTDOWN = 0x06, CW_SWITCH_ON = 0x07, CW_ENABLE = 0x0F, CW_FAULT_RESET = 0x80 };

uint16_t zl_ui_402_control(uint8_t st, uint8_t want)
{
	if (want == ZL_UI_402_RUN) switch (st) {               /* one step up per answer of the drive */
	case ZL_UI_402_DISABLED:    return CW_SHUTDOWN;
	case ZL_UI_402_READY:       return CW_SWITCH_ON;
	case ZL_UI_402_SWITCHED_ON:
	case ZL_UI_402_ENABLED:     return CW_ENABLE;
	default:                    return CW_DISABLE_VOLTAGE;
	}
	if (want == ZL_UI_402_QUICK && (st == ZL_UI_402_ENABLED || st == ZL_UI_402_QUICK_STOP)) return CW_QUICK_STOP;
	if (st == ZL_UI_402_ENABLED) return CW_SWITCH_ON;      /* disable operation: the drive ramps down first */
	if (st == ZL_UI_402_SWITCHED_ON) return CW_SHUTDOWN;
	return CW_DISABLE_VOLTAGE;
}

/* ================================================================== faceplate */

enum { T_TARGET = 9, T_START, T_STOP, T_RESET, T_QUICK, T_REMOTE, T_WARNING, T_REACHED, T_LIMIT };
static const char *const english[ZL_UI_DRIVE_TEXTS] = {
	"Not ready", "Switched off", "Ready", "Switched on", "Running", "Quick stop", "Fault, stopping", "Fault", "No data",
	"Target", "Start", "Stop", "Reset", "Quick stop", "Remote", "Warn", "Target", "Limit"
};
enum { SW_WARNING = 1 << 7, SW_REMOTE = 1 << 9, SW_REACHED = 1 << 10, SW_LIMIT = 1 << 11, SW_SHOWN = SW_WARNING | SW_REMOTE | SW_REACHED | SW_LIMIT };

typedef struct {
	zl_ui_valobj v;                                        /* val = target */
	char *name, *unit;
	const char *const *t;
	zl_ui_obj *face, *slider, *btn[4];                     /* start, stop, reset, quick stop */
	int32_t actual;
	uint32_t seen, timeout, reset_t;
	uint16_t sw, cw;
	uint8_t state, want, was_on, reset;
} drive_t;
#define DR(o) ((drive_t *)(o))

static zl_color st_color(uint8_t st)
{
	const zl_ui_theme *t = &G.theme;
	return st == ZL_UI_402_ENABLED ? t->success : st == ZL_UI_402_FAULT || st == ZL_UI_402_FAULT_REACTION ? t->danger
	     : st == ZL_UI_402_QUICK_STOP || st == ZL_UI_402_NO_DATA ? t->warning
	     : st == ZL_UI_402_READY || st == ZL_UI_402_SWITCHED_ON ? t->primary : t->muted;
}

/* ------------------------------------------------------------------ the drawn part */

static int fc_title(void) { return G.theme.normal->line_h + 8; }
static const zl_ui_font *fc_font(void) { return G.theme.title->line_h > G.theme.large->line_h ? G.theme.title : G.theme.large; }
static zl_ui_area fc_number(const zl_ui_obj *f)
{
	zl_ui_area a = f->a;
	a.y0 = (zl_coord)(a.y0 + fc_title() + 14); a.y1 = (zl_coord)(a.y0 + fc_font()->line_h);
	return a;
}
static void fc_content(zl_ui_obj *f, zl_coord *w, zl_coord *h)
{
	(void)w; (void)f;
	*h = (zl_coord)(fc_title() + 14 + fc_font()->line_h + 6 + G.theme.small->line_h);
}
static void fc_draw(zl_ui_obj *f, zl_ui_draw *d)
{
	const drive_t *r = DR(f->parent);
	const zl_ui_theme *t = &G.theme;
	zl_color c = st_color(r->state);
	/* name, and the state in a pill */
	const char *s = r->t[r->state];
	int h = fc_title() - 2, w = zl_ui_text_width(s, t->small, -1) + h;
	zl_ui_area a = { f->a.x0, f->a.y0, (zl_coord)(f->a.x1 - w - 6), (zl_coord)(f->a.y0 + h) }, p = { (zl_coord)(f->a.x1 - w), a.y0, f->a.x1, a.y1 };
	zl_ui_draw_text(d, &a, r->name ? r->name : "", t->normal, zl_ui_own_text(f), 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_VCENTER | ZL_UI_TEXT_DOTS);
	zl_ui_draw_rect(d, &p, c, 255, 1000);
	zl_ui_draw_text(d, &p, s, t->small, zl_ui_on_color(c), 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
	/* the way up in 4 steps: switched off, ready, switched on, running */
	int step = r->state >= ZL_UI_402_DISABLED && r->state <= ZL_UI_402_ENABLED ? r->state : r->state == ZL_UI_402_NOT_READY ? 0 : 4;
	int fw = zl_ui_aw(&f->a) + 4;
	for (int i = 0; i < 4; i++) {
		zl_ui_area b = { (zl_coord)(f->a.x0 + fw * i / 4), (zl_coord)(f->a.y0 + fc_title() + 4), (zl_coord)(f->a.x0 + fw * (i + 1) / 4 - 4), 0 };
		b.y1 = (zl_coord)(b.y0 + 4);
		zl_ui_draw_rect(d, &b, i < step ? c : t->dark ? t->surface2 : t->border, 255, 2);
	}
	/* actual value left, target right */
	char b[48];
	zl_ui_area n = fc_number(f), g = n;
	bool data = r->state != ZL_UI_402_NO_DATA;
	const zl_ui_font *big = fc_font();
	if (data) snprintf(b, sizeof b, "%ld", (long)r->actual); else strcpy(b, "- - -");
	int nw = zl_ui_text_width(b, big, -1);
	zl_ui_draw_text(d, &n, b, big, data ? zl_ui_own_text(f) : t->muted, 255, ZL_UI_ALIGN_LEFT, 0);
	int asc, alh, sasc, slh;
	zl_ui_text_metrics("0", big, &asc, &alh); zl_ui_text_metrics("0", t->small, &sasc, &slh);
	g.y0 = (zl_coord)(n.y0 + asc - sasc);                  /* the same baseline */
	g.x0 = (zl_coord)(n.x0 + nw + 6);
	if (r->unit) zl_ui_draw_text(d, &g, r->unit, t->small, t->muted, 255, ZL_UI_ALIGN_LEFT, 0);
	snprintf(b, sizeof b, "%s %ld", r->t[T_TARGET], (long)r->v.val);
	zl_ui_draw_text(d, &g, b, t->small, t->muted, 255, ZL_UI_ALIGN_RIGHT, 0);
	/* four lamps from the statusword */
	static const uint16_t bit[4] = { SW_REMOTE, SW_WARNING, SW_REACHED, SW_LIMIT };
	int y = n.y1 + 6, sh = t->small->line_h, tw[4], room = zl_ui_aw(&f->a), x = f->a.x0;
	for (int i = 0; i < 4; i++) room -= tw[i] = zl_ui_text_width(r->t[T_REMOTE + i], t->small, -1) + 12;
	for (int i = 0; i < 4; i++) {
		bool on = data && (r->sw & bit[i]);
		int w4 = room < 0 ? fw / 4 : tw[i] + room / 3;         /* free room between them; too long: equal parts */
		zl_ui_area l = { (zl_coord)(x + 11), (zl_coord)y, (zl_coord)(x + w4 - (room < 0 ? 2 : -1)), (zl_coord)(y + sh) };
		zl_ui_draw_circle(d, x + 4, y + sh / 2, 4, !on ? t->dark ? t->surface2 : t->border : i & 1 ? t->warning : t->success, 255);
		zl_ui_draw_text(d, &l, r->t[T_REMOTE + i], t->small, on ? zl_ui_own_text(f) : t->muted, 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_DOTS);
		x += w4;
	}
}
static const zl_ui_class face_class = { .name = "drive_face", .size = sizeof(zl_ui_obj), .draw = fc_draw, .content = fc_content };

/* ------------------------------------------------------------------ logic */

/* What the buttons may do now, and a new controlword if it changes. */
static void dr_settle(zl_ui_obj *o)
{
	drive_t *r = DR(o);
	uint8_t st = r->state;
	bool fault = st == ZL_UI_402_FAULT || st == ZL_UI_402_FAULT_REACTION;
	if (st == ZL_UI_402_ENABLED) r->was_on = 1;
	/* never back on by itself: after a fault, no data, or when a running drive went off */
	if (r->want == ZL_UI_402_RUN && (fault || st == ZL_UI_402_NO_DATA || st == ZL_UI_402_QUICK_STOP || (r->was_on && st != ZL_UI_402_ENABLED))) r->want = ZL_UI_402_OFF;
	if (r->want == ZL_UI_402_QUICK && st != ZL_UI_402_ENABLED && st != ZL_UI_402_QUICK_STOP) r->want = ZL_UI_402_OFF;
	if (st != ZL_UI_402_FAULT) r->reset = 0;
	uint16_t cw = r->reset ? CW_FAULT_RESET : zl_ui_402_control(st, r->want);
	bool can[4] = { r->want != ZL_UI_402_RUN && st >= ZL_UI_402_DISABLED && st <= ZL_UI_402_ENABLED && (r->sw & SW_REMOTE),
	                st != ZL_UI_402_NO_DATA && st != ZL_UI_402_DISABLED && !fault, st == ZL_UI_402_FAULT && !r->reset, true };
	for (int i = 0; i < 4; i++)
		if (r->btn[i] && can[i] == !!(r->btn[i]->flags & ZL_UI_DISABLED)) zl_ui_set_flag(r->btn[i], ZL_UI_DISABLED, !can[i]);
	if (cw != r->cw) { r->cw = cw; zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, cw); }
}
static void dr_check(zl_ui_obj *o)                         /* does the drive still talk to us? */
{
	drive_t *r = DR(o);
	if (r->timeout && r->state != ZL_UI_402_NO_DATA && G.now - r->seen > r->timeout) {
		r->state = ZL_UI_402_NO_DATA;
		zl_ui_invalidate(r->face);
		dr_settle(o);
	} else if (r->reset && G.now - r->reset_t > 500) { r->reset = 0; dr_settle(o); }   /* no luck: a new edge needs 0 first */
}
static void dr_timer(zl_ui_obj *o, int32_t v) { (void)v; dr_check(o); }

void zl_ui_drive_update(zl_ui_obj *o, uint16_t sw, int32_t actual)
{
	drive_t *r = DR(o);
	uint8_t st = zl_ui_402_state(sw);
	r->seen = G.now;
	if (st != r->state || ((sw ^ r->sw) & SW_SHOWN)) zl_ui_invalidate(r->face);
	else if (actual != r->actual) { zl_ui_area a = fc_number(r->face); zl_ui_invalidate_part(r->face, &a); }
	bool same = st == r->state && sw == r->sw;
	r->state = st; r->sw = sw; r->actual = actual;
	if (!same) dr_settle(o);
}
uint16_t zl_ui_drive_control(zl_ui_obj *o) { dr_check(o); return DR(o)->cw; }
void zl_ui_drive_want(zl_ui_obj *o, uint8_t want)
{
	drive_t *r = DR(o);
	if (want == ZL_UI_402_RUN && (r->state < ZL_UI_402_DISABLED || r->state > ZL_UI_402_ENABLED)) return;
	r->want = want; r->was_on = 0;
	dr_settle(o);
}
void zl_ui_drive_reset(zl_ui_obj *o)
{
	drive_t *r = DR(o);
	if (r->state != ZL_UI_402_FAULT || r->reset) return;
	r->reset = 1; r->reset_t = G.now;
	dr_settle(o);
}
void zl_ui_drive_set_timeout(zl_ui_obj *o, uint32_t ms) { DR(o)->timeout = ms; }

/* ------------------------------------------------------------------ parts and class */

static void on_part(zl_ui_obj *b, zl_ui_event *e)
{
	zl_ui_obj *o = e->target ? b->user : NULL;
	drive_t *r = DR(o);
	if (!o) return;
	if (b == r->slider) {
		if (e->code != ZL_UI_EV_VALUE_CHANGED) return;
		r->v.val = zl_ui_get_value(b);
		zl_ui_area a = fc_number(r->face);
		zl_ui_invalidate_part(r->face, &a);
		zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, r->cw);
	} else if (b == r->btn[3]) {                           /* does not wait for the finger to leave */
		if (e->code == ZL_UI_EV_PRESSED || e->code == ZL_UI_EV_CLICKED) zl_ui_drive_want(o, ZL_UI_402_QUICK);
	} else if (e->code == ZL_UI_EV_CLICKED) {
		if (b == r->btn[0]) zl_ui_drive_want(o, ZL_UI_402_RUN);
		if (b == r->btn[1]) zl_ui_drive_want(o, ZL_UI_402_OFF);
		if (b == r->btn[2]) zl_ui_drive_reset(o);
	}
}
static void dr_changed(zl_ui_obj *o)
{
	drive_t *r = DR(o);
	zl_ui_set_range(r->slider, r->v.min, r->v.max);
	zl_ui_set_value(r->slider, r->v.val, false);
	zl_ui_area a = fc_number(r->face);
	zl_ui_invalidate_part(r->face, &a);
}
static void dr_style(zl_ui_obj *o)
{
	const zl_ui_theme *t = &G.theme;
	o->st.bg = t->surface; o->st.bg_opa = 255; o->st.radius = t->radius; o->st.pad = t->pad; o->st.gap = t->gap;
	if (t->dark) { o->st.border = t->border; o->st.border_w = 1; }
}
static void dr_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_COLUMN; o->cross = ZL_UI_PLACE_STRETCH; o->w = ZL_UI_FILL; }
static void dr_destroy(zl_ui_obj *o) { zl_ui_free(DR(o)->name); zl_ui_free(DR(o)->unit); }
static const zl_ui_class drive_class = { .name = "drive", .value = 1, .size = sizeof(drive_t), .init = dr_init, .style = dr_style,
	.changed = dr_changed, .destroy = dr_destroy };

zl_ui_obj *zl_ui_drive_create(zl_ui_obj *parent, const char *name, int32_t min, int32_t max, const char *unit)
{
	zl_ui_obj *o = zl_ui_obj_make(&drive_class, zl_ui_or_screen(parent)), *row;
	if (!o) return NULL;
	drive_t *r = DR(o);
	r->t = english; r->state = ZL_UI_402_NO_DATA; r->timeout = 1000;
	r->v.min = min; r->v.max = max; r->v.val = ZCLAMP(0, min, max);
	r->name = name ? zl_ui_strdup(name) : NULL; r->unit = unit ? zl_ui_strdup(unit) : NULL;
	r->face = zl_ui_obj_make(&face_class, o);
	r->slider = zl_ui_slider_create(o, min, max, r->v.val);
	row = zl_ui_obj_create(o);
	if (r->face) r->face->w = ZL_UI_FILL;
	if (r->slider) zl_ui_set_size(r->slider, ZL_UI_FILL, ZL_UI_CONTENT);
	if (row) {
		zl_ui_set_size(row, ZL_UI_FILL, ZL_UI_CONTENT);
		zl_ui_set_layout(row, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_START, ZL_UI_PLACE_CENTER, false);
		zl_ui_set_pad(row, 0, G.theme.gap);
	}
	for (int i = 0; i < 4; i++) {
		zl_ui_obj *b = r->btn[i] = row ? zl_ui_button_create(i < 3 ? row : o, english[T_START + i]) : NULL;
		if (!b) { zl_ui_obj_del(o); return NULL; }
		if (i == 3) zl_ui_button_set_kind(b, ZL_UI_BTN_DANGER);
		else { if (i) zl_ui_button_set_kind(b, ZL_UI_BTN_OUTLINE); zl_ui_set_size(b, 0, ZL_UI_CONTENT); zl_ui_set_grow(b, 1); }
		zl_ui_set_cb(b, on_part, o);
	}
	if (!r->face || !r->slider) { zl_ui_obj_del(o); return NULL; }
	zl_ui_set_cb(r->slider, on_part, o);
	dr_settle(o);
	zl_ui_anim(o, dr_timer, 0, 100, 1000, ZL_UI_EASE_LINEAR, true);
	return o;
}
void zl_ui_drive_set_texts(zl_ui_obj *o, const char *const *t)
{
	drive_t *r = DR(o);
	r->t = t ? t : english;
	for (int i = 0; i < 4; i++) zl_ui_label_set_text(zl_ui_button_label(r->btn[i]), r->t[T_START + i]);
	zl_ui_invalidate(o);
}
