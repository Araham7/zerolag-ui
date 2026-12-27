/* w_notice.c: readings and notices: marquee, big number, scroll bar, alert banner.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "zl_ui_int.h"

#define V(o) ((zl_ui_valobj *)(o))

/* Copy of s on one line (a line break becomes a space). */
static char *one_line(const char *s)
{
	char *n = zl_ui_strdup(s ? s : "");
	for (char *p = n; p && *p; p++) if (*p == '\n') *p = ' ';
	return n;
}

/* ================================================================== marquee */

#define MQ_REST_MS 1200                        /* stands still at the start of each round */

typedef struct {
	zl_ui_obj o;
	char *text;
	const zl_ui_font *mf;                      /* font and font count that tw, th were measured with */
	int32_t tw, off;
	uint32_t t0;
	zl_coord th;
	int16_t speed;
	uint8_t mn, stale, run, rtl;
} marquee_t;

static void mq_measure(zl_ui_obj *o)
{
	marquee_t *m = (marquee_t *)o;
	const zl_ui_font *f = zl_ui_own_font(o);
	if (!m->stale && m->mf == f && m->mn == zl_ui_nxfont) return;
	int asc, lh;
	zl_ui_text_metrics(m->text, f, &asc, &lh);
	m->tw = m->text ? ZMIN(zl_ui_text_width(m->text, f, -1), 30000) : 0;
	m->th = (zl_coord)lh;
	m->rtl = m->text && zl_ui_text_rtl(m->text);
	m->mf = f; m->mn = zl_ui_nxfont; m->stale = 0;
}

static int mq_gap(const zl_ui_obj *o) { return zl_ui_own_font(o)->line_h * 2; }

static void mq_tick(zl_ui_obj *o, int32_t v)
{
	(void)v;                                   /* the time decides, so long text moves smoothly too */
	marquee_t *m = (marquee_t *)o;
	if (!zl_ui_on_show(o)) return;
	uint32_t sp = (uint32_t)(m->speed < 0 ? G.theme.touch : m->speed);
	if (!sp) return;
	uint32_t t = (G.now - m->t0) % (MQ_REST_MS + (uint32_t)(m->tw + mq_gap(o)) * 1000u / sp);
	int32_t off = t < MQ_REST_MS ? 0 : (int32_t)((uint64_t)(t - MQ_REST_MS) * sp / 1000u);
	if (off == m->off) return;
	m->off = off;
	zl_ui_area in;
	zl_ui_inner(o, &in);
	zl_ui_invalidate_part(o, &in);
}

/* Start or stop when the text, the width, the font or the speed changed. */
static void mq_layout(zl_ui_obj *o)
{
	marquee_t *m = (marquee_t *)o;
	zl_ui_area in;
	zl_ui_inner(o, &in);
	mq_measure(o);
	bool run = m->tw > zl_ui_aw(&in) && m->speed != 0;
	if (run && !m->run) {
		m->t0 = G.now; m->off = 0;
		m->run = zl_ui_anim(o, mq_tick, 0, 1, 1000, ZL_UI_EASE_LINEAR, true) >= 0;
	} else if (!run && m->run) {
		zl_ui_anim_stop(o, mq_tick);
		m->run = 0; m->off = 0;
		zl_ui_invalidate(o);
	}
}

static void mq_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	marquee_t *m = (marquee_t *)o;
	mq_measure(o);
	*w = (zl_coord)(*w > 0 ? ZMIN(*w, m->tw) : m->tw); *h = m->th;
}

