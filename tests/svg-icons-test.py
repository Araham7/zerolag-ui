#!/usr/bin/env python3
"""svg-icons-test.py: checks tools/svg-icons.py without the network: areas that can be worked
out by hand, SVG path rules, the package reader, and that demos/svg is up to date.
Part of zerolag-ui. (c) 2026 Araham Abeddin"""
import filecmp, importlib.util, io, json, math, os, subprocess, sys, tarfile, tempfile

top = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
tool = os.path.join(top, "tools", "svg-icons.py")
sys.dont_write_bytecode = True
spec = importlib.util.spec_from_file_location("svg_icons", tool)
t = importlib.util.module_from_spec(spec)
spec.loader.exec_module(t)
fails = checks = 0


def check(ok, what):
    global fails, checks
    checks += 1
    if not ok:
        fails += 1
        print("FAIL", what)


def draw(tag, size=24, root=None, child=None, **a):
    del t.notes[:]
    n = [{"tag": tag, "attr": a, "child": child or []}]
    return t.Drawing({"tag": "svg", "attr": {"viewBox": "0 0 24 24", **(root or {})}, "child": n}, {}, size)


def area(what, want, *k, tol=0.4, **a):
    got = sum(draw(*k, **a).rgba[3])
    check(abs(got - want) < tol, f"{what}: area {got:.2f}, right is {want:.2f}")


pi = math.pi
line = {"fill": "none", "stroke": "currentColor", "strokeWidth": "2"}
area("rect", 80.0, "rect", x="2.5", y="3", width="10", height="8", tol=0.01)
area("circle", 64 * pi, "circle", cx="12", cy="12", r="8")
area("circle at 48 px", 256 * pi, "circle", 48, cx="12", cy="12", r="8", tol=1)
area("rounded rect", 160 - (4 - pi) * 9, "rect", x="2", y="4", width="16", height="10", rx="3")
area("ring", 32 * pi, "circle", cx="12", cy="12", r="8", **line)
area("butt cap", 20, "path", d="M4 12h10", **line)
area("round cap", 20 + pi, "path", d="M4 12h10", strokeLinecap="round", **line)
area("square cap", 24, "path", d="M4 12h10", strokeLinecap="square", **line)
area("round dot", pi, "path", d="M12 12h0", strokeLinecap="round", **line)
area("miter join", 40, "path", d="M4 4h10v10", **line)
area("bevel join", 39.5, "path", d="M4 4h10v10", strokeLinejoin="bevel", **line)
area("round join", 39 + pi / 4, "path", d="M4 4h10v10", strokeLinejoin="round", **line)
area("closed square", 64 + 16, "path", d="M4 4h10v10h-10z", **line)
hole = "M2 2h20v20h-20zM7 7h10v10h-10z"
area("nonzero", 400, "path", d=hole)
area("evenodd", 300, "path", d=hole, fillRule="evenodd")
area("evenodd by style", 300, "path", d=hole, style="fill-rule: evenodd; fill: #123")
area("arc flags without spaces", 50 * pi, "path", d="M2 12a10 10 0 0120 0z")
area("relative after close", 25 + 9, "path", d="m2 2h5v5h-5zm10 10h3v3h-3z")
area("implicit lines", 50, "path", d="M2 2 12 2 12 12z")
area("numbers without spaces", 12.5, "path", d="M.5.5l5-0 0,5e0z")
area("quadratic", 2 / 3 * 10 * 5, "path", d="M4 14q5-10 10 0")
area("smooth quadratic", 2 / 3 * 5 * 5 * 2, "path", d="M4 12q2.5-10 5 0t5 0z")
area("cubic", 60, "path", d="M4 14c0-10 10-10 10 0")
area("scale + move", 100, "rect", width="5", height="5", transform="translate(3 3) scale(2)")
area("rotated", 50, "rect", x="7", y="9.5", width="10", height="5", transform="rotate(30 12 12)")
area("half opacity", 50, "rect", width="10", height="10", opacity=".5")
area("group + stroke of the root", 20, "g", root=line, child=[{"tag": "line", "attr": {"x1": "4", "x2": "14", "y1": "9", "y2": "9"}}])
area("display none", 0, "rect", width="10", height="10", display="none")
clip = {"tag": "clipPath", "attr": {"id": "c"}, "child": [{"tag": "rect", "attr": {"width": "4", "height": "24"}}]}
area("clip path", 40, "g", child=[clip, {"tag": "rect", "attr": {"width": "10", "height": "10", "clipPath": "url(#c)"}}])
mask = {"tag": "mask", "attr": {"id": "m"}, "child": [
    {"tag": "rect", "attr": {"width": "24", "height": "24", "fill": "#fff"}}, {"tag": "rect", "attr": {"width": "4", "height": "24", "fill": "#000"}}]}
