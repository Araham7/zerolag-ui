/* Runs setup() and a few loop() calls of a sketch against the stand-in headers. */
#include "Arduino.h"
int main() { setup(); for (int i = 0; i < 50; i++) loop(); return 0; }
