/* zll_sim.h: zerolag-ui-lite on a PC: keeps a 1-bit copy of the OLED and saves PNGs. */
#ifndef ZLL_SIM_H
#define ZLL_SIM_H
#include "zl_lite.h"
typedef struct { zll_display disp; uint8_t ram[8][128]; unsigned bytes; } zll_sim;
void zll_sim_open(zll_sim *s, uint8_t w, uint8_t h);
int  zll_sim_png(const zll_sim *s, const char *path, int scale);   /* looks like a white OLED */
#endif
