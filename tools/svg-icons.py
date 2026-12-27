#!/usr/bin/env python3
"""svg-icons.py: turn React icons (by name) or your own SVG files into zerolag-ui icons.
Part of zerolag-ui. (c) 2026 Araham Abeddin

Use: svg-icons.py NAME PX[,PX...] ICON [ICON...] [options]
     svg-icons.py --find TEXT              search the names of all React icons
     NAME: a C name for this set, e.g. app_icons
     PX:   icon size in pixels, 8 to 128; several sizes make several fonts: 16,24
     ICON: a name from https://react-icons.github.io (FaHouse, MdWifi), pack/Name when two
           packs have the same name (fa6/FaHouse), or a file (logo.svg)
     --out DIR       where to write (default: this folder)
     --color         color pictures (ARGB8888) for zl_ui_image_create(), not a font
     --lite          1-bit pictures for zerolag-ui-lite (zll_icon)
     --start HEX     first code point (default F000); give a second set of icons in the same
                     app another start, so that the sets do not overlap
     --license TEXT  license of your SVG files, written into the C file
     --package FILE  use this react-icons .tgz, no download

Writes NAME.h and NAME.c. The default output is a zl_ui_font of icons: every widget that
takes an icon or a text can show them, in the color of its text.

It needs only Python 3. The first React icon downloads the react-icons package once from the
npm registry (23 MB, checked against its SHA-512, kept in ~/.cache/zerolag-ui); its
JavaScript is only read as data and never run. SVG reading and drawing are our own code.
The icons keep the license of their pack: it is printed, and written at the top of NAME.c.
"""
import argparse, base64, hashlib, json, math, os, re, sys, tarfile, urllib.request
import xml.etree.ElementTree as ET

VERSION = "5.7.0"
SHA512 = "LBLy340Rzqy6+/yVhZKT3B/QpP1BZaesGqasf09HPOBzRarcDIFH0WwXlXQfE7q7ipxK4MSiC5DIBWURCny6fw=="
URL = f"https://registry.npmjs.org/react-icons/-/react-icons-{VERSION}.tgz"
SUB = 16                                                   # sample rows per pixel
BLACK = (0, 0, 0)
notes = []                                                 # things the user should know about one icon


def die(msg):
    sys.exit("svg-icons.py: " + msg)


def note(msg):
    if msg not in notes:
        notes.append(msg)


# ------------------------------------------------------------------ the react-icons package

class Package:
    def __init__(self, path):
        if not path:
            cache = os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache")
            path = os.path.join(cache, "zerolag-ui", f"react-icons-{VERSION}.tgz")
            if not os.path.exists(path):
                print(f"downloading {URL} (23 MB, only once)", file=sys.stderr)
                try:
                    with urllib.request.urlopen(URL, timeout=60) as r:
                        data = r.read()
                except OSError as e:
                    die(f"download failed: {e}")
                if base64.b64encode(hashlib.sha512(data).digest()).decode() != SHA512:
                    die("the downloaded package is damaged (SHA-512 differs)")
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path + ".part", "wb") as f:
                    f.write(data)
                os.replace(path + ".part", path)
        self.src, manifest = {}, ""
        try:
            with tarfile.open(path) as t:                  # read in memory, nothing is unpacked to disk
                for m in t:
                    p = m.name.split("/")
                    if p[-1] != "index.mjs" and p[-1] != "iconsManifest.mjs":
                        continue
                    text = t.extractfile(m).read().decode()
                    if p[-1] == "iconsManifest.mjs":
                        manifest = text
                    elif len(p) == 3 and p[1] != "lib":
                        self.src[p[1]] = text
        except (OSError, tarfile.TarError) as e:
            die(f"cannot read {path}: {e}")
        a, b = manifest.find("["), manifest.rfind("]")
        self.info = {x["id"]: x for x in json.loads(manifest[a:b + 1])} if a >= 0 else {}
        self.names = {k: re.findall(r"function (\w+) ?\(", s) for k, s in self.src.items()}

    def get(self, want):
        pack, _, name = want.rpartition("/")
        if pack and pack not in self.names:
            die(f"{want}: no pack '{pack}' (packs: {' '.join(sorted(self.names))})")
        hits = [k for k in sorted(self.names) if name in self.names[k] and pack in ("", k)]
        if not hits:
            low = name.lower()
            near = [f"{k}/{n}" for k in sorted(self.names) for n in self.names[k] if low[2:] in n.lower()][:8]
            die(f"no React icon '{want}'." + (f" Similar: {' '.join(near)}" if near else " Try --find"))
        if len(hits) > 1:
            die(f"{name} is in several packs, write one of: " + " ".join(f"{k}/{name}" for k in hits))
        s = self.src[hits[0]]
        at = re.search(r"function " + re.escape(name) + r" ?\(.*?GenIcon\(", s, re.S).end()
        tree = json.JSONDecoder().raw_decode(s, at)[0]
        i = self.info.get(hits[0], {})
        lic = f"{i.get('name', hits[0])}, {i.get('license', 'license unknown')}, {i.get('licenseUrl', i.get('projectUrl', ''))}"
        # what react-icons itself sets on the <svg>
        return tree, {"fill": "currentColor", "stroke": "currentColor", "strokeWidth": "0"}, name, lic


