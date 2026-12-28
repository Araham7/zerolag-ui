/* looks.c: widgets with a look of their own: gradients, shadows, outlines, border sides,
 * states, and label extras, saved as PNG. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#include "shots.h"

static zl_ui_obj *btn(zl_ui_obj *p, const char *t, int h) { zl_ui_obj *b = zl_ui_button_create(p, t); zl_ui_set_size(b, 0, (zl_coord)h); zl_ui_set_grow(b, 1); return b; }
static zl_ui_gradient grad(uint8_t kind, int angle, zl_color a, zl_color b, zl_color c)
{
	return (zl_ui_gradient){ kind, 3, (int16_t)angle, { a, b, c }, { 0, 128, 255 } };
}
static zl_ui_obj *row(zl_ui_obj *p, int gap)
{
	zl_ui_obj *r = zl_ui_obj_create(p);
	zl_ui_set_size(r, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_set_layout(r, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_START, ZL_UI_PLACE_CENTER, false);
	zl_ui_set_pad(r, (uint8_t)(gap / 2), (uint8_t)gap);
	return r;
}

static void looks(bool big)
{
	const zl_ui_theme *t = zl_ui_theme_get();
	int h = big ? 72 : 34, g = big ? 24 : 12;
	zl_ui_obj *s = shots_page(false);
	zl_ui_appbar_create(s, NULL, "Looks");
	zl_ui_obj *c = shots_box(s, ZL_UI_LAYOUT_COLUMN, true, true), *r = row(c, g), *b;
	zl_ui_gradient q = grad(ZL_UI_GRAD_LINEAR, 0, 0xff5f6d, 0xff9a5a, 0xffc371);
	b = btn(r, "Linear", h); zl_ui_look_gradient(b, 0, &q); zl_ui_look_text(b, 0, 0x401010);
	q = grad(ZL_UI_GRAD_LINEAR, 45, 0x4facfe, 0x7b6cf6, 0xc471f5); b = btn(r, "45 deg", h); zl_ui_look_gradient(b, 0, &q); zl_ui_look_text(b, 0, 0xffffff);
	r = row(c, g);
	q = grad(ZL_UI_GRAD_RADIAL, 0, 0xfff3a0, 0xf7971e, 0xc2410c); b = btn(r, "Radial", h); zl_ui_look_gradient(b, 0, &q); zl_ui_look_text(b, 0, 0x401010);
	q = (zl_ui_gradient){ ZL_UI_GRAD_CONIC, 4, 0, { 0x22c55e, 0xfacc15, 0xef4444, 0x22c55e }, { 0, 85, 170, 255 } }; b = btn(r, "Conic", h); zl_ui_look_gradient(b, 0, &q); zl_ui_look_text(b, 0, 0x101010);
	r = row(c, g);
	b = btn(r, "Glow", h); zl_ui_look_fill(b, 0, 0x06b6d4); zl_ui_look_text(b, 0, 0x04222a); zl_ui_look_shadow(b, 0, 0x06b6d4, 200, big ? 20 : 10, 0, 0);
	b = btn(r, "Hard shadow", h); zl_ui_look_fill(b, 0, 0xfacc15); zl_ui_look_text(b, 0, 0x101010); zl_ui_look_shadow(b, 0, t->dark ? 0xffffff : 0x000000, 255, 1, 5, 5); zl_ui_look_radius(b, 0, 0);
	r = row(c, g);
	b = btn(r, "Outline", h); zl_ui_look_outline(b, 0, t->primary, big ? 3 : 2, big ? 4 : 2);
	b = btn(r, "Sides", h); zl_ui_look_fill(b, 0, t->surface); zl_ui_look_text(b, 0, t->text); zl_ui_look_radius(b, 0, 0); zl_ui_look_border(b, 0, t->success, 5, ZL_UI_SIDE_LEFT | ZL_UI_SIDE_BOTTOM);
	zl_ui_obj *l = zl_ui_label_create(c, "Speed [#ff8800]1450[/] rpm, [#22a35a]normal[/]"); zl_ui_label_set_markup(l, true);
	l = zl_ui_label_create(c, "W I D E  letters"); zl_ui_label_set_spacing(l, big ? 4 : 2, 0);
	r = row(c, g);
	l = zl_ui_label_create(r, "Underline"); zl_ui_label_set_decor(l, ZL_UI_UNDERLINE);
	l = zl_ui_label_create(r, "Old price"); zl_ui_label_set_decor(l, ZL_UI_STRIKE); zl_ui_set_text_color(l, t->danger);
}

int main(int argc, char **argv) { return shots_sizes(argc > 1 ? argv[1] : "screenshots", "20-looks", looks); }
