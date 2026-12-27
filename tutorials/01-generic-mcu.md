# 01: Any microcontroller (generic port)

This guide puts zerolag-ui on any 32-bit microcontroller with an SPI display (ILI9341, ST7789, ST7796S or the round GC9A01) and a touch chip. You write 3 small bus functions for your chip; zerolag-ui's own drivers do the rest. ESP32, STM32, RP2040, nRF52, GD32, CH32V, i.MX RT, SAMD all work the same way.

**You need:** a 32-bit MCU with at least about 64 KB flash and 32 KB RAM (less if you use fewer fonts and a smaller pool), an SPI display, optional touch, and your chip's normal build tools.

```mermaid
flowchart LR
    subgraph You["You write (about 40 lines)"]
        A["lcd_cmd(): DC low, cmd byte, DC high, data"]
        B["lcd_pixels(): DC high, send bytes"]
        C["touch read: SPI or I2C"]
        D["millis()"]
    end
    subgraph ZL["zerolag-ui gives"]
        E["zl_ui_lcd_init / zl_ui_lcd_flush<br/>(ILI9341, ST7789, ST7796S, GC9A01)"]
        F["zl_ui_xpt2046_read, zl_ui_ft6x06_read,<br/>zl_ui_gt911_read, zl_ui_cst816_read"]
        G["widgets, layout, drawing"]
    end
    A --> E
    B --> E
    C --> F
    D --> G
```

## Step 1: add the files to your project

Copy the `src` folder of zerolag-ui into your project (or point your build at it) and compile **all** `.c` files in `src/`, `src/fonts/` and `src/drivers/`. Add `src` to the include path. In your code, `#include "zerolag_ui.h"` (toolkit + drivers).

To save flash, turn off fonts you do not need with compiler flags, for example `-DZL_UI_FONT_28=0 -DZL_UI_FONT_40=0` (saves about 74 KB). The theme then uses the nearest font that is left.

## Step 2: wire the display

See [07-wiring.md](07-wiring.md). You need SCK, MOSI, CS, DC, RESET and the backlight (to 3.3 V or a pin); MISO only for the XPT2046 touch.

## Step 3: the whole program

Replace the parts marked `YOUR CHIP` with your chip's SPI and GPIO calls. Everything else stays.

```c
#include "zerolag_ui.h"

#define W 240
#define H 320
#define ROWS 20                                  /* draw buffer: 20 lines = 9.6 KB */

static uint16_t buf[W * ROWS];
static uint8_t pool[24 * 1024];
static zl_ui_display disp;
static zl_ui_lcd lcd;
static zl_ui_xpt2046 touch;

/* ---------- YOUR CHIP: these 6 helpers ---------- */
static void pin_cs(int v)       { /* LCD CS pin = v */ }
static void pin_dc(int v)       { /* LCD DC pin = v */ }
static void pin_rst(int v)      { /* LCD RESET pin = v */ }
static void pin_tcs(int v)      { /* touch CS pin = v */ }
static void spi_write(const uint8_t *p, size_t n) { /* send n bytes, wait until done */ }
static uint8_t spi_xfer(uint8_t b) { /* send one byte, return the byte read */ return 0; }
extern uint32_t millis(void);                    /* a 1 ms counter (SysTick) */
extern void delay_ms(uint32_t ms);
/* ------------------------------------------------ */

static void lcd_cmd(void *u, uint8_t c, const uint8_t *d, size_t n)
{
	(void)u;
	pin_cs(0);
	pin_dc(0); spi_write(&c, 1);                 /* command byte with DC low */
	pin_dc(1); if (n) spi_write(d, n);           /* its parameters with DC high */
	pin_cs(1);
}

static void lcd_pixels(void *u, const void *px, size_t bytes)
{
	(void)u;
	pin_cs(0); pin_dc(1);
	spi_write((const uint8_t *)px, bytes);       /* use DMA here when you can (see below) */
	pin_cs(1);
}

static void wait_ms(uint32_t ms) { delay_ms(ms); }

static uint16_t touch_xfer(void *u, uint8_t ctrl)   /* XPT2046: 1 control byte in, 12-bit result out */
{
	(void)u;
	pin_tcs(0);
	spi_xfer(ctrl);
	uint16_t v = (uint16_t)(spi_xfer(0) << 8);
	v |= spi_xfer(0);
	pin_tcs(1);
	return v >> 3;
}

static zl_ui_obj *status;
static void on_button(zl_ui_obj *o, zl_ui_event *e)
{
	(void)o;
	if (e->code == ZL_UI_EV_CLICKED) zl_ui_label_set_text(status, "Pump started");
}

int main(void)
{
	/* your clock, GPIO and SPI setup here (SPI mode 0, up to 40 MHz for the LCD, 2 MHz for touch) */
	pin_cs(1); pin_tcs(1);
	pin_rst(0); delay_ms(10); pin_rst(1); delay_ms(120);

	lcd.bus.cmd = lcd_cmd; lcd.bus.pixels = lcd_pixels; lcd.bus.delay_ms = wait_ms;
	lcd.type = ZL_UI_LCD_ILI9341;                /* or ZL_UI_LCD_ST7789 (then usually lcd.invert = 1), ZL_UI_LCD_ST7796, ZL_UI_LCD_GC9A01 */
	lcd.rotation = 0; lcd.bgr = 1; lcd.w = W; lcd.h = H;
	zl_ui_lcd_init(&lcd);

	touch.xfer = touch_xfer; touch.z_min = 300;
	touch.cal.raw_x0 = 200; touch.cal.raw_x1 = 3900;     /* calibrate: step 5 */
	touch.cal.raw_y0 = 240; touch.cal.raw_y1 = 3800;
	touch.cal.w = W; touch.cal.h = H;

	disp.w = W; disp.h = H;
	disp.fmt = ZL_UI_FMT_RGB565_SWAP;            /* SPI panels want the high byte first */
	disp.buf = buf; disp.buf_px = W * ROWS;
	disp.flush = zl_ui_lcd_flush; disp.user = &lcd;
	zl_ui_init(&disp, pool, sizeof pool);

	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 8, 8);
	zl_ui_set_font(zl_ui_label_create(s, "Water tank"), zl_ui_theme_get()->title);
	zl_ui_obj *level = zl_ui_bar_create(s, 0, 100, 0);
	status = zl_ui_label_create(s, "Pump idle");
	zl_ui_obj *b = zl_ui_button_create(s, "Start pump");
	zl_ui_set_cb(b, on_button, NULL);

	bool was = false;
	uint32_t last = 0;
	for (;;) {
		zl_coord x, y;
		bool down = zl_ui_xpt2046_read(&touch, &x, &y);
		if (down || was) zl_ui_pointer(x, y, down);   /* drawn right away */
		was = down;
		if (millis() - last > 500) {                  /* a sensor value twice a second */
			last = millis();
			zl_ui_set_value(level, (int32_t)(last / 500 % 101), true);
		}
		zl_ui_tick(millis());
	}
}
```