def camel(s):
    return re.sub(r"-(\w)", lambda m: m.group(1).upper(), s.split("}")[-1])


def svg_file(path, lic):
    try:
        root = ET.parse(path).getroot()
    except (OSError, ET.ParseError) as e:
        die(f"{path}: {e}")
    if camel(root.tag) != "svg":
        die(f"{path}: not an SVG file")

    def conv(e):
        if not isinstance(e.tag, str):                     # a comment
            return None
        return {"tag": camel(e.tag), "attr": {camel(k): v for k, v in e.attrib.items()},
                "child": [c for c in map(conv, e) if c]}
    name = re.sub(r"\W+", "_", os.path.splitext(os.path.basename(path))[0]).strip("_") or "icon"
    return conv(root), {}, name, lic or f"license not given ({os.path.basename(path)}): check it yourself"


# ------------------------------------------------------------------ numbers, matrices, colors

NUM = re.compile(r"[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?")


def nums(s):
    return [float(x) for x in NUM.findall(s or "")]


def length(v, full=0.0, dflt=0.0):
    n = nums(v)
    return dflt if not n else n[0] * full / 100 if str(v).strip().endswith("%") else n[0]


def mul(m, n):                                             # first n, then m
    a, b, c, d, e, f = m
    g, h, i, j, k, l = n
    return (a * g + c * h, b * g + d * h, a * i + c * j, b * i + d * j, a * k + c * l + e, b * k + d * l + f)


def app(m, p):
    return (m[0] * p[0] + m[2] * p[1] + m[4], m[1] * p[0] + m[3] * p[1] + m[5])


def transform(s):
    m = (1, 0, 0, 1, 0, 0)
    for f, a in re.findall(r"(\w+)\s*\(([^)]*)\)", s or ""):
        v = nums(a)
        if f == "matrix" and len(v) == 6:
            t = tuple(v)
        elif f == "translate" and v:
            t = (1, 0, 0, 1, v[0], v[1] if len(v) > 1 else 0)
        elif f == "scale" and v:
            t = (v[0], 0, 0, v[-1], 0, 0)
        elif f == "rotate" and v:
            c, k = math.cos(math.radians(v[0])), math.sin(math.radians(v[0]))
            t = (c, k, -k, c, 0, 0)
            if len(v) == 3:
                t = mul(mul((1, 0, 0, 1, v[1], v[2]), t), (1, 0, 0, 1, -v[1], -v[2]))
        elif f == "skewX" and v:
            t = (1, 0, math.tan(math.radians(v[0])), 1, 0, 0)
        elif f == "skewY" and v:
            t = (1, math.tan(math.radians(v[0])), 0, 1, 0, 0)
        else:
            note(f"transform {f}() is not understood")
            continue
        m = mul(m, t)
    return m


COLORS = {"black": 0, "white": 0xFFFFFF, "red": 0xFF0000, "green": 0x008000, "blue": 0x0000FF, "yellow": 0xFFFF00,
          "orange": 0xFFA500, "gray": 0x808080, "grey": 0x808080, "silver": 0xC0C0C0, "purple": 0x800080,
          "cyan": 0x00FFFF, "magenta": 0xFF00FF, "lime": 0x00FF00, "navy": 0x000080, "teal": 0x008080,
          "maroon": 0x800000, "olive": 0x808000, "pink": 0xFFC0CB, "brown": 0xA52A2A, "gold": 0xFFD700}


def color(s, ids):
    """None = not painted, else (r, g, b, alpha). currentColor is black: a font icon ignores it."""
    s = (s or "").strip()
    low = s.lower()
    if low in ("none", "transparent"):
        return None
    if low in ("currentcolor", "inherit", ""):
        return BLACK + (1.0,)
    if low[0] == "#":
        h = low[1:]
        if len(h) in (3, 4):
            h = "".join(c * 2 for c in h)
        if re.fullmatch(r"[0-9a-f]{6}([0-9a-f]{2})?", h):
            return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4)) + (int(h[6:] or "ff", 16) / 255,)
    if low.startswith("rgb"):
        v = re.findall(r"([\d.]+)(%?)", low)
        if len(v) >= 3:
            c = tuple(min(255, round(float(n) * (2.55 if p else 1))) for n, p in v[:3])
            return c + ((float(v[3][0]) / (100 if v[3][1] else 1)) if len(v) > 3 else 1.0,)
    if low in COLORS:
        c = COLORS[low]
        return (c >> 16, c >> 8 & 255, c & 255, 1.0)
    m = re.match(r"url\(['\"]?#([^)'\"]+)", s)
    if m and m.group(1) in ids:                            # gradient: one color, the middle of its stops
        cs = []
        for st in ids[m.group(1)].get("child") or []:
            a = attrs(st)
            c = color(a.get("stopColor", "black"), {})
            if c:
                cs.append(c[:3] + (c[3] * length(a.get("stopOpacity"), 1, 1.0),))
        if cs:
            note("a gradient became one color")
            return tuple(round(sum(c[i] for c in cs) / len(cs)) for i in range(3)) + (sum(c[3] for c in cs) / len(cs),)
    note(f"color '{s}' is not understood, black used")
    return BLACK + (1.0,)


