#!/usr/bin/env bash
# run.sh: zerolag-ui and LVGL 9.6.1, the same benchmark screen (bench/), built with the real
# arm-none-eabi-gcc for a Cortex-M4 (the core of the STM32F4) and run on QEMU's MPS2 AN386
# board. QEMU runs with -icount 0: every instruction takes 1 ns of the board's time, so the
# times printed are instructions executed (exact count), not the speed of a real chip.
# Needs: gcc-arm-none-eabi libnewlib-arm-none-eabi qemu-system-arm git
set -euo pipefail
cd "$(dirname "$0")"
ROOT=../..
LV=$($ROOT/bench/fetch-lvgl.sh)
OUT=${OUT:-/tmp/zerolag-ui-cm4}
mkdir -p "$OUT"
CC=arm-none-eabi-gcc
ARCH="-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard"
CFL="$ARCH -O2 -std=gnu99 -w -ffunction-sections -fdata-sections -DLV_MEM_SIZE=65536"      # the two libraries
CF="$CFL -DBENCH_BOARD -DW=240 -DH=320 -DDEPTH=16 -DPOOL_KB=64"                             # the benchmark program
LF="$ARCH -T an386.ld -nostartfiles --specs=nano.specs -u _printf_float -Wl,--gc-sections"
if [ ! -f "$OUT/lvgl.a" ]; then
	mkdir -p "$OUT/lv"
	find "$LV/src" -name '*.c' | xargs -P "$(nproc)" -I{} sh -c 'o='"$OUT/lv"'/$(echo {} | md5sum | cut -c1-12).o; '"$CC $CFL"' -DLV_CONF_INCLUDE_SIMPLE -DLV_COLOR_DEPTH=16 -I'"$ROOT/bench"' -I'"$LV"' -c {} -o $o'
	arm-none-eabi-ar rcs "$OUT/lvgl.a" "$OUT"/lv/*.o
fi
rm -rf "$OUT/zl"; mkdir -p "$OUT/zl"
for f in $ROOT/src/*.c $ROOT/src/fonts/font_*.c; do $CC $CFL -I$ROOT/src -c "$f" -o "$OUT/zl/$(basename "$f" .c).o"; done
arm-none-eabi-ar rcs "$OUT/zlui.a" "$OUT"/zl/*.o
$CC $CF -I$ROOT/src $ROOT/bench/bench_zlui.c platform.c "$OUT/zlui.a" $LF -lm -o "$OUT/zlui.elf"
$CC $CF -DLV_CONF_INCLUDE_SIMPLE -DLV_COLOR_DEPTH=16 -I$ROOT/bench -I"$LV" $ROOT/bench/bench_lvgl.c platform.c "$OUT/lvgl.a" $LF -lm -o "$OUT/lvgl.elf"
for t in zlui lvgl; do
	arm-none-eabi-size "$OUT/$t.elf" | tail -1 | awk -v t=$t '{printf "%s: flash %d B (code + constants), RAM %d B (data + bss, with a 64 KB UI pool)\n", t, $1 + $2, $2 + $3}'
	timeout 600 qemu-system-arm -M mps2-an386 -nographic -monitor none -serial stdio -semihosting-config enable=on,target=native -icount shift=0 -kernel "$OUT/$t.elf"
done
