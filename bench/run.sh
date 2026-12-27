#!/usr/bin/env bash
# run.sh: build both toolkits the same way (-O2, same draw buffer) and run the comparison.
set -euo pipefail
cd "$(dirname "$0")"
LV=$(./fetch-lvgl.sh)
OUT=${OUT:-/tmp/zerolag-ui-bench}
mkdir -p "$OUT"
CF="-O2 -std=gnu99 -w"
for cfg in "240 320 16" "480 800 32" "1080 2340 32"; do
	set -- $cfg; W=$1; H=$2; D=$3
	tag=${W}x${H}-$D
	if [ ! -f "$OUT/lvgl-$D.a" ]; then
		rm -rf "$OUT/lv-$D"; mkdir -p "$OUT/lv-$D"
		find "$LV/src" -name '*.c' | xargs -P "$(nproc)" -I{} sh -c 'o='"$OUT/lv-$D"'/$(echo {} | md5sum | cut -c1-12).o; cc '"$CF"' -DLV_CONF_INCLUDE_SIMPLE -DLV_COLOR_DEPTH='"$D"' -I. -I'"$LV"' -c {} -o $o'
		ar rcs "$OUT/lvgl-$D.a" "$OUT"/lv-$D/*.o
	fi
	cc $CF -DW=$W -DH=$H -DDEPTH=$D -DLV_CONF_INCLUDE_SIMPLE -DLV_COLOR_DEPTH=$D -I. -I"$LV" bench_lvgl.c "$OUT/lvgl-$D.a" -lm -o "$OUT/b-lvgl-$tag"
	if [ "$tag" = "240x320-16" ]; then   # rebuild zerolag-ui each run (it is small)
		rm -rf "$OUT/zl"; mkdir -p "$OUT/zl"
		for f in ../src/*.c ../src/fonts/*.c; do cc $CF -I../src -I../src -c "$f" -o "$OUT/zl/$(basename "$f" .c).o"; done
		ar rcs "$OUT/zlui.a" "$OUT"/zl/*.o
	fi
	cc $CF -DW=$W -DH=$H -DDEPTH=$D -I../src bench_zlui.c "$OUT/zlui.a" -lm -o "$OUT/b-zlui-$tag"
	"$OUT/b-lvgl-$tag"; "$OUT/b-zlui-$tag"
done