# ------------------------------------------------------------------ paths to polygons

def cubic(out, p1, p2, p3, tol):
    p0 = out[-1]
    d = max(math.hypot(p0[0] - 2 * p1[0] + p2[0], p0[1] - 2 * p1[1] + p2[1]),
            math.hypot(p1[0] - 2 * p2[0] + p3[0], p1[1] - 2 * p2[1] + p3[1]))
    n = min(64, max(1, math.ceil(math.sqrt(0.75 * d / tol))))
    for i in range(1, n + 1):
        t = i / n
        u = 1 - t
        a, b, c, e = u * u * u, 3 * u * u * t, 3 * u * t * t, t * t * t
        out.append((a * p0[0] + b * p1[0] + c * p2[0] + e * p3[0], a * p0[1] + b * p1[1] + c * p2[1] + e * p3[1]))


def arc(out, rx, ry, rot, large, sweep, p1, tol):
    """The SVG elliptic arc, by the center formulas of the SVG standard (appendix B.2)."""
    p0 = out[-1]
    rx, ry = abs(rx), abs(ry)
    if p0 == p1:
        return
    if not rx or not ry:
        out.append(p1)
        return
    c, s = math.cos(math.radians(rot)), math.sin(math.radians(rot))
    dx, dy = (p0[0] - p1[0]) / 2, (p0[1] - p1[1]) / 2
    x, y = c * dx + s * dy, c * dy - s * dx
    k = (x / rx) ** 2 + (y / ry) ** 2
    if k > 1:
        rx, ry = rx * math.sqrt(k), ry * math.sqrt(k)
    q = (rx * y) ** 2 + (ry * x) ** 2
    f = math.sqrt(max(0, (rx * ry) ** 2 / q - 1)) * (-1 if large == sweep else 1)
    cx, cy = f * rx * y / ry, -f * ry * x / rx
    a0 = math.atan2((y - cy) / ry, (x - cx) / rx)
    da = math.atan2((-y - cy) / ry, (-x - cx) / rx) - a0
    if sweep and da < 0:
        da += 2 * math.pi
    if not sweep and da > 0:
        da -= 2 * math.pi
    mx, my = c * cx - s * cy + (p0[0] + p1[0]) / 2, s * cx + c * cy + (p0[1] + p1[1]) / 2
    n = max(1, math.ceil(abs(da) / arc_step(max(rx, ry), tol)))
    for i in range(1, n):
        a = a0 + da * i / n
        ex, ey = rx * math.cos(a), ry * math.sin(a)
        out.append((c * ex - s * ey + mx, s * ex + c * ey + my))
    out.append(p1)


def arc_step(r, tol):
    return max(0.06, 2 * math.acos(max(0.0, 1 - tol / r)) if r > tol else 1.5)


def path(d, tol):
    """[(points, closed)] of an SVG path. A mistake ends the path there, as in browsers."""
    subs, cur, i, cmd, last, ctrl = [], None, 0, "", "", None
    start = pos = (0.0, 0.0)
    sep = re.compile(r"[\s,]*")
    flag = re.compile(r"[01]")

    def read(kinds):
        nonlocal i
        v = []
        for k in kinds:
            i = sep.match(d, i).end()
            m = (flag if k == "f" else NUM).match(d, i)
            if not m:
                return None
            v.append(float(m.group()))
            i = m.end()
        return v

    while True:
        i = sep.match(d, i).end()
        if i >= len(d):
            break
        if d[i].isalpha():
            cmd = d[i]
            i += 1
            if cmd not in "MmLlHhVvCcSsQqTtAaZz":
                note("a path has a mistake")
                break
        elif cmd in "Zz":                                  # also "": a path must start with a command
            note("a path has a mistake")
            break
        up = cmd.upper()
        if up == "Z":
            if cur and cur in [s[0] for s in subs[-1:]]:
                subs[-1] = (cur, True)
            pos, cur, last, ctrl = start, None, "Z", None
            continue
        v = read({"M": "nn", "L": "nn", "H": "n", "V": "n", "C": "nnnnnn", "S": "nnnn", "Q": "nnnn", "T": "nn",
                  "A": "nnnffnn"}[up])
        if v is None or (up != "M" and not subs):
            note("a path has a mistake")
            break
        rx, ry = pos if cmd.islower() else (0.0, 0.0)
        if up == "M":
            start = pos = (v[0] + rx, v[1] + ry)
            cur = [pos]
            subs.append((cur, False))
            cmd = "l" if cmd == "m" else "L"
            last = "M"
            continue
        if cur is None:                                    # drawing goes on after Z
            cur = [pos]
            subs.append((cur, False))
        if up == "A":
            end = (v[5] + rx, v[6] + ry)
            arc(cur, v[0], v[1], v[2], v[3], v[4], end, tol)
        elif up in "HV":
            end = (v[0] + rx, pos[1]) if up == "H" else (pos[0], v[0] + ry)
            cur.append(end)
        else:
            p = [(v[k] + rx, v[k + 1] + ry) for k in range(0, len(v), 2)]
            end = p[-1]
            mirror = (2 * pos[0] - ctrl[0], 2 * pos[1] - ctrl[1]) if ctrl and last in ("CS" if up == "S" else "QT") else pos
            if up == "L":
                cur.append(end)
            elif up in "CS":
                if up == "S":
                    p.insert(0, mirror)
                cubic(cur, p[0], p[1], end, tol)
                ctrl = p[1]
            else:
                q = mirror if up == "T" else p[0]
                cubic(cur, tuple(pos[k] + (q[k] - pos[k]) * 2 / 3 for k in (0, 1)),
                      tuple(end[k] + (q[k] - end[k]) * 2 / 3 for k in (0, 1)), end, tol)
                ctrl = q
        if up not in "CSQT":
            ctrl = None
        pos, last = end, up
    return subs


