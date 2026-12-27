/* lite-gallery: the demo screens on a simulated 128x64 OLED, saved as PNG, plus checks. */
#include "zll_sim.h"
#include "screens.h"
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
	printf("zll_obj is %zu bytes here (20 on AVR)\n", sizeof(zll_obj));
	printf("lite-gallery: %s\n", fails ? "FAIL" : "PASS");
	return fails;
}
