#pragma once
#include "Arduino.h"
struct TwoWire { void begin() {} void setClock(uint32_t) {} void beginTransmission(uint8_t) {} size_t write(uint8_t) { return 1; }
	size_t write(const uint8_t *, size_t n) { return n; } uint8_t endTransmission(bool = true) { return 0; }
	uint8_t requestFrom(uint8_t, uint8_t n) { left = n; return n; } int available() { return left; }
	int read() { if (!left) return -1; left--; return 0; } int left = 0; };
static TwoWire Wire;
