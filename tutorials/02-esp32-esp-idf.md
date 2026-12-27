# 02: ESP32 with ESP-IDF

zerolag-ui is an ESP-IDF component: the `CMakeLists.txt` at the top of the repository registers it when `ESP_PLATFORM` is set. This guide builds a small screen with an arc, a label and a switch on an ESP32 with a 2.4" or 2.8" ILI9341 + XPT2046 SPI module (the common red board).

**Status:** written for ESP-IDF 5.x and checked against zerolag-ui's API, but **not built with ESP-IDF and not run on a board yet**.

**You need:** ESP-IDF 5.1 or newer installed ([Espressif's guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/index.html)), an ESP32 dev board, an ILI9341 + XPT2046 module, 9 jumper wires.

## Step 1: wiring

| Module pin | ESP32 pin | Note |
|---|---|---|
| VCC | 3V3 (or 5V if the module has a regulator) | |
| GND | GND | |
| CS | GPIO 5 | LCD chip select |
| RESET | GPIO 4 | |
| DC | GPIO 2 | data / command |
| SDI (MOSI) | GPIO 23 | shared with touch T_DIN |
| SCK | GPIO 18 | shared with touch T_CLK |
| LED | 3V3 | backlight always on |
| SDO (MISO) | GPIO 19 | shared with touch T_DO |
| T_CLK | GPIO 18 | |
| T_CS | GPIO 15 | touch chip select |
| T_DIN | GPIO 23 | |
| T_DO | GPIO 19 | |
| T_IRQ | not used | |

More boards and screens: [07-wiring.md](07-wiring.md).

## Step 2: folders

```
zerolag-ui/                       <- this repository (keep the folder name: it is the component name)
  CMakeLists.txt                  <- registers the component
  src/ ...
  ports/esp-idf/example/          <- the ESP-IDF project of this guide
    CMakeLists.txt
    main/CMakeLists.txt
    main/main.c
```

For your own project, either copy `ports/esp-idf/example` somewhere and change `EXTRA_COMPONENT_DIRS` to the path of the `zerolag-ui` folder, or put `zerolag-ui` into your project's `components/` folder.

`ports/esp-idf/example/CMakeLists.txt`:

```cmake
# ESP-IDF project: zerolag-ui on an ESP32 with an ILI9341 + XPT2046 SPI screen.
cmake_minimum_required(VERSION 3.16)
# The zerolag-ui folder itself is the component (its folder name, zerolag-ui, is the component name).
set(EXTRA_COMPONENT_DIRS ${CMAKE_CURRENT_LIST_DIR}/../../..)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(zerolag_ui_esp32)
```

`ports/esp-idf/example/main/CMakeLists.txt`:

```cmake
idf_component_register(SRCS "main.c" INCLUDE_DIRS "." REQUIRES zerolag-ui driver esp_timer)
```

## Step 3: the program

`ports/esp-idf/example/main/main.c`:

```c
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
```

What it does:

- One SPI bus (SPI2) with two devices: the LCD at 40 MHz and the touch chip at 2 MHz.
- `zl_ui_lcd_init` sends the ILI9341 start commands; `zl_ui_lcd_flush` sets the window and sends the pixels.
- The draw buffer (24 rows, 11.5 KB) is taken from DMA capable RAM. The pool (32 KB) is a static array.
- The loop reads the touch every 5 ms and calls `zl_ui_pointer` while the finger is down and once when it goes up, then `zl_ui_tick`.

## Step 4: build and flash

```sh
. $IDF_PATH/export.sh
cd zerolag-ui/ports/esp-idf/example
idf.py set-target esp32           # or esp32s3
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

## Step 5: fix the first problems

- **White screen**: check RESET and DC wiring, and that LED (backlight) has 3.3 V.
- **Wrong colors**: change `.bgr = 1` to `0`.
- **Picture turned**: set `lcd.rotation` (0 to 3) and swap `W` and `H` for 1 and 3.
- **Touch in the wrong place**: calibrate as in [01-generic-mcu.md](01-generic-mcu.md#step-5-calibrate-the-touch-xpt2046) and change the 4 numbers in `.cal`.
- **ST7789 module instead**: `.type = ZL_UI_LCD_ST7789, .invert = 1`, and `.bgr = 0` for most.

## Faster: DMA in the background

`spi_device_polling_transmit` waits for each transfer. For more speed, use `spi_device_queue_trans` in `lcd_pixels`, add a second buffer (`disp.buf2`) and a `disp.wait` that calls `spi_device_get_trans_result` for the queued transfers, so the CPU draws while the SPI sends. The STM32 guide shows the same idea with full code.

## ESP32-S3 with a parallel RGB panel

Boards like the ESP32-S3 4.3" with an RGB panel use `esp_lcd_new_rgb_panel`. Use `ZL_UI_FMT_RGB565`, make the flush call `esp_lcd_panel_draw_bitmap(panel, a->x0, a->y0, a->x1, a->y1, px)`, and use the GT911 driver (`zl_ui_gt911_read`) with the ESP-IDF I2C master functions for touch. This setup has not been written as an example yet.
