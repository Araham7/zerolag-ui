#!/usr/bin/env python3
"""make-unidata.py: make src/zl_ui_unidata.c (bidi classes, Arabic joining types, mirrored
pairs) from the Unicode Character Database files.
Use: make-unidata.py DerivedBidiClass.txt ArabicShaping.txt BidiMirroring.txt IndicSyllabicCategory.txt\n     IndicPositionalCategory.txt > src/zl_ui_unidata.c
The UCD files are from unicode.org (Unicode 15.1); this only reads them."""
import sys, unicodedata
BIDI = "L R AL EN ES ET AN CS NSM BN B S WS ON LRE LRO RLE RLO PDF LRI RLI FSI PDI".split()
LONG = {"Left_To_Right": "L", "Right_To_Left": "R", "Arabic_Letter": "AL", "European_Terminator": "ET",
        "Boundary_Neutral": "BN"}
JT = {"U": 0, "R": 1, "D": 2, "C": 3, "L": 4, "T": 5}
MAX = 0x110000

def ranges(path):
    for line in open(path, encoding="utf-8"):
        if line.startswith("# @missing:"):
            r, v = line[11:].split(";")[:2]; yield r.strip(), v.strip(), True; continue
        line = line.split("#")[0].strip()
        if not line: continue
        r, v = [x.strip() for x in line.split(";")[:2]]; yield r, v, False

def span(r):
    a, _, b = r.partition("..")
    return int(a, 16), int(b or a, 16)

bidi = bytearray([BIDI.index("L")]) * MAX
missing, explicit = [], []
for r, v, m in ranges(sys.argv[1]):
    v = LONG.get(v, v)
    (missing if m else explicit).append((span(r), BIDI.index(v)))
for (a, b), v in missing: bidi[a:b + 1] = bytes([v]) * (b - a + 1)
for (a, b), v in explicit: bidi[a:b + 1] = bytes([v]) * (b - a + 1)

jt = bytearray(MAX)
for cp in range(0x10000 * 2):
    try: c = chr(cp); gc = unicodedata.category(c)
    except ValueError: continue
    if gc in ("Mn", "Me", "Cf"): jt[cp] = JT["T"]
for line in open(sys.argv[2], encoding="utf-8"):
    line = line.split("#")[0].strip()
    if not line: continue
    f = [x.strip() for x in line.split(";")]
    jt[int(f[0], 16)] = JT[f[2]]
jt[0x200C] = JT["U"]; jt[0x200D] = JT["C"]

def merge(arr, bits):
    out, prev = [], None
    for cp in range(MAX):
        if arr[cp] != prev: out.append(cp << bits | arr[cp]); prev = arr[cp]
    return out
ccc = bytearray(MAX)
for cp in range(0x20000):
    try: ccc[cp] = unicodedata.combining(chr(cp))
    except ValueError: pass
br, jr, cr = merge(bidi, 5), merge(jt, 3), merge(ccc, 8)
# Indic syllabic and positional categories, 0900..0D7F (as the OpenType Indic spec uses them)
CAT = dict(X=0, C=1, V=2, N=3, H=4, ZWNJ=5, ZWJ=6, M=7, SM=8, A=9, PH=10, DC=11, RA=12)
SYL = {"Bindu": "SM", "Cantillation_Mark": "A", "Consonant": "C", "Consonant_Dead": "C", "Consonant_Final": "M",
       "Consonant_Head_Letter": "C", "Consonant_Initial_Postfixed": "C", "Consonant_Killer": "M", "Consonant_Medial": "M",
       "Consonant_Placeholder": "PH", "Consonant_Subjoined": "M", "Consonant_Succeeding_Repha": "M", "Consonant_With_Stacker": "C",
       "Gemination_Mark": "SM", "Invisible_Stacker": "H", "Joiner": "ZWJ", "Non_Joiner": "ZWNJ", "Nukta": "N", "Number": "PH",
       "Pure_Killer": "M", "Syllable_Modifier": "SM", "Tone_Mark": "N", "Virama": "H", "Visarga": "SM", "Vowel": "V",
       "Vowel_Dependent": "M", "Vowel_Independent": "V"}
POS = {"Left": 1, "Top": 2, "Bottom": 3, "Right": 4, "Bottom_And_Right": 4, "Left_And_Right": 4, "Top_And_Bottom": 3,
       "Top_And_Bottom_And_Left": 3, "Top_And_Bottom_And_Right": 4, "Top_And_Left": 2, "Top_And_Left_And_Right": 4,
       "Top_And_Right": 4, "Overstruck": 5, "Visual_order_left": 6}
LO, HI = 0x0900, 0x0D80
icat = [0] * (HI - LO); ipos = [0] * (HI - LO)
for r, v, m in ranges(sys.argv[4]):
    if m: continue
    a, b = span(r)
    for cp in range(max(a, LO), min(b, HI - 1) + 1): icat[cp - LO] = CAT[SYL.get(v, "X")]