static void mq_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	marquee_t *m = (marquee_t *)o;
	const zl_ui_font *f = zl_ui_own_font(o);
	zl_color c = zl_ui_own_text(o);
	zl_ui_area in, save = d->clip;
	zl_ui_inner(o, &in);
	if (!m->text || !zl_ui_area_clip(&d->clip, &save, &in)) { d->clip = save; return; }
	in.y0 = (zl_coord)((in.y0 + in.y1 - m->th) / 2); in.y1 = (zl_coord)(in.y0 + m->th);
	if (m->tw <= zl_ui_aw(&in)) zl_ui_draw_text(d, &in, m->text, f, c, 255, o->st.text_align, 0);
	else for (int k = 0; k < 2; k++) {         /* the text, and the next round behind it */
		int go = m->off - k * (m->tw + mq_gap(o));
		int x = m->rtl ? in.x1 - m->tw + go : in.x0 - go;
		if (x >= in.x1 || x + m->tw <= in.x0) continue;
		zl_ui_area a = { (zl_coord)x, in.y0, (zl_coord)(x + m->tw), in.y1 };
		zl_ui_draw_text(d, &a, m->text, f, c, 255, ZL_UI_ALIGN_LEFT, 0);
	}
	d->clip = save;
}

static void mq_init(zl_ui_obj *o) { marquee_t *m = (marquee_t *)o; o->w = ZL_UI_FILL; m->speed = -1; m->stale = 1; }
static void mq_destroy(zl_ui_obj *o) { zl_ui_free(((marquee_t *)o)->text); }
static const zl_ui_class marquee_class = { .name = "marquee", .size = sizeof(marquee_t), .init = mq_init,
	.draw = mq_draw, .content = mq_content, .layout = mq_layout, .destroy = mq_destroy };

zl_ui_obj *zl_ui_marquee_create(zl_ui_obj *parent, const char *text)
{
	zl_ui_obj *o = zl_ui_obj_make(&marquee_class, zl_ui_or_screen(parent));
	if (o) ((marquee_t *)o)->text = one_line(text);
	return o;
}

/* From the start again; the next layout decides if it has to move. */
static void mq_restart(zl_ui_obj *o)
{
	marquee_t *m = (marquee_t *)o;
	zl_ui_anim_stop(o, mq_tick);
	m->run = 0; m->off = 0;
	zl_ui_invalidate(o);
	G.layout_dirty = true;
}

void zl_ui_marquee_set_text(zl_ui_obj *o, const char *text)
{
	marquee_t *m = (marquee_t *)o;
	char *n = one_line(text);
	if (!n) return;
	if (m->text && !strcmp(m->text, n)) { zl_ui_free(n); return; }
	zl_ui_free(m->text);
	m->text = n; m->stale = 1;
	mq_restart(o);
}

void zl_ui_marquee_set_speed(zl_ui_obj *o, int px_per_s)
{
	((marquee_t *)o)->speed = (int16_t)ZCLAMP(px_per_s, -1, 2000);
	mq_restart(o);
}

/* ================================================================== big number */

typedef struct { zl_ui_valobj v; char *unit; char txt[16]; uint8_t dec; } bignum_t;

/* val with dec digits after the point: -5 and 2 = "-0.05". out: at least 14 bytes. */
static void num_text(char *out, int32_t val, int dec)
{
	char b[16];
	int n = 0, k = 0;
	uint32_t u = val < 0 ? 0u - (uint32_t)val : (uint32_t)val;
	do {
		if (n && k == dec) b[n++] = '.';
		b[n++] = (char)('0' + u % 10); u /= 10; k++;
	} while (u || k <= dec);
	if (val < 0) b[n++] = '-';
	while (n) *out++ = b[--n];
	*out = 0;
}

/* All digits are as wide as the widest one, so the others stand still when one changes. */
static int ch_w(const zl_ui_font *f, char c)
{
	if (c == '-') return zl_ui_text_width(ZL_UI_SYM_MINUS, f, -1);
	if (c == '.') return zl_ui_text_width(".", f, -1);
	int w = 0;
	for (char k[2] = "0"; k[0] <= '9'; k[0]++) w = ZMAX(w, zl_ui_text_width(k, f, -1));
	return w;
}
static int num_w(const zl_ui_font *f, const char *s) { int w = 0; for (; *s; s++) w += ch_w(f, *s); return w; }
static const zl_ui_font *unit_font(const zl_ui_obj *o)
{
	return o->st.font->px >= 40 ? G.theme.large : G.theme.normal;
}
static int unit_w(const zl_ui_obj *o)          /* with the space before it */
{
	const char *u = ((const bignum_t *)o)->unit;
	return u && *u ? zl_ui_text_width(u, unit_font(o), -1) + o->st.font->line_h / 8 : 0;
}

