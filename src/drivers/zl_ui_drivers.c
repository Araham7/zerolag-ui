/* zl_ui_drivers.c: see zl_ui_drivers.h. Register values are from the ILI9341, ST7789,
 * ST7796S, GC9A01, XPT2046, FT6x06, GT911 and CST816 datasheets. */
#include "zl_ui_drivers.h"

/* ------------------------------------------------------------ display */

#define MADCTL_MY  0x80
#define MADCTL_MX  0x40
#define MADCTL_MV  0x20
#define MADCTL_BGR 0x08

static void c0(zl_ui_lcd *l, uint8_t c) { l->bus.cmd(l->bus.user, c, NULL, 0); }
static void cn(zl_ui_lcd *l, uint8_t c, const uint8_t *d, size_t n) { l->bus.cmd(l->bus.user, c, d, n); }

void zl_ui_lcd_init(zl_ui_lcd *l)
{
	c0(l, 0x01);                                  /* software reset */
	l->bus.delay_ms(150);
	if (l->type == ZL_UI_LCD_ILI9341) {
		static const uint8_t pw1[] = { 0x23 }, pw2[] = { 0x10 }, vm1[] = { 0x3E, 0x28 }, vm2[] = { 0x86 };
		static const uint8_t frm[] = { 0x00, 0x18 }, dfun[] = { 0x08, 0x82, 0x27 };
		cn(l, 0xC0, pw1, 1); cn(l, 0xC1, pw2, 1);   /* power control 1, 2 */
		cn(l, 0xC5, vm1, 2); cn(l, 0xC7, vm2, 1);   /* VCOM control 1, 2 */
		cn(l, 0xB1, frm, 2);                        /* frame rate 70 Hz */
		cn(l, 0xB6, dfun, 3);                       /* display function control */
	} else if (l->type == ZL_UI_LCD_GC9A01) {
		c0(l, 0xFE);                                /* inter register enable 1 */
		c0(l, 0xEF);                                /* inter register enable 2 */
	}
	/* ST7796S: its reset values (power, VCOM, gamma) work for most panels; only the pixel
	 * format has to change (it wakes up in 18-bit mode). */
	static const uint8_t colmod[] = { 0x55 };      /* 16 bits per pixel (DPI and DBI) */
	cn(l, 0x3A, colmod, 1);
	/* rotation: ILI9341 and ST7796S modules have the glass mirrored (MX at rotation 0) */
	static const uint8_t rot_ili[4] = { MADCTL_MX, MADCTL_MV, MADCTL_MY, MADCTL_MX | MADCTL_MY | MADCTL_MV };
	static const uint8_t rot_st[4] = { 0, MADCTL_MX | MADCTL_MV, MADCTL_MX | MADCTL_MY, MADCTL_MY | MADCTL_MV };
	bool ili = l->type == ZL_UI_LCD_ILI9341 || l->type == ZL_UI_LCD_ST7796;
	uint8_t mad = (ili ? rot_ili : rot_st)[l->rotation & 3] | (l->bgr ? MADCTL_BGR : 0);
	if (l->mirror) mad ^= MADCTL_MX;              /* column order: flips left-right as seen */
	cn(l, 0x36, &mad, 1);
	for (const uint8_t *p = l->init_seq; p && !(p[0] == 0x00 && p[1] == 0xFF); p += 2 + p[1])
		cn(l, p[0], p + 2, p[1]);
	c0(l, l->invert ? 0x21 : 0x20);               /* inversion on / off */
	c0(l, 0x11);                                  /* sleep out */
	l->bus.delay_ms(120);
	c0(l, 0x13);                                  /* normal mode */
	c0(l, 0x29);                                  /* display on */
	l->bus.delay_ms(20);
}

