/* lite-gallery: the demo screens on a simulated 128x64 OLED, saved as PNG, plus checks. */
#include "zll_sim.h"
#include "screens.h"
#include "screens2.h"
#include "screens3.h"
#include "screens4.h"
#include "screens5.h"
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c, m) do { if (!(c)) { fails++; printf("FAIL: %s\n", m); } } while (0)

int main(int argc, char **argv)
{
	const char *out = argc > 1 ? argv[1] : ".";
	char p[256];
	zll_sim s;
	zll_sim_open(&s, 128, 64);
	make_screens();
	zll_show(&scr_menu);
	zll_key(ZLL_KEY_DOWN); zll_key(ZLL_KEY_DOWN);
	snprintf(p, sizeof p, "%s/lite-1-menu.png", out); zll_sim_png(&s, p, 4);
	CHECK(m_list.val == 2, "list moved down 2");
	for (int i = 0; i < 5; i++) zll_key(ZLL_KEY_DOWN);
	CHECK(m_list.val == 5 && m_list.min == 1, "list scrolled to the last item");

	zll_show(&scr_ctl);
	unsigned before = zll_pages_sent();
	zll_key(ZLL_KEY_DOWN); zll_key(ZLL_KEY_DOWN); zll_key(ZLL_KEY_DOWN); zll_key(ZLL_KEY_DOWN);   /* focus to slider */
	zll_key(ZLL_KEY_RIGHT);
	CHECK(c_sl.val == 65, "slider +5");
	zll_key(ZLL_KEY_DOWN); zll_key(ZLL_KEY_OK);
	CHECK(clicks == 1, "button clicked");
	zll_key(ZLL_KEY_UP);
	snprintf(p, sizeof p, "%s/lite-2-controls.png", out); zll_sim_png(&s, p, 4);
	printf("controls: %u page writes for 7 keys (full screen = 8)\n", zll_pages_sent() - before);

	zll_show(&scr_dash);
	for (int t = 0; t < 400; t += 50) zll_tick((uint32_t)t);
	before = zll_pages_sent();
	zll_set_value(&d_temp, 241);
	zll_render();
	CHECK(zll_pages_sent() - before <= 2, "changing one number sends only the pages it covers");
	snprintf(p, sizeof p, "%s/lite-3-dashboard.png", out); zll_sim_png(&s, p, 4);

	zll_show(&scr_gauge);
	snprintf(p, sizeof p, "%s/lite-4-gauge.png", out); zll_sim_png(&s, p, 4);
	make_screens2();
	uint32_t now = 1000;
#define SHOT(n) do { snprintf(p, sizeof p, "%s/lite-%s.png", out, n); zll_sim_png(&s, p, 4); } while (0)
	/* navigation: tabs, spin box, roller */
	zll_show(&s_nav);
	CHECK(zll_focused() == &n_tabs, "tabs take the first focus");
	zll_key(ZLL_KEY_RIGHT); CHECK(n_tabs.val == 1, "tabs: RIGHT goes to the next tab");
	zll_key(ZLL_KEY_DOWN); CHECK(zll_focused() == &n_spin, "DOWN moves to the spin box");
	zll_key(ZLL_KEY_RIGHT); CHECK(zll_focused() == &n_roll && n_spin.val == 12, "not editing: arrows move the focus");
	zll_key(ZLL_KEY_UP); zll_key(ZLL_KEY_OK); CHECK(zll_editing(&n_spin), "OK starts editing");
	zll_key(ZLL_KEY_RIGHT); zll_key(ZLL_KEY_RIGHT); zll_key(ZLL_KEY_UP); CHECK(n_spin.val == 15, "spin box +3");
	zll_key(ZLL_KEY_OK); CHECK(!zll_editing(&n_spin), "OK ends editing");
	zll_key(ZLL_KEY_DOWN); zll_key(ZLL_KEY_OK); zll_key(ZLL_KEY_UP); zll_key(ZLL_KEY_UP);
	CHECK(n_roll.val == 3, "roller wraps from 1 back to 3");
	SHOT("05-navigation");
	zll_key(ZLL_KEY_OK);

	zll_show(&s_time);
	for (int i = 0; i < 12; i++) zll_tick(now += 100);
	CHECK(t_mq.val > 0, "marquee moved");
	SHOT("06-time");

	zll_show(&s_cal);
	zll_key(ZLL_KEY_OK); for (int i = 0; i < 5; i++) zll_key(ZLL_KEY_RIGHT);
	int16_t y; uint8_t mo, d; zll_calendar_get(&k_cal, &y, &mo, &d);
	CHECK(y == 2027 && mo == 1 && d == 1, "calendar: 5 days after Dec 27 is Jan 1 2027");
	zll_key(ZLL_KEY_UP); zll_key(ZLL_KEY_UP); zll_key(ZLL_KEY_UP); zll_key(ZLL_KEY_DOWN); zll_key(ZLL_KEY_DOWN);
	zll_calendar_get(&k_cal, &y, &mo, &d);
	CHECK(y == 2026 && mo == 12 && d == 25, "calendar: back one week to Dec 25");
	zll_key(ZLL_KEY_OK);
	SHOT("07-calendar");

	zll_show(&s_dials);
	zll_key(ZLL_KEY_RIGHT); CHECK(d_knob.val == 70, "knob +5");
	SHOT("08-dials");

	zll_show(&s_charts);
	zll_chart_push(&ch_line, 90); zll_chart_push(&ch_bars, 100); zll_render();
	CHECK(chart_v[23] == 90 && bars_v[11] == 100, "charts take new values");
	SHOT("09-charts");

	zll_show(&s_table); SHOT("10-table");

	zll_show(&s_text);
	zll_key(ZLL_KEY_OK);                                   /* edit the text */
	zll_key(ZLL_KEY_UP);                                   /* append: ' ' -> 'A' */
	zll_key(ZLL_KEY_RIGHT); zll_key(ZLL_KEY_UP); zll_key(ZLL_KEY_UP);   /* 'B' */
	CHECK(strcmp(tx_buf, "HiAB") == 0, "text input typed HiAB");
	zll_key(ZLL_KEY_BACK); CHECK(strcmp(tx_buf, "HiA") == 0, "BACK deleted the B");
	zll_key(ZLL_KEY_OK);
	zll_key(ZLL_KEY_DOWN);                                 /* to the key pad */
	zll_key(ZLL_KEY_OK); zll_key(ZLL_KEY_RIGHT); zll_key(ZLL_KEY_DOWN); zll_key(ZLL_KEY_OK);
	CHECK(last_key == '5' && keys_pressed == 1, "key pad pressed 5");
	SHOT("11-text-entry");
	zll_key(ZLL_KEY_BACK);

	zll_show(&s_pop);
	zll_key(ZLL_KEY_DOWN);
	zll_popup(&p_box);
	CHECK(zll_focused() == NULL, "popup holds the keys");
	zll_key(ZLL_KEY_RIGHT);
	SHOT("12-message-box");
	zll_key(ZLL_KEY_OK);
	CHECK(last_box == 1 && zll_focused() == &p_lst, "message box: Yes, focus back on the list");
	zll_toast(&p_toast, PSTR("Deleted"), ZLL_PGM, 1000);
	zll_tick(now += 100);
	SHOT("13-toast");
	for (int i = 0; i < 12; i++) zll_tick(now += 100);
	CHECK(zll_current()->first->next->next == NULL, "toast went away by itself");

	zll_show(&s_sym); zll_tick(now += 400); SHOT("14-symbols-alert");
	zll_show(&s_meter);
	for (int i = 0; i < 3; i++) zll_tick(now += 100);
	zll_set_value(&m_lvl, 30); for (int i = 0; i < 4; i++) zll_tick(now += 100);
	CHECK(m_lvl.min > 12 && m_lvl.min < 22, "level meter: the peak falls slowly");
	SHOT("15-meters");
	zll_set_inverted(true); zll_show(&scr_menu); SHOT("16-inverted"); zll_set_inverted(false);

	make_screens3();
	zll_show(&s_i8); SHOT("17-icons-8x8");
	zll_show(&s_i16);
	for (int pg = 0; pg < 4; pg++) {                   /* the rest: screenshots/lite-icons-16.png */
		char nm[32]; icons16_page(pg); zll_render();
		snprintf(nm, sizeof nm, "18-icons-16x16-%d", pg + 1); SHOT(nm);
	}
	zll_show(&s_big); SHOT("19-big-icons");
	CHECK(big[2].w == 48 && big[2].h == 48, "16x16 icon at scale 3 is 48x48");
	zll_show(&s_home); SHOT("20-icon-menu");
	make_screens4();
	zll_show(&s_tiles);
	zll_key(ZLL_KEY_RIGHT); zll_key(ZLL_KEY_OK);
	CHECK((ti[1].flags & ZLL_CHECKED) && ti_events == 1, "tile: OK turns it on");
	zll_key(ZLL_KEY_OK); CHECK(!(ti[1].flags & ZLL_CHECKED), "tile: OK turns it off");
	zll_key(ZLL_KEY_OK); zll_key(ZLL_KEY_DOWN); zll_key(ZLL_KEY_DOWN);
	CHECK(zll_focused() == &ib, "focus on the icon bar");
	zll_key(ZLL_KEY_RIGHT); CHECK(ib.val == 1, "icon bar: RIGHT");
	zll_key(ZLL_KEY_LEFT); zll_key(ZLL_KEY_LEFT); CHECK(ib.val == 3, "icon bar wraps");
	SHOT("21-tiles");
	make_screens5();
	zll_show(&s_pin);
	zll_key(ZLL_KEY_OK); zll_key(ZLL_KEY_UP); zll_key(ZLL_KEY_OK); zll_key(ZLL_KEY_DOWN); zll_key(ZLL_KEY_OK);
	zll_key(ZLL_KEY_UP); zll_key(ZLL_KEY_UP);
	SHOT("22-pin");
	zll_key(ZLL_KEY_OK); zll_key(ZLL_KEY_BACK); zll_key(ZLL_KEY_OK); zll_key(ZLL_KEY_OK);
	CHECK(pn_done == 1 && !strcmp(pn_buf, "1900") && !zll_editing(&pn), "PIN: digits, BACK, READY");
	zll_key(ZLL_KEY_OK); zll_key(ZLL_KEY_LEFT); CHECK(!zll_editing(&pn), "PIN: LEFT at the start leaves it");
	zll_show(&s_plant); SHOT("23-plant");
	CHECK(!memcmp(lg_buf, "Start", 6) && !memcmp(lg_buf + 48, "Valve 2 open", 12), "log keeps the last lines, cut to the width");
	zll_set_value(&tk[0], 1000); zll_set_value(&tk[1], 0); zll_tick(now += 100);
	uint16_t sent = zll_pages_sent();
	for (int i = 0; i < 8; i++) zll_tick(now += 100);
	CHECK(zll_pages_sent() == sent, "full and empty tanks have no waves");
	printf("zll_obj is %zu bytes here (22 on AVR)\n", sizeof(zll_obj));
	printf("lite-gallery: %s\n", fails ? "FAIL" : "PASS");
	return fails;
}
