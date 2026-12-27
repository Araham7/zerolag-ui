/* Stand-in for a CubeMX main.h + HAL, only to compile-check the STM32 port. */
#pragma once
#include <stdint.h>
typedef struct { int x; } SPI_HandleTypeDef;
typedef struct { int x; } I2C_HandleTypeDef;
typedef struct { int x; } GPIO_TypeDef;
typedef enum { HAL_OK = 0, HAL_ERROR } HAL_StatusTypeDef;
typedef enum { GPIO_PIN_RESET = 0, GPIO_PIN_SET } GPIO_PinState;
#define I2C_MEMADD_SIZE_8BIT 1
#define I2C_MEMADD_SIZE_16BIT 2
extern GPIO_TypeDef *LCD_CS_GPIO_Port, *LCD_DC_GPIO_Port, *LCD_RST_GPIO_Port;
#define LCD_RST_Pin 4
#define LCD_CS_Pin 1
#define LCD_DC_Pin 2
void HAL_GPIO_WritePin(GPIO_TypeDef *, uint16_t, GPIO_PinState);
HAL_StatusTypeDef HAL_SPI_Transmit(SPI_HandleTypeDef *, uint8_t *, uint16_t, uint32_t);
HAL_StatusTypeDef HAL_SPI_Transmit_DMA(SPI_HandleTypeDef *, uint8_t *, uint16_t);
HAL_StatusTypeDef HAL_I2C_Mem_Read(I2C_HandleTypeDef *, uint16_t, uint16_t, uint16_t, uint8_t *, uint16_t, uint32_t);
void HAL_Delay(uint32_t);
uint32_t HAL_GetTick(void);
