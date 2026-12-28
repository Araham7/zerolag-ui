/* w_basic.c: label, button, checkbox, radio, switch, led, divider, badge, chip, card,
 * image, icon, line, avatar. */
#include "zl_ui_int.h"
#include <math.h>

#include <stdarg.h>
#include <stdio.h>

/* ================================================================== label */

typedef struct { zl_ui_obj o; char *text; uint8_t mode; int16_t off; zl_ui_text_fx *fx; } label_t;
/* the label's own spacing, lines and colors, only while its text is measured or drawn */
#define FX(l) (zl_ui_fx = (l)->fx)
#define NOFX() (zl_ui_fx = NULL)

static void label_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	label_t *l = (label_t *)o;
	zl_coord tw, th;
	bool wrap = l->mode == ZL_UI_LABEL_WRAP && *w > 0;
	FX(l);
	zl_ui_text_size(l->text, zl_ui_own_font(o), wrap ? *w : 32000, wrap, &tw, &th);
	if (l->mode != ZL_UI_LABEL_WRAP && o->w == ZL_UI_CONTENT && tw > *w && *w > 0 && l->mode != ZL_UI_LABEL_CLIP) tw = *w;
	if (l->mode == ZL_UI_LABEL_DOTS || l->mode == ZL_UI_LABEL_SCROLL) th = zl_ui_own_font(o)->line_h;
	*w = tw; *h = th;
	NOFX();
}

static void label_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	label_t *l = (label_t *)o;
	zl_ui_area in;
	zl_ui_inner(o, &in);
	uint8_t f = l->mode == ZL_UI_LABEL_WRAP ? ZL_UI_TEXT_WRAP : l->mode == ZL_UI_LABEL_DOTS ? ZL_UI_TEXT_DOTS : 0;
	FX(l);
	if (zl_ui_ah(&in) > zl_ui_own_font(o)->line_h + 2 && l->mode != ZL_UI_LABEL_WRAP) f |= ZL_UI_TEXT_VCENTER;
	if (l->mode == ZL_UI_LABEL_SCROLL && l->off) { in.x0 -= l->off; in.x1 = (zl_coord)(in.x0 + zl_ui_text_width(l->text, zl_ui_own_font(o), -1) + 4); }
	zl_ui_area save = d->clip;
	zl_ui_area_clip(&d->clip, &d->clip, &o->a);
	zl_ui_draw_text(d, &in, l->text, zl_ui_own_font(o), zl_ui_own_text(o), 255, o->st.text_align, f);
	NOFX();
	d->clip = save;
}

static void label_destroy(zl_ui_obj *o)
{
	label_t *l = (label_t *)o;
	zl_ui_free(l->text);
	if (l->fx) { zl_ui_free(l->fx->run); zl_ui_free(l->fx->raw); zl_ui_free(l->fx); }
}
static zl_ui_text_fx *label_fx(label_t *l)
{
	if (!l->fx && (l->fx = zl_ui_alloc(sizeof *l->fx))) memset(l->fx, 0, sizeof *l->fx);
	G.layout_dirty = true;
	zl_ui_invalidate(&l->o);
	return l->fx;
}
static int hexd(char c) { return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1; }
/* "[#rrggbb]" at s -> its length, else 0 */
static int tag(const char *s, zl_color *c)
{
	if (s[0] != '[' || s[1] != '#') return 0;
	*c = 0;
	for (int i = 2; i < 8; i++) { int h = hexd(s[i]); if (h < 0) return 0; *c = *c << 4 | (zl_color)h; }
	return s[8] == ']' ? 9 : 0;
}
/* takes the marks out of the text and remembers the pieces */
static void label_parse(label_t *l)
{
	zl_ui_text_fx *x = l->fx;
	zl_color c;
	int n = 0, open = -1;
	zl_ui_free(x->run); x->run = NULL; x->n = 0;
	for (const char *s = x->raw; *s; s++) n += tag(s, &c) > 0;
	n = ZMIN(n, 200);
	if (n && !(x->run = zl_ui_alloc(sizeof(zl_ui_run) * (size_t)n))) n = 0;
	char *o = l->text;
	for (const char *s = x->raw; *s; ) {
		int k = tag(s, &c);
		bool end = !strncmp(s, "[/]", 3);
		if ((k || end) && open >= 0) { x->run[open].to = (uint16_t)(o - l->text); open = -1; }
		if (end) { s += 3; continue; }
		if (k) { if (x->n < n) { open = x->n++; x->run[open].from = (uint16_t)(o - l->text); x->run[open].to = 0xffff; x->run[open].c = c; } s += k; continue; }
		if (s[0] == '[' && s[1] == '[') s++;
		*o++ = *s++;
	}
	*o = 0;
	x->base = l->text;
}
void zl_ui_label_set_spacing(zl_ui_obj *o, int8_t letter, int8_t line) { zl_ui_text_fx *x = label_fx((label_t *)o); if (x) { x->letter = letter; x->line = line; } }
void zl_ui_label_set_decor(zl_ui_obj *o, uint8_t deco) { zl_ui_text_fx *x = label_fx((label_t *)o); if (x) x->deco = deco; }
void zl_ui_label_set_markup(zl_ui_obj *o, bool on)
{
	label_t *l = (label_t *)o;
	zl_ui_text_fx *x = label_fx(l);
	if (!x || x->markup == on) return;
	if (on) {
		if (!(x->raw = zl_ui_strdup(l->text ? l->text : ""))) return;
		x->markup = true;
		label_parse(l);
	} else {
		char *raw = x->raw;
		x->markup = false; x->raw = NULL; x->n = 0;
		zl_ui_free(l->text); l->text = raw;
	}
}
static void label_style(zl_ui_obj *o) { (void)o; }

