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
