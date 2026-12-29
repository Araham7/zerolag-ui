#!/usr/bin/env python3
"""make-script-font.py: make a zerolag-ui font for a complex script (Hindi, Bangla, Urdu...)
from a TTF/OTF font: 4-bit glyph bitmaps plus the font's own shaping rules (OpenType GSUB,
GPOS and GDEF), written in zerolag-ui's own compact table format. zerolag-ui's shaper
(src/zl_ui_shape.c) reads those tables at run time, so the C code needs no font library.

Use: make-script-font.py FONT SCRIPT NAME PX [PX ...] [--text FILE] [--out DIR]
     FONT: a .ttf/.otf file, or FILE.ttc#N for font N of a collection
     SCRIPT: deva beng gujr guru orya taml telu knda mlym arab hebr thai ethi sinh mymr khmr tibt lao latn hans hant jpan kore
     Writes DIR/script_NAME.c (code points and shaping rules, shared by all sizes) and
     DIR/script_NAME_PX.c for each size (glyph pictures, packed). DIR: src/fonts.
     --credit TEXT: license and credit line of the font (default: Noto or DejaVu)
     --fit: a taller line when the font's own line height would cut its tall and deep forms
     --text FILE: keep only the characters that FILE uses (and the shaped forms they need),
     so a product's font holds just the text of its screens.
Needs: pip install fonttools freetype-py   (only to make fonts, never at run time)

The glyph shapes and the rules come from the font and keep its license (written at the top
of the C file). Everything else (this tool, the table format) is zerolag-ui's own.
"""
import io, math, sys, unicodedata
from fontTools.ttLib import TTFont
from fontTools import subset
import freetype, os

args = sys.argv[1:]
text_file = out_dir = credit = None
fit = "--fit" in args
if fit: args.remove("--fit")
if "--credit" in args: i = args.index("--credit"); credit = args[i + 1]; del args[i:i + 2]
if "--text" in args: i = args.index("--text"); text_file = args[i + 1]; del args[i:i + 2]
if "--out" in args: i = args.index("--out"); out_dir = args[i + 1]; del args[i:i + 2]
out_dir = out_dir or "src/fonts"
path, script, name = args[0], args[1], args[2]
sizes = [int(x) for x in args[3:]]
font_no = 0
if "#" in path: path, font_no = path.rsplit("#", 1); font_no = int(font_no)

# script: (OpenType script tags to try, code point ranges, zerolag-ui script id)
INDIC_F = ["locl", "ccmp", "nukt", "akhn", "rphf", "rkrf", "pref", "blwf", "abvf", "half", "pstf", "vatu", "cjct",
           "init", "pres", "abvs", "blws", "psts", "haln", "calt", "clig", "liga", "rlig",
           "abvm", "blwm", "dist", "kern", "mark", "mkmk", "rclt"]
ARAB_F = ["locl", "ccmp", "isol", "fina", "fin2", "fin3", "medi", "med2", "init", "rlig", "calt", "liga", "mset",
          "curs", "kern", "mark", "mkmk", "rclt"]
SIMPLE_F = ["locl", "ccmp", "liga", "clig", "calt", "rlig", "kern", "mark", "mkmk", "rclt"]
COMMON = [0x200C, 0x200D, 0x25CC]
SCRIPTS = {
    "deva": (["dev2", "deva"], [(0x0900, 0x097F), (0xA8E0, 0xA8FF), (0x1CD0, 0x1CFF)], 1, INDIC_F),
    "beng": (["bng2", "beng"], [(0x0980, 0x09FF)], 2, INDIC_F),
    "guru": (["gur2", "guru"], [(0x0A00, 0x0A7F)], 3, INDIC_F),
    "gujr": (["gjr2", "gujr"], [(0x0A80, 0x0AFF)], 4, INDIC_F),
    "orya": (["ory2", "orya"], [(0x0B00, 0x0B7F)], 5, INDIC_F),
    "taml": (["tml2", "taml"], [(0x0B80, 0x0BFF)], 6, INDIC_F),
    "telu": (["tel2", "telu"], [(0x0C00, 0x0C7F)], 7, INDIC_F),
    "knda": (["knd2", "knda"], [(0x0C80, 0x0CFF)], 8, INDIC_F),
    "mlym": (["mlm2", "mlym"], [(0x0D00, 0x0D7F)], 9, INDIC_F),
    "arab": (["arab"], [(0x0600, 0x06FF), (0x0750, 0x077F), (0x08A0, 0x08FF), (0xFD3E, 0xFD3F)], 20, ARAB_F),
    "hebr": (["hebr"], [(0x0590, 0x05FF), (0xFB1D, 0xFB4F)], 21, SIMPLE_F),
    "thai": (["thai"], [(0x0E00, 0x0E7F)], 22, SIMPLE_F),
    "ethi": (["ethi"], [(0x1200, 0x139F), (0x2D80, 0x2DDF), (0xAB00, 0xAB2F)], 23, ["ccmp", "liga", "mark", "mkmk"]),
    "sinh": (["sinh"], [(0x0D80, 0x0DFF)], 24, INDIC_F),
    "mymr": (["mym2"], [(0x1000, 0x109F), (0xAA60, 0xAA7F), (0xA9E0, 0xA9FE)], 25, INDIC_F),
    "khmr": (["khmr"], [(0x1780, 0x17FF), (0x19E0, 0x19FF)], 26, INDIC_F),
    "tibt": (["tibt"], [(0x0F00, 0x0FFF)], 27, INDIC_F),
    "lao": (["lao "], [(0x0E80, 0x0EFF)], 28, SIMPLE_F),
    # CJK: no shaping rules (None); common characters of GB 2312, JIS X 0208 and KS X 1001 level 1
    "hans": (["hani", "DFLT"], "gb2312", 0, None),
    "hant": (["hani", "DFLT"], "big5", 0, None),       # traditional Chinese: Big5 level 1
    "jpan": (["kana", "hani", "DFLT"], "euc_jp", 0, None),
    "kore": (["hang", "DFLT"], "euc_kr", 0, None),
    "latn": (["latn", "cyrl", "grek", "DFLT"], [(0x0100, 0x024F), (0x0250, 0x02AF), (0x0370, 0x03FF), (0x0400, 0x052F),
             (0x0530, 0x058F), (0x10A0, 0x10FF), (0x1E00, 0x1EFF), (0x1F00, 0x1FFF), (0x2000, 0x206F), (0x20A0, 0x20CF)], 0, []),
}
tags, ranges, sid, feats = SCRIPTS[script]
simple = feats is None          # no shaping rules: a plain font (CJK)

