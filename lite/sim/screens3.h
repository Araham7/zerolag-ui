/* screens3.h: the icon screens for the PC gallery (zerolag-ui-lite 0.3). */
#include "icon_tables.h"
#include <string.h>

static zll_screen s_i8, s_i16, s_big, s_home;
static zll_obj i8o[N_I8], i16o[21], big[3], hm_icon[4], hm_lbl[4], hm_title, hm_sel;

static void icons16_page(int page)
{
	for (int k = 0; k < 21; k++) {
		int idx = page * 21 + k;
		zll_set_hidden(&i16o[k], idx >= N_I16);
		if (idx < N_I16) { i16o[k].data = all_i16[idx]; zll_invalidate(&i16o[k]); }
	}
}

static void make_screens3(void)
{
	for (int i = 0; i < N_I8; i++) { zll_icon(&i8o[i], (uint8_t)(2 + (i % 12) * 10 + 1), (uint8_t)(1 + (i / 12) * 10 + 1), all_i8[i], 8, 8); zll_add(&s_i8, &i8o[i]); }
	for (int k = 0; k < 21; k++) { zll_icon(&i16o[k], (uint8_t)(3 + (k % 7) * 18), (uint8_t)(3 + (k / 7) * 21), all_i16[k], 16, 16); zll_add(&s_i16, &i16o[k]); }
	zll_icon_big(&big[0], 0, 16, ZLL_ICON16(smile), 2);
	zll_icon_big(&big[1], 34, 16, ZLL_ICON16(rocket), 2);
	zll_icon_big(&big[2], 72, 8, ZLL_ICON16(heart), 3);
	for (int i = 0; i < 3; i++) zll_add(&s_big, &big[i]);

	static const char *const names[4] = { "Light", "Fan", "Lock", "Music" };
	const uint8_t *ic[4] = { zll_i16_bulb_on, zll_i16_fan, zll_i16_lock, zll_i16_music };
	zll_label(&hm_title, 0, 0, PSTR(" MY ROOM"), ZLL_PGM | ZLL_INVERT);
	zll_add(&s_home, &hm_title);
	for (int i = 0; i < 4; i++) {
		zll_icon(&hm_icon[i], (uint8_t)(8 + i * 30), 20, ic[i], 16, 16);
		zll_label(&hm_lbl[i], (uint8_t)(16 + i * 30 - (int)strlen(names[i]) * 3), 42, names[i], 0);
		zll_add(&s_home, &hm_icon[i]); zll_add(&s_home, &hm_lbl[i]);
	}
	zll_frame(&hm_sel, 34, 15, 28, 38, NULL, 0);
	zll_add(&s_home, &hm_sel);
}