for r, v, m in ranges(sys.argv[5]):
    if m: continue
    a, b = span(r)
    for cp in range(max(a, LO), min(b, HI - 1) + 1): ipos[cp - LO] = POS.get(v, 0)
for cp in (0x0930, 0x09B0, 0x09F0, 0x0A30, 0x0AB0, 0x0B30, 0x0BB0, 0x0C30, 0x0CB0, 0x0D30): icat[cp - LO] = CAT["RA"]
for cp, c in ((0x0953, "SM"), (0x0954, "SM"), (0x0A40, "M"), (0x0A72, "C"), (0x0A73, "C"), (0x0A51, "M"), (0x0AFB, "N"),
              (0x0B55, "N"), (0x09FC, "PH"), (0x0C80, "PH"), (0x0D04, "PH")): icat[cp - LO] = CAT[c]
# canonical decompositions in the Indic blocks: code point, first, second, may stay composed
dec = []
for cp in range(LO, HI):
    d = unicodedata.decomposition(chr(cp))
    if not d or d.startswith("<") or cp in (0x0931, 0x09DC, 0x09DD, 0x0B94): continue
    a, b = [int(x, 16) for x in d.split()]
    keep = unicodedata.category(chr(a))[0] != "M" and unicodedata.normalize("NFC", chr(a) + chr(b)) == chr(cp)
    dec.append((cp, a, b, int(keep)))
mir = []
for line in open(sys.argv[3], encoding="utf-8"):
    line = line.split("#")[0].strip()
    if not line: continue
    a, b = [int(x.strip(), 16) for x in line.split(";")[:2]]
    mir.append((a, b))
mir.sort()
o = ["/* zl_ui_unidata.c: Unicode data that the text code needs (Unicode 15.1): bidi class, Arabic",
     " * joining type, combining class, mirrored characters and Indic categories. Made by",
     " * tools/make-unidata.py from the Unicode Character Database (DerivedBidiClass, ArabicShaping,",
     " * BidiMirroring, IndicSyllabicCategory, IndicPositionalCategory). */",
     '#include "zl_ui_int.h"', "",
     "/* (first code point << 5) | bidi class, sorted; a range lasts until the next entry */",
     f"const uint32_t zl_ui_bidi_tab[{len(br)}] = {{"]
for i in range(0, len(br), 10): o.append("\t" + ", ".join(f"0x{x:X}" for x in br[i:i + 10]) + ",")
o += ["};", f"const uint16_t zl_ui_bidi_n = {len(br)};", "",
      "/* (first code point << 3) | joining type (0 U, 1 R, 2 D, 3 C, 4 L, 5 T) */",
      f"const uint32_t zl_ui_join_tab[{len(jr)}] = {{"]
for i in range(0, len(jr), 10): o.append("\t" + ", ".join(f"0x{x:X}" for x in jr[i:i + 10]) + ",")
o += ["};", f"const uint16_t zl_ui_join_n = {len(jr)};", "",
      "/* (first code point << 8) | canonical combining class */",
      f"const uint32_t zl_ui_ccc_tab[{len(cr)}] = {{"]
for i in range(0, len(cr), 10): o.append("\t" + ", ".join(f"0x{x:X}" for x in cr[i:i + 10]) + ",")
o += ["};", f"const uint16_t zl_ui_ccc_n = {len(cr)};", "",
      "/* mirrored pairs: code point, its mirror */",
      f"const uint32_t zl_ui_mirror_tab[{len(mir) * 2}] = {{"]
for i in range(0, len(mir), 8): o.append("\t" + ", ".join(f"0x{a:04X}, 0x{b:04X}" for a, b in mir[i:i + 8]) + ",")
o += ["};", f"const uint16_t zl_ui_mirror_n = {len(mir)};", "",
      "/* Indic scripts 0900..0D7F: (matra side << 4) | category (see zl_ui_shape.c) */",
      f"const uint8_t zl_ui_indic_tab[{HI - LO}] = {{"]
for i in range(0, HI - LO, 32): o.append("\t" + ",".join(str(ipos[k] << 4 | icat[k]) for k in range(i, i + 32)) + ",")
o += ["};", "", "/* Indic canonical decompositions: code point, first, second, 1 = may stay composed */",
      f"const uint16_t zl_ui_indic_dec[{len(dec) * 4}] = {{"]
for cp, a, b, k in dec: o.append(f"\t0x{cp:04X}, 0x{a:04X}, 0x{b:04X}, {k},")
o += ["};", f"const uint8_t zl_ui_indic_dec_n = {len(dec)};"]
print("\n".join(o))
print(f"bidi {len(br)} ranges, joining {len(jr)} ranges, mirror {len(mir)} pairs", file=sys.stderr)