def ellipse(cx, cy, rx, ry, tol):
    if rx <= 0 or ry <= 0:
        return []
    n = max(8, math.ceil(2 * math.pi / arc_step(max(rx, ry), tol)))
    return [([(cx + rx * math.cos(2 * math.pi * k / n), cy + ry * math.sin(2 * math.pi * k / n)) for k in range(n)], True)]


def shape(tag, a, vb, tol):
    g = lambda k, full=0.0: length(a.get(k), full)
    if tag == "path":
        return path(a.get("d", ""), tol)
    if tag == "circle":
        return ellipse(g("cx", vb[2]), g("cy", vb[3]), g("r", vb[2]), g("r", vb[2]), tol)
    if tag == "ellipse":
        return ellipse(g("cx", vb[2]), g("cy", vb[3]), g("rx", vb[2]), g("ry", vb[3]), tol)
    if tag == "line":
        return [([(g("x1", vb[2]), g("y1", vb[3])), (g("x2", vb[2]), g("y2", vb[3]))], False)]
    if tag in ("polyline", "polygon"):
        v = nums(a.get("points"))
        p = list(zip(v[::2], v[1::2]))
        return [(p, tag == "polygon")] if p else []
    x, y, w, h = g("x", vb[2]), g("y", vb[3]), g("width", vb[2]), g("height", vb[3])      # rect
    if w <= 0 or h <= 0:
        return []
    rx, ry = a.get("rx"), a.get("ry")
    rx, ry = length(rx if rx is not None else ry, vb[2]), length(ry if ry is not None else rx, vb[3])
    rx, ry = min(rx, w / 2), min(ry, h / 2)
    if rx <= 0 or ry <= 0:
        return [([(x, y), (x + w, y), (x + w, y + h), (x, y + h)], True)]
    p = [(x + rx, y), (x + w - rx, y)]
    for ex, ey, lx, ly in ((x + w, y + ry, x + w, y + h - ry), (x + w - rx, y + h, x + rx, y + h),
                           (x, y + h - ry, x, y + ry), (x + rx, y, None, None)):
        arc(p, rx, ry, 0, 0, 1, (ex, ey), tol)
        if lx is not None:
            p.append((lx, ly))
    return [(p, True)]


def stroke(subs, w, cap, join, limit, tol):
    """Polygons that together cover the line. All turn the same way, so nonzero filling joins them."""
    out, r = [], w / 2

    def add(p):
        if sum(p[k - 1][0] * p[k][1] - p[k][0] * p[k - 1][1] for k in range(len(p))) < 0:
            p = p[::-1]
        out.append(p)

    for pts, closed in subs:
        p = [q for k, q in enumerate(pts) if not k or math.dist(q, pts[k - 1]) > 1e-6]
        if closed and len(p) > 1 and math.dist(p[0], p[-1]) < 1e-6:
            p.pop()
        if len(p) == 1:                                    # a dot
            x, y = p[0]
            if cap == "round":
                add(ellipse(x, y, r, r, tol)[0][0])
            elif cap == "square":
                add([(x - r, y - r), (x + r, y - r), (x + r, y + r), (x - r, y + r)])
            continue
        n = len(p)
        segs = []
        for k in range(n if closed else n - 1):
            a, b = p[k], p[(k + 1) % n]
            l = math.dist(a, b)
            segs.append((a, b, (b[0] - a[0]) / l, (b[1] - a[1]) / l))
        for k, (a, b, ux, uy) in enumerate(segs):
            e0 = r if cap == "square" and not closed and k == 0 else 0
            e1 = r if cap == "square" and not closed and k == len(segs) - 1 else 0
            ax, ay, bx, by = a[0] - ux * e0, a[1] - uy * e0, b[0] + ux * e1, b[1] + uy * e1
            nx, ny = -uy * r, ux * r
            add([(ax + nx, ay + ny), (bx + nx, by + ny), (bx - nx, by - ny), (ax - nx, ay - ny)])
        if cap == "round" and not closed:
            for q in (p[0], p[-1]):
                add(ellipse(q[0], q[1], r, r, tol)[0][0])
        for k in range(len(segs) if closed else len(segs) - 1):
            _, q, ux, uy = segs[k]
            _, _, vx, vy = segs[(k + 1) % len(segs)]
            cross, dot = ux * vy - uy * vx, ux * vx + uy * vy
            if abs(cross) < 1e-9 and dot > 0:
                continue
            if join == "round":
                add(ellipse(q[0], q[1], r, r, tol)[0][0])
                continue
            s = -r if cross > 0 else r                     # the outer side of the turn
            a, b = (q[0] - uy * s, q[1] + ux * s), (q[0] - vy * s, q[1] + vx * s)
            poly = [q, a, b]
            half = math.sqrt(max(0.0, (1 + dot) / 2))      # sine of half the angle between the lines
            if join != "bevel" and half > 1e-6 and 1 / half <= limit:
                mx, my = a[0] + b[0] - 2 * q[0], a[1] + b[1] - 2 * q[1]
                l = math.hypot(mx, my)
                poly = [q, a, (q[0] + mx / l * r / half, q[1] + my / l * r / half), b]
            add(poly)
    return out


