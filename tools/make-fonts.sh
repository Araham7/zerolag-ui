#!/bin/sh
# make-fonts.sh: make all script fonts of src/fonts/ again from their .ttf files.
# Needs Python 3 with fonttools and freetype-py (pip install fonttools freetype-py), only on your PC.
# Font folders: NOTO (default /usr/share/fonts/truetype/noto, Debian/Ubuntu package fonts-noto-core)
# and DEJAVU (default /usr/share/fonts/truetype/dejavu). The fonts keep their own licenses.
set -e
NOTO=${NOTO:-/usr/share/fonts/truetype/noto}
DEJAVU=${DEJAVU:-/usr/share/fonts/truetype/dejavu}
OUT=${OUT:-src/fonts}
T=tools/make-script-font.py
mk() { # ttf script name px...
	ttf=$1; sc=$2; nm=$3; shift 3
	for px in "$@"; do python3 $T "$ttf" $px zl_ui_font_${nm}_$px $sc > $OUT/script_${nm}_$px.c; done
}
mk $NOTO/NotoSansDevanagari-Regular.ttf deva deva 14 16 20 28
mk $NOTO/NotoSansBengali-Regular.ttf    beng beng 14 16 20 28
mk $NOTO/NotoNaskhArabic-Regular.ttf    arab arab 14 16 20 28
mk $NOTO/NotoNastaliqUrdu-Regular.ttf   arab nast 20
mk $DEJAVU/DejaVuSans.ttf               latn latn 14 16 20
mk $NOTO/NotoSansGurmukhi-Regular.ttf   guru guru 16
mk $NOTO/NotoSansGujarati-Regular.ttf   gujr gujr 16
mk $NOTO/NotoSansOriya-Regular.ttf      orya orya 16
mk $NOTO/NotoSansTamil-Regular.ttf      taml taml 16
mk $NOTO/NotoSansTelugu-Regular.ttf     telu telu 16
mk $NOTO/NotoSansKannada-Regular.ttf    knda knda 16
mk $NOTO/NotoSansMalayalam-Regular.ttf  mlym mlym 16
mk $NOTO/NotoSansHebrew-Regular.ttf     hebr hebr 16
mk $NOTO/NotoSansThai-Regular.ttf       thai thai 16
mk $NOTO/NotoSansEthiopic-Regular.ttf   ethi ethi 16
