# Build the ZeroLag OS port. ZEROLAG = path of a zerolag-os checkout.
ZEROLAG ?= ../../../zerolag-os
CROSS_COMPILE ?= aarch64-linux-gnu-
CC := $(CROSS_COMPILE)gcc
PROTO := $(ZEROLAG)/architecture/compositor/protocol
CFLAGS ?= -O2
CFLAGS += -std=gnu99 -Wall -Wextra -I../../src -I. -I$(PROTO)
LIB := $(wildcard ../../src/*.c ../../src/fonts/*.c ../../src/drivers/*.c)
zerolag-ui-example: example.c zl_ui_zerolag.c $(LIB) $(PROTO)/libzl-display.a
	$(CC) $(CFLAGS) $^ -o $@ -static -lm
$(PROTO)/libzl-display.a:
	$(MAKE) -C $(PROTO) CROSS_COMPILE=$(CROSS_COMPILE) libzl-display.a
clean:
	rm -f zerolag-ui-example

# Host test: the port against a stand-in compositor on this PC (no ZeroLag kernel needed).
host-test: host-test.c zl_ui_zerolag.c ../sim/zl_ui_sim.c $(LIB) $(PROTO)/libzl-display.c
	cc -O2 -std=gnu99 -Wall -Wextra -I../../src -I. -I../sim -I$(PROTO) -I$(PROTO)/zl $^ -o $@ -lm
	./host-test zerolag-host-test.png
