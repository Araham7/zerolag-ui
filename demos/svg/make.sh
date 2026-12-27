#!/bin/sh
# Makes the icon files of demos/svg_icons.c again from the SVG drawings in this folder.
# make.sh [DIR]: write them to DIR. Part of zerolag-ui. (c) 2026 Araham Abeddin
set -e
cd "$(dirname "$0")/../.."
D=${1:-demos/svg} S=demos/svg L="Drawn for zerolag-ui, (c) 2026 Araham Abeddin"
tools/svg-icons.py own_icons 16,24,32 $S/drop.svg $S/thermo.svg $S/fan.svg $S/lamp.svg $S/valve.svg $S/battery.svg \
	$S/signal.svg $S/tank.svg --out "$D" --license "$L"
tools/svg-icons.py own_color 48 $S/weather.svg $S/sprout.svg --color --out "$D" --license "$L"