static const zl_ui_class label_class = { .name = "label", .size = sizeof(label_t), .style = label_style,
	.draw = label_draw, .content = label_content, .destroy = label_destroy };

zl_ui_obj *zl_ui_label_create(zl_ui_obj *parent, const char *text)
{
	zl_ui_obj *o = zl_ui_obj_make(&label_class, zl_ui_or_screen(parent));
	if (o) ((label_t *)o)->text = zl_ui_strdup(text);
	return o;
}

void zl_ui_label_set_text(zl_ui_obj *o, const char *t)
{
	label_t *l = (label_t *)o;
	bool mark = l->fx && l->fx->markup;
	const char *was = mark ? l->fx->raw : l->text;
	if (was && t && !strcmp(was, t)) return;
	char *n = zl_ui_strdup(t), *raw = mark ? zl_ui_strdup(t) : NULL;
	if (!n || (mark && !raw)) { zl_ui_free(n); zl_ui_free(raw); return; }
	zl_ui_free(l->text);
	l->text = n;
	if (mark) { zl_ui_free(l->fx->raw); l->fx->raw = raw; label_parse(l); }
	zl_ui_invalidate(o);
	G.layout_dirty = true;
}

void zl_ui_label_set_textf(zl_ui_obj *o, const char *fmt, ...)
{
	char b[160];
	va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
	zl_ui_label_set_text(o, b);
}

const char *zl_ui_label_get_text(const zl_ui_obj *o) { return ((const label_t *)o)->text; }

static void marquee(zl_ui_obj *o, int32_t v) { ((label_t *)o)->off = (int16_t)v; zl_ui_invalidate(o); }

void zl_ui_label_set_mode(zl_ui_obj *o, uint8_t m)
{
	label_t *l = (label_t *)o;
	l->mode = m;
	zl_ui_anim_stop(o, marquee);
	l->off = 0;
	if (m == ZL_UI_LABEL_SCROLL) {
		if (o->w == ZL_UI_CONTENT) o->w = ZL_UI_FILL;
		int tw = zl_ui_text_width(l->text, zl_ui_own_font(o), -1);
		zl_ui_anim(o, marquee, 0, tw / 2 + 40, (uint32_t)tw * 12 + 600, ZL_UI_EASE_LINEAR, true);
	}
	G.layout_dirty = true;
	zl_ui_invalidate(o);
}

/* ================================================================== button */

typedef struct { zl_ui_obj o; uint8_t kind; } button_t;

static void button_style(zl_ui_obj *o)
{
	const zl_ui_theme *t = &G.theme;
	button_t *b = (button_t *)o;
	zl_ui_style *s = &o->st;
	s->bg_opa = 255; s->bg = t->primary; s->text = t->on_primary; s->radius = t->radius;
	s->pad = (uint8_t)(t->pad + t->pad / 2); s->pad_v = (uint8_t)(t->pad / 2 + 2);
	if (b->kind == ZL_UI_BTN_OUTLINE) { s->bg_opa = 0; s->border = t->primary; s->border_w = t->border_w; s->text = t->primary; }
	else if (b->kind == ZL_UI_BTN_TEXT) { s->bg_opa = 0; s->text = t->primary; }
	else if (b->kind == ZL_UI_BTN_DANGER) { s->bg = t->danger; s->text = 0xffffff; }
	else if (b->kind == ZL_UI_BTN_ROUND) { s->radius = ZL_UI_RADIUS_FULL; s->pad = s->pad_v; }
	o->min_w = t->touch;
}

static void button_init(zl_ui_obj *o)
{
	o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE;
	o->layout = ZL_UI_LAYOUT_ROW; o->place = ZL_UI_PLACE_CENTER; o->cross = ZL_UI_PLACE_CENTER;
}

static void button_content(zl_ui_obj *o, zl_coord *w, zl_coord *h);
static const zl_ui_class button_class = { .name = "button", .size = sizeof(button_t), .init = button_init,
	.style = button_style, .content = button_content };

