/* screens5.h: PIN entry, tank and log of zerolag-ui-lite 0.5 for the PC gallery.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin */
static zll_screen s_pin, s_plant;
static zll_obj pn, pn_title, tk[2], lg;
static char pn_buf[5], lg_buf[5 * 12];
static int pn_done;
static void on_pin(zll_obj *o, uint8_t ev) { (void)o; if (ev == ZLL_EV_CLICK) pn_done++; }

static void make_screens5(void)
{
	zll_label(&pn_title, 0, 10, PSTR("Enter PIN"), ZLL_PGM | ZLL_CENTER);
	zll_pin(&pn, 35, 28, pn_buf, 4, on_pin);
	zll_add(&s_pin, &pn_title); zll_add(&s_pin, &pn);

	zll_tank(&tk[0], 0, 0, 25, 64, 0, 1000, 640);
	zll_tank(&tk[1], 28, 0, 25, 64, 0, 1000, 180);
	zll_log(&lg, 56, 12, lg_buf, 5, 12);
	zll_add(&s_plant, &tk[0]); zll_add(&s_plant, &tk[1]); zll_add(&s_plant, &lg);
	zll_log_add(&lg, "this line is pushed out", 0);
	zll_log_add(&lg, PSTR("Start"), ZLL_PGM); zll_log_add(&lg, "Pump on", 0); zll_log_add(&lg, "T1 640 L", 0);
	zll_log_add(&lg, "T2 low!", 0); zll_log_add(&lg, "Valve 2 open now", 0);
}
