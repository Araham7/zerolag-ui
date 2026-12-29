/* zl_ui_world.c: add every script font that comes with zerolag-ui (one call, for apps that
 * want all languages; it links all of them, about 2 MB of flash) and the Thai word list. */
#include "zl_ui_int.h"

void zl_ui_font_add_world(void)
{
	static const zl_ui_font *const all[] = {
		&zl_ui_font_deva_14, &zl_ui_font_deva_16, &zl_ui_font_deva_20, &zl_ui_font_deva_28,
		&zl_ui_font_beng_14, &zl_ui_font_beng_16, &zl_ui_font_beng_20, &zl_ui_font_beng_28,
		&zl_ui_font_arab_14, &zl_ui_font_arab_16, &zl_ui_font_arab_20, &zl_ui_font_arab_28,
		&zl_ui_font_latn_14, &zl_ui_font_latn_16, &zl_ui_font_latn_20,
		&zl_ui_font_guru_16, &zl_ui_font_gujr_16, &zl_ui_font_orya_16, &zl_ui_font_taml_16, &zl_ui_font_telu_16,
		&zl_ui_font_knda_16, &zl_ui_font_mlym_16, &zl_ui_font_hebr_16, &zl_ui_font_thai_16, &zl_ui_font_thai_20, &zl_ui_font_thai_28, &zl_ui_font_ethi_16,
		&zl_ui_font_sinh_16, &zl_ui_font_mymr_16, &zl_ui_font_khmr_16, &zl_ui_font_lao_16, &zl_ui_font_tibt_16,
	};
	for (unsigned i = 0; i < sizeof all / sizeof all[0]; i++) zl_ui_font_add(all[i]);
	zl_ui_use_thai_words();
}