/* children in a row, but at least a touch target tall */
static void button_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	int cw = 0, ch = 0, n = 0;
	for (zl_ui_obj *c = o->child; c; c = c->next) {
		if (c->flags & ZL_UI_HIDDEN) continue;
		zl_coord a = *w, b = *h;
		if (c->cls->content) c->cls->content(c, &a, &b);
		else { a = (zl_coord)ZMAX(0, zl_ui_size_eval(c->w, *w)); b = (zl_coord)ZMAX(0, zl_ui_size_eval(c->h, *h)); }
		a = (zl_coord)(a + 2 * c->st.pad); b = (zl_coord)(b + 2 * zl_ui_pad_v(c));
		cw += a + (n++ ? o->st.gap : 0); ch = ZMAX(ch, b);
	}
	int minh = G.theme.touch - 2 * zl_ui_pad_v(o);
	*w = (zl_coord)cw; *h = (zl_coord)ZMAX(ch, minh);
}

zl_ui_obj *zl_ui_button_create(zl_ui_obj *parent, const char *text)
{
	zl_ui_obj *o = zl_ui_obj_make(&button_class, zl_ui_or_screen(parent));
	if (o && text) zl_ui_label_create(o, text);
	return o;
}

zl_ui_obj *zl_ui_button_label(zl_ui_obj *b)
{
	for (zl_ui_obj *c = b->child; c; c = c->next) if (c->cls == &label_class) return c;
	return NULL;
}

void zl_ui_button_set_kind(zl_ui_obj *o, uint8_t k) { ((button_t *)o)->kind = k; zl_ui_apply_style(o); G.layout_dirty = true; zl_ui_invalidate(o); }

/* ================================================================== checkbox / radio */

typedef struct { zl_ui_obj o; char *text; uint8_t radio; } check_t;

static int check_box(const zl_ui_obj *o) { return o->st.font->line_h + 2; }

static void check_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	check_t *c = (check_t *)o;
	int b = check_box(o);
	int tw = c->text && *c->text ? zl_ui_text_width(c->text, o->st.font, -1) + o->st.gap : 0;
	*w = (zl_coord)(b + tw); *h = (zl_coord)ZMAX(b, G.theme.touch * 2 / 3);
}

static void check_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	check_t *c = (check_t *)o;
	const zl_ui_theme *t = &G.theme;
	int b = check_box(o), y = (o->a.y0 + o->a.y1 - b) / 2, x = o->a.x0 + o->st.pad;
	bool on = o->flags & ZL_UI_CHECKED, pr = o->flags & ZL_UI_PRESSED;
	zl_ui_area box = { (zl_coord)x, (zl_coord)y, (zl_coord)(x + b), (zl_coord)(y + b) };
	zl_color ac = pr ? zl_ui_darken(o->st.accent, 40) : o->st.accent;
	if (c->radio) {
		zl_ui_draw_circle(d, x + b / 2, y + b / 2, b / 2, on ? ac : t->surface, 255);
		if (!on) zl_ui_draw_border(d, &box, pr ? ac : t->muted, 255, b, t->border_w);
		else zl_ui_draw_circle(d, x + b / 2, y + b / 2, b / 5 + 1, t->on_primary, 255);
	} else {
		int r = b / 4;
		if (on) {
			zl_ui_draw_rect(d, &box, ac, 255, r);
			int lw = ZMAX(2, b / 8);
			zl_ui_draw_line(d, x + b * 24 / 100, y + b * 52 / 100, x + b * 42 / 100, y + b * 70 / 100, lw, t->on_primary, 255);
			zl_ui_draw_line(d, x + b * 42 / 100, y + b * 70 / 100, x + b * 76 / 100, y + b * 32 / 100, lw, t->on_primary, 255);
		} else {
			zl_ui_draw_rect(d, &box, t->surface, 255, r);
			zl_ui_draw_border(d, &box, pr ? ac : t->muted, 255, r, t->border_w);
		}
	}
	if (c->text) {
		zl_ui_area ta = { (zl_coord)(x + b + o->st.gap), o->a.y0, o->a.x1, o->a.y1 };
		zl_ui_draw_text(d, &ta, c->text, o->st.font, o->st.text, 255, ZL_UI_ALIGN_LEFT, ZL_UI_TEXT_VCENTER);
	}
}

static void check_event(zl_ui_obj *o, zl_ui_event *e)
{
	check_t *c = (check_t *)o;
	if (c->radio && e->code == ZL_UI_EV_CLICKED && e->target == o) {
		if (o->flags & ZL_UI_CHECKED) return;
		for (zl_ui_obj *s = o->parent ? o->parent->child : NULL; s; s = s->next)
			if (s != o && s->cls == o->cls && ((check_t *)s)->radio && (s->flags & ZL_UI_CHECKED)) { s->flags &= ~ZL_UI_CHECKED; zl_ui_invalidate(s); }
		o->flags |= ZL_UI_CHECKED;
		zl_ui_invalidate(o);
		zl_ui_send(o, ZL_UI_EV_VALUE_CHANGED, 0);
	}
}

