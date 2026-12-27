# zerolag-ui Linux framebuffer port. Cross build: make CC=aarch64-linux-gnu-gcc
CC ?= cc
CFLAGS ?= -O2
CFLAGS += -std=gnu99 -Wall -Wextra -I../../src -I.
LIB := $(wildcard ../../src/*.c ../../src/fonts/*.c ../../src/drivers/*.c)
zerolag-ui-fb: example.c zl_ui_linux_fb.c $(LIB)
	$(CC) $(CFLAGS) $^ -o $@ -lm
clean:
	rm -f zerolag-ui-fb
