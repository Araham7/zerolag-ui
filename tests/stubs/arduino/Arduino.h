/* Stand-in for Arduino.h so the examples can be compile-checked on a PC. Not a real core. */
#pragma once
#include <stdint.h>
#include <stddef.h>
#define LOW 0
#define HIGH 1
#define OUTPUT 1
#define INPUT 0
#define INPUT_PULLUP 2
#define A0 14
#define PROGMEM
#define PSTR(s) (s)
inline int digitalRead(int) { return 1; }
inline int analogRead(int) { return 512; }
#define MSBFIRST 1
#define SPI_MODE0 0
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline void delay(unsigned long) {}
inline unsigned long millis() { static unsigned long t; return t += 5; }
void setup();
void loop();
