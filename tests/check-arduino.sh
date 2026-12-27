#!/usr/bin/env bash
# Compile every Arduino example on the PC against stand-in Arduino headers, and run its
# setup() and loop(). This checks our API use; it does not replace a real board.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/arduino
make -s build/libzerolag-ui.a
for ino in examples/*/*.ino; do
	n=$(basename "$ino" .ino)
	g++ -std=gnu++11 -O1 -Wall -Wno-unused-parameter -Itests/stubs/arduino -Isrc -x c++ "$ino" -x c++ tests/stubs/arduino/main.cpp -x none build/libzerolag-ui.a -lm -o "build/arduino/$n"
	"build/arduino/$n" && echo "ok   $n"
done
for ino in lite/examples/*/*.ino; do
	n=$(basename "$ino" .ino)
	for c in lite/src/*.c; do gcc -std=c99 -O1 -Wall -Wextra -c "$c" -o "build/arduino/lite-$(basename "$c" .c).o"; done
	g++ -std=gnu++11 -O1 -Wall -Wno-unused-parameter -Itests/stubs/arduino -Ilite/src -x c++ "$ino" -x c++ tests/stubs/arduino/main.cpp -x none build/arduino/lite-*.o -o "build/arduino/$n"
	"build/arduino/$n" && echo "ok   $n (lite)"
done