This file was compiled with `arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -Os` with the helpers left empty; it has not run on a board.

## Step 4: check that the display works

1. Build and flash. You should see the title, an empty bar, the text and a blue button on a light grey background.
2. If the screen stays white or black, or the colors are wrong, see the checklist in [docs/porting.md](../docs/porting.md) (`bgr`, `invert`, `x_off`, `rotation`).

## Step 5: calibrate the touch (XPT2046)

1. For a moment set `raw_x0 = 0, raw_x1 = 4095, raw_y0 = 0, raw_y1 = 4095`.
2. Print `x` and `y` from `zl_ui_xpt2046_read` while you press the left, right, top and bottom edge of the screen with a stylus. Turn each printed value back into a raw reading: `raw = x * 4095 / (W - 1)` (and `y * 4095 / (H - 1)` for y).
3. Put the raw readings of the left, right, top and bottom edge in `raw_x0`, `raw_x1`, `raw_y0`, `raw_y1`. If left and right come out swapped, swap the two numbers (or set `flip_x = 1`); if x and y are swapped, set `touch.cal.swap_xy = 1`.

Capacitive chips (FT6206, GT911, CST816) give pixels already: set `raw_x1 = W - 1`, `raw_y1 = H - 1` and the zeros, as in [04-stm32-hal.md](04-stm32-hal.md).

## Step 6: make it faster with DMA

With DMA the CPU draws the next strip while the last one is still going out:

1. Make two buffers and set `disp.buf2` and `disp.wait`.
2. In `lcd_pixels`, start the DMA and return at once; raise CS in the DMA done interrupt.
3. In `wait`, wait until that DMA is done. In `lcd_cmd`, also wait first.

[04-stm32-hal.md](04-stm32-hal.md) has this full code for STM32.

## Using buttons or an encoder instead of touch

```c
if (button_pressed(UP))    zl_ui_key(ZL_UI_KEY_PREV);    /* focus the widget before */
if (button_pressed(DOWN))  zl_ui_key(ZL_UI_KEY_NEXT);    /* focus the next widget */
if (button_pressed(LEFT))  zl_ui_key(ZL_UI_KEY_LEFT);    /* lower a slider / value */
if (button_pressed(RIGHT)) zl_ui_key(ZL_UI_KEY_RIGHT);
if (button_pressed(OK))    zl_ui_key(ZL_UI_KEY_ENTER);   /* click */
```

A rotary encoder: turn right = `ZL_UI_KEY_NEXT`, turn left = `ZL_UI_KEY_PREV`, press = `ZL_UI_KEY_ENTER`. The focused widget gets a blue ring.
