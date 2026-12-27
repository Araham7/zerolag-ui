/* screens.h: the demo screens, shared by the PC gallery and the AVR build. */
#include "zl_lite.h"
#ifndef PSTR
#define PSTR(s) (s)
#endif

static const uint8_t icon_wifi[] ZLL_PROGMEM = { 0x04, 0x02, 0x09, 0x05, 0x15, 0x05, 0x09, 0x02, 0x04 };   /* 9x8 */
static const uint8_t icon_temp[] ZLL_PROGMEM = { 0x00, 0x3E, 0x41, 0x5D, 0x41, 0x3E, 0x00 };

static zll_screen scr_menu, scr_ctl, scr_dash, scr_gauge;
static zll_obj m_title, m_bat, m_sig, m_list;
static zll_obj c_title, c_chk, c_tog, c_r1, c_r2, c_sl, c_btn;
static zll_obj d_title, d_icon, d_temp, d_hum, d_spark, d_bar, d_spin;
static zll_obj g_gauge, g_big, g_unit, g_prog, g_frame;
static uint8_t spark_v[60];
static int8_t clicks;

static void on_btn(zll_obj *o, uint8_t ev) { (void)o; if (ev == ZLL_EV_CLICK) clicks++; }

static void make_screens(void)
{
	zll_label(&m_title, 0, 0, PSTR(" SETTINGS"), ZLL_PGM | ZLL_INVERT);
	zll_battery(&m_bat, 108, 1, 70);
	zll_signal(&m_sig, 94, 0, 3);
	zll_list(&m_list, 0, 12, 128, 50, PSTR("Wi-Fi\nDisplay\nSound\nSensors\nAbout\nRestart"), ZLL_PGM, NULL);
	zll_add(&scr_menu, &m_title); zll_add(&scr_menu, &m_sig); zll_add(&scr_menu, &m_bat); zll_add(&scr_menu, &m_list);

	zll_label(&c_title, 0, 0, PSTR("Controls"), ZLL_PGM);
	zll_check(&c_chk, 0, 10, PSTR("Auto"), ZLL_PGM, true, NULL);
	zll_toggle(&c_tog, 64, 10, PSTR("Fan"), ZLL_PGM, true, NULL);
	zll_radio(&c_r1, 0, 21, PSTR("Low"), ZLL_PGM, false, NULL);
	zll_radio(&c_r2, 40, 21, PSTR("High"), ZLL_PGM, true, NULL);
	zll_slider(&c_sl, 0, 34, 128, 0, 100, 60, NULL);
	zll_button(&c_btn, 34, 50, 60, PSTR("Save"), ZLL_PGM, on_btn);
	zll_add(&scr_ctl, &c_title); zll_add(&scr_ctl, &c_chk); zll_add(&scr_ctl, &c_tog); zll_add(&scr_ctl, &c_r1);
	zll_add(&scr_ctl, &c_r2); zll_add(&scr_ctl, &c_sl); zll_add(&scr_ctl, &c_btn);

	zll_icon(&d_icon, 0, 0, icon_temp, 7, 8);
	zll_label(&d_title, 10, 0, PSTR("Greenhouse"), ZLL_PGM);
	zll_spinner(&d_spin, 120, 0);
	zll_number(&d_temp, 0, 11, 128, PSTR("Temp"), ZLL_PGM, 235, 1, "\x86" "C");
	zll_number(&d_hum, 0, 21, 128, PSTR("Humidity"), ZLL_PGM, 61, 0, "%");
	for (int i = 0; i < 60; i++) spark_v[i] = (uint8_t)(8 + ((i * 7) % 13) - (i % 5));
	zll_spark(&d_spark, 0, 32, 60, 20, spark_v);
	zll_bar(&d_bar, 66, 40, 62, 9, 0, 100, 61);
	zll_add(&scr_dash, &d_icon); zll_add(&scr_dash, &d_title); zll_add(&scr_dash, &d_spin); zll_add(&scr_dash, &d_temp);
	zll_add(&scr_dash, &d_hum); zll_add(&scr_dash, &d_spark); zll_add(&scr_dash, &d_bar);

	zll_gauge(&g_gauge, 0, 2, 60, 0, 120, 72);
	zll_bignum(&g_big, 68, 6, 3, 72, 0);
	zll_label(&g_unit, 110, 20, PSTR("kmh"), ZLL_PGM);
	zll_frame(&g_frame, 66, 0, 62, 34, NULL, 0);
	zll_progress_text(&g_prog, 0, 50, 128, 63);
	zll_add(&scr_gauge, &g_gauge); zll_add(&scr_gauge, &g_frame); zll_add(&scr_gauge, &g_big); zll_add(&scr_gauge, &g_unit); zll_add(&scr_gauge, &g_prog);
}
