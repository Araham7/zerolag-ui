#!/usr/bin/env python3
# Copyright (c) 2026 Araham Abeddin. Part of zerolag-ui.
"""google-font.py: use any Google Font in zerolag-ui. Give its name and the sizes; the tool
downloads it and writes C files. It runs on your PC, the board gets only the C files.

Use: google-font.py "FONT NAME" PX [PX ...] [options]
     google-font.py Poppins 16 20 28                 whole font, regular
     google-font.py Poppins 28 --weight 700          bold (also: --italic)
     google-font.py "Hind Siliguri" 16 --text app.c  only the characters app.c shows (small)
     google-font.py Poppins --info                   weights and scripts, writes nothing
Options:
     --weight N      100 to 900 (default 400, or the font's only weight)
     --italic        the italic style
     --script LIST   only these scripts, for example latin or latin,deva (default: all the font has)
     --text FILE     keep only the characters of FILE (a C file: of its strings)
     --name NAME     C name (default: the font name, then weight and italic if not regular)
     --out DIR       where to write (default: this repository's src/fonts)
Writes font_NAME.h (include it), font_NAME_PX.c (Latin), script_NAME_SCRIPT*.c (other scripts)
and LICENSE-FONT.txt (the font's own license: keep it with your product).
Needs: pip install pillow fonttools freetype-py   (only on your PC, never at run time)
"""
import argparse, os, re, subprocess, sys, tempfile, urllib.error, urllib.parse, urllib.request
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = "https://raw.githubusercontent.com/google/fonts/main"
LICENSES = {"ofl": ("OFL.txt", "SIL Open Font License 1.1"), "apache": ("LICENSE.txt", "Apache License 2.0"),
            "ufl": ("UFL.txt", "Ubuntu Font License 1.0")}
# Google's subset name -> script of make-script-font.py, and the characters that need that script
SUBSETS = {
    "latin-ext": "latn", "vietnamese": "latn", "cyrillic": "latn", "cyrillic-ext": "latn", "greek": "latn", "greek-ext": "latn",
    "armenian": "latn", "georgian": "latn", "devanagari": "deva", "bengali": "beng", "gurmukhi": "guru", "gujarati": "gujr",
    "oriya": "orya", "tamil": "taml", "telugu": "telu", "kannada": "knda", "malayalam": "mlym", "arabic": "arab",
    "hebrew": "hebr", "thai": "thai", "ethiopic": "ethi", "lao": "lao", "khmer": "khmr", "myanmar": "mymr", "sinhala": "sinh", "tibetan": "tibt", "chinese-simplified": "hans", "chinese-traditional": "hant",
    "chinese-hongkong": "hant", "japanese": "jpan", "korean": "kore"}
CHARS = {"latn": "\u0100-\u058f\u10a0-\u10ff\u1e00-\u1fff", "deva": "\u0900-\u097f", "beng": "\u0980-\u09ff", "guru": "\u0a00-\u0a7f",
         "gujr": "\u0a80-\u0aff", "orya": "\u0b00-\u0b7f", "taml": "\u0b80-\u0bff", "telu": "\u0c00-\u0c7f", "knda": "\u0c80-\u0cff",
         "mlym": "\u0d00-\u0d7f", "arab": "\u0600-\u06ff\u0750-\u077f", "hebr": "\u0590-\u05ff", "thai": "\u0e00-\u0e7f",
         "ethi": "\u1200-\u139f", "lao": "\u0e80-\u0eff", "khmr": "\u1780-\u17ff", "mymr": "\u1000-\u109f", "sinh": "\u0d80-\u0dff", "tibt": "\u0f00-\u0fff", "hans": "\u3400-\u9fff", "hant": "\u3400-\u9fff", "jpan": "\u3040-\u30ff\u3400-\u9fff", "kore": "\uac00-\ud7af"}
# the Latin font: ASCII, Latin-1, common punctuation and money signs
LATIN = [*range(0x20, 0x7F), *range(0xA0, 0xAD), *range(0xAE, 0x100), *map(ord, "–—‘’‚“”„†‡•…‰‹›€₹™−")]
RUNTIME = " +-.,:%/0123456789"        # always kept with --text: numbers are made while the app runs

def fetch(url):
    """The file, or None when the server says there is none."""
    req = urllib.request.Request(url, headers={"User-Agent": "Python-urllib"})
    try:
        with urllib.request.urlopen(req, timeout=60) as r: return r.read()
    except urllib.error.HTTPError as e:
        if e.code in (400, 404): return None
        raise SystemExit(f"{url}: {e}")
    except urllib.error.URLError as e:
        raise SystemExit(f"cannot reach {url}: {e.reason}")

