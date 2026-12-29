# zerolag-ui: build the library and the host simulator programs.
#   make            -> libzerolag-ui.a + examples (host)
#   make test       -> run tests (core + lite edition)
#   make screens    -> write gallery screenshots to screenshots/ (full + lite)
#   make test-gpu   -> OpenGL ES 2 renderer vs CPU, page by page (needs EGL + GLES2, e.g. Mesa)
CC      ?= cc
AR      ?= ar
CFLAGS  ?= -O2
CFLAGS  += -std=c99 -Wall -Wextra -Wno-missing-field-initializers -Isrc -Iports/sim
LDLIBS  += -lm

SRC  := $(wildcard src/*.c) $(wildcard src/fonts/*.c) $(wildcard src/drivers/*.c)
OBJ  := $(patsubst %.c,build/%.o,$(SRC))
SIM  := build/ports/sim/zl_ui_sim.o
EX   := $(patsubst demos/%.c,build/%,$(wildcard demos/*.c))
TST  := $(patsubst tests/%.c,build/%,$(wildcard tests/*.c))

all: build/libzerolag-ui.a $(EX) $(TST)

build/%.o: %.c src/zl_ui.h src/zl_ui_icons.h src/zl_ui_conf.h src/zl_ui_int.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Isrc -c $< -o $@

build/libzerolag-ui.a: $(OBJ)
	$(AR) rcs $@ $^

# fonts made by tools/google-font.py, for the demo and the shaping test only
GF := $(wildcard demos/fonts/*.c)
build/google_fonts: demos/google_fonts.c $(GF) build/libzerolag-ui.a $(SIM)
	$(CC) $(CFLAGS) $< $(GF) $(SIM) build/libzerolag-ui.a -o $@ $(LDLIBS)
build/test_shape: tests/test_shape.c $(GF) build/libzerolag-ui.a $(SIM)
	$(CC) $(CFLAGS) -Idemos $< $(GF) $(SIM) build/libzerolag-ui.a -o $@ $(LDLIBS)

build/%: demos/%.c build/libzerolag-ui.a $(SIM)
	$(CC) $(CFLAGS) $< $(SIM) build/libzerolag-ui.a -o $@ $(LDLIBS)

build/%: tests/%.c build/libzerolag-ui.a $(SIM)
	$(CC) $(CFLAGS) $< $(SIM) build/libzerolag-ui.a -o $@ $(LDLIBS)

LITE := $(wildcard lite/src/*.c) lite/sim/zll_sim.c
build/lite-gallery: lite/sim/lite-gallery.c $(LITE) lite/src/zl_lite.h lite/src/zll_int.h lite/sim/screens.h lite/sim/screens2.h lite/sim/screens3.h lite/sim/screens4.h lite/sim/screens5.h lite/sim/icon_tables.h
	@mkdir -p build
	$(CC) -O2 -std=c99 -Wall -Ilite/src -Ilite/sim lite/sim/lite-gallery.c $(LITE) -o $@

test: all build/lite-gallery
	@mkdir -p build/tmp
	@echo "== every file as gnu99 (ESP-IDF, STM32) and gnu2x (new compilers)"; for s in gnu99 gnu2x; do for f in src/*.c src/drivers/*.c lite/src/*.c; do $(CC) -std=$$s -Wall -Wextra -Wno-missing-field-initializers -Werror -Isrc -Ilite/src -fsyntax-only $$f || exit 1; done; done
	@for t in $(TST); do echo "== $$t"; $$t || exit 1; done
	@echo "== build/lite-gallery"; build/lite-gallery build/tmp
	@if command -v python3 >/dev/null; then echo "== tests/svg-icons-test.py"; python3 tests/svg-icons-test.py; else echo "no python3: tools/svg-icons.py not tested"; fi
	@if command -v python3 >/dev/null; then echo "== tests/codes-test.py"; python3 tests/codes-test.py; echo "== tests/pics-test.py"; python3 tests/pics-test.py; fi

screens: all build/lite-gallery
	@mkdir -p screenshots build/tmp
	build/gallery screenshots
	build/themes screenshots
	build/shell screenshots
	build/icons screenshots
	build/panel screenshots
	build/drive screenshots
	build/codes screenshots
	build/looks screenshots
	build/more screenshots
	build/grid screenshots
	build/google_fonts screenshots
	build/svg_icons screenshots
	build/notices screenshots build/tmp
	-ffmpeg -v error -y -framerate 12.5 -i build/tmp/f%03d.png -vf "split[a][b];[a]palettegen[p];[b][p]paletteuse" screenshots/notices.gif
	build/hello screenshots/hello.png
	build/test_lcd build/tmp && cp build/tmp/gc9a01-round.png screenshots/driver-gc9a01-round.png && cp build/tmp/st7796-rot0.png screenshots/driver-st7796.png
	build/test_clip build/tmp && cp build/tmp/clip-round.png screenshots/clip-round.png
	build/lite-gallery screenshots

GL_LIBS ?= -lEGL -lGLESv2
GLES2 := ports/gles2/gpu-test.c ports/gles2/zl_ui_gles2.c ports/gles2/zl_ui_egl.c ports/sim/zl_ui_sim.c
build/gpu-test: $(GLES2) ports/gles2/zl_ui_gles2.h ports/gles2/zl_ui_egl.h demos/gallery.c demos/languages.c build/libzerolag-ui.a
	$(CC) $(CFLAGS) -Iports/gles2 $(GLES2) build/libzerolag-ui.a -o $@ $(GL_LIBS) $(LDLIBS)

test-gpu: build/gpu-test
	@mkdir -p build/gpu
	build/gpu-test build/gpu

clean:
	rm -rf build
.PHONY: all test screens clean test-gpu
