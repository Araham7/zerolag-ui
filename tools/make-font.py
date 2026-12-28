#!/usr/bin/env python3
"""make-font.py: make a zerolag-ui bitmap font (C file) from a TTF font.

Use: make-font.py FONT.ttf PX NAME [latin1 | num | ascii] [--chars FILE] [--fallback FONT] [--credit TEXT] > NAME.c
(num: only digits and the signs of a number, for big readings; ascii: plain ASCII, no symbols)
--chars FILE: exactly the characters in FILE.  --fallback zl_ui_font_16: font to ask for a missing
character.  --credit TEXT: license and credit line of the font (default: DejaVu).
For a Google Font use tools/google-font.py, it calls this tool.
Each glyph is a 4-bit alpha bitmap (antialiased), proportional width. The C file holds
only data; zerolag-ui's text code reads it. The glyph shapes keep the license of the
source font (written at the top of the file).
"""
import sys
from PIL import Image, ImageDraw, ImageFont

def opt(key):
    if key not in sys.argv: return None
    i = sys.argv.index(key); v = sys.argv[i + 1]; del sys.argv[i:i + 2]; return v
chars, fallback, credit = opt("--chars"), opt("--fallback"), opt("--credit")
path, px, name = sys.argv[1], int(sys.argv[2]), sys.argv[3]
latin1 = len(sys.argv) > 4 and sys.argv[4] == "latin1"
font = ImageFont.truetype(path, px)
asc, desc = font.getmetrics()

cps = list(range(32, 127))
if latin1:
    cps += list(range(0xA0, 0x100))
SYMS = "…✓✕◀▶▲▼←↑→↓★☆●○☰⚙⌂♪⚡☀☁✎⌫↵−°•♥⚠⇧"
SIGNS = "₹€–—‘’“”"                              # money, dashes and quotes that texts often have
cps += [ord(c) for c in SYMS + SIGNS]
if len(sys.argv) > 4 and sys.argv[4] == "num":
    cps = [ord(c) for c in " +,-.0123456789:%°−"]
if len(sys.argv) > 4 and sys.argv[4] == "ascii":
    cps = list(range(32, 127))
if chars:
    cps = [ord(c) for c in open(chars, encoding="utf-8", newline="").read()]
cps = sorted(set(cps))

def shape(ch):
    l, t, r, b = font.getbbox(ch)
    im = Image.new("L", (max(1, r - l), max(1, b - t)), 0)
    ImageDraw.Draw(im).text((-l, -t), ch, font=font, fill=255)
    return (r - l, b - t, im.tobytes())
notdef = shape("\U0010FFFD")
def has(cp):
    return chars or cp < 0x100 or shape(chr(cp)) != notdef

glyphs, bmp = [], []
for cp in cps:
    ch = chr(cp)
    if not has(cp):
        print(f"warning: {name}: U+{cp:04X} not in font", file=sys.stderr)
        continue
    adv = int(round(font.getlength(ch)))
    l, t, r, b = font.getbbox(ch)
    w, h = max(0, r - l), max(0, b - t)
    ofs = len(bmp)
    if w and h:
        im = Image.new("L", (w, h), 0)
        ImageDraw.Draw(im).text((-l, -t), ch, font=font, fill=255)
        p = im.tobytes()
        for y in range(h):
            row = [(p[y * w + x] + 8) // 17 for x in range(w)]
            if w % 2:
                row.append(0)
            for x in range(0, len(row), 2):
                bmp.append(row[x] << 4 | row[x + 1])
    if not (adv < 256 and w < 256 and h < 256 and -128 <= l < 128 and -128 <= t < 128):
        raise SystemExit(f"{name}: {px} px is too big for this font (U+{cp:04X} is {w}x{h})")
    glyphs.append((cp, ofs, adv, w, h, l, t))
if asc + desc > 255: raise SystemExit(f"{name}: {px} px is too big for this font (line {asc + desc} px)")

fam, style = font.getname()
lic = [f" * {credit} */"] if credit else [
     " * src/fonts/LICENSE-DejaVu.txt (Bitstream Vera license: free to use, copy and change; the",
     " * names 'Bitstream Vera' and 'DejaVu' are only for the original). Credit: DejaVu fonts. */"]
o = [f"/* {name}: {fam} {style} {px}px, {len(glyphs)} glyphs, 4-bit alpha. Made by tools/make-font.py",
     f" * from {path.split('/')[-1]}. Glyph shapes come from that font and keep its license:", *lic,
     '#include "zl_ui.h"', ""]
o.append(f"static const uint8_t bmp[{max(1, len(bmp))}] = {{")
for i in range(0, len(bmp), 24):
    o.append("  " + ",".join(f"0x{v:02x}" for v in bmp[i:i + 24]) + ",")
if not bmp:
    o.append("  0")
o.append("};")
o.append(f"static const uint32_t cp[{len(glyphs)}] = {{" + ",".join(str(g[0]) for g in glyphs) + "};")
o.append(f"static const zl_ui_glyph gl[{len(glyphs)}] = {{")
for g in glyphs:
    o.append(f"  {{{g[1]},{g[2]},{g[3]},{g[4]},{g[5]},{g[6]}}},")
o.append("};")
o.append(f"const zl_ui_font zl_ui_{name} = {{ {asc + desc}, {asc}, 4, {len(glyphs)}, cp, gl, bmp, {'&' + fallback if fallback else 0}, NULL, {px} }};")
print("\n".join(o))
print(f"{name}: {len(glyphs)} glyphs, {len(bmp)} bytes bitmap", file=sys.stderr)
