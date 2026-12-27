#!/usr/bin/env python3
"""make-script-font.py: make a zerolag-ui font for a complex script (Hindi, Bangla, Urdu...)
from a TTF/OTF font: 4-bit glyph bitmaps plus the font's own shaping rules (OpenType GSUB,
GPOS and GDEF), written in zerolag-ui's own compact table format. zerolag-ui's shaper
(src/zl_ui_shape.c) reads those tables at run time, so the C code needs no font library.

Use: make-script-font.py FONT.ttf PX NAME SCRIPT > NAME.c
     SCRIPT: deva beng gujr guru orya taml telu knda mlym arab hebr thai latn
Needs: pip install fonttools freetype-py   (only to make fonts, never at run time)

The glyph shapes and the rules come from the font and keep its license (written at the top
of the C file). Everything else (this tool, the table format) is zerolag-ui's own.
"""
import io, sys
from fontTools.ttLib import TTFont
from fontTools import subset
import freetype

path, px, name, script = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4]

# script: (OpenType script tags to try, code point ranges, zerolag-ui script id)
INDIC_F = ["locl", "ccmp", "nukt", "akhn", "rphf", "rkrf", "pref", "blwf", "abvf", "half", "pstf", "vatu", "cjct",
           "init", "pres", "abvs", "blws", "psts", "haln", "calt", "clig", "liga", "rlig",
           "abvm", "blwm", "dist", "kern", "mark", "mkmk"]
ARAB_F = ["locl", "ccmp", "isol", "fina", "fin2", "fin3", "medi", "med2", "init", "rlig", "calt", "liga", "mset",
          "curs", "kern", "mark", "mkmk"]
SIMPLE_F = ["locl", "ccmp", "liga", "clig", "calt", "rlig", "kern", "mark", "mkmk"]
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
    "latn": (["latn", "cyrl", "grek", "DFLT"], [(0x0100, 0x024F), (0x0250, 0x02AF), (0x0370, 0x03FF), (0x0400, 0x052F),
             (0x0530, 0x058F), (0x10A0, 0x10FF), (0x1E00, 0x1EFF), (0x1F00, 0x1FFF), (0x2000, 0x206F), (0x20A0, 0x20CF)], 0, []),
}
tags, ranges, sid, feats = SCRIPTS[script]

src = TTFont(path)
cmap = src.getBestCmap()
cps = sorted(cp for lo, hi in ranges for cp in range(lo, hi + 1) if cp in cmap)
cps += [cp for cp in COMMON if cp in cmap and cp not in cps]
cps = sorted(set(cps))

# Keep only these code points and the glyphs the shaping rules can reach (fontTools does the closure).
opt = subset.Options()
opt.layout_features = feats
opt.layout_scripts = tags
opt.name_IDs = []
opt.notdef_outline = False
opt.glyph_names = True
opt.hinting = True
opt.drop_tables += ["FFTM"]
ss = subset.Subsetter(opt)
ss.populate(unicodes=cps)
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