# ------------------------------------------------------------------ drawing

def fill(polys, size, evenodd):
    """Coverage 0..1 of each pixel: SUB sample rows per pixel, exact in x."""
    rows = [[] for _ in range(size * SUB)]
    for p in polys:
        for k in range(len(p)):
            (x0, y0), (x1, y1) = p[k - 1], p[k]
            if y0 == y1:
                continue
            d = 1
            if y0 > y1:
                x0, y0, x1, y1, d = x1, y1, x0, y0, -1
            a = max(0, math.ceil(y0 * SUB - 0.5))
            b = min(size * SUB, math.ceil(y1 * SUB - 0.5))
            dx = (x1 - x0) / (y1 - y0)
            for j in range(a, b):
                rows[j].append((x0 + ((j + 0.5) / SUB - y0) * dx, d))
    cov = [0.0] * (size * size)
    for j, r in enumerate(rows):
        r.sort()
        base, wind = j // SUB * size, 0
        for (xa, d), (xb, _) in zip(r, r[1:]):
            wind += d
            if not (wind & 1 if evenodd else wind):
                continue
            a, b = max(0.0, xa), min(float(size), xb)
            if b <= a:
                continue
            i, e = int(a), min(size - 1, int(b))
            if i == e:
                cov[base + i] += (b - a) / SUB
                continue
            cov[base + i] += (i + 1 - a) / SUB
            for k in range(i + 1, e):
                cov[base + k] += 1 / SUB
            cov[base + e] += (b - e) / SUB
    return [min(1.0, c) for c in cov]


def attrs(node):
    a = dict(node.get("attr") or {})
    st = a.pop("style", None)
    if isinstance(st, str):
        st = {camel(k.strip()): v.strip() for k, _, v in (x.partition(":") for x in st.split(";")) if v}
    a.update(st or {})
    return {k: str(v) for k, v in a.items()}


INHERIT = ("fill", "stroke", "strokeWidth", "strokeLinecap", "strokeLinejoin", "strokeMiterlimit", "fillRule",
           "clipRule", "fillOpacity", "strokeOpacity", "color", "visibility", "strokeDasharray")
SHAPES = ("path", "circle", "ellipse", "line", "polyline", "polygon", "rect")
SILENT = ("defs", "title", "desc", "metadata", "clipPath", "mask", "linearGradient", "radialGradient", "symbol",
          "filter", "namedview")