static void check_destroy(zl_ui_obj *o) { zl_ui_free(((check_t *)o)->text); }
static void check_style(zl_ui_obj *o) { o->st.pad_v = 0; }

static const zl_ui_class check_class = { .name = "checkbox", .size = sizeof(check_t), .style = check_style,
	.draw = check_draw, .event = check_event, .content = check_content, .destroy = check_destroy };

static zl_ui_obj *check_make(zl_ui_obj *parent, const char *text, bool radio)
{
	zl_ui_obj *o = zl_ui_obj_make(&check_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	check_t *c = (check_t *)o;
	c->text = text ? zl_ui_strdup(text) : NULL;
	c->radio = radio;
	o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE | (radio ? 0 : ZL_UI_CHECKABLE);
	return o;
}
zl_ui_obj *zl_ui_checkbox_create(zl_ui_obj *p, const char *t) { return check_make(p, t, false); }
zl_ui_obj *zl_ui_radio_create(zl_ui_obj *p, const char *t) { return check_make(p, t, true); }

bool zl_ui_is_checked(const zl_ui_obj *o) { return o->flags & ZL_UI_CHECKED; }

/* ================================================================== switch */

typedef struct { zl_ui_obj o; int16_t pos; } switch_t;     /* pos 0..256 (knob, animated) */

static void sw_anim(zl_ui_obj *o, int32_t v) { ((switch_t *)o)->pos = (int16_t)v; zl_ui_invalidate(o); }

static void sw_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	(void)o;
	int hh = G.theme.touch * 6 / 10 + 2;
	*w = (zl_coord)(hh * 7 / 4); *h = (zl_coord)hh;
}

static void sw_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	switch_t *s = (switch_t *)o;
	const zl_ui_theme *t = &G.theme;
	int h = zl_ui_ah(&o->a), w = zl_ui_aw(&o->a);
	zl_color off = t->dark ? t->surface2 : t->border;
	zl_ui_draw_rect(d, &o->a, zl_ui_mix(off, o->st.accent, (uint8_t)ZMIN(255, s->pos)), 255, h);
	int r = h / 2 - 3, cx = o->a.x0 + h / 2 + (w - h) * s->pos / 256, cy = o->a.y0 + h / 2;
	if (o->flags & ZL_UI_PRESSED) r += 1;
	zl_ui_draw_circle(d, cx, cy + 1, r, 0x000000, 40);
	zl_ui_draw_circle(d, cx, cy, r, G.knob, 255);
}

static void sw_event(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_VALUE_CHANGED && e->target == o) {
		switch_t *s = (switch_t *)o;
		zl_ui_anim(o, sw_anim, s->pos, (o->flags & ZL_UI_CHECKED) ? 256 : 0, 160, ZL_UI_EASE_OUT, false);
	}
}

static const zl_ui_class switch_class = { .name = "switch", .keep_size = 1, .size = sizeof(switch_t),
	.draw = sw_draw, .event = sw_event, .content = sw_content };

zl_ui_obj *zl_ui_switch_create(zl_ui_obj *parent)
{
	zl_ui_obj *o = zl_ui_obj_make(&switch_class, zl_ui_or_screen(parent));
	if (o) o->flags |= ZL_UI_CLICKABLE | ZL_UI_CHECKABLE | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE;
	return o;
}

void zl_ui_set_checked(zl_ui_obj *o, bool on)
{
	if (!!(o->flags & ZL_UI_CHECKED) == on) return;
	if (on) o->flags |= ZL_UI_CHECKED; else o->flags &= ~ZL_UI_CHECKED;
	if (o->cls == &switch_class) ((switch_t *)o)->pos = on ? 256 : 0;
	if (o->cls == &check_class && on && ((check_t *)o)->radio)
		for (zl_ui_obj *s = o->parent ? o->parent->child : NULL; s; s = s->next)
			if (s != o && s->cls == &check_class && ((check_t *)s)->radio) { s->flags &= ~ZL_UI_CHECKED; zl_ui_invalidate(s); }
	zl_ui_invalidate(o);
}

/* ================================================================== led */

typedef struct { zl_ui_obj o; uint8_t bright; } led_t;

