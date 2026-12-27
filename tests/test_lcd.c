/* test_lcd.c: the SPI display drivers against a model of the panel chip.
 * The model is written from the MIPI DCS rules in the ILI9341, ST7789, ST7796S and GC9A01
 * datasheets: CASET / RASET set a window, RAMWR fills it column by column, and MADCTL
 * decides how the address maps to the glass (MX column order, MY row order, MV exchange).
 * For every chip and rotation the test checks that what the glass shows is the screen
 * zerolag-ui drew, turned by 0/90/180/270 degrees and never mirrored.
 * It can't check a real panel's power and gamma values; those need the real module.
 *
 *   build/test_lcd            run the checks
 *   build/test_lcd DIR        also write DIR/gc9a01-round.png and DIR/st7796-rot0.png */
#include "zl_ui.h"
#include "drivers/zl_ui_drivers.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* ------------------------------------------------------------ panel model */

typedef struct {
	int pw, ph;                     /* glass size in its own (portrait) orientation */
	uint16_t *gram;
	uint8_t mad, colmod, on, awake;
	int xs, xe, ys, ye, c, r, writing;
	uint8_t log[512]; int nlog;     /* command bytes in order */
} panel;

static void addr_to_glass(const panel *p, int c, int r, int *gx, int *gy)
{
	bool mv = p->mad & 0x20;
	int cw = mv ? p->ph : p->pw, rh = mv ? p->pw : p->ph;   /* address space */
	if (p->mad & 0x40) c = cw - 1 - c;                      /* MX: column address order */
	if (p->mad & 0x80) r = rh - 1 - r;                      /* MY: row address order */
	if (mv) { *gx = r; *gy = c; } else { *gx = c; *gy = r; }
}

static void bus_cmd(void *u, uint8_t cmd, const uint8_t *d, size_t n)
{
	panel *p = u;
	if (p->nlog < (int)sizeof p->log) p->log[p->nlog++] = cmd;
	p->writing = 0;
	switch (cmd) {
	case 0x01: p->mad = 0; p->colmod = 0x66; p->on = p->awake = 0; break;
	case 0x11: p->awake = 1; break;
	case 0x29: p->on = 1; break;
	case 0x36: p->mad = d[0]; break;
	case 0x3A: p->colmod = d[0]; break;
	case 0x2A: p->xs = d[0] << 8 | d[1]; p->xe = d[2] << 8 | d[3]; break;
	case 0x2B: p->ys = d[0] << 8 | d[1]; p->ye = d[2] << 8 | d[3]; break;
	case 0x2C: p->c = p->xs; p->r = p->ys; p->writing = 1; break;
	}
	(void)n;
}

static void bus_pixels(void *u, const void *px, size_t bytes)
{
	panel *p = u;
	const uint8_t *b = px;
	if (!p->writing) return;
	for (size_t i = 0; i + 1 < bytes; i += 2) {
		int gx, gy;
		addr_to_glass(p, p->c, p->r, &gx, &gy);
		if (gx >= 0 && gx < p->pw && gy >= 0 && gy < p->ph) p->gram[gy * p->pw + gx] = (uint16_t)(b[i] << 8 | b[i + 1]);
		if (++p->c > p->xe) { p->c = p->xs; p->r++; }
	}
}

static void no_delay(uint32_t ms) { (void)ms; }

/* ------------------------------------------------------------ zerolag-ui side */

static uint8_t pool[192 * 1024];
static uint16_t buf[480 * 20];
static uint16_t *logical;          /* what zerolag-ui drew, w x h */
static int lw;

static void flush(zl_ui_display *d, const zl_ui_area *a, const void *px)
{
	const uint16_t *s = px;
	int w = a->x1 - a->x0;
	for (int y = a->y0; y < a->y1; y++)
		for (int x = a->x0; x < a->x1; x++) {
			uint16_t v = s[(y - a->y0) * w + (x - a->x0)];
			logical[y * lw + x] = (uint16_t)(v << 8 | v >> 8);     /* RGB565_SWAP -> value */
		}
	zl_ui_lcd_flush(d, a, px);
}

