#!/usr/bin/env python3
"""draw-icons.py: draws the zerolag-ui icon set (tools/icon-set.txt) at 16 and 24 px.
Part of zerolag-ui. (c) 2026 Araham Abeddin

  python3 tools/draw-icons.py                       the whole set, into src/ and lite/
  python3 tools/draw-icons.py --only home,wifi,bell --name my_icons -o my_icons.c
                                                    a small font with only these icons, 16 + 24 px
                                                    (zl_ui_my_icons_16, zl_ui_my_icons_24)
  python3 tools/draw-icons.py --list                all names

Lines are exact: each pixel gets its value from the distance to the line. At 24 px one grid step is
one pixel. At 16 px the points move to whole pixels around the middle, so that lines stay sharp and
both sides stay equal. Needs only Python; Pillow (optional) for the picture sheets."""
import argparse, math, os, re, sys

TOP = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
FIRST = 0xE000                                   # private use area, U+E000 - U+E0FF is for this set
TINT = 0.28                                      # the light fill inside a shape
SIZES = {16: (0.7, 7.5, 1.3), 24: (1.0, 12.0, 2.0)}  # size: scale, middle, line width

def load():
    icons = []
    for ln in open(os.path.join(TOP, 'tools', 'icon-set.txt'), encoding='utf-8'):
        if ln.strip() and not ln.startswith('#'):
            name, group, steps = (p.strip() for p in ln.split('|'))
            icons.append((name, group, steps))
    assert len({i[0] for i in icons}) == len(icons), 'an icon name is used twice'
    return icons