def legacy_set(enc):
    """Characters of a legacy East Asian character set, level 1 (common ones), plus punctuation."""
    if enc == "big5":
        two = (bytes([a, b]) for a in range(0xA4, 0xC7) for b in [*range(0x40, 0x7F), *range(0xA1, 0xFF)])
        return {ord(c) for t in two for c in t.decode(enc, "ignore")} | {*range(0x3000, 0x3040), *range(0xFF01, 0xFF5F)}
    rows = {"gb2312": range(1, 56), "euc_jp": range(1, 48), "euc_kr": range(1, 41)}[enc]
    out = set()
    for r in rows:
        for c in range(0xA1, 0xFF):
            try: out.update(ord(ch) for ch in bytes([r + 0xA0, c]).decode(enc))
            except UnicodeDecodeError: pass
    out.update(range(0x3000, 0x3040)); out.update(range(0xFF01, 0xFF5F))
    if enc == "euc_jp": out.update(range(0x3040, 0x3100))
    if enc == "euc_kr": out.update(range(0x3131, 0x318F))
    return {c for c in out if c >= 0x2E80 or 0x3000 <= c}

src = TTFont(path, fontNumber=font_no)
cmap = src.getBestCmap()
CJK_R = {"gb2312": [(0x2E80, 0x2FFF), (0x3000, 0x303F), (0x3400, 0x4DBF), (0x4E00, 0x9FFF), (0xF900, 0xFAFF), (0xFF00, 0xFFEF)],
         "big5": [(0x2E80, 0x2FFF), (0x3000, 0x303F), (0x3105, 0x312F), (0x3400, 0x4DBF), (0x4E00, 0x9FFF), (0xF900, 0xFAFF), (0xFF00, 0xFFEF)],
         "euc_jp": [(0x2E80, 0x2FFF), (0x3000, 0x30FF), (0x31F0, 0x31FF), (0x3400, 0x4DBF), (0x4E00, 0x9FFF), (0xF900, 0xFAFF), (0xFF00, 0xFFEF)],
         "euc_kr": [(0x1100, 0x11FF), (0x3000, 0x303F), (0x3130, 0x318F), (0xAC00, 0xD7AF), (0xFF00, 0xFFEF)]}
if isinstance(ranges, str):
    in_script = {cp for lo, hi in CJK_R[ranges] for cp in range(lo, hi + 1)}
    want = in_script if text_file else legacy_set(ranges) & in_script   # --text: any character of the script
else:
    want = {cp for lo, hi in ranges for cp in range(lo, hi + 1)}
def text_lines(fn):
    """The app's text: string literals of a C file, or the lines of any other file; every
    line also word by word, because a label may wrap at any space."""
    t = open(fn, encoding="utf-8").read()
    if fn.endswith((".c", ".h", ".cpp", ".ino")):
        import re
        lines = [m.replace("\\n", "\n").replace("\\t", " ").replace('\\"', '"').replace("\\\\", "\\")
                 for m in re.findall(r'"((?:[^"\\\n]|\\.)*)"', t)]
        lines = [x for y in lines for x in y.split("\n")]
    else:
        lines = t.split("\n")
    out = []
    for x in lines:
        if x.strip(): out.append(x); out += [w for w in x.split(" ") if w and w != x]
    return out
