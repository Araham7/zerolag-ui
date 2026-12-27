/* zl_ui_ppa.h: use the ESP32-P4 PPA (Pixel-Processing Accelerator) with zerolag-ui.
 *
 * PPA does big plain fills and blends images onto the draw buffer; the CPU keeps
 * rounded corners, text and shapes. Needs ESP-IDF 5.3 or newer and an ESP32-P4.
 *
 *   disp.buf = heap_caps_aligned_calloc(64, 1, bytes, MALLOC_CAP_DMA | MALLOC_CAP_SPIRAM);
 *   disp.gpu = zl_ui_ppa_gpu(bytes);        // before zl_ui_init(); bytes = size of disp.buf
 *
 * PPA wants the draw buffer aligned to 64 bytes and its size a multiple of 64.
 * Status: written from the ESP-IDF PPA documentation; NOT yet built with ESP-IDF and
 * NOT run on an ESP32-P4. Treat it as a first version until it is tested on a board. */
#ifndef ZL_UI_PPA_H
#define ZL_UI_PPA_H
#include "zl_ui.h"
const zl_ui_gpu *zl_ui_ppa_gpu(size_t buf_bytes);   /* NULL if the PPA could not start */
#endif