void zl_ui_lcd_flush(zl_ui_display *d, const zl_ui_area *a, const void *px)
{
	zl_ui_lcd *l = d->user;
	uint16_t x0 = (uint16_t)(a->x0 + l->x_off), x1 = (uint16_t)(a->x1 - 1 + l->x_off);
	uint16_t y0 = (uint16_t)(a->y0 + l->y_off), y1 = (uint16_t)(a->y1 - 1 + l->y_off);
	uint8_t ca[4] = { (uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1 };
	uint8_t ra[4] = { (uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1 };
	cn(l, 0x2A, ca, 4);                           /* column address */
	cn(l, 0x2B, ra, 4);                           /* row address */
	c0(l, 0x2C);                                  /* memory write */
	l->bus.pixels(l->bus.user, px, (size_t)(a->x1 - a->x0) * (a->y1 - a->y0) * 2);
}

/* ------------------------------------------------------------ touch */

void zl_ui_touch_map(const zl_ui_touch_cal *c, int rx, int ry, zl_coord *x, zl_coord *y)
{
	if (c->swap_xy) { int t = rx; rx = ry; ry = t; }
	int dx = c->raw_x1 - c->raw_x0, dy = c->raw_y1 - c->raw_y0;
	long px = dx ? (long)(rx - c->raw_x0) * (c->w - 1) / dx : rx;
	long py = dy ? (long)(ry - c->raw_y0) * (c->h - 1) / dy : ry;
	if (c->flip_x) px = c->w - 1 - px;
	if (c->flip_y) py = c->h - 1 - py;
	*x = (zl_coord)(px < 0 ? 0 : px >= c->w ? c->w - 1 : px);
	*y = (zl_coord)(py < 0 ? 0 : py >= c->h ? c->h - 1 : py);
}

bool zl_ui_xpt2046_read(zl_ui_xpt2046 *t, zl_coord *x, zl_coord *y)
{
	/* control byte: start bit, channel, 12-bit, differential mode, power down between reads */
	int z1 = t->xfer(t->user, 0xB1), z2 = t->xfer(t->user, 0xC1);
	int z = z1 + 4095 - z2;
	if (z < (t->z_min ? t->z_min : 300)) { t->xfer(t->user, 0x90); return false; }
	int sx = 0, sy = 0;
	for (int i = 0; i < 4; i++) { sx += t->xfer(t->user, 0xD1); sy += t->xfer(t->user, 0x91); }
	t->xfer(t->user, 0x90);                       /* power down, keep the pen IRQ on */
	zl_ui_touch_map(&t->cal, sx / 4, sy / 4, x, y);
	return true;
}

bool zl_ui_ft6x06_read(zl_ui_i2c_touch *t, zl_coord *x, zl_coord *y)
{
	uint8_t b[5];
	if (t->read(t->user, 0x38, 0x02, 1, b, 5)) return false;   /* TD_STATUS, P1_XH, P1_XL, P1_YH, P1_YL */
	if ((b[0] & 0x0F) == 0 || (b[0] & 0x0F) > 2) return false;
	zl_ui_touch_map(&t->cal, (b[1] & 0x0F) << 8 | b[2], (b[3] & 0x0F) << 8 | b[4], x, y);
	return true;
}

bool zl_ui_gt911_read(zl_ui_i2c_touch *t, zl_coord *x, zl_coord *y)
{
	uint8_t st, p[6];
	if (t->read(t->user, 0x5D, 0x814E, 2, &st, 1)) return false;   /* status: bit 7 = data ready, low bits = points */
	if (!(st & 0x80)) return false;
	uint8_t zero = 0;
	bool down = (st & 0x0F) > 0;
	if (down) t->read(t->user, 0x5D, 0x8150, 2, p, 6);             /* point 1: x lo, x hi, y lo, y hi, size */
	if (t->write) t->write(t->user, 0x5D, 0x814E, 2, &zero, 1);    /* clear the ready flag */
	if (!down) return false;
	zl_ui_touch_map(&t->cal, p[0] | p[1] << 8, p[2] | p[3] << 8, x, y);
	return true;
}

bool zl_ui_cst816_read(zl_ui_i2c_touch *t, zl_coord *x, zl_coord *y)
{
	uint8_t b[6];
	if (t->read(t->user, 0x15, 0x01, 1, b, 6)) return false;   /* gesture, fingers, XH, XL, YH, YL */
	if (!b[1]) return false;
	zl_ui_touch_map(&t->cal, (b[2] & 0x0F) << 8 | b[3], (b[4] & 0x0F) << 8 | b[5], x, y);
	return true;
}