/* Left edge of the number and top of its line. */
static void num_pos(const zl_ui_obj *o, int *x, int *y)
{
	const bignum_t *b = (const bignum_t *)o;
	zl_ui_area in;
	zl_ui_inner(o, &in);
	int room = zl_ui_aw(&in) - num_w(o->st.font, b->txt) - unit_w(o);
	*x = in.x0 + (o->st.text_align == ZL_UI_ALIGN_CENTER ? room / 2 : o->st.text_align == ZL_UI_ALIGN_RIGHT ? room : 0);
	*y = (in.y0 + in.y1 - o->st.font->line_h) / 2;
}

static void num_changed(zl_ui_obj *o)
{
	bignum_t *b = (bignum_t *)o;
	char n[16];
	num_text(n, b->v.val, b->dec);
	bool same = strlen(n) == strlen(b->txt) && (n[0] == '-') == (b->txt[0] == '-');
	if (same) {                                /* same places: only the digits that differ */
		int x, y;
		num_pos(o, &x, &y);
		for (int i = 0; n[i]; i++) {
			int w = ch_w(o->st.font, n[i]);
			zl_ui_area a = { (zl_coord)(x - 1), (zl_coord)y, (zl_coord)(x + w + 1), (zl_coord)(y + o->st.font->line_h) };
			if (n[i] != b->txt[i]) zl_ui_invalidate_part(o, &a);
			x += w;
		}
	}
	memcpy(b->txt, n, sizeof n);
	if (!same) { zl_ui_invalidate(o); G.layout_dirty = true; }
}

static void num_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	*w = (zl_coord)(num_w(o->st.font, ((bignum_t *)o)->txt) + unit_w(o)); *h = o->st.font->line_h;
}

static void num_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	bignum_t *b = (bignum_t *)o;
	const zl_ui_font *f = o->st.font, *uf = unit_font(o);
	zl_color c = zl_ui_own_text(o);
	int x, y;
	num_pos(o, &x, &y);
	for (const char *s = b->txt; *s; s++) {
		zl_ui_draw_glyph(d, x, y, f, *s == '-' ? 0x2212 : (uint32_t)*s, c, 255);
		x += ch_w(f, *s);
	}
	int uw = unit_w(o), asc, lh;
	if (!uw) return;
	zl_ui_text_metrics(b->unit, uf, &asc, &lh);   /* on the baseline of the number */
	zl_ui_area a = { (zl_coord)(x + f->line_h / 8), (zl_coord)(y + f->base - asc), (zl_coord)(x + uw), (zl_coord)(y + f->base - asc + lh) };
	zl_ui_draw_text(d, &a, b->unit, uf, c, 170, ZL_UI_ALIGN_LEFT, 0);
}

static void num_style(zl_ui_obj *o) { o->st.font = G.theme.huge; }
static void num_destroy(zl_ui_obj *o) { zl_ui_free(((bignum_t *)o)->unit); }
static const zl_ui_class bignum_class = { .name = "bignum", .value = 1, .size = sizeof(bignum_t), .style = num_style,
	.draw = num_draw, .content = num_content, .destroy = num_destroy, .changed = num_changed };

