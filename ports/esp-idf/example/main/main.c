/* main.c: zerolag-ui on ESP32 (ESP-IDF 5.x), ILI9341 240x320 + XPT2046 touch on one SPI bus.
 * Status: written for ESP-IDF 5.x and checked against zerolag-ui's API; not yet built
 * with ESP-IDF or run on a board. Change the pins to your wiring. */
#include <string.h>
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "zerolag_ui.h"

#define PIN_MOSI 23
#define PIN_MISO 19
#define PIN_SCK  18
#define PIN_LCD_CS 5
#define PIN_LCD_DC 2
#define PIN_LCD_RST 4
#define PIN_TOUCH_CS 15
#define W 240
#define H 320
#define ROWS 24

static spi_device_handle_t lcd_dev, touch_dev;
static zl_ui_lcd lcd;
static zl_ui_xpt2046 touch;
static zl_ui_display disp;
static uint8_t pool[32 * 1024];

static void spi_send(const void *data, size_t n)
{
	const uint8_t *p = data;
	while (n) {                                       /* the bus takes at most max_transfer_sz per go */
		size_t k = n > 4092 ? 4092 : n;
		spi_transaction_t t = { .length = k * 8, .tx_buffer = p };
		spi_device_polling_transmit(lcd_dev, &t);
		p += k; n -= k;
	}
}
static void lcd_cmd(void *u, uint8_t c, const uint8_t *d, size_t n)
{
	(void)u;
	gpio_set_level(PIN_LCD_DC, 0); spi_send(&c, 1);
	gpio_set_level(PIN_LCD_DC, 1); if (n) spi_send(d, n);
}
static void lcd_pixels(void *u, const void *px, size_t bytes) { (void)u; gpio_set_level(PIN_LCD_DC, 1); spi_send(px, bytes); }
static void wait_ms(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms) ? pdMS_TO_TICKS(ms) : 1); }
static uint16_t touch_xfer(void *u, uint8_t ctrl)
{
	(void)u;
	uint8_t tx[3] = { ctrl, 0, 0 }, rx[3] = { 0 };
	spi_transaction_t t = { .length = 24, .tx_buffer = tx, .rx_buffer = rx };
	spi_device_polling_transmit(touch_dev, &t);
	return (uint16_t)(((rx[1] << 8) | rx[2]) >> 3);
}

static zl_ui_obj *value_label;
static void on_arc(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_VALUE_CHANGED) zl_ui_label_set_textf(value_label, "Fan %d%%", (int)zl_ui_get_value(o));
}

void app_main(void)
{
	gpio_set_direction(PIN_LCD_DC, GPIO_MODE_OUTPUT);
	gpio_set_direction(PIN_LCD_RST, GPIO_MODE_OUTPUT);
	gpio_set_level(PIN_LCD_RST, 0); vTaskDelay(pdMS_TO_TICKS(10));
	gpio_set_level(PIN_LCD_RST, 1); vTaskDelay(pdMS_TO_TICKS(120));

	spi_bus_config_t bus = { .mosi_io_num = PIN_MOSI, .miso_io_num = PIN_MISO, .sclk_io_num = PIN_SCK,
	                         .quadwp_io_num = -1, .quadhd_io_num = -1, .max_transfer_sz = 4096 };
	spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO);
	spi_device_interface_config_t lcfg = { .clock_speed_hz = 40 * 1000 * 1000, .mode = 0, .spics_io_num = PIN_LCD_CS, .queue_size = 4 };
	spi_device_interface_config_t tcfg = { .clock_speed_hz = 2 * 1000 * 1000, .mode = 0, .spics_io_num = PIN_TOUCH_CS, .queue_size = 1 };
	spi_bus_add_device(SPI2_HOST, &lcfg, &lcd_dev);
	spi_bus_add_device(SPI2_HOST, &tcfg, &touch_dev);

	lcd = (zl_ui_lcd){ .bus = { lcd_cmd, lcd_pixels, wait_ms, NULL }, .type = ZL_UI_LCD_ILI9341, .bgr = 1, .w = W, .h = H };
	zl_ui_lcd_init(&lcd);
	touch = (zl_ui_xpt2046){ .xfer = touch_xfer, .z_min = 300,
	                         .cal = { .raw_x0 = 200, .raw_x1 = 3900, .raw_y0 = 240, .raw_y1 = 3800, .w = W, .h = H } };

	disp = (zl_ui_display){ .w = W, .h = H, .fmt = ZL_UI_FMT_RGB565_SWAP,
	                        .buf = heap_caps_malloc(W * ROWS * 2, MALLOC_CAP_DMA), .buf_px = W * ROWS,
	                        .flush = zl_ui_lcd_flush, .user = &lcd };
	zl_ui_init(&disp, pool, sizeof pool);

	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_CENTER, false);
	zl_ui_set_pad(s, 8, 8);
	value_label = zl_ui_label_create(s, "Fan 40%");
	zl_ui_obj *arc = zl_ui_arc_create(s, 0, 100, 40);
	zl_ui_set_cb(arc, on_arc, NULL);
	zl_ui_switch_create(s);

	bool was = false;
	for (;;) {
		zl_coord x, y;
		bool down = zl_ui_xpt2046_read(&touch, &x, &y);
		if (down || was) zl_ui_pointer(x, y, down);  /* drawn right away */
		was = down;
		zl_ui_tick((uint32_t)(esp_timer_get_time() / 1000));
		vTaskDelay(pdMS_TO_TICKS(5));
	}
}
