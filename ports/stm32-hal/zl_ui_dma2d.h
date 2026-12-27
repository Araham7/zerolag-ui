/* zl_ui_dma2d.h: use the STM32 DMA2D (Chrom-ART) 2D engine with zerolag-ui.
 *
 * DMA2D does big plain fills, image copies, format changes and alpha blending while the
 * CPU only sets registers. Rounded corners, text and shapes stay on the CPU.
 * Chips with DMA2D: STM32F42x/F43x, F469/F479, F7, H7, L4R/L4S, U5 (not F1/F3/G0/G4).
 *
 *   RCC->AHB1ENR |= RCC_AHB1ENR_DMA2DEN;    // or __HAL_RCC_DMA2D_CLK_ENABLE()
 *   disp.gpu = zl_ui_dma2d_gpu();           // before zl_ui_init()
 *
 * With a data cache (F7, H7), clean the draw buffer before DMA2D reads it: define
 * ZL_UI_DMA2D_CACHE_CLEAN(addr, bytes) to SCB_CleanInvalidateDCache_by_Addr(...).
 * RGB565_SWAP buffers stay on the CPU (DMA2D has no byte swap on most chips). */
#ifndef ZL_UI_DMA2D_H
#define ZL_UI_DMA2D_H
#include "zl_ui.h"
const zl_ui_gpu *zl_ui_dma2d_gpu(void);
#endif
