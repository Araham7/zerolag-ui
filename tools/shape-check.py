#!/usr/bin/env python3
"""shape-check.py: compare zerolag-ui's own shaper with HarfBuzz, word by word.
HarfBuzz is used here ONLY as a reference in this test tool; zerolag-ui never uses it.
Use: shape-check.py SCRIPT FONT.ttf NAMES.json WORDS.txt   (needs: pip install uharfbuzz)
A word passes when the glyphs are the same and every glyph is within 1 px of HarfBuzz."""
import json, subprocess, sys
import uharfbuzz as hb
script, ttf, names, words = sys.argv[1:5]
import os
PX = int(os.environ.get("PX", "16"))
glist = json.load(open(names))
blob = hb.Blob.from_file_path(ttf); face = hb.Face(blob); font = hb.Font(face)
upem = face.upem
ws = [w.strip() for w in open(words, encoding="utf-8") if w.strip() and not w.startswith("#")]
out = subprocess.run(["build/shape-dump", script], input="\n".join(ws) + "\n", capture_output=True, text=True).stdout.split("\n")
ok = 0; bad = []
for w, line in zip(ws, out):
    buf = hb.Buffer(); buf.add_str(w); buf.guess_segment_properties()
    hb.shape(font, buf, {})
    hn, hx, pen = [], [], 0
    for info, pos in zip(buf.glyph_infos, buf.glyph_positions):
        nm = font.glyph_to_string(info.codepoint)
        if nm == "space" and not pos.x_advance: continue            # a joiner: HarfBuzz keeps an empty glyph
        hn.append(nm); hx.append((pen + pos.x_offset, pos.y_offset)); pen += pos.x_advance
    f = line.split()
    zn, zx = [], []
    for it in f[1:]:
        g, x, y, cl = (int(v) for v in it.split(":"))
        zn.append(glist[g] if g >= 0 else "?"); zx.append((x * upem / (PX * 64), y * upem / (PX * 64)))
    if buf.direction == "rtl": zn.reverse(); zx.reverse()      # we keep logical order
    tol = upem / PX * 1.01
    same = hn == zn and all(abs(a[0] - b[0]) <= tol and abs(a[1] - b[1]) <= tol for a, b in zip(hx, zx))
    if same: ok += 1
    else: bad.append((w, hn, zn, hx, zx))
print(f"{script}: {ok} of {len(ws)} words shaped the same as HarfBuzz")
for w, hn, zn, hx, zx in bad[:int(sys.argv[5]) if len(sys.argv) > 5 else 8]:
    print("  ", w, [hex(ord(c)) for c in w]); print("     hb ", hn, [(round(a), round(b)) for a, b in hx]); print("     zl ", zn, [(round(a), round(b)) for a, b in zx])
sys.exit(0 if ok == len(ws) else 1)