if text_file:
    # the shaper takes some letters apart (Bangla o = e + aa, Thai am) or joins them (Bangla ya + nukta)
    t = open(text_file, encoding="utf-8").read()
    used = {ord(ch) for ch in t + unicodedata.normalize("NFD", t) + unicodedata.normalize("NFKD", t)}
    if {0x09AF, 0x09BC} <= used: used.add(0x09DF)
    want &= used
cps = sorted(cp for cp in want if cp in cmap)
if not simple: cps += [cp for cp in COMMON if cp in cmap and cp not in cps]
cps = sorted(set(cps))
if not cps: raise SystemExit(f"{name}: the font has none of the characters asked for")

# Keep only these code points and the glyphs the shaping rules can reach (fontTools does the closure).
opt = subset.Options()
opt.layout_features = feats or []
opt.layout_scripts = tags + ["DFLT"] * any(         # a table without this script: its default rules count
    t in src and not {r.ScriptTag for r in src[t].table.ScriptList.ScriptRecord} & set(tags) for t in ("GSUB", "GPOS"))
opt.name_IDs = []
opt.notdef_outline = False
opt.glyph_names = True
opt.hinting = True
opt.drop_tables += ["FFTM"]
# --text: shape the app's text with zerolag-ui's own shaper on the whole font first, note
# every glyph it uses on the way, and keep only those (and the rules between them).
import subprocess, tempfile, json
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
def tracer(tmp, font_c_dir, sym):
    exe = f"{tmp}/trace_{sym}"
    srcs = [f"{ROOT}/src/{x}" for x in os.listdir(f"{ROOT}/src") if x.endswith(".c") and x != "zl_ui_world.c"]
    srcs += [f"{ROOT}/src/fonts/{x}" for x in os.listdir(f"{ROOT}/src/fonts") if x.startswith("font_") and x.endswith(".c")]
    srcs += [f"{font_c_dir}/{x}" for x in os.listdir(font_c_dir) if x.endswith(".c")]
    subprocess.run([os.environ.get("CC", "cc"), "-std=c99", "-O1", "-w", "-DZL_UI_SHAPE_TRACE", f"-DFONT={sym}", f"-I{ROOT}/src",
                    f"{HERE}/shape-trace.c", *srcs, "-o", exe, "-lm"], check=True)
    return exe
keep = None
if text_file and not simple and not os.environ.get("ZL_TRACE_INNER"):
    tmp = tempfile.mkdtemp()
    os.makedirs(f"{tmp}/full")
    env = dict(os.environ, ZL_TRACE_INNER="1", ZL_GLYPH_NAMES=f"{tmp}/full.json")
    subprocess.run([sys.executable, __file__, path + (f"#{font_no}" if font_no else ""), script, "zzfull", str(sizes[0] if sizes else 16),
                    "--text", text_file, "--out", f"{tmp}/full"], env=env, check=True, stderr=subprocess.DEVNULL)
    full_names = json.load(open(f"{tmp}/full.json"))
    exe = tracer(tmp, f"{tmp}/full", f"zl_ui_font_zzfull_{sizes[0] if sizes else 16}")
    lines = "\n".join(text_lines(text_file)) + "\n"
    ids = subprocess.run([exe], input=lines, capture_output=True, text=True, check=True).stdout.split()
    keep = sorted({full_names[int(x)] for x in ids if int(x) < len(full_names)})
    opt.layout_closure = False
ss = subset.Subsetter(opt)
ss.populate(unicodes=cps, glyphs=keep or [])
ss.subset(src)
font = src
buf = io.BytesIO(); font.save(buf); data = buf.getvalue()
order = font.getGlyphOrder()
gid = {g: i for i, g in enumerate(order)}
cmap = font.getBestCmap()
upem = font["head"].unitsPerEm

# Local glyph numbers: first one entry per code point (sorted by code point, as zerolag-ui's
# font struct wants), then every other glyph. A glyph used by two code points gets a copy;
# "canon" maps the copy to the first entry so the rules see one glyph.
entries = [(cp, cmap[cp]) for cp in cps if cp in cmap]
local_of, canon, glist = {}, [], []
for i, (cp, g) in enumerate(entries):
    if g in local_of:
        canon.append((i, local_of[g]))
    else:
        local_of[g] = i
    glist.append(g)
for g in order:
    if g not in local_of and g != ".notdef":
        local_of[g] = len(glist); glist.append(g)
L = lambda g: local_of[g]