static void led_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { (void)o; *w = *h = (zl_coord)(G.theme.touch / 2); }
static void led_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	led_t *l = (led_t *)o;
	int r = zl_ui_aw(&o->a) / 2, cx = o->a.x0 + r, cy = o->a.y0 + zl_ui_ah(&o->a) / 2;
	zl_color c = o->st.accent, dim = zl_ui_mix(G.theme.dark ? 0x000000 : 0x404040, c, 70);
	if (l->bright > 40) {
		zl_ui_area g = { (zl_coord)(cx - r), (zl_coord)(cy - r), (zl_coord)(cx + r), (zl_coord)(cy + r) };
		zl_ui_area save = d->clip; zl_ui_area_clip(&d->clip, &d->clip, &(zl_ui_area){ (zl_coord)(cx - 2 * r), (zl_coord)(cy - 2 * r), (zl_coord)(cx + 2 * r), (zl_coord)(cy + 2 * r) });
		zl_ui_draw_shadow(d, &g, c, (uint8_t)(l->bright / 2), r, r);
		d->clip = save;
	}
	zl_ui_draw_circle(d, cx, cy, r, zl_ui_mix(dim, c, l->bright), 255);
	zl_ui_draw_circle(d, cx - r / 3, cy - r / 3, r / 4, 0xffffff, (uint8_t)(60 + l->bright / 3));
}
static const zl_ui_class led_class = { .name = "led", .keep_size = 1, .size = sizeof(led_t), .draw = led_draw, .content = led_content };

zl_ui_obj *zl_ui_led_create(zl_ui_obj *parent, zl_color c)
{
	zl_ui_obj *o = zl_ui_obj_make(&led_class, zl_ui_or_screen(parent));
	if (o) { o->st.accent = c; ((led_t *)o)->bright = 255; o->flags |= ZL_UI_NO_CLIP; }
	return o;
}
void zl_ui_led_set(zl_ui_obj *o, uint8_t b) { ((led_t *)o)->bright = b; zl_ui_invalidate(o); }

/* ================================================================== divider, badge, chip, card */

static void div_style(zl_ui_obj *o) { o->st.bg = G.theme.border; o->st.bg_opa = 255; }
static const zl_ui_class div_class = { .name = "divider", .size = sizeof(zl_ui_obj), .style = div_style };
zl_ui_obj *zl_ui_divider_create(zl_ui_obj *parent, bool vertical)
{
	zl_ui_obj *o = zl_ui_obj_make(&div_class, zl_ui_or_screen(parent));
	if (o) { o->w = vertical ? 1 : ZL_UI_FILL; o->h = vertical ? ZL_UI_FILL : 1; }
	return o;
}

static void badge_style(zl_ui_obj *o)
{
	o->st.bg = G.theme.danger; o->st.bg_opa = 255; o->st.radius = ZL_UI_RADIUS_FULL;
	o->st.text = 0xffffff; o->st.font = G.theme.small; o->st.pad = (uint8_t)(G.theme.pad / 2); o->st.pad_v = 1;
}
static void badge_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_ROW; o->place = ZL_UI_PLACE_CENTER; o->cross = ZL_UI_PLACE_CENTER; }
static const zl_ui_class badge_class = { .name = "badge", .keep_size = 1, .size = sizeof(zl_ui_obj), .init = badge_init, .style = badge_style };

zl_ui_obj *zl_ui_badge_create(zl_ui_obj *parent, int count)
{
	zl_ui_obj *o = zl_ui_obj_make(&badge_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	zl_ui_label_create(o, "");
	zl_ui_badge_set(o, count);
	return o;
}
void zl_ui_badge_set(zl_ui_obj *o, int n)
{
	zl_ui_obj *l = o->child;
	if (n > 99) zl_ui_label_set_text(l, "99+");
	else zl_ui_label_set_textf(l, "%d", n);
	o->min_w = (zl_coord)(G.theme.small->line_h + 2);
	zl_ui_set_hidden(o, n <= 0);
}

static void chip_style(zl_ui_obj *o)
{
	o->st.bg = G.theme.surface2; o->st.bg_opa = 255; o->st.radius = ZL_UI_RADIUS_FULL;
	o->st.pad = G.theme.pad; o->st.pad_v = (uint8_t)(G.theme.pad / 2); o->st.font = G.theme.small; o->st.gap = (uint8_t)(G.theme.gap / 2);
}
static void chip_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_ROW; o->cross = ZL_UI_PLACE_CENTER; o->flags |= ZL_UI_CLICKABLE | ZL_UI_CHECKABLE; }
static void chip_event(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_VALUE_CHANGED && e->target == o) {
		bool on = o->flags & ZL_UI_CHECKED;
		o->st.bg = on ? o->st.accent : G.theme.surface2;
		o->st.text = on ? G.theme.on_primary : G.theme.text;
		zl_ui_invalidate(o);
	}
}
static const zl_ui_class chip_class = { .name = "chip", .size = sizeof(zl_ui_obj), .init = chip_init, .style = chip_style, .event = chip_event };

static void chip_close(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_CLICKED) { zl_ui_send(o->parent, ZL_UI_EV_CANCEL, 0); zl_ui_obj_del(o->parent); }
}