# ---------------------------------------------------------------- bitmaps (FreeType, light hinting)
face = freetype.Face(io.BytesIO(data))
face.set_pixel_sizes(0, px)
asc = face.size.ascender / 64.0
desc = -face.size.descender / 64.0
base = int(round(asc)); line_h = int(round(asc + desc))
hmtx = font["hmtx"].metrics
bmp, gls = [], []
for g in glist:
    face.load_glyph(gid[g], freetype.FT_LOAD_RENDER | freetype.FT_LOAD_TARGET_LIGHT)
    s = face.glyph
    b = s.bitmap
    w, h = b.width, b.rows
    ofs = len(bmp)
    for y in range(h):
        row = [(b.buffer[y * b.pitch + x] + 8) // 17 for x in range(w)]
        if w % 2: row.append(0)
        for x in range(0, len(row), 2):
            bmp.append(row[x] << 4 | row[x + 1])
    adv = int(round(hmtx[g][0] * px / upem))
    gx, gy = s.bitmap_left, base - s.bitmap_top
    assert 0 <= adv < 256 and w < 256 and h < 256 and -128 <= gx < 128 and -128 <= gy < 128, (g, adv, w, h, gx, gy)
    gls.append((ofs, adv, w, h, gx, gy))

# ---------------------------------------------------------------- tables, own format (see zl_ui_shape.c)
D, SUB, LOOK = [], [], []
def u(v): return v & 0xFFFF
def emit(block): o = len(D); D.extend(u(x) for x in block); return o

class Blk:
    """A block of u16 with children placed after it; offsets are relative to the block start."""
    def __init__(s): s.w, s.fix = [], []
    def put(s, *v): s.w.extend(v)
    def ref(s, child): s.fix.append((len(s.w), child)); s.w.append(0)
    def flat(s):
        out = list(s.w)
        for pos, ch in s.fix:
            out[pos] = len(out); out.extend(ch.flat())
        assert len(out) < 65536
        return out

def cov(c):
    b = Blk(); gs = sorted(L(g) for g in c.glyphs); b.put(len(gs), *gs); return b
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
    first = len(SUB)
    for st in sts:
        SUB.append(emit((sub_gsub(st, ty) if tbl == "GSUB" else sub_gpos(st, ty)).flat()) if True else 0)
        if tbl == "GSUB" and ty in (5, 6) or tbl == "GPOS" and ty in (7, 8): pass
    mset = lk.MarkFilteringSet if (lk.LookupFlag & 0x10) else 0xFFFF
    fmt_of = lambda st: getattr(st, "Format", 0)
    LOOK.append(emit([ty, lk.LookupFlag, mset, len(sts), first >> 16, first & 0xFFFF]))

# features of the first script tag the font has (default language)
feat_list = []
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

# ---------------------------------------------------------------- C file
fam = font["name"].getDebugName(1) or path.split("/")[-1]
LIC = ("Bitstream Vera license,\n * see src/fonts/LICENSE-DejaVu.txt. Credit: the DejaVu fonts." if "DejaVu" in fam else
       "SIL Open Font\n * License 1.1, see src/fonts/LICENSE-Noto-OFL.txt. Credit: the Noto project (Google).")
o = [f"/* {name}: {fam} {px}px for script '{script}', {len(glist)} glyphs ({len(entries)} with a code point),",
     f" * 4-bit alpha, with the font's shaping rules in zerolag-ui's own table format.",
     f" * Made by tools/make-script-font.py from {path.split('/')[-1]}.",
     " * Glyph shapes and shaping rules come from that font and keep its license: " + LIC + " */",
     '#include "zl_ui.h"', "",
     f"static const uint32_t cp[{len(entries)}] = {{"]
for i in range(0, len(entries), 12): o.append("\t" + ", ".join(f"0x{c:04X}" for c, _ in entries[i:i + 12]) + ",")
o.append("};")
o.append(f"static const zl_ui_glyph gl[{len(gls)}] = {{")
for g in gls: o.append("\t{ %d, %d, %d, %d, %d, %d }," % g)
o.append("};")
o.append(f"static const uint8_t bmp[{max(1, len(bmp))}] = {{")
for i in range(0, len(bmp), 24): o.append("\t" + ",".join(str(x) for x in bmp[i:i + 24]) + ",")
if not bmp: o.append("\t0,")
o.append("};")
o.append(f"static const uint16_t d[{len(D)}] = {{")
for i in range(0, len(D), 20): o.append("\t" + ",".join(str(x) for x in D[i:i + 20]) + ",")
o.append("};")
o.append(f"static const uint32_t sub[{max(1, len(SUB))}] = {{ " + ", ".join(str(x) for x in SUB or [0]) + " };")
o.append(f"static const uint32_t look[{max(1, len(LOOK))}] = {{ " + ", ".join(str(x) for x in LOOK or [0]) + " };")
o.append(f"static const zl_ui_otl otl = {{ d, sub, look, {off_cls}, {off_adv}, {off_feat}, {off_ms}, {off_canon},")
o.append(f"\t{len(gls)}, {upem}, {len(LOOK)}, {len(feat_list)}, {len(ms)}, {len(canon)}, {ms_first}, {sid}, {px} }};")
o.append(f"const zl_ui_font {name} = {{ {line_h}, {base}, 4, {len(entries)}, cp, gl, bmp, NULL, &otl, {px} }};")
print("\n".join(o))
import os, json
if os.environ.get("ZL_GLYPH_NAMES"):
    json.dump(glist, open(os.environ["ZL_GLYPH_NAMES"], "w"))
print(f"{name}: {len(gls)} glyphs, bitmaps {len(bmp)} B, tables {len(D) * 2} B, {len(LOOK)} lookups, "
      f"{len(feat_list)} features, line {line_h} base {base}", file=sys.stderr)
