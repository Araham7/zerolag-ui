#!/bin/sh
# Copyright (c) 2026 Araham Abeddin. Part of zerolag-ui.
# Make the fonts of demos/google_fonts.c again (needs the internet): only that file's characters.
set -e
cd "$(dirname "$0")/../.."
mk() { python3 tools/google-font.py "$@" --text demos/google_fonts.c --out demos/fonts; }
jobs=""
mk "Poppins" 14 16 20 --script latin,deva & jobs="$jobs $!"
mk "Poppins" 28 --weight 600 --script latin & jobs="$jobs $!"
mk "Pacifico" 36 --script latin & jobs="$jobs $!"
mk "Bebas Neue" 48 --script latin & jobs="$jobs $!"
mk "JetBrains Mono" 20 --script latin & jobs="$jobs $!"
mk "Rozha One" 32 --script deva & jobs="$jobs $!"
mk "Tiro Bangla" 28 --script beng & jobs="$jobs $!"
mk "Gulzar" 28 --script arab & jobs="$jobs $!"
mk "Ramabhadra" 28 --script telu & jobs="$jobs $!"
mk "Tiro Kannada" 28 --script knda & jobs="$jobs $!"
for j in $jobs; do wait "$j"; done