class Pen:
    """Coverage of one icon at one size."""
    def __init__(self, size):
        self.n = size
        self.k, self.mid, self.lw = SIZES[size]
        self.a = [0.0] * (size * size)

    def snap(self, v):                           # a distance, to whole pixels
        return math.copysign(math.floor(abs(v) * self.k + 0.5), v)
    def pt(self, x, y, snap):
        f = self.snap if snap else (lambda v: v * self.k)
        return self.mid + f(x - 12), self.mid + f(y - 12)

    def points(self, text, snap, turn):
        out = []
        def add(x, y, s):
            if turn:
                c, d = math.cos(turn), math.sin(turn)
                x, y = 12 + (x - 12) * c - (y - 12) * d, 12 + (x - 12) * d + (y - 12) * c
            out.append(self.pt(x, y, s))
        for w in text.split():
            v = [float(p) for p in w.lstrip('@$*%~').split(',')]
            if w[0] in '@$':
                x, y, rx, ry, a0, a1 = v if w[0] == '$' else (v[0], v[1], v[2], v[2], v[3], v[4])
                cx, cy = self.pt(x, y, snap)
                if snap: rx, ry = max(1, self.snap(rx)), max(1, self.snap(ry))
                else: rx, ry = rx * self.k, ry * self.k
                m = max(4, int(abs(a1 - a0) / 7.5))
                for i in range(m + 1):
                    t = math.radians(a0 + (a1 - a0) * i / m)
                    out.append((cx + rx * math.cos(t), cy + ry * math.sin(t)))
            elif w[0] == '*':
                x, y, R, r, m = v
                for i in range(int(m) * 2):
                    t = math.pi * i / m - math.pi / 2
                    q = r if i % 2 else R
                    add(x + q * math.cos(t), y + q * math.sin(t), False)
            elif w[0] == '%':
                x, y, R, r, m = v
                for i in range(int(m)):
                    for d, q in ((-.30, r), (-.18, R), (.18, R), (.30, r)):
                        t = 2 * math.pi * (i + d) / m - math.pi / 2
                        add(x + q * math.cos(t), y + q * math.sin(t), False)
            elif w[0] == '~':
                x0, x1, y, h, m = v
                for i in range(33):
                    add(x0 + (x1 - x0) * i / 32, y - h * math.sin(2 * math.pi * m * i / 32), False)
            else:
                add(v[0], v[1], snap)
        return out

    def blend(self, cov):
        for i, c in enumerate(cov):
            if c > self.a[i]: self.a[i] = c
    def rub(self, cov):
        for i, c in enumerate(cov): self.a[i] *= 1 - c

    def line(self, pts, closed, width):
        n, cov = self.n, [0.0] * (self.n * self.n)
        segs = list(zip(pts, pts[1:] + (pts[:1] if closed else []))) if len(pts) > 1 else [(pts[0], pts[0])]
        for (x0, y0), (x1, y1) in segs:
            dx, dy = x1 - x0, y1 - y0
            q, m = dx * dx + dy * dy, width / 2 + 1
            for y in range(max(0, int(min(y0, y1) - m)), min(n, int(max(y0, y1) + m) + 1)):
                for x in range(max(0, int(min(x0, x1) - m)), min(n, int(max(x0, x1) + m) + 1)):
                    px, py = x + .5 - x0, y + .5 - y0
                    t = min(1, max(0, (px * dx + py * dy) / q)) if q else 0
                    c = width / 2 + .5 - math.hypot(px - t * dx, py - t * dy)
                    if c > cov[y * n + x]: cov[y * n + x] = min(1.0, c)
        return cov

    def area(self, pts):                         # 8 x 8 samples per pixel, even-odd
        n, S, cov = self.n, 8, [0.0] * (self.n * self.n)
        for sy in range(n * S):
            y = (sy + .5) / S
            xs = sorted(x0 + (y - y0) * (x1 - x0) / (y1 - y0)
                        for (x0, y0), (x1, y1) in zip(pts, pts[1:] + pts[:1]) if (y0 <= y) != (y1 <= y))
            for a, b in zip(xs[::2], xs[1::2]):
                for sx in range(max(0, math.ceil(a * S - .5)), min(n * S, math.ceil(b * S - .5))):
                    cov[sy // S * n + sx // S] += 1 / (S * S)
        return cov

def rounded(pts, r, closed):
    out, n = [], len(pts)
    for i, p in enumerate(pts):
        if not closed and i in (0, n - 1): out.append(p); continue
        a, b = pts[i - 1], pts[(i + 1) % n]
        la, lb = math.dist(a, p), math.dist(b, p)
        q = min(r, la / 2, lb / 2)
        if q <= 0: out.append(p); continue
        s = (p[0] + (a[0] - p[0]) * q / la, p[1] + (a[1] - p[1]) * q / la)
        e = (p[0] + (b[0] - p[0]) * q / lb, p[1] + (b[1] - p[1]) * q / lb)
        for j in range(7):                       # close to a circle for square corners
            t = j / 6; u = 1 - t; w = 2 * u * t * .7071; d = u * u + w + t * t
            out.append(((u*u*s[0] + w*p[0] + t*t*e[0]) / d, (u*u*s[1] + w*p[1] + t*t*e[1]) / d))
    return out

def curve(pts, closed):                          # smooth, through every point
    n, out = len(pts), []
    at = (lambda i: pts[i % n]) if closed else (lambda i: pts[min(n - 1, max(0, i))])
    for i in range(n if closed else n - 1):
        a, b, c, d = at(i - 1), at(i), at(i + 1), at(i + 2)
        for j in range(8):
            t = j / 8
            out.append(tuple(.5 * (2*b[k] + (c[k]-a[k])*t + (2*a[k]-5*b[k]+4*c[k]-d[k])*t*t + (3*b[k]-a[k]-3*c[k]+d[k])*t**3) for k in (0, 1)))
    return out if closed else out + [pts[-1]]

STEP = re.compile(r'(?:\^(\d+))?\s*(!?)\s*([a-zA-Z])([\d.]*)\s+(.*)')
def draw(name, size, icons, pen=None):
    pen = pen or Pen(size)
    for st in icons[name].split(';'):
        st = st.strip()
        if st[0] == '=': draw(st[1:], size, icons, pen); continue
        m = STEP.fullmatch(st)
        assert m, f'{name}: cannot read "{st}"'
        times, raw, op, rad, arg = int(m[1] or 1), m[2], m[3], float(m[4] or 0) * pen.k, m[5]
        for i in range(times):
            turn = 2 * math.pi * i / times
            if op in 'cCDKa':
                w = arg.split()
                x, y = pen.points(w[0], not raw, turn)[0]
                r = float(w[1])
                if op == 'a': arg2 = f'@{w[0]},{w[1]},{w[2]},{w[3]}'; pen.blend(pen.line(pen.points(arg2, not raw, 0), False, pen.lw)); continue
                if op == 'D': pen.blend(pen.line([(x, y)], False, 2 * r * pen.k if size > 16 else max(2.0, 2 * r * .72))); continue
                r = r * pen.k if raw else max(1, pen.snap(r))
                if op == 'K': pen.rub(pen.line([(x, y)], False, 2 * r)); continue
                pts = [(x + r * math.cos(t * math.pi / 24), y + r * math.sin(t * math.pi / 24)) for t in range(48)]
                if op == 'C': pen.blend([v * TINT for v in pen.area(pts)])
                pen.blend(pen.line(pts, True, pen.lw)); continue
            pts = pen.points(arg, not raw, turn)
            if op in 'rRS':
                (x0, y0), (x1, y1) = pts
                pts = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
            closed = op not in 'pqk'
            if op in 'qQ': pts = curve(pts, closed)
            elif rad: pts = rounded(pts, rad, closed)
            if op == 'k': pen.rub(pen.line(pts, False, pen.lw * 3)); continue
            if op == 'x': pen.rub(pen.area(pts)); continue
            if op in 'fRQt': pen.blend([v * TINT for v in pen.area(pts)])
            if op in 'sS': pen.blend(pen.area(pts))
            if op != 't': pen.blend(pen.line(pts, closed, pen.lw))
    return [min(15, int(v * 15 + .5)) for v in pen.a]

HEAD = ' * Made by tools/draw-icons.py from tools/icon-set.txt (own drawings of zerolag-ui).\n * (c) 2026 Araham Abeddin */\n'
def font(sym, size, cps, pics):
    """One plain zl_ui_font: only the box that has ink is stored."""
    bmp, gl, top = [], [], round(size * .865)    # base line: the icon centers on capital letters
    for p in pics:
        ys = [y for y in range(size) if any(p[y * size:(y + 1) * size])]
        xs = [x for x in range(size) if any(p[x::size])]
        x0, y0, w, h = xs[0], ys[0], xs[-1] - xs[0] + 1, ys[-1] - ys[0] + 1
        gl.append((len(bmp), size, w, h, x0, y0))
        for y in range(y0, y0 + h):
            row = p[y * size + x0:y * size + x0 + w] + [0]
            bmp += [row[x] << 4 | row[x + 1] for x in range(0, w, 2)]
    o = [f'static const uint8_t bmp{size}[{len(bmp)}] = {{']
    o += ['  ' + ','.join('0x%02x' % v for v in bmp[i:i + 24]) + ',' for i in range(0, len(bmp), 24)]
    o += ['};', f'static const uint32_t cp{size}[{len(cps)}] = {{' + ','.join(map(str, cps)) + '};',
          f'static const zl_ui_glyph gl{size}[{len(gl)}] = {{']
    o += ['  {%d,%d,%d,%d,%d,%d},' % g for g in gl]
    o += ['};', f'const zl_ui_font {sym} = {{ {size}, {top}, 4, {len(gl)}, cp{size}, gl{size}, bmp{size}, 0, NULL, {size} }};']
    return '\n'.join(o) + '\n', len(bmp) + 4 * len(cps) + 12 * len(gl)

def utf8c(cp): return ''.join('\\x%02X' % b for b in chr(cp).encode())

def sheet(path, icons, pics, scale, cols=12):
    try: from PIL import Image, ImageDraw
    except ImportError: return
    cw, ch = 96, 24 * scale + 22
    im = Image.new('RGB', (cols * cw + 16, (len(icons) + cols - 1) // cols * ch + 16), (14, 18, 27))
    d = ImageDraw.Draw(im)
    for i, (name, _, _) in enumerate(icons):
        x, y = 8 + i % cols * cw, 8 + i // cols * ch
        tot = (24 + 16) * scale + 8
        ox = x + (cw - tot) // 2
        for size, dy in ((24, 0), (16, 4 * scale)):
            a = Image.frombytes('L', (size, size), bytes(v * 17 for v in pics[size][i])).resize((size * scale,) * 2, Image.NEAREST)
            im.paste((160, 205, 255), (ox, y + dy), a)
            ox += 24 * scale + 8
        d.text((x + (cw - d.textlength(name)) / 2, y + 24 * scale + 4), name, fill=(200, 208, 222))
    im.save(path)

def main():
    ap = argparse.ArgumentParser(description='Draws the zerolag-ui icon set.')
    ap.add_argument('--only', help='names, separated by commas: write a small font with these')
    ap.add_argument('--name', default='my_icons', help='C name of the small font')
    ap.add_argument('-o', '--out', help='file of the small font (default: NAME.c)')
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--sheet', help='only write a picture of all icons')
    a = ap.parse_args()
    icons = load()
    steps = {n: s for n, _, s in icons}
    cps = {n: FIRST + i for i, (n, _, _) in enumerate(icons)}
    if a.list:
        print('\n'.join(steps)); return
    if a.only:
        want = [w.strip() for w in a.only.split(',') if w.strip()]
        bad = [w for w in want if w not in steps]
        if bad: sys.exit('no such icon: ' + ', '.join(bad) + '  (see --list)')
        if not re.fullmatch(r'[a-z_][a-z0-9_]*', a.name): sys.exit('--name: small letters, digits and _ only')
        want = sorted(set(want), key=cps.get)
        body, total = '', 0
        for size in SIZES:
            t, n = font(f'zl_ui_{a.name}_{size}', size, [cps[w] for w in want], [draw(w, size, steps) for w in want])
            body += t; total += n
        out = a.out or a.name + '.c'
        open(out, 'w').write(f'/* {a.name}: {len(want)} icons at 16 and 24 px: {", ".join(want)}.\n{HEAD}#include "zl_ui.h"\n\n' + body)
        print(f'{out}: {len(want)} icons, {total} bytes of flash for both sizes\n'
              f'  extern const zl_ui_font zl_ui_{a.name}_16, zl_ui_{a.name}_24;\n  zl_ui_icons_add(&zl_ui_{a.name}_16);')
        return
    pics = {s: [draw(n, s, steps) for n, _, _ in icons] for s in SIZES}
    if a.sheet:
        sheet(a.sheet, icons, pics, 2); return
    for size in SIZES:
        t, n = font(f'zl_ui_icons_{size}', size, list(cps.values()), pics[size])
        open(os.path.join(TOP, 'src', 'fonts', f'icons_{size}.c'), 'w').write(
            f'/* icons_{size}.c: the {len(icons)} zerolag-ui icons at {size} px, 4-bit alpha.\n{HEAD}#include "../zl_ui.h"\n\n' + t)
        print(f'icons_{size}: {len(icons)} icons, {n} bytes of flash')
    w = max(len(n) for n in steps)
    h = [f'/* zl_ui_icons.h: names of the {len(icons)} zerolag-ui icons (included by zl_ui.h).', HEAD.rstrip('\n'),
         '#ifndef ZL_UI_ICONS_H', '#define ZL_UI_ICONS_H', '']
    h += [f'#define ZL_UI_ICON_{n.upper():<{w}} "{utf8c(cps[n])}"' for n in steps]
    h += ['', '/* Every icon once, for pickers and tests: X(text, "name", "group") */', f'#define ZL_UI_ICON_COUNT {len(icons)}', '#define ZL_UI_ICON_LIST(X) \\']
    h += [f'\tX(ZL_UI_ICON_{n.upper()}, "{n}", "{g}")' + (' \\' if i < len(icons) - 1 else '') for i, (n, g, _) in enumerate(icons)]
    open(os.path.join(TOP, 'src', 'zl_ui_icons.h'), 'w').write('\n'.join(h + ['', '#endif']) + '\n')
    sheet(os.path.join(TOP, 'screenshots', 'icons-all.png'), icons, pics, 2)

if __name__ == '__main__': main()