static void build_ui(int w, int h, bool round)
{
	zl_ui_use_theme(ZL_UI_THEME_DARK);
	zl_ui_obj *s = zl_ui_screen();
	if (round) {
		zl_ui_obj *g = zl_ui_gauge_create(s, 0, 100, 72, "%");
		zl_ui_set_size(g, (zl_coord)(w - 40), (zl_coord)(h - 40));
		zl_ui_set_at(g, ZL_UI_AT_CENTER, 0, 0);
		zl_ui_obj *l = zl_ui_label_create(s, "GC9A01 240x240");
		zl_ui_set_text_color(l, 0x8fd3ff);
		zl_ui_set_at(l, ZL_UI_AT_BOTTOM_MID, 0, -14);
	} else {
		zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
		zl_ui_set_pad(s, 10, 10);
		zl_ui_obj *t = zl_ui_label_create(s, w > h ? "ST7796S 480x320 (landscape)" : "ST7796S 320x480");
		zl_ui_set_font(t, &zl_ui_font_20);
		zl_ui_button_create(s, "Button");
		zl_ui_slider_create(s, 0, 100, 35);
		zl_ui_obj *row = zl_ui_obj_create(s);
		zl_ui_set_size(row, ZL_UI_PCT(100), ZL_UI_CONTENT);
		zl_ui_set_layout(row, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_START, ZL_UI_PLACE_CENTER, false);
		zl_ui_switch_create(row);
		zl_ui_checkbox_create(row, "Check");
		zl_ui_bar_create(s, 0, 100, 60);
		zl_ui_progress_ring_create(s, 40);
	}
	/* an L mark in the top-left corner: shows any turn or mirror */
	zl_ui_obj *m = zl_ui_obj_create(s);
	zl_ui_set_flag(m, ZL_UI_FLOATING, true);
	zl_ui_set_pos(m, (zl_coord)(round ? 70 : w - 34), (zl_coord)(round ? 70 : h - 26)); zl_ui_set_size(m, 24, 6); zl_ui_set_bg(m, 0xff3030, 255);
	zl_ui_obj *m2 = zl_ui_obj_create(s);
	zl_ui_set_flag(m2, ZL_UI_FLOATING, true);
	zl_ui_set_pos(m2, (zl_coord)(round ? 70 : w - 34), (zl_coord)(round ? 70 : h - 26)); zl_ui_set_size(m2, 6, 16); zl_ui_set_bg(m2, 0xff3030, 255);
}

/* which turn k (0..3) of the logical picture the glass shows; mirrored: mirror first. -1: none */
static int find_turn(const panel *p, int w, int h, bool glass_mirrored, bool *mirrored)
{
	for (int mir = 0; mir < 2; mir++)
		for (int k = 0; k < 4; k++) {
			int tw = (k & 1) ? h : w, th = (k & 1) ? w : h;
			if (tw != p->pw || th != p->ph) continue;
			bool ok = true;
			for (int gy = 0; gy < p->ph && ok; gy++)
				for (int gx = 0; gx < p->pw && ok; gx++) {
					int vx = glass_mirrored ? p->pw - 1 - gx : gx, vy = gy;   /* seen through the glass */
					int x, y;
					switch (k) {                                             /* seen -> logical */
					case 0: x = vx; y = vy; break;
					case 1: x = vy; y = h - 1 - vx; break;
					case 2: x = w - 1 - vx; y = h - 1 - vy; break;
					default: x = w - 1 - vy; y = vx; break;
					}
					if (mir) x = w - 1 - x;
					ok = p->gram[gy * p->pw + gx] == logical[y * w + x];
				}
			if (ok) { *mirrored = mir; return k; }
		}
	return -1;
}

static int log_has(const panel *p, uint8_t c) { for (int i = 0; i < p->nlog; i++) if (p->log[i] == c) return i; return -1; }

static void write_png(const panel *p, bool glass_mirrored, bool round, const char *path);

static const uint8_t vendor_table[] = { 0xC3, 1, 0x13, 0xC4, 1, 0x13, 0x00, 0xFF };