zl_ui_obj *zl_ui_chip_create(zl_ui_obj *parent, const char *text, bool closable)
{
	zl_ui_obj *o = zl_ui_obj_make(&chip_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	zl_ui_label_create(o, text);
	if (closable) {
		zl_ui_obj *x = zl_ui_label_create(o, ZL_UI_SYM_CLOSE);
		x->flags |= ZL_UI_CLICKABLE | ZL_UI_NO_PRESS_STYLE;
		zl_ui_set_cb(x, chip_close, NULL);
	}
	return o;
}

static void card_style(zl_ui_obj *o)
{
	const zl_ui_theme *t = &G.theme;
	o->st.bg = t->surface; o->st.bg_opa = 255; o->st.radius = t->radius; o->st.pad = t->pad;
	o->st.shadow = t->dark ? 0 : t->shadow_size;
	if (t->dark) { o->st.border = t->border; o->st.border_w = 1; }
}
static void card_init(zl_ui_obj *o) { o->layout = ZL_UI_LAYOUT_COLUMN; }
static const zl_ui_class card_class = { .name = "card", .size = sizeof(zl_ui_obj), .init = card_init, .style = card_style };
zl_ui_obj *zl_ui_card_create(zl_ui_obj *parent) { return zl_ui_obj_make(&card_class, zl_ui_or_screen(parent)); }

/* ================================================================== image, icon, avatar */

typedef struct { zl_ui_obj o; const zl_ui_image_dsc *img, *fr; const uint16_t *ms; zl_color tint; uint16_t n, zoom, zoom0; int16_t angle, angle0; } image_t;
static void img_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	image_t *i = (image_t *)o;
	*w = (zl_coord)(i->img ? i->img->w : 0); *h = (zl_coord)(i->img ? i->img->h : 0);
}
static void img_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	image_t *i = (image_t *)o;
	if (!i->img) return;
	if (i->angle || i->zoom != 256) {
		int z = i->zoom ? i->zoom : ZMIN(zl_ui_aw(&o->a) * 256 / ZMAX(1, i->img->w), zl_ui_ah(&o->a) * 256 / ZMAX(1, i->img->h));
		zl_ui_area save = d->clip;
		if (zl_ui_area_clip(&d->clip, &d->clip, &o->a))
			zl_ui_draw_image_turned(d, (o->a.x0 + o->a.x1 - i->img->w) / 2 + i->img->w / 2, (o->a.y0 + o->a.y1 - i->img->h) / 2 + i->img->h / 2, i->img, i->angle, z,
			                        i->img->fmt == ZL_UI_IMG_A8 || i->img->fmt == ZL_UI_IMG_A1 ? (i->tint ? i->tint : o->st.text) : i->tint, 255);
		d->clip = save;
		return;
	}
	zl_ui_draw_image(d, (o->a.x0 + o->a.x1 - i->img->w) / 2, (o->a.y0 + o->a.y1 - i->img->h) / 2, i->img,
	                 i->img->fmt == ZL_UI_IMG_A8 || i->img->fmt == ZL_UI_IMG_A1 ? (i->tint ? i->tint : o->st.text) : i->tint, 255);
}
static void img_event(zl_ui_obj *o, zl_ui_event *e);
static const zl_ui_class image_class = { .name = "image", .keep_size = 1, .size = sizeof(image_t), .event = img_event, .draw = img_draw, .content = img_content };
zl_ui_obj *zl_ui_image_create(zl_ui_obj *parent, const zl_ui_image_dsc *img)
{
	zl_ui_obj *o = zl_ui_obj_make(&image_class, zl_ui_or_screen(parent));
	if (o) { ((image_t *)o)->img = img; ((image_t *)o)->zoom = 256; }
	return o;
}
void zl_ui_image_set_angle(zl_ui_obj *o, int32_t a) { ((image_t *)o)->angle = (int16_t)(a % 3600); zl_ui_invalidate(o); }
void zl_ui_image_set_zoom(zl_ui_obj *o, int32_t z) { ((image_t *)o)->zoom = (uint16_t)ZCLAMP(z, 0, 65535); zl_ui_invalidate(o); }