zl_ui_obj *zl_ui_bignum_create(zl_ui_obj *parent, int32_t val, int decimals, const char *unit)
{
	zl_ui_obj *o = zl_ui_obj_make(&bignum_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	bignum_t *b = (bignum_t *)o;
	b->v.min = INT32_MIN; b->v.max = INT32_MAX; b->v.val = val;
	b->dec = (uint8_t)ZCLAMP(decimals, 0, 9);
	if (unit) b->unit = one_line(unit);
	num_text(b->txt, val, b->dec);
	return o;
}

void zl_ui_bignum_set_unit(zl_ui_obj *o, const char *unit)
{
	bignum_t *b = (bignum_t *)o;
	char *n = one_line(unit);
	if (!n) return;
	zl_ui_free(b->unit);
	b->unit = n;
	zl_ui_invalidate(o);
	G.layout_dirty = true;
}

/* ================================================================== scroll bar */

typedef struct sbar {
	zl_ui_valobj v;                            /* val = position, max = total - visible */
	int32_t vis;
	zl_ui_obj *target;                         /* follows this object */
	struct sbar *next;                         /* list of the bars that follow something */
	zl_ui_area thumb;                          /* as last laid out; empty = everything fits */
	zl_coord grab;                             /* finger to thumb start while dragging */
	uint8_t vert;
} sbar_t;

static sbar_t *followers;

/* Work out the thumb; redraw only where it was and where it is now. */
static void sb_place(zl_ui_obj *o)
{
	sbar_t *s = (sbar_t *)o;
	zl_ui_area t = { 0, 0, 0, 0 };
	if (s->v.max > 0) {
		int len = s->vert ? zl_ui_ah(&o->a) : zl_ui_aw(&o->a);
		int th = (int)((int64_t)len * s->vis / ((int64_t)s->v.max + s->vis));
		th = ZMIN(ZMAX(th, G.theme.touch / 2), len);
		int p = (int)((int64_t)(len - th) * s->v.val / s->v.max);
		t = o->a;
		if (s->vert) { t.y0 = (zl_coord)(o->a.y0 + p); t.y1 = (zl_coord)(t.y0 + th); }
		else { t.x0 = (zl_coord)(o->a.x0 + p); t.x1 = (zl_coord)(t.x0 + th); }
	}
	if (!memcmp(&t, &s->thumb, sizeof t)) return;
	if ((t.x1 > t.x0) != (s->thumb.x1 > s->thumb.x0)) zl_ui_invalidate(o);   /* the track comes or goes */
	else { zl_ui_invalidate_part(o, &s->thumb); zl_ui_invalidate_part(o, &t); }
	s->thumb = t;
}

static void sb_numbers(zl_ui_obj *o, int32_t total, int32_t visible, int32_t pos)
{
	sbar_t *s = (sbar_t *)o;
	s->vis = ZMAX(visible, 1);
	s->v.max = total > s->vis ? total - s->vis : 0;
	s->v.val = ZCLAMP(pos, 0, s->v.max);
	sb_place(o);
}

static void sb_layout(zl_ui_obj *o)
{
	sbar_t *s = (sbar_t *)o;
	const zl_ui_obj *t = s->target;
	if (!t) { sb_place(o); return; }
	zl_ui_area in;
	zl_ui_inner(t, &in);
	if (s->vert) sb_numbers(o, t->content_h, zl_ui_ah(&in), t->scroll_y);
	else sb_numbers(o, t->content_w, zl_ui_aw(&in), t->scroll_x);
}

static void sb_changed(zl_ui_obj *o)           /* a new position: move the target too */
{
	sbar_t *s = (sbar_t *)o;
	zl_ui_obj *t = s->target;
	sb_place(o);
	if (t) zl_ui_scroll_to(t, s->vert ? t->scroll_x : (zl_coord)s->v.val, s->vert ? (zl_coord)s->v.val : t->scroll_y, false);
}

static void sb_user(zl_ui_obj *o, int64_t pos)
{
	int32_t p = (int32_t)ZCLAMP(pos, 0, (int64_t)V(o)->max);
	if (p == V(o)->val) return;
	V(o)->val = p;
	sb_changed(o);
	zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, p);
}

