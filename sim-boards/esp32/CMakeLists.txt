# zerolag-ui (or LVGL 9.6.1, for the comparison) on an ESP32, run on Espressif's QEMU.
# Build with: idf.py -DBENCH=zlui build   or   idf.py -DBENCH=lvgl -DLVGL_DIR=<path> build
cmake_minimum_required(VERSION 3.16)
set(BENCH "zlui" CACHE STRING "zlui or lvgl")
set(LVGL_DIR "" CACHE PATH "LVGL source, from bench/fetch-lvgl.sh")
set(COMPONENTS main)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(zerolag-ui-esp32-bench)