def about(family):
    """What the google/fonts repository says about a font."""
    folder = re.sub(r"[^a-z0-9]", "", family.lower())
    for lic in LICENSES:
        raw = fetch(f"{REPO}/{lic}/{folder}/METADATA.pb")
        if raw: break
    else:
        raise SystemExit(f'no Google Font is named "{family}". Look the name up on fonts.google.com')
    t = raw.decode("utf-8")
    styles = set()
    wght = re.search(r'tag: "wght"\s+min_value: ([\d.]+)\s+max_value: ([\d.]+)', t)
    for f in re.findall(r"^fonts \{(.*?)^\}", t, re.S | re.M):
        style, w = re.search(r'style: "(\w+)"', f)[1], int(re.search(r"weight: (\d+)", f)[1])
        styles.add((style, w))
        if wght: styles.update((style, x) for x in range(100, 1000, 100) if float(wght[1]) <= x <= float(wght[2]))
    return {"name": re.search(r'^name: "(.*)"', t, re.M)[1], "styles": styles, "lic": lic, "folder": folder,
            "subsets": [s for s in re.findall(r'^subsets: "(.*)"', t, re.M) if s != "menu"],
            "copyright": (re.search(r'copyright: "((?:[^"\\]|\\.)*)"', t) or ["", ""])[1].replace('\\"', "'")}

def download(name, weight, italic):
    axis = f"ital,wght@1,{weight}" if italic else f"wght@{weight}"
    css = fetch(f"https://fonts.googleapis.com/css2?family={urllib.parse.quote_plus(name)}:{axis}")
    m = css and re.search(r"url\((https://fonts\.gstatic\.com/[^)]+)\)", css.decode("utf-8"))
    data = m and fetch(m[1])
    if not data: raise SystemExit(f"Google Fonts did not give {name} {weight}{' italic' if italic else ''}")
    return data

def shown_text(fn):
    t = open(fn, encoding="utf-8").read()
    return "".join(re.findall(r'"((?:[^"\\\n]|\\.)*)"', t)) if fn.endswith((".c", ".h", ".cpp", ".ino")) else t