class Drawing:
    """An SVG tree drawn on size x size pixels: self.rgba = [r, g, b, alpha], colors premultiplied."""

    def __init__(self, tree, defaults, size):
        self.size, self.ids, self.used = size, {}, set()
        self.index(tree)
        root = {**{"fill": "black", "stroke": "none", "strokeWidth": "1"}, **defaults, **attrs(tree)}
        vb = nums(root.get("viewBox"))
        if len(vb) != 4 or vb[2] <= 0 or vb[3] <= 0:
            vb = [0, 0, length(root.get("width")), length(root.get("height"))]
            if vb[2] <= 0 or vb[3] <= 0:
                note("no viewBox and no size, 24 x 24 used")
                vb = [0, 0, 24, 24]
        self.vb = vb
        s = size / max(vb[2], vb[3])                       # keep the shape, center it
        m = (s, 0, 0, s, (size - vb[2] * s) / 2 - vb[0] * s, (size - vb[3] * s) / 2 - vb[1] * s)
        inh = {k: root[k] for k in INHERIT if k in root}
        self.rgba = self.group({"tag": "g", "attr": {k: root[k] for k in ("opacity", "clipPath", "mask") if k in root},
                                "child": tree.get("child")}, inh, m, 0)

    def index(self, n):
        i = (n.get("attr") or {}).get("id")
        if i:
            self.ids.setdefault(i, n)
        for c in n.get("child") or []:
            self.index(c)

    def ref(self, v):
        m = re.match(r"(?:url\(['\"]?)?#([^)'\"]+)", v or "")
        return self.ids.get(m.group(1)) if m else None

    def blank(self):
        return [[0.0] * (self.size * self.size) for _ in range(4)]

    @staticmethod
    def over(dst, src, k):
        """src over dst; k = opacity of each pixel"""
        for i, a in enumerate(src[3]):
            t = a * k[i]
            if t:
                for c in range(4):
                    dst[c][i] = src[c][i] * k[i] + dst[c][i] * (1 - t)

    def group(self, node, inh, m, depth):
        out = self.blank()
        for c in node.get("child") or []:
            self.node(out, c, inh, m, depth + 1)
        return out

    def limits(self, a, inh, m, depth):
        """opacity, clip path and mask of an element, as one value per pixel (None = all full)"""
        k = None
        op = length(a.get("opacity"), 1, 1.0)
        if op < 1:
            k = [max(0.0, op)] * (self.size * self.size)
        for key in ("clipPath", "mask"):
            if a.get(key, "none") == "none":
                continue
            r = self.ref(a[key])
            if not r or r["tag"] != key:
                note(f"{key} not found")
                continue
            ra = attrs(r)
            if "objectBoundingBox" in (ra.get("clipPathUnits"), ra.get("maskContentUnits")):
                note(f"{key} units are not supported, ignored")
                continue
            m2 = mul(m, transform(ra.get("transform")))
            if key == "clipPath":
                g = self.group(r, {"fill": "black", "stroke": "none", "clip": "1", **{x: inh[x] for x in ("clipRule",) if x in inh}}, m2, depth)
                v = g[3]
            else:
                inh2 = {**inh, **{x: ra[x] for x in INHERIT if x in ra}}
                used, self.used = self.used, set()
                g = self.group(r, inh2, m2, depth)
                self.used = used
                lum = ra.get("maskType") != "alpha"
                v = [(0.2126 * g[0][i] + 0.7152 * g[1][i] + 0.0722 * g[2][i]) / 255 if lum else g[3][i] for i in range(len(g[3]))]
            k = v if k is None else [x * y for x, y in zip(k, v)]
        return k

    def node(self, out, n, inh, m, depth):
        tag, a = n["tag"], attrs(n)
        if depth > 32:
            note("nested too deep")
            return
        if tag in SILENT:
            return
        if tag not in SHAPES and tag not in ("g", "svg", "a", "use"):
            note(f"<{tag}> is not supported, left out")
            return
        if a.get("display") == "none":
            return
        if a.get("filter", "none") != "none":
            note("a filter effect was left out")
        st = {**inh, **{k: a[k] for k in INHERIT if k in a and a[k] != "inherit"}}
        m = mul(m, transform(a.get("transform")))
        k = self.limits(a, inh, m, depth)
        dst = out if k is None else self.blank()
        if tag == "use":
            r = self.ref(a.get("href"))
            if r:
                m = mul(m, (1, 0, 0, 1, length(a.get("x"), self.vb[2]), length(a.get("y"), self.vb[3])))
                self.node(dst, {**r, "tag": "g"} if r["tag"] == "symbol" else r, st, m, depth + 1)
            else:
                note("<use> of something that is not there")
        elif tag in SHAPES:
            if st.get("visibility", "visible") == "visible":
                self.paint(dst, tag, a, st, m)
        else:
            if tag == "svg":
                note("an <svg> inside the SVG is drawn without its own size")
            for c in n.get("child") or []:
                self.node(dst, c, st, m, depth + 1)
        if k is not None:
            self.over(out, dst, k)

    def paint(self, out, tag, a, st, m):
        scale = math.sqrt(abs(m[0] * m[3] - m[1] * m[2]))
        if scale < 1e-9:
            return
        tol = 0.01 / scale                                 # curves are right to 0.01 pixel
        subs = [s for s in shape(tag, a, self.vb, tol) if s[0]]
        cur = color(st["color"], self.ids) if "color" in st and "clip" not in st else None

        def put(polys, what, alpha, evenodd):
            c = color(st.get(what), self.ids)
            if c and cur and st[what].strip().lower() == "currentcolor":
                c = cur
            if not c or not polys:
                return
            cov = fill([[app(m, q) for q in p] for p in polys], self.size, evenodd)
            al = min(1.0, max(0.0, length(st.get(alpha), 1, 1.0))) * c[3]
            if al > 0 and any(cov):
                self.used.add(c[:3])
            self.over(out, [[v * x for x in cov] for v in c[:3]] + [cov], [al] * len(cov))

        if tag != "line":
            rule = st.get("clipRule" if "clip" in st else "fillRule")
            put([s[0] for s in subs], "fill", "fillOpacity", rule == "evenodd")
        w = length(st.get("strokeWidth"), self.vb[2], 1.0)
        if w > 0 and st.get("stroke", "none") != "none":
            if st.get("strokeDasharray", "none") not in ("none", "0"):
                note("a dashed line is drawn solid")
            put(stroke(subs, w, st.get("strokeLinecap", "butt"), st.get("strokeLinejoin", "miter"),
                       length(st.get("strokeMiterlimit"), 1, 4.0), tol), "stroke", "strokeOpacity", False)


# ------------------------------------------------------------------ C output