static void sb_event(zl_ui_obj *o, zl_ui_event *e)
{
	sbar_t *s = (sbar_t *)o;
	if (e->target != o || s->v.max <= 0) return;
	if (e->code == ZL_UI_EV_PRESSED || e->code == ZL_UI_EV_PRESSING) {
		int at = s->vert ? e->y : e->x, t0 = s->vert ? s->thumb.y0 : s->thumb.x0, t1 = s->vert ? s->thumb.y1 : s->thumb.x1;
		int start = s->vert ? o->a.y0 : o->a.x0, room = (s->vert ? zl_ui_ah(&o->a) : zl_ui_aw(&o->a)) - (t1 - t0);
		if (e->code == ZL_UI_EV_PRESSED)       /* beside the thumb: its middle jumps to the finger */
			s->grab = (zl_coord)(at >= t0 && at < t1 ? at - t0 : (t1 - t0) / 2);
		if (room > 0) sb_user(o, ((int64_t)(at - s->grab - start) * s->v.max + room / 2) / room);
	} else if (e->code == ZL_UI_EV_KEY) {
		int64_t v = s->v.val, st = ZMAX(1, s->vis / 4);
		if (e->key == ZL_UI_KEY_DOWN || e->key == ZL_UI_KEY_RIGHT) sb_user(o, v + st);
		if (e->key == ZL_UI_KEY_UP || e->key == ZL_UI_KEY_LEFT) sb_user(o, v - st);
		if (e->key == ZL_UI_KEY_HOME) sb_user(o, 0);
		if (e->key == ZL_UI_KEY_END) sb_user(o, s->v.max);
	}
}

static void sb_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	zl_coord thick = (zl_coord)(G.theme.touch * 2 / 5), len = (zl_coord)(G.theme.touch * 3);
	bool vt = ((sbar_t *)o)->vert;
	*w = vt ? thick : len; *h = vt ? len : thick;
}

static void sb_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const sbar_t *s = (const sbar_t *)o;
	const zl_ui_theme *t = &G.theme;
	if (s->thumb.x1 <= s->thumb.x0) return;
	bool pr = o->flags & ZL_UI_PRESSED;
	int across = s->vert ? zl_ui_aw(&o->a) : zl_ui_ah(&o->a);   /* a thin bar in a wider touch area */
	int in = (across - ZMAX(4, across * (pr ? 6 : 4) / 10)) / 2;
	zl_ui_area a = o->a, b = s->thumb;
	if (s->vert) { a.x0 += in; a.x1 -= in; b.x0 += in; b.x1 -= in; }
	else { a.y0 += in; a.y1 -= in; b.y0 += in; b.y1 -= in; }
	zl_ui_draw_rect(d, &a, t->dark ? t->surface2 : t->border, 255, 1000);
	zl_ui_draw_rect(d, &b, pr ? o->st.accent : t->muted, 255, 1000);
}

static void sb_let_go(sbar_t *s)
{
	if (!s->target) return;
	for (sbar_t **p = &followers; *p; p = &(*p)->next)
		if (*p == s) { *p = s->next; break; }
	s->target->own_bar = 0;
	s->target = NULL;
	for (sbar_t *f = followers; f; f = f->next) if (f->vert) f->target->own_bar = 1;   /* two bars on one object */
}

static void sb_obj_gone(zl_ui_obj *o)          /* the core tells about every freed object */
{
	for (sbar_t *s = followers, *n; s; s = n) {
		n = s->next;
		if (s->target == o) { sb_let_go(s); sb_numbers(&s->v.o, 0, 1, 0); }
	}
}

static void sb_init(zl_ui_obj *o) { o->flags |= ZL_UI_CLICKABLE | ZL_UI_PRESS_LOCK | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE; }
static void sb_destroy(zl_ui_obj *o) { sb_let_go((sbar_t *)o); }
static const zl_ui_class sbar_class = { .name = "scrollbar", .value = 1, .keep_size = 1, .size = sizeof(sbar_t), .init = sb_init,
	.draw = sb_draw, .event = sb_event, .content = sb_content, .layout = sb_layout, .destroy = sb_destroy, .changed = sb_changed };

