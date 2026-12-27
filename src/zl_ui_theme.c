/* zl_ui_theme.c: light and dark themes that size themselves to the screen. */
#include "zl_ui_int.h"

static int abs_diff(int a, int b) { return a > b ? a - b : b - a; }

/* Fonts that were left out in zl_ui_conf.h fall back to the nearest one. */
static const zl_ui_font *pick(int px)
{
	const zl_ui_font *list[] = {
#if ZL_UI_FONT_12
		&zl_ui_font_12,
#endif
#if ZL_UI_FONT_14
		&zl_ui_font_14,
#endif
#if ZL_UI_FONT_16
		&zl_ui_font_16,
#endif
#if ZL_UI_FONT_20
		&zl_ui_font_20,
#endif
#if ZL_UI_FONT_28
		&zl_ui_font_28,
#endif
#if ZL_UI_FONT_40
		&zl_ui_font_40,
#endif
	};
	static const int sz[] = {
#if ZL_UI_FONT_12
		12,
#endif
#if ZL_UI_FONT_14
		14,
#endif
#if ZL_UI_FONT_16
		16,
#endif
#if ZL_UI_FONT_20
		20,
#endif
#if ZL_UI_FONT_28
		28,
#endif
#if ZL_UI_FONT_40
		40,
#endif
	};
	int n = (int)(sizeof sz / sizeof sz[0]), best = 0;
	for (int i = 0; i < n; i++)
		if (abs_diff(sz[i], px) < abs_diff(sz[best], px)) best = i;
	return list[best];
}

void zl_ui_theme_auto(zl_ui_theme *t, zl_coord sw, zl_coord sh, bool dark)
{
	int m = ZMIN(sw, sh);
	/* 3 size classes: small MCU screens (<= 240), medium (<= 480), big (phones, tablets) */
	int k = m <= 240 ? 0 : m <= 480 ? 1 : 2;
	static const uint8_t pad[] = { 6, 12, 16 }, gap[] = { 6, 10, 14 }, rad[] = { 6, 10, 14 };
	static const int fs[3][5] = { { 12, 14, 16, 20, 28 }, { 14, 16, 20, 28, 40 }, { 16, 20, 28, 28, 40 } };
	t->pad = pad[k]; t->gap = gap[k]; t->radius = rad[k];
	t->border_w = k ? 2 : 1;
	t->shadow_size = (uint8_t)(k ? 12 : 6);
	t->touch = (zl_coord)(k == 0 ? 28 : k == 1 ? 40 : 48);
	t->small = pick(fs[k][0]); t->normal = pick(fs[k][1]); t->large = pick(fs[k][2]);
	t->title = pick(fs[k][3]); t->huge = pick(fs[k][4]);
	t->dark = dark;
	if (!dark) {
		t->bg = 0xf2f4f8; t->surface = 0xffffff; t->surface2 = 0xe6eaf0;
		t->primary = 0x2f6fe4; t->on_primary = 0xffffff; t->text = 0x1b2230; t->muted = 0x6b7588;
		t->border = 0xd3d9e2; t->success = 0x22a35a; t->warning = 0xe8a317; t->danger = 0xdd3b3b;
		t->shadow = 0x1b2a44;
	} else {
		t->bg = 0x10141c; t->surface = 0x1b2130; t->surface2 = 0x283043;
		t->primary = 0x5b93ff; t->on_primary = 0x0b1220; t->text = 0xe8ecf3; t->muted = 0x8f9ab0;
		t->border = 0x333c50; t->success = 0x3ccb7f; t->warning = 0xf5bf42; t->danger = 0xff6363;
		t->shadow = 0x000000;
	}
}
