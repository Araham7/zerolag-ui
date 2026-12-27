/* TFT_eSPI_Settings: zerolag-ui with the TFT_eSPI library (display + resistive touch).
 * Boards: ESP32, ESP32-S3, RP2040 (Pico). Set your pins in TFT_eSPI's User_Setup.h.
 * Status: compiled on a PC against stand-in headers; not yet run on a real board. */
#include <TFT_eSPI.h>
#include <zerolag_ui.h>

#define SCREEN_W 240
#define SCREEN_H 320
#define BUF_ROWS 20

TFT_eSPI tft;
static uint16_t buf[SCREEN_W * BUF_ROWS];      /* 9.6 KB draw buffer (a strip of the screen) */
static uint8_t pool[24 * 1024];                /* widgets and text live here */
static zl_ui_display disp;
static zl_ui_obj *label;

static void flush(zl_ui_display *d, const zl_ui_area *a, const void *px)
{
	(void)d;
	tft.startWrite();
	tft.setAddrWindow(a->x0, a->y0, a->x1 - a->x0, a->y1 - a->y0);
	tft.pushColors((uint16_t *)px, (a->x1 - a->x0) * (a->y1 - a->y0), false);   /* already byte-swapped */
	tft.endWrite();
}

static void on_slider(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_VALUE_CHANGED) zl_ui_label_set_textf(label, "Brightness %d%%", (int)zl_ui_get_value(o));
}

void setup()
{
	tft.init();
	tft.setRotation(0);
	disp.w = SCREEN_W; disp.h = SCREEN_H;
	disp.fmt = ZL_UI_FMT_RGB565_SWAP;            /* SPI panels want big-endian pixels */
	disp.buf = buf; disp.buf_px = SCREEN_W * BUF_ROWS;
	disp.flush = flush;
	zl_ui_init(&disp, pool, sizeof pool);

	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 8, 8);
	zl_ui_set_font(zl_ui_label_create(s, "Settings"), zl_ui_theme_get()->title);
	label = zl_ui_label_create(s, "Brightness 50%");
	zl_ui_obj *sl = zl_ui_slider_create(s, 0, 100, 50);
	zl_ui_set_cb(sl, on_slider, NULL);
	zl_ui_checkbox_create(s, "Wi-Fi");
	zl_ui_button_create(s, "Save");
}

void loop()
{
	uint16_t x, y;
	bool down = tft.getTouch(&x, &y);            /* calibrate once with TFT_eSPI's Touch_calibrate example */
	static bool was_down;
	if (down || was_down) zl_ui_pointer((zl_coord)x, (zl_coord)y, down);   /* drawn at once */
	was_down = down;
	zl_ui_tick(millis());                        /* timers and animations */
	delay(5);
}