def main():
    ap = argparse.ArgumentParser(usage='google-font.py "FONT NAME" PX [PX ...] [options]', description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("family"); ap.add_argument("px", type=int, nargs="*")
    ap.add_argument("--weight", type=int); ap.add_argument("--italic", action="store_true")
    ap.add_argument("--script"); ap.add_argument("--text"); ap.add_argument("--name")
    ap.add_argument("--out", default=os.path.join(os.path.dirname(HERE), "src", "fonts")); ap.add_argument("--info", action="store_true")
    a = ap.parse_args()
    info = about(a.family)
    name, style = info["name"], "normal"
    if a.italic or all(s == "italic" for s, _ in info["styles"]): style, a.italic = "italic", True
    scripts = sorted({SUBSETS[s] for s in info["subsets"] if s in SUBSETS})
    unknown = [s for s in info["subsets"] if s not in SUBSETS and s != "latin"]
    if a.info or not a.px:
        print(f"{name}: {LICENSES[info['lic']][1]}")
        for st in sorted({s for s, _ in info["styles"]}, reverse=True):
            print(f"  {st}: weights {', '.join(str(w) for s, w in sorted(info['styles']) if s == st)}")
        print(f"  scripts: {', '.join(['latin'] + ['latn (more Latin, Greek, Cyrillic)' if s == 'latn' else s for s in scripts])}" + (f"   (not supported: {', '.join(unknown)})" if unknown else ""))
        return
    if min(a.px) < 6: raise SystemExit("the smallest size is 6 px")
    weights = sorted(w for s, w in info["styles"] if s == style)
    if not weights: raise SystemExit(f"{name} has no {style} style")
    weight = a.weight or (400 if 400 in weights else min(weights, key=lambda w: abs(w - 400)))
    if weight not in weights: raise SystemExit(f"{name} {style} has weights {', '.join(map(str, weights))}, not {weight}")
    if a.script:
        want = [s.strip() for s in a.script.split(",")]
        bad = [s for s in want if s != "latin" and s not in scripts]
        if bad: raise SystemExit(f"{name} has no {', '.join(bad)}; it has {', '.join(['latin'] + scripts)}")
        scripts = [s for s in want if s != "latin"]
    elif unknown:
        print(f"note: zerolag-ui cannot shape {', '.join(unknown)} yet, left out", file=sys.stderr)
    cname = a.name or info["folder"] + (f"_{weight}" if weight != 400 else "") + ("_italic" if a.italic else "")
    if not re.fullmatch(r"[A-Za-z0-9_]+", cname): raise SystemExit("--name: only letters, digits and _")

    data = download(name, weight, a.italic)
    from fontTools.ttLib import TTFont
    os.makedirs(a.out, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        ttf = f"{tmp}/{info['folder']}-{weight}{'-italic' if a.italic else ''}.ttf"
        open(ttf, "wb").write(data)
        font = TTFont(ttf)
        if any(t in font for t in ("COLR", "CBDT", "sbix", "SVG ")):
            raise SystemExit(f"{name} is a color font (emoji style). zerolag-ui fonts have one color, so it cannot be used")
        have = set(font.getBestCmap())
        text = shown_text(a.text) if a.text else None
        file, lic = LICENSES[info["lic"]]
        full = (fetch(f"{REPO}/{info['lic']}/{info['folder']}/{file}") or b"").decode("utf-8-sig")
        if not full: raise SystemExit(f"could not get the license of {name}, so nothing was made")
        owner = (info["copyright"] or full.split("\n")[0]).replace("*/", "")
        credit = f"{lic}, see LICENSE-{info['folder']}.txt. Credit: {name}, {owner}"

        made, failed = [], []
        def run(what, cmd, out=None):
            r = subprocess.run([sys.executable, *cmd], capture_output=True, text=True)
            print(r.stderr.strip()[-600:] + "\n", end="", file=sys.stderr)
            if r.returncode: failed.append(what); return False
            if out: open(out, "w", encoding="utf-8").write(r.stdout)
            return True
        latin = [c for c in LATIN if c in have and (text is None or chr(c) in text + RUNTIME)]
        if (not a.script or "latin" in want) and latin:
            open(f"{tmp}/chars", "w", encoding="utf-8", newline="").write("".join(map(chr, latin)))
            for px in a.px:
                near = min((12, 14, 16, 20, 28, 40), key=lambda s: abs(s - px))    # icons and other signs come from here
                if run(f"latin {px}", [f"{HERE}/make-font.py", ttf, str(px), f"font_{cname}_{px}", "--chars", f"{tmp}/chars",
                                       "--fallback", f"zl_ui_font_{near}", "--credit", credit], f"{a.out}/font_{cname}_{px}.c"):
                    made.append(f"{cname}_{px}")
        if text is not None: scripts = [s for s in scripts if re.search(f"[{CHARS[s]}]", text)]
        def script(s):
            return run(s, [f"{HERE}/make-script-font.py", ttf, s, f"{cname}_{s}", *map(str, a.px), "--out", a.out, "--credit", credit, "--fit",
                       *(["--text", a.text] if a.text else [])])
        with ThreadPoolExecutor(os.cpu_count()) as pool:
            for s, ok in zip(scripts, pool.map(script, scripts)):
                if ok: made += [f"{cname}_{s}_{px}" for px in a.px]
    if not made: raise SystemExit(f"{name}: no font was made")
    open(f"{a.out}/LICENSE-{info['folder']}.txt", "w", encoding="utf-8").write(full)
    # The header lists this run's fonts and those of earlier runs (other sizes) that are still there.
    h = f"{a.out}/font_{cname}.h"
    old = re.findall(r"zl_ui_font_(\w+);", open(h, encoding="utf-8").read()) if os.path.exists(h) else []
    made += [m for m in old if m not in made and any(os.path.exists(f"{a.out}/{p}_{m}.c") for p in ("font", "script"))]
    made.sort(key=lambda m: (not re.fullmatch(cname + r"_\d+", m), re.sub(r"\d+$", "", m), int(m.rsplit("_", 1)[1])))
    guard = f"ZL_UI_FONT_{cname.upper()}_H"
    open(h, "w", encoding="utf-8").write("\n".join([
        f"/* {name} {weight}{' italic' if a.italic else ''} for zerolag-ui. Made by tools/google-font.py.",
        f" * {credit} */", f"#ifndef {guard}", f"#define {guard}", '#include "zl_ui.h"',
        *(f"extern const zl_ui_font zl_ui_font_{m};" for m in made), "#endif", ""]))
    print(f"\n{name}: made {', '.join('zl_ui_font_' + m for m in made)}\nIn your app:\n  #include \"fonts/font_{cname}.h\"")
    for m in made:
        print(f"  zl_ui_set_font(label, &zl_ui_font_{m});" if re.fullmatch(cname + r"_\d+", m) else f"  zl_ui_font_add(&zl_ui_font_{m});")
    if "Reserved Font Name" in full.split("-----")[0]:
        print(f"note: the font's name is reserved (OFL). To give your changed copy to others, pick another C name with --name.")
    if failed: raise SystemExit(f"{name}: could not make {', '.join(failed)} (reason above)")

if __name__ == "__main__":
    main()