static void run(uint8_t type, const char *name, int pw, int ph, bool glass_mirrored, int rot, bool mirror, const char *png)
{
	panel p = { .pw = pw, .ph = ph };
	p.gram = calloc((size_t)pw * ph, 2);
	zl_ui_lcd lcd = { .bus = { bus_cmd, bus_pixels, no_delay, &p }, .type = type, .rotation = (uint8_t)rot,
	                  .bgr = 1, .mirror = mirror, .invert = type == ZL_UI_LCD_GC9A01,
	                  .init_seq = type == ZL_UI_LCD_GC9A01 ? vendor_table : NULL };
	int w = (rot & 1) ? ph : pw, h = (rot & 1) ? pw : ph;
	lcd.w = (uint16_t)w; lcd.h = (uint16_t)h;
	zl_ui_lcd_init(&lcd);
	CHECK(p.colmod == 0x55, "%s: 16-bit pixels (COLMOD %02x)", name, p.colmod);
	CHECK(p.awake && p.on, "%s: awake and on", name);
	CHECK(log_has(&p, 0x11) < log_has(&p, 0x29), "%s: sleep out before display on", name);
	CHECK(log_has(&p, 0x36) > log_has(&p, 0x01), "%s: MADCTL after reset", name);
	if (type == ZL_UI_LCD_GC9A01) {
		CHECK(log_has(&p, 0xFE) >= 0 && log_has(&p, 0xEF) > log_has(&p, 0xFE), "%s: inter registers enabled", name);
		CHECK(log_has(&p, 0xC3) > log_has(&p, 0x36) && log_has(&p, 0xC4) > log_has(&p, 0xC3) && log_has(&p, 0xC4) < log_has(&p, 0x11),
		      "%s: module table sent before sleep out", name);
		CHECK(log_has(&p, 0x21) >= 0, "%s: inversion on", name);
	}

	lw = w;
	logical = calloc((size_t)w * h, 2);
	zl_ui_display d = { .w = (zl_coord)w, .h = (zl_coord)h, .fmt = ZL_UI_FMT_RGB565_SWAP, .buf = buf,
	                    .buf_px = (uint32_t)(sizeof buf / 2), .flush = flush, .user = &lcd };
	zl_ui_init(&d, pool, sizeof pool);
	build_ui(w, h, type == ZL_UI_LCD_GC9A01);
	zl_ui_refresh();
	bool mir = false;
	int k = find_turn(&p, w, h, glass_mirrored, &mir);
	CHECK(k >= 0, "%s rotation %d: glass shows the screen", name, rot);
	CHECK(k < 0 || mir == mirror, "%s rotation %d: mirrored %d, asked %d", name, rot, mir, mirror);
	/* rotation 1 and 3 are a quarter turn each way (which way is the chip family's habit) */
	CHECK(k < 0 || k == rot || k == (4 - rot) % 4, "%s rotation %d: turned %d degrees", name, rot, k * 90);
	if (png) write_png(&p, glass_mirrored, type == ZL_UI_LCD_GC9A01, png);
	free(logical); free(p.gram);
}

int main(int argc, char **argv)
{
	char path[512];
	const char *dir = argc > 1 ? argv[1] : NULL;
	struct { uint8_t type; const char *name; int pw, ph; bool glass_mirrored; } chips[] = {
		{ ZL_UI_LCD_ILI9341, "ILI9341", 240, 320, true },
		{ ZL_UI_LCD_ST7789, "ST7789", 240, 320, false },
		{ ZL_UI_LCD_ST7796, "ST7796S", 320, 480, true },
		{ ZL_UI_LCD_GC9A01, "GC9A01", 240, 240, false },
	};
	for (unsigned i = 0; i < sizeof chips / sizeof chips[0]; i++)
		for (int rot = 0; rot < 4; rot++)
			for (int mirror = 0; mirror < 2; mirror++) {
				const char *png = NULL;
				if (dir && !mirror && chips[i].type == ZL_UI_LCD_GC9A01 && rot == 0) { snprintf(path, sizeof path, "%s/gc9a01-round.png", dir); png = path; }
				if (dir && !mirror && chips[i].type == ZL_UI_LCD_ST7796 && rot == 0) { snprintf(path, sizeof path, "%s/st7796-rot%d.png", dir, rot); png = path; }
				run(chips[i].type, chips[i].name, chips[i].pw, chips[i].ph, chips[i].glass_mirrored, rot, mirror, png);
			}
	printf("test_lcd: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}

/* ------------------------------------------------------------ picture of the glass */

#include "zl_ui_sim.h"

static void write_png(const panel *p, bool glass_mirrored, bool round, const char *path)
{
	int s = round ? 2 : 1, W = p->pw * s, H = p->ph * s;
	uint32_t *img = malloc((size_t)W * H * 4);
	for (int y = 0; y < H; y++)
		for (int x = 0; x < W; x++) {
			int gx = x / s, gy = y / s;
			if (glass_mirrored) gx = p->pw - 1 - gx;
			uint16_t v = p->gram[gy * p->pw + gx];
			uint32_t r = (v >> 11) & 31, g = (v >> 5) & 63, b = v & 31;
			uint32_t c = (r * 255 / 31) << 16 | (g * 255 / 63) << 8 | (b * 255 / 31);
			if (round) {                                    /* the round glass: outside is the bezel */
				double dx = x + 0.5 - W / 2.0, dy = y + 0.5 - H / 2.0, rr = W / 2.0;
				if (dx * dx + dy * dy > rr * rr) c = 0x2a2a2a;
			}
			img[(size_t)y * W + x] = c;
		}
	zl_ui_sim sim;
	memset(&sim, 0, sizeof sim);
	sim.disp.w = (zl_coord)W; sim.disp.h = (zl_coord)H; sim.fb = img;
	if (zl_ui_sim_png(&sim, path)) printf("could not write %s\n", path);
	free(img);
}