def macro(name):
    """FaArrowUp2 -> FA_ARROW_UP2"""
    s = re.sub(r"(?<=[a-z0-9])(?=[A-Z])|(?<=[A-Z])(?=[A-Z][a-z])", "_", name)
    return re.sub(r"\W", "_", s).upper()


def comment(s):
    return re.sub(r"[^\x20-\x7e]", "?", s).replace("*/", "* /").replace("/*", "/ *")


def rows(v, fmt="0x%02x", n=24):
    return ["  " + ",".join(fmt % x for x in v[i:i + n]) + "," for i in range(0, len(v), n)]


def font(name, px, pics, start):
    bmp, gl = [], []
    for alpha in pics:
        a = [int(v * 15 + 0.5) for v in alpha]
        ys = [y for y in range(px) if any(a[y * px:(y + 1) * px])]
        xs = [x for x in range(px) if any(a[x::px])]
        x0, y0 = (xs[0], ys[0]) if xs else (0, 0)
        w, h = (xs[-1] - x0 + 1, ys[-1] - y0 + 1) if xs else (0, 0)
        gl.append((len(bmp), px, w, h, x0, y0))
        for y in range(y0, y0 + h):
            r = a[y * px + x0:y * px + x0 + w] + [0] * (w & 1)
            bmp += [r[i] << 4 | r[i + 1] for i in range(0, len(r), 2)]
    f = f"{name}_{px}"
    base = int(px * 0.865 + 0.5)                           # the middle of the icon on the middle of capital letters
    o = [f"static const uint8_t bmp_{px}[{max(1, len(bmp))}] = {{"] + (rows(bmp) or ["  0"]) + ["};"]
    o += [f"static const zl_ui_glyph gl_{px}[{len(gl)}] = {{"]
    o += ["  {" + ",".join(map(str, g)) + "}," for g in gl] + ["};"]
    o += [f"const zl_ui_font {f} = {{ {px}, {base}, 4, {len(gl)}, cp, gl_{px}, bmp_{px}, 0, NULL, {px} }};", ""]
    return o, len(bmp) + len(gl) * 12