zl_ui_obj *zl_ui_scrollbar_create(zl_ui_obj *parent, bool vertical)
{
	zl_ui_obj *o = zl_ui_obj_make(&sbar_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	((sbar_t *)o)->vert = vertical; ((sbar_t *)o)->vis = 1;
	if (vertical) o->h = ZL_UI_FILL; else o->w = ZL_UI_FILL;
	return o;
}

void zl_ui_scrollbar_set(zl_ui_obj *o, int32_t total, int32_t visible, int32_t pos) { sb_numbers(o, total, visible, pos); }

void zl_ui_scrollbar_attach(zl_ui_obj *o, zl_ui_obj *target)
{
	sbar_t *s = (sbar_t *)o;
	if (!G.obj_gone) { followers = NULL; G.obj_gone = sb_obj_gone; }   /* first one since zl_ui_init() */
	sb_let_go(s);
	if (target) {
		s->target = target; s->next = followers; followers = s;
		if (s->vert) target->own_bar = 1;      /* no second bar while it scrolls */
	}
	G.layout_dirty = true;
}

/* ================================================================== alert banner */

#define BLINK_MS 500

typedef struct { zl_ui_obj o; char *text; uint8_t kind, closable, blink, on, hold; } alert_t;

static zl_color al_color(const zl_ui_obj *o)
{
	const zl_ui_theme *t = &G.theme;
	switch (((const alert_t *)o)->kind) {
	case ZL_UI_ALERT_SUCCESS: return t->success;
	case ZL_UI_ALERT_WARNING: return t->warning;
	case ZL_UI_ALERT_ERROR:   return t->danger;
	default:                  return t->primary;
	}
}

static zl_color on_color(zl_color c)           /* black or white, whichever reads better on c */
{
	return ((c >> 16 & 255) * 77 + (c >> 8 & 255) * 151 + (c & 255) * 28) >> 8 > 125 ? 0x101010 : 0xffffff;
}

static int al_sign(const zl_ui_obj *o) { return o->st.font->line_h + 2; }          /* size of the sign */
static int al_close(const zl_ui_obj *o) { return ((const alert_t *)o)->closable ? G.theme.touch - o->st.pad : 0; }

static void al_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	int extra = al_sign(o) + o->st.gap + al_close(o);
	zl_coord tw, th;
	zl_ui_text_size(((alert_t *)o)->text, o->st.font, (zl_coord)ZMAX(*w - extra, 1), true, &tw, &th);
	*w = (zl_coord)(tw + extra);
	*h = (zl_coord)ZMAX(ZMAX(th, al_sign(o)), G.theme.touch - 2 * zl_ui_pad_v(o));
}