# ---------------------------------------------------------------- bitmaps (FreeType, light hinting), packed
def rle(px_list):
    """Pack 4-bit pixels: 0x00-0x3F runs of 0, 0x40-0x7F runs of 15, 0x80-0xFF literals (see zl_ui.h)."""
    out, i, n = [], 0, len(px_list)
    lit = []
    def flush():
        while lit:
            k = lit[:128]; del lit[:128]
            out.append(0x80 | (len(k) - 1))
            if len(k) % 2: k = k + [0]
            out.extend(k[j] << 4 | k[j + 1] for j in range(0, len(k), 2))
    while i < n:
        v = px_list[i]
        j = i
        while j < n and px_list[j] == v and j - i < 64: j += 1
        if v in (0, 15) and (j - i >= 3 or (j - i >= 1 and not lit)):
            flush(); out.append((0x40 if v else 0) | (j - i - 1)); i = j
        else:
            lit.append(v); i += 1
    flush()
    return out

face = freetype.Face(io.BytesIO(data))
hmtx = font["hmtx"].metrics
def render(px):
    face.set_pixel_sizes(0, px)
    asc = face.size.ascender / 64.0
    desc = -face.size.descender / 64.0
    if fit:         # whole fonts: all but the 2 % most extreme pictures; --text: every picture
        cut = len(glist) // 50 if not text_file else 0
        up, down = [], []
        for g in glist:
            face.load_glyph(gid[g], freetype.FT_LOAD_TARGET_LIGHT)
            b = face.glyph.outline.get_bbox()
            up.append(b.yMax / 64); down.append(-b.yMin / 64)
        asc = max(asc, math.ceil(sorted(up)[-1 - cut])); desc = max(desc, math.ceil(sorted(down)[-1 - cut]))
    base = int(round(asc)); line_h = int(round(asc + desc))
    bmp, gls, rawb, rgls = [], [], [], []
    for g in glist:
        face.load_glyph(gid[g], freetype.FT_LOAD_RENDER | freetype.FT_LOAD_TARGET_LIGHT)
        sl = face.glyph
        bm = sl.bitmap
        w, h = bm.width, bm.rows
        raw, pitch = bytes(bm.buffer), bm.pitch      # bm.buffer copies the picture at every use
        pix = [(raw[y * pitch + x] + 8) // 17 for y in range(h) for x in range(w)]
        ofs = len(bmp)
        bmp.extend(rle(pix))
        rofs = len(rawb)
        for y in range(h):
            row = pix[y * w:(y + 1) * w] + ([0] if w % 2 else [])
            rawb.extend(row[x] << 4 | row[x + 1] for x in range(0, len(row), 2))
        adv = int(round(hmtx[g][0] * px / upem))
        gx, gy = sl.bitmap_left, base - sl.bitmap_top
        assert 0 <= adv < 256 and w < 256 and h < 256 and -128 <= gx < 128 and -128 <= gy < 128, (g, adv, w, h, gx, gy)
        gls.append((ofs, adv, w, h, gx, gy)); rgls.append((rofs, adv, w, h, gx, gy))
    if len(bmp) >= len(rawb): return line_h, base, rawb, rgls, False      # packing would not help
    return line_h, base, bmp, gls, True

# ---------------------------------------------------------------- tables, own format (see zl_ui_shape.c)
D, SUB, LOOK = [], [], []
def u(v): return v & 0xFFFF
def emit(block): o = len(D); D.extend(u(x) for x in block); return o

class Blk:
    """A block of u16 with children placed after it; offsets are relative to the block start."""
    def __init__(s): s.w, s.fix = [], []
    def put(s, *v): s.w.extend(v)
    def ref(s, child): s.fix.append((len(s.w), child)); s.w.append(0)
    def flat(s, share=False):
        out, seen = list(s.w), {}
        for pos, ch in s.fix:
            f = ch.flat(share)
            if share and tuple(f) in seen: out[pos] = seen[tuple(f)]; continue
            out[pos] = seen[tuple(f)] = len(out); out.extend(f)
        if len(out) >= 65536:                    # too long for 16-bit offsets: keep equal children once
            if share: raise SystemExit("a rule table of this font is too big for zerolag-ui; with --text it is usually small enough")
            return s.flat(True)
        return out

def cov(c):
    b = Blk(); gs = sorted(L(g) for g in c.glyphs if g in local_of); b.put(len(gs), *gs); return b
def cdef(cd):
    b = Blk(); it = sorted((L(g), c) for g, c in (cd.classDefs.items() if cd else []) if g in local_of)
    b.put(len(it)); [b.put(g, c) for g, c in it]; return b

def gdef_classes():
    cls = [0] * len(glist)
    if "GDEF" in font:
        t = font["GDEF"].table
        if t.GlyphClassDef:
            for g, c in t.GlyphClassDef.classDefs.items():
                if g in local_of: cls[L(g)] |= c
        if t.MarkAttachClassDef:
            for g, c in t.MarkAttachClassDef.classDefs.items():
                if g in local_of: cls[L(g)] |= c << 8
    for i, g in enumerate(glist):
        if g not in local_of or L(g) != i:
            pass
    return cls

def marksets():
    if "GDEF" not in font or not getattr(font["GDEF"].table, "MarkGlyphSetsDef", None): return []
    return [cov(c) for c in font["GDEF"].table.MarkGlyphSetsDef.Coverage]

def rules_chain(st, ty, gpos):
    """Context (5/7) and chain context (6/8) subtables, all as chain rules."""
    b = Blk(); chain = ty in (6, 8)
    f = st.Format
    def recs(r): return [(x.SequenceIndex, x.LookupListIndex) for x in (r.SubstLookupRecord if not gpos else r.PosLookupRecord)] if hasattr(r, "SubstLookupRecord" if not gpos else "PosLookupRecord") else []
    if f == 3:
        bt = st.BacktrackCoverage if chain else []
        ip = st.InputCoverage if chain else st.Coverage
        la = st.LookAheadCoverage if chain else []
        b.put(3, len(bt)); [b.ref(cov(c)) for c in bt]
        b.put(len(ip)); [b.ref(cov(c)) for c in ip]
        b.put(len(la)); [b.ref(cov(c)) for c in la]
        rr = [(x.SequenceIndex, x.LookupListIndex + (gsub_n if gpos else 0)) for x in (st.PosLookupRecord if gpos else st.SubstLookupRecord)]
        b.put(len(rr)); [b.put(s_, l_) for s_, l_ in rr]
        return b
    def rule(r, by_class):
        rb = Blk()
        if chain:
            bt, ip, la = (r.Backtrack, r.Input, r.LookAhead) if not by_class else (r.Backtrack, r.Input, r.LookAhead)
        else:
            bt, ip, la = [], (r.Input if not by_class else r.Class), []
        conv = (lambda x: x) if by_class else L
        rb.put(len(bt), *[conv(x) for x in bt]); rb.put(len(ip), *[conv(x) for x in ip]); rb.put(len(la), *[conv(x) for x in la])
        rr = [(x.SequenceIndex, x.LookupListIndex + (gsub_n if gpos else 0)) for x in (r.PosLookupRecord if gpos else r.SubstLookupRecord)]
        rb.put(len(rr)); [rb.put(s_, l_) for s_, l_ in rr]
        return rb
    def ruleset(rs, by_class):
        sb = Blk()
        if rs is None: sb.put(0); return sb
        rl = (rs.ChainPosRule if gpos else rs.ChainSubRule) if chain and not by_class else \
             (rs.ChainPosClassRule if gpos else rs.ChainSubClassRule) if chain else \
             (rs.PosRule if gpos else rs.SubRule) if not by_class else (rs.PosClassRule if gpos else rs.SubClassRule)
        sb.put(len(rl)); [sb.ref(rule(r, by_class)) for r in rl]
        return sb
    if f == 1:
        sets = (st.ChainPosRuleSet if gpos else st.ChainSubRuleSet) if chain else (st.PosRuleSet if gpos else st.SubRuleSet)
        pairs = sorted((L(g), s_) for g, s_ in zip(st.Coverage.glyphs, sets))
        b.put(1, len(pairs))
        for g, s_ in pairs: b.put(g); b.ref(ruleset(s_, False))
        return b
    sets = (st.ChainPosClassSet if gpos else st.ChainSubClassSet) if chain else (st.PosClassSet if gpos else st.SubClassSet)
    b.put(2); b.ref(cov(st.Coverage))
    if chain: b.ref(cdef(st.BacktrackClassDef)); b.ref(cdef(st.InputClassDef)); b.ref(cdef(st.LookAheadClassDef))
    else: e = cdef(None); b.ref(e); b.ref(cdef(st.ClassDef)); b.ref(cdef(None))
    b.put(len(sets)); [b.ref(ruleset(s_, True)) for s_ in sets]
    return b

def val(v):
    if v is None: return (0, 0, 0)
    return (getattr(v, "XPlacement", 0) or 0, getattr(v, "YPlacement", 0) or 0, getattr(v, "XAdvance", 0) or 0)
def anc(a): return (0, 0, 0) if a is None else (a.XCoordinate, a.YCoordinate, 1)

def sub_gsub(st, ty):
    b = Blk()
    if ty == 1:
        it = sorted((L(a), L(c)) for a, c in st.mapping.items())
        b.put(len(it)); [b.put(a, c) for a, c in it]
    elif ty == 2:
        it = sorted((L(a), c) for a, c in st.mapping.items())
        b.put(len(it))
        for a, c in it:
            sq = Blk(); sq.put(len(c), *[L(x) for x in c]); b.put(a); b.ref(sq)
    elif ty == 3:
        it = sorted((L(a), L(c[0])) for a, c in st.alternates.items())
        b.put(len(it)); [b.put(a, c) for a, c in it]
    elif ty == 4:
        it = sorted((L(a), ls) for a, ls in st.ligatures.items())
        b.put(len(it))
        for a, ls in it:
            sb = Blk(); sb.put(len(ls))
            for lg in ls:
                r = Blk(); r.put(L(lg.LigGlyph), len(lg.Component) + 1, *[L(x) for x in lg.Component]); sb.ref(r)
            b.put(a); b.ref(sb)
    elif ty in (5, 6):
        return rules_chain(st, ty, False)
    elif ty == 8:
        for covs in (st.BacktrackCoverage, st.LookAheadCoverage):
            b.put(len(covs)); [b.ref(cov(c)) for c in covs]
        it = sorted((L(a), L(c)) for a, c in zip(st.Coverage.glyphs, st.Substitute))
        b.put(len(it)); [b.put(a, c) for a, c in it]
    else:
        raise SystemExit(f"GSUB lookup type {ty} not supported")
    return b

def sub_gpos(st, ty):
    b = Blk()
    if ty == 1:
        gs = st.Coverage.glyphs
        vs = [st.Value] * len(gs) if st.Format == 1 else st.Value
        it = sorted((L(g), val(v)) for g, v in zip(gs, vs))
        b.put(len(it)); [b.put(g, *v) for g, v in it]
    elif ty == 2:
        if st.Format == 1:
            it = sorted((L(g), ps) for g, ps in zip(st.Coverage.glyphs, st.PairSet))
            b.put(1, len(it))
            for g, ps in it:
                sb = Blk(); recs = sorted((L(r.SecondGlyph), val(r.Value1), val(r.Value2)) for r in ps.PairValueRecord)
                sb.put(len(recs)); [sb.put(a, *v1, *v2) for a, v1, v2 in recs]
                b.put(g); b.ref(sb)
        else:
            b.put(2); b.ref(cov(st.Coverage)); b.ref(cdef(st.ClassDef1)); b.ref(cdef(st.ClassDef2))
            b.put(st.Class1Count, st.Class2Count)
            for c1 in st.Class1Record:
                for c2 in c1.Class2Record: b.put(*val(c2.Value1), *val(c2.Value2))
    elif ty == 3:
        it = sorted((L(g), r) for g, r in zip(st.Coverage.glyphs, st.EntryExitRecord))
        b.put(len(it)); [b.put(g, *anc(r.EntryAnchor), *anc(r.ExitAnchor)) for g, r in it]
    elif ty in (4, 6):
        nc = st.ClassCount
        mc, ma = (st.MarkCoverage, st.MarkArray) if ty == 4 else (st.Mark1Coverage, st.Mark1Array)
        mk = sorted((L(g), r.Class, *anc(r.MarkAnchor)[:2]) for g, r in zip(mc.glyphs, ma.MarkRecord))
        b.put(nc, len(mk)); [b.put(*m) for m in mk]
        bases = st.BaseCoverage.glyphs if ty == 4 else st.Mark2Coverage.glyphs
        arr = st.BaseArray.BaseRecord if ty == 4 else st.Mark2Array.Mark2Record
        it = sorted((L(g), r) for g, r in zip(bases, arr))
        b.put(len(it))
        for g, r in it:
            a = r.BaseAnchor if ty == 4 else r.Mark2Anchor
            b.put(g); [b.put(*anc(x)) for x in a]
    elif ty == 5:
        nc = st.ClassCount
        mk = sorted((L(g), r.Class, *anc(r.MarkAnchor)[:2]) for g, r in zip(st.MarkCoverage.glyphs, st.MarkArray.MarkRecord))
        b.put(nc, len(mk)); [b.put(*m) for m in mk]
        it = sorted((L(g), r) for g, r in zip(st.LigatureCoverage.glyphs, st.LigatureArray.LigatureAttach))
        b.put(len(it))
        for g, r in it:
            cb = Blk(); cb.put(len(r.ComponentRecord))
            for c in r.ComponentRecord: [cb.put(*anc(x)) for x in c.LigatureAnchor]
            b.put(g); b.ref(cb)
    elif ty in (7, 8):
        return rules_chain(st, ty, True)
    else:
        raise SystemExit(f"GPOS lookup type {ty} not supported")
    return b

def split(st, sets, size):
    """A long table with one set of rules per first glyph, as several parts, each short enough
    for 16-bit offsets. A glyph is in one part only, so the result is the same."""
    parts, room = [], 0
    for g, one in zip(st.Coverage.glyphs, getattr(st, sets)):
        n = size(one)
        if not parts or n > room:
            p = type(st)(); p.Format = 1; p.Coverage = type(st.Coverage)(); p.Coverage.glyphs = []; setattr(p, sets, [])
            parts.append(p); room = 65000
        parts[-1].Coverage.glyphs.append(g); getattr(parts[-1], sets).append(one); room -= n
    return parts
def parts(st, tbl, ty):
    if getattr(st, "Format", 0) == 1 and (tbl, ty) == ("GPOS", 2):
        return split(st, "PairSet", lambda ps: 3 + 7 * len(ps.PairValueRecord))
    if getattr(st, "Format", 0) == 1 and (tbl, ty) == ("GSUB", 6):
        return split(st, "ChainSubRuleSet", lambda rs: 3 + sum(6 + len(r.Backtrack) + len(r.Input) + len(r.LookAhead) +
                                                               2 * len(r.SubstLookupRecord) for r in (rs.ChainSubRule if rs else [])))
    return [st]

cls = gdef_classes()
off_cls = emit(cls)
off_adv = emit([u(hmtx[g][0]) for g in glist])
ms = marksets()
off_ms = len(D); D.extend([0] * len(ms))
for i, m in enumerate(ms): D[off_ms + i] = 0; o = emit(m.flat()); D[off_ms + i] = 0; SUB.append(o)
ms_first = len(SUB) - len(ms)

lookups = []   # (table, lookup)
for tbl in ("GSUB", "GPOS"):
    if tbl not in font or not font[tbl].table.LookupList: continue
    for lk in font[tbl].table.LookupList.Lookup: lookups.append((tbl, lk))
gsub_n = sum(1 for t, _ in lookups if t == "GSUB")
for tbl, lk in lookups:
    ty = lk.LookupType; sts = lk.SubTable
    if (tbl == "GSUB" and ty == 7) or (tbl == "GPOS" and ty == 9):
        ty = sts[0].ExtensionLookupType; sts = [s.ExtSubTable for s in sts]
    sts = [p for s in sts for p in parts(s, tbl, ty)]
    first = len(SUB)
    for st in sts:
        SUB.append(emit((sub_gsub(st, ty) if tbl == "GSUB" else sub_gpos(st, ty)).flat()) if True else 0)
        if tbl == "GSUB" and ty in (5, 6) or tbl == "GPOS" and ty in (7, 8): pass
    mset = lk.MarkFilteringSet if (lk.LookupFlag & 0x10) else 0xFFFF
    fmt_of = lambda st: getattr(st, "Format", 0)
    LOOK.append(emit([ty, lk.LookupFlag, mset, len(sts), first >> 16, first & 0xFFFF]))

# features of the first script tag the font has (default language)
feat_list = []
if 1 <= sid <= 9 and "GSUB" in font and not any(s.ScriptTag == tags[0] for s in font["GSUB"].table.ScriptList.ScriptRecord):
    sid |= 0x40          # only first generation Indic rules (deva, not dev2): other order of the halant
for tbl in ("GSUB", "GPOS"):
    if tbl not in font: continue
    t = font[tbl].table
    recs = {s.ScriptTag: s.Script for s in t.ScriptList.ScriptRecord}
    sc = next((recs[x] for x in tags if x in recs), recs.get("DFLT"))
    if sc is None or sc.DefaultLangSys is None: continue
    for fi in sc.DefaultLangSys.FeatureIndex:
        fr = t.FeatureList.FeatureRecord[fi]
        lks = [x + (gsub_n if tbl == "GPOS" else 0) for x in fr.Feature.LookupListIndex]
        tag = fr.FeatureTag
        feat_list.append((tag, 0 if tbl == "GSUB" else 1, lks))
off_feat = len(D)
for tag, tb, lks in feat_list:
    t = int.from_bytes(tag.encode(), "big")
    emit([t >> 16, t & 0xFFFF, tb, len(lks)] + lks)
off_canon = emit([x for p in canon for x in p])

# ---------------------------------------------------------------- C files
fam = font["name"].getDebugName(1) or path.split("/")[-1]
LIC = "\n * " + credit if credit else ("Bitstream Vera license,\n * see src/fonts/LICENSE-DejaVu.txt. Credit: the DejaVu fonts." if "DejaVu" in fam else
       "SIL Open Font\n * License 1.1, see src/fonts/LICENSE-Noto-OFL.txt. Credit: the Noto project (Google).")
head = lambda what: [f"/* {what}",
     f" * Made by tools/make-script-font.py from {path.split('/')[-1]}" + (f" (font {font_no})" if font_no else "") +
     (f", only the characters of {text_file.split('/')[-1]}" if text_file else "") + ".",
     " * Glyph shapes and shaping rules come from that font and keep its license: " + LIC + " */",
     '#include "zl_ui.h"', ""]
def nums(arr, per, fmt=str):
    return ["\t" + ",".join(fmt(x) for x in arr[i:i + per]) + "," for i in range(0, len(arr), per)] or ["\t0,"]
P = f"zl_ui_otl_{name}"
o = head(f"{name}: {fam} for script '{script}': {len(entries)} code points, {len(glist)} glyphs" +
         ("" if simple else ", and the font's shaping rules in zerolag-ui's own table format (shared by all sizes)."))
o.append(f"const uint32_t {P}_cp[{len(entries)}] = {{")
o += nums([c for c, _ in entries], 12, lambda c: f"0x{c:04X}")
o.append("};")
if not simple:
    o.append(f"const uint16_t {P}_d[{len(D)}] = {{"); o += nums(D, 20); o.append("};")
    o.append(f"const uint32_t {P}_sub[{max(1, len(SUB))}] = {{"); o += nums(SUB or [0], 16); o.append("};")
    o.append(f"const uint32_t {P}_look[{max(1, len(LOOK))}] = {{"); o += nums(LOOK or [0], 16); o.append("};")
os.makedirs(out_dir, exist_ok=True)
open(f"{out_dir}/script_{name}.c", "w").write("\n".join(o) + "\n")
print(f"{name}: {len(entries)} code points, {len(glist)} glyphs, tables {len(D) * 2} B, {len(LOOK)} lookups, "
      f"{len(feat_list)} features", file=sys.stderr)
for px in sizes:
    line_h, base, bmp, gls, packed = render(px)
    BPP = "4 | ZL_UI_FONT_RLE" if packed else "4"
    raw = sum(h * ((w + 1) // 2) for _, _, w, h, _, _ in gls)
    o = head(f"zl_ui_font_{name}_{px}: {fam} {px} px, {len(gls)} glyphs, 4-bit alpha" + (f" packed ({len(bmp)} B, {raw} B unpacked)." if packed else f" ({raw} B)."))
    o.append(f"extern const uint32_t {P}_cp[];")
    if not simple: o.append(f"extern const uint16_t {P}_d[];\nextern const uint32_t {P}_sub[], {P}_look[];")
    o.append(f"static const zl_ui_glyph gl[{len(gls)}] = {{")
    o += ["\t{ %d, %d, %d, %d, %d, %d }," % g for g in gls]
    o.append("};")
    o.append(f"static const uint8_t bmp[{max(1, len(bmp))}] = {{"); o += nums(bmp, 32); o.append("};")
    if simple:
        o.append(f"const zl_ui_font zl_ui_font_{name}_{px} = {{ {line_h}, {base}, {BPP}, {len(entries)}, {P}_cp, gl, bmp, NULL, NULL, {px} }};")
    else:
        o.append(f"static const zl_ui_otl otl = {{ {P}_d, {P}_sub, {P}_look, {off_cls}, {off_adv}, {off_feat}, {off_ms}, {off_canon},")
        o.append(f"\t{len(gls)}, {upem}, {len(LOOK)}, {len(feat_list)}, {len(ms)}, {len(canon)}, {ms_first}, {sid}, {px} }};")
        o.append(f"const zl_ui_font zl_ui_font_{name}_{px} = {{ {line_h}, {base}, {BPP}, {len(entries)}, {P}_cp, gl, bmp, NULL, &otl, {px} }};")
    open(f"{out_dir}/script_{name}_{px}.c", "w").write("\n".join(o) + "\n")
    print(f"zl_ui_font_{name}_{px}: line {line_h} base {base}, pictures {len(bmp)} B packed ({raw} B unpacked)", file=sys.stderr)
if os.environ.get("ZL_GLYPH_NAMES"):
    json.dump(glist, open(os.environ["ZL_GLYPH_NAMES"], "w"))
if keep is not None:
    # check: the cut-down font must shape the app's text exactly like the whole font
    px0 = sizes[0] if sizes else 16
    if not sizes:
        raise SystemExit("--text needs at least one size")
    def dump(exe):
        return subprocess.run([exe, "dump"], input=lines, capture_output=True, text=True, check=True).stdout.split("\n")
    a = dump(exe)
    os.makedirs(f"{tmp}/new", exist_ok=True)
    import shutil
    for fn in (f"script_{name}.c", f"script_{name}_{px0}.c"): shutil.copy(f"{out_dir}/{fn}", f"{tmp}/new/{fn}")
    b = dump(tracer(tmp, f"{tmp}/new", f"zl_ui_font_{name}_{px0}"))
    def names(line, nl):
        it = line.split()
        return (it[0], [(nl[int(g)], x, y) for g, x, y in (v.split(":") for v in it[1:])]) if it else None
    bad = [ln for ln, x, y in zip(lines.split("\n"), a, b) if names(x, full_names) != names(y, glist)]
    if bad and os.environ.get("ZL_TRACE_DEBUG"):
        for ln, x, y in zip(lines.split("\n"), a, b):
            if names(x, full_names) != names(y, glist): print(ln, names(x, full_names), names(y, glist), sep="\n", file=sys.stderr); break
    if bad:
        print(f"{name}: the cut-down font shapes {len(bad)} lines differently, for example: {bad[0]!r}. "
              "Make it again without --text, or report this.", file=sys.stderr)
        sys.exit(1)
    print(f"{name}: checked, {len(lines.split(chr(10))) - 1} text lines shape the same as with the whole font", file=sys.stderr)
