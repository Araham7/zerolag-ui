# Bare-metal ATmega328P build of zerolag-ui-lite (needs gcc-avr + avr-libc).
MCU ?= atmega328p
F_CPU ?= 16000000UL
CC := avr-gcc
CFLAGS := -mmcu=$(MCU) -DF_CPU=$(F_CPU) -Os -flto -std=gnu99 -Wall -Wextra -ffunction-sections -fdata-sections -I../../src -I../../sim
SRC := main.c ../../src/zl_lite.c ../../src/zll_font.c
zll-uno.hex: zll-uno.elf
	avr-objcopy -O ihex -R .eeprom $< $@
zll-uno.elf: $(SRC)
	$(CC) $(CFLAGS) $(SRC) -Wl,--gc-sections -o $@
	avr-size --mcu=$(MCU) -C $@ || avr-size $@
clean:
	rm -f zll-uno.elf zll-uno.hex
