#pragma once
#include "Arduino.h"
struct TFT_eSPI {
	void init() {} void setRotation(int) {} void startWrite() {} void endWrite() {}
	void setAddrWindow(int32_t, int32_t, int32_t, int32_t) {} void pushColors(uint16_t *, uint32_t, bool) {}
	bool getTouch(uint16_t *x, uint16_t *y) { *x = 10; *y = 10; return false; }
};
