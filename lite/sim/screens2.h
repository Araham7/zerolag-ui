/* screens2.h: more demo screens for the PC gallery: every widget of zerolag-ui-lite 0.2. */
#include "zl_lite.h"
#ifndef PSTR
#define PSTR(s) (s)
#endif

static zll_screen s_nav, s_time, s_cal, s_dials, s_charts, s_table, s_text, s_pop, s_sym, s_meter;
static zll_obj n_tabs, n_spin, n_roll, n_dots, n_lbl;
static zll_obj t_bar, t_ac, t_clk, t_led1, t_led2, t_mq;
static zll_obj k_cal;
static zll_obj d_knob, d_comp, d_th;
static zll_obj ch_line, ch_bars, ch_l1, ch_l2;
static zll_obj tb_tab, tb_sb, tb_step;
static zll_obj tx_lbl, tx_in, tx_pad;
static zll_obj p_title, p_lst, p_box, p_toast, p_alert;
static zll_obj sy[ZLL_SYM_COUNT], sy_lbl;
static zll_obj m_seg, m_lvl, m_lvl2, m_l1, m_bar;
static uint8_t chart_v[24], bars_v[12];
static char tx_buf[13] = "Hi";
static int16_t last_box = -1, keys_pressed;
static char last_key;

static void on_box(zll_obj *o, uint8_t ev) { last_box = ev == ZLL_EV_CLICK ? o->val : -2; }
static void on_key(zll_obj *o, uint8_t ev) { if (ev == ZLL_EV_CLICK) { last_key = zll_keypad_key(o); keys_pressed++; } }

static void make_screens2(void)
{
	zll_tabs(&n_tabs, 0, PSTR("Home\nStats\nSetup"), ZLL_PGM, NULL);
	zll_spinbox(&n_spin, 0, 13, 128, PSTR("Volume"), ZLL_PGM, 0, 30, 12, 1, NULL);
	zll_label(&n_lbl, 0, 34, PSTR("Mode"), ZLL_PGM);
	zll_roller(&n_roll, 40, 24, 88, PSTR("Eco\nNormal\nTurbo\nNight"), ZLL_PGM, 1, NULL);
	zll_dots(&n_dots, 0, 59, 128, 4, 1);
	zll_add(&s_nav, &n_tabs); zll_add(&s_nav, &n_spin); zll_add(&s_nav, &n_lbl); zll_add(&s_nav, &n_roll); zll_add(&s_nav, &n_dots);

	zll_statusbar(&t_bar, PSTR("Clock"), ZLL_PGM, 80, 3);
	zll_clock_set(&t_bar, 10, 9, 0);
	zll_aclock(&t_ac, 0, 12, 50);
	zll_clock(&t_clk, 56, 16, 2, false);
	zll_clock_set(&t_clk, 10, 9, 41);
	zll_clock_set(&t_ac, 10, 9, 41);
	zll_led(&t_led1, 56, 36, PSTR("Alarm"), ZLL_PGM, 1);
	zll_led(&t_led2, 100, 36, PSTR("Run"), ZLL_PGM, 2);
	zll_marquee(&t_mq, 56, 52, 72, PSTR("Next: meeting at 11:30 with the team"), ZLL_PGM);
	zll_add(&s_time, &t_bar); zll_add(&s_time, &t_ac); zll_add(&s_time, &t_clk); zll_add(&s_time, &t_led1);
	zll_add(&s_time, &t_led2); zll_add(&s_time, &t_mq);

	zll_calendar(&k_cal, 1, 0, 2026, 12, 27, NULL);
	zll_add(&s_cal, &k_cal);

	zll_knob(&d_knob, 0, 4, 44, 0, 100, 65, NULL);
	zll_compass(&d_comp, 46, 2, 46, 30);
	zll_thermo(&d_th, 96, 2, 60, -10, 50, 24);
	zll_add(&s_dials, &d_knob); zll_add(&s_dials, &d_comp); zll_add(&s_dials, &d_th);

	for (int i = 0; i < 24; i++) chart_v[i] = (uint8_t)(50 + ((i * 23) % 40) - 20 + i);
	for (int i = 0; i < 12; i++) bars_v[i] = (uint8_t)(20 + (i * 37) % 75);
	zll_label(&ch_l1, 0, 0, PSTR("Power (W)"), ZLL_PGM);
	zll_chart(&ch_line, 0, 9, 74, 55, chart_v, 24);
	zll_label(&ch_l2, 78, 0, PSTR("Rain"), ZLL_PGM);
	zll_barchart(&ch_bars, 78, 12, 50, 52, bars_v, 12);
	zll_add(&s_charts, &ch_l1); zll_add(&s_charts, &ch_line); zll_add(&s_charts, &ch_l2); zll_add(&s_charts, &ch_bars);

	zll_table(&tb_tab, 0, 0, 120, PSTR("Room|Temp|Hum\nHall|24.1|61\nKitchen|26.3|55\nBed|22.8|58\nOut|12.0|80"), ZLL_PGM | ZLL_INVERT);
	zll_scrollbar(&tb_sb, 124, 0, 46, 9, 5, 0);
	zll_stepper(&tb_step, 0, 52, 128, 4, 2);
	zll_add(&s_table, &tb_tab); zll_add(&s_table, &tb_sb); zll_add(&s_table, &tb_step);

	zll_label(&tx_lbl, 0, 0, PSTR("Wi-Fi name"), ZLL_PGM);
	zll_textinput(&tx_in, 0, 9, 128, tx_buf, 12, NULL);
	zll_keypad(&tx_pad, 0, 22, 128, 42, PSTR("123A\n456B\n789C\n*0#D"), ZLL_PGM, on_key);
	zll_add(&s_text, &tx_lbl); zll_add(&s_text, &tx_in); zll_add(&s_text, &tx_pad);

	zll_label(&p_title, 0, 0, PSTR(" FILES"), ZLL_PGM | ZLL_INVERT);
	zll_list(&p_lst, 0, 11, 128, 40, PSTR("log-01.csv\nlog-02.csv\nsetup.ini\nnotes.txt"), ZLL_PGM, NULL);
	zll_msgbox(&p_box, PSTR("Delete log-02.csv?\nNo undo after this."), PSTR("No\nYes"), ZLL_PGM, on_box);
	zll_add(&s_pop, &p_title); zll_add(&s_pop, &p_lst);

	for (int i = 0; i < ZLL_SYM_COUNT; i++) { zll_symbol(&sy[i], (uint8_t)(4 + (i % 10) * 12), (uint8_t)(4 + (i / 10) * 12), (uint8_t)i); zll_add(&s_sym, &sy[i]); }
	zll_label(&sy_lbl, 0, 30, PSTR("20 symbols, 8x8"), ZLL_PGM | ZLL_CENTER);
	zll_alert(&p_alert, 44, PSTR("WATER LEAK"), ZLL_PGM);
	zll_add(&s_sym, &sy_lbl); zll_add(&s_sym, &p_alert);

	zll_seg7(&m_seg, 0, 0, 30, 4, 1234, 1);
	zll_label(&m_l1, 92, 22, PSTR("kWh"), ZLL_PGM);
	zll_level(&m_lvl, 0, 38, 128, 8, 70);
	zll_level(&m_lvl2, 0, 48, 128, 4, 45);
	zll_bar(&m_bar, 118, 0, 10, 30, 0, 100, 60);
	zll_add(&s_meter, &m_seg); zll_add(&s_meter, &m_l1); zll_add(&s_meter, &m_lvl); zll_add(&s_meter, &m_lvl2); zll_add(&s_meter, &m_bar);
}
