/* Copyright (c) 2026 Araham Abeddin. Part of zerolag-ui. */
/* google_fonts: fonts from Google Fonts in zerolag-ui, saved as PNG. The fonts in demos/fonts/
 * were made by tools/google-font.py (demos/fonts/make.sh) and hold only the text of this file. */
#include "zl_ui_sim.h"
#include "fonts/font_poppins.h"
#include "fonts/font_poppins_600.h"
#include "fonts/font_pacifico.h"
#include "fonts/font_bebasneue.h"
#include "fonts/font_jetbrainsmono.h"
#include "fonts/font_rozhaone.h"
#include "fonts/font_tirobangla.h"
#include "fonts/font_gulzar.h"
#include "fonts/font_ramabhadra.h"
#include "fonts/font_tirokannada.h"
#include <stdio.h>

static uint8_t pool[256 * 1024];

static zl_ui_obj *page(const char *title)
{
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj_clean(s);
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 16, 10);
	zl_ui_set_font(zl_ui_label_create(s, title), &zl_ui_font_poppins_600_28);
	return s;
}
static void sample(zl_ui_obj *s, const char *name, const char *text, const zl_ui_font *f)
{
	zl_ui_obj *c = zl_ui_card_create(s);
	zl_ui_set_size(c, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_set_layout(c, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_text_color(zl_ui_label_create(c, name), zl_ui_theme_get()->muted);
	zl_ui_obj *l = zl_ui_label_create(c, text);
	zl_ui_set_font(l, f);
	zl_ui_set_pad(l, 3, 0);            /* room for the strokes that reach over the edge (Urdu, script fonts) */
}

/* Every widget in Poppins: the theme's fonts are changed once. Hindi comes from Poppins too. */
static void widgets(void)
{
	zl_ui_obj *s = page("Poppins everywhere");
	zl_ui_label_create(s, "The theme's fonts are Poppins, so every widget uses it.");
	zl_ui_label_create(s, "नमस्ते! हिन्दी भी Poppins में: क्षत्रिय, ज्ञान, राष्ट्र");
	zl_ui_obj *r = zl_ui_obj_create(s);
	zl_ui_set_size(r, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_set_layout(r, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_START, ZL_UI_PLACE_CENTER, true);
	zl_ui_button_create(r, "Save");
	zl_ui_button_set_kind(zl_ui_button_create(r, "Cancel"), ZL_UI_BTN_OUTLINE);
	zl_ui_set_checked(zl_ui_checkbox_create(r, "Remember me"), true);
	zl_ui_obj *l = zl_ui_list_create(s);
	zl_ui_set_size(l, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_list_add(l, ZL_UI_SYM_HOME, "Home", "Living room");
	zl_ui_list_add(l, ZL_UI_SYM_SETTINGS, "Settings", "भाषा: हिन्दी");
	zl_ui_list_add(l, ZL_UI_SYM_BOLT, "Energy", "₹ 1,250");
	zl_ui_dropdown_create(s, "Regular\nSemi bold", 0);
	zl_ui_slider_create(s, 0, 100, 60);
}

static void latin(void)
{
	zl_ui_obj *s = page("Any Google Font");
	sample(s, "Poppins", "The quick brown fox, 0123456789", &zl_ui_font_poppins_20);
	sample(s, "Poppins 600", "The quick brown fox", &zl_ui_font_poppins_600_28);
	sample(s, "Pacifico", "Good morning, Araham", &zl_ui_font_pacifico_36);
	sample(s, "Bebas Neue", "SPEED 120 KM/H", &zl_ui_font_bebasneue_48);
	sample(s, "JetBrains Mono", "for (i = 0; i < 10; i++)", &zl_ui_font_jetbrainsmono_20);
}

static void scripts(void)
{
	zl_ui_obj *s = page("Hindi, Bangla, Urdu ...");
	sample(s, "Rozha One", "राष्ट्र की श्रेष्ठ क्षमता", &zl_ui_font_rozhaone_deva_32);
	sample(s, "Tiro Bangla", "আমার সোনার বাংলা, বিশ্ববিদ্যালয়", &zl_ui_font_tirobangla_beng_28);
	sample(s, "Gulzar", "پاکستان زندہ باد، شکریہ", &zl_ui_font_gulzar_arab_28);
	sample(s, "Ramabhadra", "నమస్కారం, ధన్యవాదాలు", &zl_ui_font_ramabhadra_telu_28);
	sample(s, "Tiro Kannada", "ನಮಸ್ಕಾರ, ಕನ್ನಡ", &zl_ui_font_tirokannada_knda_28);
}

int main(int argc, char **argv)
{
	const char *out = argc > 1 ? argv[1] : "screenshots";
	zl_ui_sim sim;
	if (zl_ui_sim_open(&sim, 480, 800, ZL_UI_FMT_XRGB8888, 40, pool, sizeof pool)) return 1;
	zl_ui_font_add(&zl_ui_font_poppins_deva_16);
	zl_ui_font_add(&zl_ui_font_poppins_deva_20);
	zl_ui_theme t = *zl_ui_theme_get();
	t.small = &zl_ui_font_poppins_14;
	t.normal = &zl_ui_font_poppins_16;
	t.large = &zl_ui_font_poppins_20;
	t.title = t.huge = &zl_ui_font_poppins_600_28;
	zl_ui_set_theme(&t);
	static void (*const pg[])(void) = { latin, scripts, widgets };
	static const char *nm[] = { "1-latin", "2-scripts", "3-widgets" };
	for (int i = 0; i < 3; i++) {
		char p[256];
		pg[i]();
		zl_ui_sim_wait(400);
		snprintf(p, sizeof p, "%s/google-fonts-%s.png", out, nm[i]);
		zl_ui_sim_png(&sim, p);
	}
	zl_ui_sim_close(&sim);
	return 0;
}