void zl_ui_image_set_pinch(zl_ui_obj *o, bool on) { ((image_t *)o)->zoom0 = on; }
static void img_event(zl_ui_obj *o, zl_ui_event *e)
{
	image_t *i = (image_t *)o;
	if (!i->zoom0 || (e->code != ZL_UI_EV_PINCH && e->code != ZL_UI_EV_ROTATE)) return;
	if (e->code == ZL_UI_EV_PINCH && !e->param) { i->zoom0 = i->zoom ? i->zoom : (uint16_t)ZMIN(zl_ui_aw(&o->a) * 256 / ZMAX(1, i->img->w), zl_ui_ah(&o->a) * 256 / ZMAX(1, i->img->h)); i->angle0 = i->angle; }
	else if (e->code == ZL_UI_EV_PINCH) zl_ui_image_set_zoom(o, ZCLAMP((int32_t)i->zoom0 * e->param / 256, 26, 5120));
	else zl_ui_image_set_angle(o, i->angle0 + e->param);
}
typedef struct { zl_ui_obj o; const zl_ui_image_dsc *img[3]; } imgb_t;
static void imgb_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { const zl_ui_image_dsc *m = ((imgb_t *)o)->img[0]; *w = (zl_coord)(m ? m->w : 0); *h = (zl_coord)(m ? m->h : 0); }
static void imgb_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	imgb_t *b = (imgb_t *)o;
	bool dn = o->flags & ZL_UI_PRESSED;
	const zl_ui_image_dsc *m = dn && b->img[1] ? b->img[1] : (o->flags & ZL_UI_CHECKED) && b->img[2] ? b->img[2] : b->img[0];
	if (m) zl_ui_draw_image(d, (o->a.x0 + o->a.x1 - m->w) / 2, (o->a.y0 + o->a.y1 - m->h) / 2, m, m->fmt == ZL_UI_IMG_A8 || m->fmt == ZL_UI_IMG_A1 ? zl_ui_own_text(o) : 0, dn && !b->img[1] ? 160 : 255);
}
static void imgb_init(zl_ui_obj *o) { o->flags |= ZL_UI_CLICKABLE | ZL_UI_FOCUSABLE | ZL_UI_NO_PRESS_STYLE; }
static const zl_ui_class imgb_class = { .name = "imgbutton", .keep_size = 1, .size = sizeof(imgb_t), .init = imgb_init, .draw = imgb_draw, .content = imgb_content };
zl_ui_obj *zl_ui_imgbutton_create(zl_ui_obj *parent, const zl_ui_image_dsc *img, const zl_ui_image_dsc *pressed, const zl_ui_image_dsc *checked)
{
	zl_ui_obj *o = zl_ui_obj_make(&imgb_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	imgb_t *b = (imgb_t *)o;
	b->img[0] = img; b->img[1] = pressed; b->img[2] = checked;
	if (checked) o->flags |= ZL_UI_CHECKABLE;
	return o;
}

typedef struct { zl_ui_obj o; char *text; int16_t mid; bool inward; } arct_t;
static void arct_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	arct_t *a = (arct_t *)o;
	const zl_ui_font *f = zl_ui_own_font(o);
	int R = ZMIN(zl_ui_aw(&o->a), zl_ui_ah(&o->a)) / 2;
	zl_ui_draw_text_arc(d, (o->a.x0 + o->a.x1) / 2, (o->a.y0 + o->a.y1) / 2, a->inward ? R - (f->line_h - f->base) : R - f->base, a->mid, a->inward, a->text, f, zl_ui_own_text(o), 255);
}
static void arct_content(zl_ui_obj *o, zl_coord *w, zl_coord *h) { (void)o; *w = *h = (zl_coord)(G.theme.touch * 3); }
static void arct_destroy(zl_ui_obj *o) { zl_ui_free(((arct_t *)o)->text); }
static void arct_style(zl_ui_obj *o) { (void)o; }
static const zl_ui_class arct_class = { .name = "arctext", .keep_size = 1, .size = sizeof(arct_t), .style = arct_style, .draw = arct_draw, .content = arct_content, .destroy = arct_destroy };
zl_ui_obj *zl_ui_arctext_create(zl_ui_obj *parent, const char *text, int mid, bool inward)
{
	zl_ui_obj *o = zl_ui_obj_make(&arct_class, zl_ui_or_screen(parent));
	if (o) { arct_t *a = (arct_t *)o; a->text = zl_ui_strdup(text); a->mid = (int16_t)mid; a->inward = inward; }
	return o;
}
void zl_ui_arctext_set_text(zl_ui_obj *o, const char *text) { arct_t *a = (arct_t *)o; char *n = zl_ui_strdup(text); if (n) { zl_ui_free(a->text); a->text = n; zl_ui_invalidate(o); } }
void zl_ui_arctext_set_angle(zl_ui_obj *o, int32_t mid) { ((arct_t *)o)->mid = (int16_t)(mid % 360); zl_ui_invalidate(o); }
static void img_frame(zl_ui_obj *o, int32_t t)
{
	image_t *i = (image_t *)o;
	int k = 0;
	for (; k < i->n - 1; k++) { int ms = i->ms ? i->ms[k] : 100; if (t < ms) break; t -= ms; }
	if (i->img == i->fr + k) return;
	i->img = i->fr + k;
	zl_ui_invalidate(o);
}
void zl_ui_image_set_src(zl_ui_obj *o, const zl_ui_image_dsc *img)
{
	image_t *i = (image_t *)o;
	zl_ui_anim_stop(o, img_frame);
	bool same = i->img && img && i->img->w == img->w && i->img->h == img->h;
	i->img = img;
	zl_ui_invalidate(o);
	if (!same) zl_ui_relayout();
}
void zl_ui_image_set_frames(zl_ui_obj *o, const zl_ui_image_dsc *fr, const uint16_t *ms, int n, bool repeat)
{
	image_t *i = (image_t *)o;
	uint32_t all = 0;
	zl_ui_image_set_src(o, n > 0 ? fr : NULL);
	i->fr = fr; i->ms = ms; i->n = (uint16_t)(n > 0 ? n : 0);
	for (int k = 0; k < n; k++) all += ms ? ms[k] : 100;
	if (n > 1) zl_ui_anim(o, img_frame, 0, (int32_t)all, all, ZL_UI_EASE_LINEAR, repeat);
}
void zl_ui_image_set_tint(zl_ui_obj *o, zl_color c) { ((image_t *)o)->tint = c; zl_ui_invalidate(o); }

