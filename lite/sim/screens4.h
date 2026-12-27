/* screens4.h: the panel widgets of zerolag-ui-lite 0.4 for the PC gallery.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
static zll_screen s_tiles;
static zll_obj ti[3], ti_title, ib;
static int ti_events;
static void on_tile(zll_obj *o, uint8_t ev) { (void)o; if (ev == ZLL_EV_CHANGE) ti_events++; }

static void make_screens4(void)
{
	static const uint8_t *const bar[4] = { zll_i8_home, zll_i8_bell, zll_i8_gear, zll_i8_lock };
	zll_label(&ti_title, 0, 0, PSTR(" ROOM"), ZLL_PGM | ZLL_INVERT);
	zll_tile(&ti[0], 0, 12, 42, zll_i16_bulb_on, PSTR("Light"), ZLL_PGM, true, on_tile);
	zll_tile(&ti[1], 43, 12, 42, zll_i16_fan, PSTR("Fan"), ZLL_PGM, false, on_tile);
	zll_tile(&ti[2], 86, 12, 42, zll_i16_music, PSTR("Music"), ZLL_PGM, false, on_tile);
	zll_iconbar(&ib, 52, bar, 4, NULL);
	zll_add(&s_tiles, &ti_title);
	for (int i = 0; i < 3; i++) zll_add(&s_tiles, &ti[i]);
	zll_add(&s_tiles, &ib);
}