static void al_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const alert_t *al = (const alert_t *)o;
	const zl_ui_font *f = o->st.font;
	bool full = al->blink && al->on;
	zl_color c = al_color(o), text = full ? on_color(c) : o->st.text, sign = full ? text : c;
	zl_ui_area in;
	zl_ui_inner(o, &in);
	if (full) zl_ui_draw_rect(d, &o->a, c, 255, o->st.radius);
	int s = al_sign(o), cy = (in.y0 + in.y1) / 2;
	zl_ui_area box = { in.x0, (zl_coord)(cy - s / 2), (zl_coord)(in.x0 + s), (zl_coord)(cy - s / 2 + s) };
	if (al->kind == ZL_UI_ALERT_WARNING)       /* a triangle, so it differs from an error without color too */
		zl_ui_draw_text(d, &box, ZL_UI_SYM_WARNING, f, sign, 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
	else {
		zl_ui_draw_circle(d, in.x0 + s / 2, cy, s / 2, sign, 255);
		zl_ui_draw_text(d, &box, al->kind == ZL_UI_ALERT_INFO ? "i" : al->kind == ZL_UI_ALERT_SUCCESS ? ZL_UI_SYM_OK : "!",
		                G.theme.small, full ? c : on_color(c), 255, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
	}
	zl_ui_area ta = { (zl_coord)(box.x1 + o->st.gap), in.y0, (zl_coord)(in.x1 - al_close(o)), in.y1 };
	zl_ui_draw_text(d, &ta, al->text, f, text, 255, o->st.text_align, ZL_UI_TEXT_WRAP | ZL_UI_TEXT_VCENTER);
	if (al->closable) {
		int r = G.theme.touch / 2;
		zl_ui_area x = { (zl_coord)(o->a.x1 - 2 * r), (zl_coord)(cy - r), o->a.x1, (zl_coord)(cy + r) };
		if (al->hold) zl_ui_draw_circle(d, o->a.x1 - r, cy, r * 7 / 10, text, 40);
		zl_ui_draw_text(d, &x, ZL_UI_SYM_CLOSE, G.theme.small, text, 200, ZL_UI_ALIGN_CENTER, ZL_UI_TEXT_VCENTER);
	}
}

static void al_event(zl_ui_obj *o, zl_ui_event *e)
{
	alert_t *al = (alert_t *)o;
	if (e->target != o || !al->closable) return;
	bool on_x = e->x >= o->a.x1 - G.theme.touch && zl_ui_area_in(&o->a, e->x, e->y), close = false;
	if (e->code == ZL_UI_EV_PRESSED) al->hold = on_x;
	else if (e->code == ZL_UI_EV_PRESS_LOST) al->hold = 0;
	else if (e->code == ZL_UI_EV_RELEASED) { close = al->hold && on_x; al->hold = 0; }
	else if (e->code == ZL_UI_EV_KEY) close = e->key == ZL_UI_KEY_ENTER || e->key == ZL_UI_KEY_ESC;
	if (close) { zl_ui_send(o, ZL_UI_EV_CANCEL, 0); zl_ui_obj_del(o); }
}

static void al_style(zl_ui_obj *o)
{
	const zl_ui_theme *t = &G.theme;
	zl_color c = al_color(o);
	o->st.bg = zl_ui_mix(t->surface, c, t->dark ? 45 : 30); o->st.bg_opa = 255;
	o->st.border = zl_ui_mix(t->surface, c, 120); o->st.border_w = 1;
	o->st.radius = t->radius; o->st.pad = t->pad; o->st.pad_v = (uint8_t)(t->pad * 2 / 3);
}

static void al_init(zl_ui_obj *o) { o->w = ZL_UI_FILL; o->flags |= ZL_UI_NO_PRESS_STYLE; }
static void al_destroy(zl_ui_obj *o) { zl_ui_free(((alert_t *)o)->text); }
static const zl_ui_class alert_class = { .name = "alert", .size = sizeof(alert_t), .init = al_init, .style = al_style,
	.draw = al_draw, .event = al_event, .content = al_content, .destroy = al_destroy };

zl_ui_obj *zl_ui_alert_create(zl_ui_obj *parent, uint8_t kind, const char *text, bool closable)
{
	zl_ui_obj *o = zl_ui_obj_make(&alert_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	alert_t *al = (alert_t *)o;
	al->text = zl_ui_strdup(text ? text : "");
	al->kind = kind; al->closable = closable;
	if (closable) o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE;
	zl_ui_apply_style(o);                      /* now that the kind is known */
	return o;
}

void zl_ui_alert_set(zl_ui_obj *o, uint8_t kind, const char *text)
{
	alert_t *al = (alert_t *)o;
	char *n = zl_ui_strdup(text ? text : "");
	if (n) { zl_ui_free(al->text); al->text = n; }
	if (kind != al->kind) { al->kind = kind; zl_ui_apply_style(o); }
	zl_ui_invalidate(o);
	G.layout_dirty = true;
}

static void al_tick(zl_ui_obj *o, int32_t v)   /* v 0, then 1: half a second each */
{
	alert_t *al = (alert_t *)o;
	if (al->on == (v < 1)) return;
	al->on = v < 1;
	if (zl_ui_on_show(o)) zl_ui_invalidate(o);
}

void zl_ui_alert_set_blink(zl_ui_obj *o, bool on)
{
	alert_t *al = (alert_t *)o;
	al->blink = on; al->on = 0;
	if (on) zl_ui_anim(o, al_tick, 0, 2, 2 * BLINK_MS, ZL_UI_EASE_LINEAR, true);
	else zl_ui_anim_stop(o, al_tick);
	zl_ui_invalidate(o);
}