zl_ui_obj *zl_ui_icon_create(zl_ui_obj *parent, const char *sym, const zl_ui_font *f)
{
	zl_ui_obj *o = zl_ui_label_create(parent, sym);
	if (o && f) o->st.font = f;
	return o;
}

static void avatar_style(zl_ui_obj *o) { o->st.bg_opa = 255; o->st.radius = ZL_UI_RADIUS_FULL; o->st.text = 0xffffff; o->st.font = G.theme.large; }
static void avatar_init(zl_ui_obj *o) { o->w = o->h = (zl_coord)(G.theme.touch * 5 / 4); }
static const zl_ui_class avatar_class = { .name = "avatar", .keep_size = 1, .size = sizeof(zl_ui_obj), .init = avatar_init, .style = avatar_style };
zl_ui_obj *zl_ui_avatar_create(zl_ui_obj *parent, const char *initials, zl_color c)
{
	zl_ui_obj *o = zl_ui_obj_make(&avatar_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	o->st.bg = c;
	zl_ui_obj *l = zl_ui_label_create(o, initials);
	zl_ui_set_at(l, ZL_UI_AT_CENTER, 0, 0);
	return o;
}

/* ================================================================== line */

typedef struct { zl_ui_obj o; zl_coord *xy; int n, width; uint8_t dash, gap; } line_t;
static void line_content(zl_ui_obj *o, zl_coord *w, zl_coord *h)
{
	line_t *l = (line_t *)o;
	int mw = 0, mh = 0;
	for (int i = 0; i < l->n; i++) { mw = ZMAX(mw, l->xy[2 * i]); mh = ZMAX(mh, l->xy[2 * i + 1]); }
	*w = (zl_coord)(mw + l->width); *h = (zl_coord)(mh + l->width);
}
static void line_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	line_t *l = (line_t *)o;
	int ox = o->a.x0 + l->width / 2, oy = o->a.y0 + l->width / 2;
	if (l->dash) {                                     /* the pattern goes on around the corners */
		float at = 0, per = (float)(l->dash + l->gap);
		for (int i = 1; i < l->n; i++) {
			float x0 = (float)(ox + l->xy[2 * i - 2]), y0 = (float)(oy + l->xy[2 * i - 1]), dx = (float)(l->xy[2 * i] - l->xy[2 * i - 2]), dy = (float)(l->xy[2 * i + 1] - l->xy[2 * i - 1]), len = sqrtf(dx * dx + dy * dy);
			if (len < 1) continue;
			for (float s = -at; s < len; s += per) {
				float a = ZMAX(s, 0), b = ZMIN(s + l->dash, len);
				if (b > a) zl_ui_draw_line(d, (int)lroundf(x0 + dx * a / len), (int)lroundf(y0 + dy * a / len), (int)lroundf(x0 + dx * b / len), (int)lroundf(y0 + dy * b / len), l->width, o->st.accent, 255);
			}
			at = fmodf(at + len, per);
		}
		return;
	}
	for (int i = 1; i < l->n; i++)
		zl_ui_draw_line(d, ox + l->xy[2 * i - 2], oy + l->xy[2 * i - 1], ox + l->xy[2 * i], oy + l->xy[2 * i + 1], l->width, o->st.accent, 255);
}
void zl_ui_line_set_dash(zl_ui_obj *o, uint8_t dash, uint8_t gap) { line_t *l = (line_t *)o; l->dash = dash; l->gap = gap; zl_ui_invalidate(o); }
static void line_destroy(zl_ui_obj *o) { zl_ui_free(((line_t *)o)->xy); }
static const zl_ui_class line_class = { .name = "line", .size = sizeof(line_t), .draw = line_draw, .content = line_content, .destroy = line_destroy };
zl_ui_obj *zl_ui_line_create(zl_ui_obj *parent, const zl_coord *xy, int n, int width)
{
	zl_ui_obj *o = zl_ui_obj_make(&line_class, zl_ui_or_screen(parent));
	if (!o) return NULL;
	line_t *l = (line_t *)o;
	l->xy = zl_ui_alloc(sizeof(zl_coord) * 2 * (size_t)n);
	if (l->xy) { memcpy(l->xy, xy, sizeof(zl_coord) * 2 * (size_t)n); l->n = n; }
	l->width = width;
	return o;
}
