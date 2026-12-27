# ESP-IDF project: zerolag-ui on an ESP32 with an ILI9341 + XPT2046 SPI screen.
cmake_minimum_required(VERSION 3.16)
# The zerolag-ui folder itself is the component (its folder name, zerolag-ui, is the component name).
set(EXTRA_COMPONENT_DIRS ${CMAKE_CURRENT_LIST_DIR}/../../..)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(zerolag_ui_esp32)
