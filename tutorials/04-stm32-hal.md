# 04: STM32 with the HAL (STM32CubeIDE)

This guide uses an ST7789 240x320 SPI display with DMA and an FT6206 / FT6336 capacitive touch on I2C. It works on any STM32 with SPI + DMA (F4, F7, G4, H7, L4, U5, also F1/F0 with less RAM).

**Status:** the port compiles with `arm-none-eabi-gcc` for Cortex-M4 and links into a whole firmware (52 KB flash with two fonts, 45 KB RAM) against a stand-in HAL; **not yet run on a board.**

## Step 1: CubeMX settings

| Peripheral | Setting |
|---|---|
| SPI1 | Mode: Transmit Only Master, 8 bit, CPOL low, CPHA 1 edge, prescaler for 20 to 40 MHz |
| SPI1 DMA | add **SPI1_TX**, normal mode, byte width; NVIC: DMA stream interrupt **on** |
| I2C1 | Fast mode 400 kHz (for the touch chip) |
| GPIO outputs | user labels **LCD_CS**, **LCD_DC**, **LCD_RST** (push pull, high speed), start level high |
| SysTick | normal HAL 1 ms tick (used as the clock) |

Example pins on an STM32F411 "Black Pill": SPI1 SCK PA5, MOSI PA7; LCD_CS PA4, LCD_DC PB0, LCD_RST PB1; I2C1 SCL PB6, SDA PB7. Full tables: [07-wiring.md](07-wiring.md).

## Step 2: add zerolag-ui to the project

1. Copy the folder `zerolag-ui/src` into your project, for example as `Middlewares/zerolag-ui/src`.
2. Project **Properties > C/C++ General > Paths and Symbols > Includes**: add `Middlewares/zerolag-ui/src` and `.../src/drivers`.
3. **Source Location**: add the `Middlewares` folder so the `.c` files are built.
4. Copy `ports/stm32-hal/zl_ui_stm32.c` into `Core/Src/`.
5. Optional, to save flash: in **Symbols** add `ZL_UI_FONT_28=0`, `ZL_UI_FONT_40=0`.

## Step 3: the port file

`Core/Src/zl_ui_stm32.c` (change `hspi1` / `hi2c1` if you used others):

```c
/* zl_ui_stm32.c: zerolag-ui on STM32 with the ST HAL. Display on SPI (DMA), touch on I2C
 * (FT6206/FT6336) or SPI (XPT2046). Copy this file into your CubeIDE project and set the
 * handles and pins below to the ones CubeMX made for you.
 * Status: compile-checked with arm-none-eabi-gcc against a stand-in HAL header; not yet run
 * on a board. */
#include "main.h"            /* CubeMX: HAL, pin names, hspi1, hi2c1 */
#include "zerolag_ui.h"

extern SPI_HandleTypeDef hspi1;
extern I2C_HandleTypeDef hi2c1;
#define LCD_SPI   (&hspi1)
#define TOUCH_I2C (&hi2c1)
#define LCD_CS(v) HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, (v) ? GPIO_PIN_SET : GPIO_PIN_RESET)
#define LCD_DC(v) HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, (v) ? GPIO_PIN_SET : GPIO_PIN_RESET)

#define W 240
#define H 320
#define ROWS 20

static uint16_t buf_a[W * ROWS], buf_b[W * ROWS];   /* two buffers: draw one while DMA sends the other */
static uint8_t pool[24 * 1024];
static zl_ui_display disp;
static zl_ui_lcd lcd;
static zl_ui_i2c_touch touch;
static volatile int dma_busy;

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *h) { if (h == LCD_SPI) { LCD_CS(1); dma_busy = 0; } }

static void lcd_cmd(void *u, uint8_t c, const uint8_t *d, size_t n)
{
	(void)u;
	while (dma_busy) {}
	LCD_CS(0);
	LCD_DC(0); HAL_SPI_Transmit(LCD_SPI, &c, 1, 10);
	LCD_DC(1); if (n) HAL_SPI_Transmit(LCD_SPI, (uint8_t *)d, (uint16_t)n, 10);
	LCD_CS(1);
}
static void lcd_pixels(void *u, const void *px, size_t bytes)
{
	(void)u;
	while (dma_busy) {}
	LCD_CS(0); LCD_DC(1);
	dma_busy = 1;
	HAL_SPI_Transmit_DMA(LCD_SPI, (uint8_t *)px, (uint16_t)bytes);   /* CS goes high in the callback */
}
static void wait_buf(zl_ui_display *d, const void *px) { (void)d; (void)px; while (dma_busy) {} }
static void wait_ms(uint32_t ms) { HAL_Delay(ms); }

static int i2c_read(void *u, uint8_t addr, uint16_t reg, uint8_t reg_len, uint8_t *b, size_t n)
{
	(void)u;
	return HAL_I2C_Mem_Read(TOUCH_I2C, (uint16_t)(addr << 1), reg, reg_len == 2 ? I2C_MEMADD_SIZE_16BIT : I2C_MEMADD_SIZE_8BIT, b, (uint16_t)n, 10) != HAL_OK;
}

void zl_ui_stm32_start(void)
{
#ifdef LCD_RST_Pin                       /* CubeMX pin with the user label LCD_RST */
	HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_RESET); HAL_Delay(10);
	HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_SET); HAL_Delay(120);
#endif
	LCD_CS(1);
	lcd.bus.cmd = lcd_cmd; lcd.bus.pixels = lcd_pixels; lcd.bus.delay_ms = wait_ms;
	lcd.type = ZL_UI_LCD_ST7789; lcd.invert = 1; lcd.w = W; lcd.h = H;
	zl_ui_lcd_init(&lcd);
	touch.read = i2c_read;
	touch.cal.raw_x0 = 0; touch.cal.raw_x1 = W - 1; touch.cal.raw_y0 = 0; touch.cal.raw_y1 = H - 1;
	touch.cal.w = W; touch.cal.h = H;
	disp.w = W; disp.h = H; disp.fmt = ZL_UI_FMT_RGB565_SWAP;
	disp.buf = buf_a; disp.buf2 = buf_b; disp.buf_px = W * ROWS;
	disp.flush = zl_ui_lcd_flush; disp.wait = wait_buf; disp.user = &lcd;
	zl_ui_init(&disp, pool, sizeof pool);
}

/* Call from the while (1) loop in main.c. */
void zl_ui_stm32_loop(void)
{
	static bool was;
	zl_coord x, y;
	bool down = zl_ui_ft6x06_read(&touch, &x, &y);
	if (down || was) zl_ui_pointer(x, y, down);
	was = down;
	zl_ui_tick(HAL_GetTick());
}
```

