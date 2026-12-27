#!/usr/bin/env bash
# fetch-lvgl.sh: download LVGL (only for the speed comparison, never copied into this repo).
# LVGL: https://lvgl.io, MIT license, (c) LVGL Kft. We only build it and call its public API.
set -euo pipefail
VER="${LVGL_VER:-9.6.1}"
DST="${LVGL_DIR:-$HOME/.cache/zerolag-ui-bench/lvgl-$VER}"
if [ -f "$DST/lvgl.h" ]; then echo "$DST"; exit 0; fi
mkdir -p "$(dirname "$DST")"
git clone -q --depth 1 --branch "v$VER" https://github.com/lvgl/lvgl "$DST"
echo "$DST"
