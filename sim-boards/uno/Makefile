# Uno (ATmega328P) on simavr: real avr-gcc build, cycle-exact timing.
# Needs: gcc-avr avr-libc simavr libsimavr-dev zlib (Debian/Ubuntu packages).
LITE := ../../lite/src
CFLAGS_AVR := -mmcu=atmega328p -DF_CPU=16000000UL -Os -flto -std=gnu99 -Wall -Wextra -ffunction-sections -fdata-sections -I$(LITE)
all: bench.elf panel.elf uno-sim
bench.elf: bench.c $(wildcard $(LITE)/*.c) ../../lite/sim/screens.h
	avr-gcc $(CFLAGS_AVR) bench.c $(wildcard $(LITE)/*.c) -Wl,--gc-sections -o $@
	avr-size -C --mcu=atmega328p $@ 2>/dev/null || avr-size $@
panel.elf: panel.c $(wildcard $(LITE)/*.c) ../../lite/sim/screens4.h ../../lite/sim/screens5.h
	avr-gcc $(CFLAGS_AVR) panel.c $(wildcard $(LITE)/*.c) -Wl,--gc-sections -o $@
	avr-size -C --mcu=atmega328p $@ 2>/dev/null || avr-size $@
uno-sim: uno-sim.c
	cc -O2 -Wall -I/usr/include/simavr -I/usr/include/simavr/parts uno-sim.c -o $@ -lsimavr -lsimavrparts -lelf -lz
clean:
	rm -f bench.elf panel.elf uno-sim
