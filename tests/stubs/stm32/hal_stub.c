/* Empty HAL functions so a whole STM32 firmware can be linked to measure flash and RAM. */
#include "main.h"
SPI_HandleTypeDef hspi1; I2C_HandleTypeDef hi2c1; GPIO_TypeDef g; GPIO_TypeDef *LCD_CS_GPIO_Port = &g, *LCD_DC_GPIO_Port = &g, *LCD_RST_GPIO_Port = &g;
void HAL_GPIO_WritePin(GPIO_TypeDef *a, uint16_t b, GPIO_PinState c) { (void)a; (void)b; (void)c; }
HAL_StatusTypeDef HAL_SPI_Transmit(SPI_HandleTypeDef *a, uint8_t *b, uint16_t c, uint32_t d) { (void)a; (void)b; (void)c; (void)d; return HAL_OK; }
HAL_StatusTypeDef HAL_SPI_Transmit_DMA(SPI_HandleTypeDef *a, uint8_t *b, uint16_t c) { (void)a; (void)b; (void)c; return HAL_OK; }
HAL_StatusTypeDef HAL_I2C_Mem_Read(I2C_HandleTypeDef *a, uint16_t b, uint16_t c, uint16_t d, uint8_t *e, uint16_t f, uint32_t g2) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g2; return HAL_ERROR; }
void HAL_Delay(uint32_t a) { (void)a; }
uint32_t HAL_GetTick(void) { return 0; }
void app_ui(void);
int main(void) { app_ui(); return 0; }
