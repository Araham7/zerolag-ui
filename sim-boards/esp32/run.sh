#!/usr/bin/env bash
# run.sh: zerolag-ui and LVGL 9.6.1, the same benchmark screen (bench/), built with ESP-IDF
# (the real xtensa-esp32-elf-gcc, -O2) and run on Espressif's own QEMU for the ESP32.
# QEMU runs with -icount 0: every instruction takes 1 ns of the board's time, so the times
# printed are instructions executed, not the speed of a real ESP32.
# Needs: ESP-IDF 5.4 (. export.sh done) and its QEMU: python $IDF_PATH/tools/idf_tools.py install qemu-xtensa
set -euo pipefail
cd "$(dirname "$0")"
export IDF_COMPONENT_MANAGER=0
LV=$(../../bench/fetch-lvgl.sh)
OUT=${OUT:-/tmp/zerolag-ui-esp32}
for b in zlui lvgl; do
	idf.py -B "$OUT/$b" -DBENCH=$b -DLVGL_DIR="$LV" build > "$OUT-$b-build.log" 2>&1 || { tail -20 "$OUT-$b-build.log"; exit 1; }
	idf.py -B "$OUT/$b" size 2>/dev/null | grep -E "Flash Code|Flash Data|DRAM  |Total image" | tr -s ' │' ' '
	(cd "$OUT/$b" && esptool.py --chip esp32 merge_bin --fill-flash-size 4MB -o flash.bin @flash_args > /dev/null 2>&1)
	log="$OUT-$b-run.log"
	timeout 900 qemu-system-xtensa -M esp32 -m 4M -nographic -icount shift=0 \
		-drive file="$OUT/$b/flash.bin",if=mtd,format=raw \
		-global driver=timer.esp32.timg,property=wdt_disable,value=true > "$log" 2>&1 &
	q=$!
	until grep -q "BENCH_DONE" "$log"; do kill -0 $q 2> /dev/null || { tail -20 "$log"; exit 1; }; sleep 2; done
	kill $q; grep "240x320" "$log" | head -1
done