area("mask", 60, "g", child=[mask, {"tag": "rect", "attr": {"width": "10", "height": "10", "mask": "url(#m)"}}])
wide = t.Drawing({"tag": "svg", "attr": {"viewBox": "0 0 48 24"}, "child": [{"tag": "rect", "attr": {"width": "48", "height": "24"}}]}, {}, 24)
check(abs(sum(wide.rgba[3]) - 24 * 12) < 0.01 and wide.rgba[3][0] == 0, "a wide picture keeps its shape, in the middle")
draw("path", d="M2 2h5q")
check(t.notes == ["a path has a mistake"], "a broken path gives a warning")
draw("text")
check("<text> is not supported, left out" in t.notes, "text gives a warning")
check([t.macro(x) for x in ("FaHouse", "MdOutlineWifi2Bar", "GiABTesting", "my-logo")]
      == ["FA_HOUSE", "MD_OUTLINE_WIFI2_BAR", "GI_AB_TESTING", "MY_LOGO"], "names")
check(t.color("#fa0", {}) == (255, 170, 0, 1.0) and t.color("rgb(1, 2, 3)", {}) == (1, 2, 3, 1.0) and t.color("none", {}) is None, "colors")


def run(*a):
    return subprocess.run([sys.executable, tool, *a], capture_output=True, text=True)


with tempfile.TemporaryDirectory() as d:
    # a package like react-icons, with our own drawing in it
    def js(name):
        return "export function %s (props) {\n  return GenIcon(%s)(props);\n};\n" % (name, json.dumps(
            {"tag": "svg", "attr": {"viewBox": "0 0 24 24"}, "child": [{"tag": "path", "attr": {"d": "M4 4h16v16H4z"}, "child": []}]}))
    files = {"package/lib/iconsManifest.mjs": 'export var IconsManifest = [{"id": "aa", "name": "Pack A", "license": "MIT */", '
             '"licenseUrl": "https://example.com/a"}, {"id": "bb", "name": "Pack B", "license": "ISC", "licenseUrl": "u"}];',
             "package/aa/index.mjs": js("AaBox") + js("Same"), "package/bb/index.mjs": js("Same")}
    tgz = os.path.join(d, "p.tgz")
    with tarfile.open(tgz, "w:gz") as f:
        for n, s in files.items():
            i = tarfile.TarInfo(n)
            i.size = len(s)
            f.addfile(i, io.BytesIO(s.encode()))
    r = run("x", "16", "AaBox", "bb/Same", "--package", tgz, "--out", d)
    c = open(os.path.join(d, "x.c")).read() if not r.returncode else ""
    h = open(os.path.join(d, "x.h")).read() if not r.returncode else ""
    check('#define X_AA_BOX "\\xEF\\x80\\x80"' in h and "X_SAME" in h and "x_16" in h, "React icons by name " + r.stderr)
    check("Pack A, MIT * /, https://example.com/a" in c and "Pack B" in c and "Pack A" in r.stdout, "the license is written and printed")
    r = run("x", "16", "Same", "--package", tgz, "--out", d)
    check(r.returncode and "aa/Same bb/Same" in r.stderr, "a name in two packs asks which one")
    check("AaBox" in run("x", "16", "XxBox", "--package", tgz).stderr, "a wrong name shows similar ones")
    check(run("--find", "box", "--package", tgz).stdout == "aa/AaBox\n", "--find")
    svg = os.path.join(top, "demos", "svg", "drop.svg")
    for bad in (("1x", "16", svg), ("x", "4", svg), ("x", "200", svg), ("x", "16", svg, "--start", "41"), ("x", "16", svg, svg), ("x", "16", "no.svg")):
        check(run(*bad, "--out", d).returncode, f"refused: {bad[:2]}")
    r = run("lt", "8,16", svg, "--lite", "--out", d)
    check("LT_DROP_16 lt_drop_16, 16, 16" in open(os.path.join(d, "lt.h")).read(), "--lite " + r.stderr)
    subprocess.run([os.path.join(top, "demos", "svg", "make.sh"), d], check=True, stdout=subprocess.DEVNULL)
    for n in ("own_icons.c", "own_icons.h", "own_color.c", "own_color.h"):
        check(filecmp.cmp(os.path.join(d, n), os.path.join(top, "demos", "svg", n), False), f"demos/svg/{n} is old: run demos/svg/make.sh")
print(f"svg icons: {checks} checks, {fails} failed")
sys.exit(bool(fails))