How the DMA works here: `lcd_pixels` starts `HAL_SPI_Transmit_DMA` and returns; zerolag-ui draws the next strip into the other buffer; `wait_buf` waits until the DMA done callback cleared `dma_busy`. A strip must stay under 65,535 bytes (HAL size limit): 240 x 20 rows x 2 bytes = 9,600.

If you already have a `HAL_SPI_TxCpltCallback` in your project, merge the two.

## Step 4: main.c

Add this in `main.c` (inside the `USER CODE` blocks) and call `app_ui()` after the `MX_..._Init()` calls:

```c
/* What to add to CubeMX's main.c (inside the USER CODE blocks). */
#include "zerolag_ui.h"
void zl_ui_stm32_start(void);
void zl_ui_stm32_loop(void);

void app_ui(void)               /* call after MX_..._Init() */
{
	zl_ui_stm32_start();
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 8, 8);
	zl_ui_label_create(s, "Motor speed");
	zl_ui_slider_create(s, 0, 3000, 1200);
	zl_ui_button_create(s, "Start");
	for (;;) zl_ui_stm32_loop();
}
```

## Step 4b: DMA2D (STM32F429, F469, F7, H7, L4R/L4S, U5)

If your chip has DMA2D (Chrom-ART), let it do the big fills and images. Copy `ports/stm32-hal/zl_ui_dma2d.c` and `.h` into the project and add two lines before `zl_ui_init()`:

```c
__HAL_RCC_DMA2D_CLK_ENABLE();
disp.gpu = zl_ui_dma2d_gpu();
```

Use `ZL_UI_FMT_RGB565` (not `_SWAP`) for the buffer, or the CPU keeps drawing everything. On F7 / H7 with the data cache on, add `-DZL_UI_DMA2D_CACHE_CLEAN(a,n)=SCB_CleanInvalidateDCache_by_Addr((void*)(a),(int32_t)(n))`. Not yet tested on a board: see [docs/gpu.md](../docs/gpu.md).

## Step 5: XPT2046 instead of a capacitive touch

Use the XPT2046 part of [01-generic-mcu.md](01-generic-mcu.md) with a second SPI (or the same SPI at 2 MHz with its own CS): `zl_ui_xpt2046 touch` with an `xfer` that uses `HAL_SPI_TransmitReceive`, and call `zl_ui_xpt2046_read` in `zl_ui_stm32_loop`.

## Step 6: other touch chips

| Chip | Function | I2C address |
|---|---|---|
| FT6206, FT6236, FT6336 | `zl_ui_ft6x06_read` | 0x38 |
| GT911 | `zl_ui_gt911_read` | 0x5D (or 0x14) |
| CST816S | `zl_ui_cst816_read` | 0x15 |

The `i2c_read` function in the port works for all of them (it handles 16-bit register addresses for the GT911).
