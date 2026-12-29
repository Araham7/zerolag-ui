#!/bin/sh
# make-fonts.sh: make all script fonts of src/fonts/ again from their .ttf files.
# Needs Python 3 with fonttools and freetype-py (pip install fonttools freetype-py), only on your PC.
# Font folders: NOTO (default /usr/share/fonts/truetype/noto, Debian/Ubuntu package fonts-noto-core)
# and DEJAVU (default /usr/share/fonts/truetype/dejavu). The fonts keep their own licenses.
set -e
# Chinese, Japanese, Korean come from Noto Sans CJK (Debian/Ubuntu package fonts-noto-cjk), CJK=path.
NOTO=${NOTO:-/usr/share/fonts/truetype/noto}
DEJAVU=${DEJAVU:-/usr/share/fonts/truetype/dejavu}
OUT=${OUT:-src/fonts}
T=tools/make-script-font.py
mk() { # font script name px...
	python3 $T "$@" --out $OUT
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
mk $NOTO/NotoSansThai-Regular.ttf       thai thai 16 20 28
mk $NOTO/NotoSansEthiopic-Regular.ttf   ethi ethi 16
mk $NOTO/NotoSansSinhala-Regular.ttf    sinh sinh 16
mk $NOTO/NotoSansMyanmar-Regular.ttf    mymr mymr 16
mk $NOTO/NotoSansKhmer-Regular.ttf      khmr khmr 16
mk $NOTO/NotoSansLao-Regular.ttf        lao lao 16
# Tibetan: the letter stacks in use; the whole font (900 KB) without --text
python3 tools/tibetan-common.py > ${TMPDIR:-/tmp}/tibetan-common.txt
python3 $T $NOTO/NotoSerifTibetan-Regular.ttf tibt tibt 16 --text ${TMPDIR:-/tmp}/tibetan-common.txt --out $OUT
# Chinese, Japanese, Korean: the small fonts for demos/languages.c (only its text), always.
CJK=${CJK:-/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc}
python3 $T "$CJK#2" hans hans_demo 16 20 --text demos/languages.c --out $OUT
python3 $T "$CJK#0" jpan jpan_demo 16 20 --text demos/languages.c --out $OUT
python3 $T "$CJK#1" kore kore_demo 16 20 --text demos/languages.c --out $OUT
# The whole common sets (GB 2312, JIS X 0208, KS X 1001 level 1; 300 to 500 KB each at 16 px):
python3 $T "$CJK#2" hans hans 16 --out $OUT
python3 $T "$CJK#0" jpan jpan 16 --out $OUT
python3 $T "$CJK#1" kore kore 16 --out $OUT