def main():
    ap = argparse.ArgumentParser(usage="svg-icons.py NAME PX[,PX...] ICON [ICON...] [options]\n"
                                 "       svg-icons.py --find TEXT", epilog="The whole help is at the top of this file.")
    ap.add_argument("name", nargs="?", metavar="NAME", help="C name of the set, e.g. app_icons")
    ap.add_argument("px", nargs="?", metavar="PX", help="size, or sizes: 16,24")
    ap.add_argument("icons", nargs="*", metavar="ICON", help="FaHouse, fa6/FaHouse or logo.svg")
    ap.add_argument("--find", metavar="TEXT", help="search React icon names")
    ap.add_argument("--out", default=".", metavar="DIR")
    kind = ap.add_mutually_exclusive_group()
    kind.add_argument("--color", action="store_true", help="color pictures for zl_ui_image_create()")
    kind.add_argument("--lite", action="store_true", help="1-bit pictures for zerolag-ui-lite")
    ap.add_argument("--start", default="F000", metavar="HEX", help="first code point (default F000)")
    ap.add_argument("--license", metavar="TEXT", help="license of your SVG files")
    ap.add_argument("--package", metavar="FILE", help="a react-icons .tgz")
    o = ap.parse_args()

    if o.find:
        pk = Package(o.package)
        hits = [(k, n) for k in sorted(pk.names) for n in pk.names[k] if o.find.lower() in n.lower()]
        for k, n in hits:
            print(f"{k}/{n}")
        for k in sorted({k for k, _ in hits}):
            i = pk.info.get(k, {})
            print(f"{k}: {i.get('name')}, {i.get('license')}", file=sys.stderr)
        sys.exit(0 if hits else f"no React icon with '{o.find}' in its name")

    if not o.name or not o.px or not o.icons:
        ap.error("NAME, PX and at least one ICON are needed")
    if not re.fullmatch(r"[A-Za-z_]\w*", o.name, re.A):
        ap.error(f"'{o.name}' is not a C name")
    if not re.fullmatch(r"\d+(,\d+)*", o.px, re.A):
        ap.error(f"'{o.px}' is not a size, write 24 or 16,24")
    sizes = sorted({int(x) for x in o.px.split(",")})
    if sizes[0] < 8 or sizes[-1] > 128:
        ap.error("sizes go from 8 to 128 pixels")
    try:
        start = int(re.sub(r"^(0x|U\+)", "", o.start, flags=re.I), 16)
    except ValueError:
        ap.error(f"'{o.start}' is not a code point, write for example F100")
    last = start + len(o.icons) - 1
    if not (0xE000 <= start and last <= 0xF8FF or 0xF0000 <= start and last <= 0xFFFFD):
        ap.error("the code points must stay inside E000 to F8FF or F0000 to FFFFD (private use)")

    pk, got, seen, lics = None, [], set(), {}
    for want in o.icons:
        if want.lower().endswith(".svg"):
            tree, dflt, name, lic = svg_file(want, o.license)
        else:
            pk = pk or Package(o.package)
            tree, dflt, name, lic = pk.get(want)
        mac = macro(name)
        if mac in seen:
            die(f"two icons get the name {mac}")
        seen.add(mac)
        lics.setdefault(lic, []).append(name)
        del notes[:]
        pics = {}
        for px in sizes:
            d = Drawing(tree, dflt, px)
            pics[px] = d.rgba
        if not any(max(p[3]) > 0.05 for p in pics.values()):
            die(f"{want}: the picture is empty (61 icons of react-icons are, in React too)" if not want.lower().endswith(".svg") else f"{want}: the picture is empty")
        if len(d.used) > 1 and not o.color:
            note(f"it has {len(d.used)} colors and becomes one shape of one color; --color keeps them")
        for t in notes:
            print(f"warning: {want}: {t}", file=sys.stderr)
        got.append((name, mac, pics))

    up = o.name.upper()
    head = [f"/* {o.name}.c: {len(got)} icons, {', '.join(map(str, sizes))} px, made by zerolag-ui tools/svg-icons.py.",
            " * The pictures keep the license of their makers. Follow it when you ship them (many ask you",
            " * to name the maker):"]
    for lic, names in lics.items():
        head.append(f" *   {comment(lic)}")
        line = " *     "
        for n in names:
            if len(line) + len(n) > 95:
                head.append(line.rstrip())
                line = " *     "
            line += n + " "
        head.append(line.rstrip())
    head[-1] += " */"
    c = head + [f'#include "{o.name}.h"', ""]
    h = [f"/* {o.name}.h: made by zerolag-ui tools/svg-icons.py. Licenses of the icons: see {o.name}.c */",
         f"#ifndef {up}_H", f"#define {up}_H", f'#include "{"zl_lite.h" if o.lite else "zl_ui.h"}"',
         "#ifdef __cplusplus", 'extern "C" {', "#endif", ""]
    total = 0
    if o.lite:
        h += ["/* zll_icon(&obj, x, y, " + f"{up}_{got[0][1]}_{sizes[0]}); */"]
        for _, mac, pics in got:
            for px in sizes:
                a, n = pics[px][3], f"{o.name}_{mac.lower()}_{px}"
                b = [sum((a[(y + k) * px + x] >= 0.5) << k for k in range(8) if y + k < px) for y in range(0, px, 8) for x in range(px)]
                if not any(b):
                    print(f"warning: {mac}: nothing is left of it at {px} px, 1 bit", file=sys.stderr)
                h += [f"extern const uint8_t {n}[{len(b)}] ZLL_PROGMEM;", f"#define {up}_{mac}_{px} {n}, {px}, {px}"]
                c += [f"const uint8_t {n}[{len(b)}] ZLL_PROGMEM = {{"] + rows(b) + ["};"]
                total += len(b)
    elif o.color:
        h += ["/* zl_ui_image_create(parent, &" + f"{o.name}_{got[0][1].lower()}_{sizes[0]}); */"]
        for _, mac, pics in got:
            for px in sizes:
                p, n = pics[px], f"{o.name}_{mac.lower()}_{px}"
                v = []
                for i, a in enumerate(p[3]):
                    a8 = int(a * 255 + 0.5)
                    v.append(a8 << 24 | sum(min(255, int(p[k][i] / a + 0.5)) << (16 - 8 * k) for k in range(3)) if a8 else 0)
                h.append(f"extern const zl_ui_image_dsc {n};")
                c += [f"static const uint32_t {n}_px[{len(v)}] = {{"] + rows(v, "0x%08x", 8) + ["};"]
                c += [f"const zl_ui_image_dsc {n} = {{ {px}, {px}, ZL_UI_IMG_ARGB8888, {n}_px }};"]
                total += len(v) * 4
    else:
        h += [f"/* Once at start: zl_ui_icons_add(&{o.name}_{sizes[0]});  then use the names below as icon or in any text. */"]
        h += [f"extern const zl_ui_font {o.name}_{px};" for px in sizes] + [""]
        for i, (name, mac, _) in enumerate(got):
            u = "".join(f"\\x{b:02X}" for b in chr(start + i).encode())
            h.append(f'#define {up}_{mac} "{u}"   /* {name}, U+{start + i:04X} */')
        c += [f"static const uint32_t cp[{len(got)}] = {{ " + ",".join(f"0x{start + i:X}" for i in range(len(got))) + " };"]
        for px in sizes:
            t, n = font(o.name, px, [p[px][3] for _, _, p in got], start)
            c += t
            total += n
    h += ["", "#ifdef __cplusplus", "}", "#endif", "#endif"]
    os.makedirs(o.out, exist_ok=True)
    for ext, t in (("h", h), ("c", c)):
        with open(os.path.join(o.out, f"{o.name}.{ext}"), "w", encoding="utf-8") as f:
            f.write("\n".join(t).rstrip("\n") + "\n")
    print(f"{os.path.join(o.out, o.name)}.c and .h: {len(got)} icons, about {(total + 512) // 1024 or 1} KB of flash")
    print("license of the icons (also in the C file):")
    for lic, names in lics.items():
        print(f"  {lic}: {' '.join(names)}")


if __name__ == "__main__":
    main()
