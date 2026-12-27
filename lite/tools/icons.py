#!/usr/bin/env python3
"""icons.py: the zerolag-ui-lite icon sets, drawn by hand for this project (rows of text for
8x8, and small drawing steps or rows of text for 16x16). Nothing is copied from another icon
set. Writes:
  lite/src/zll_icons.c      the 20 symbols of zll_symbol() (one table, as in 0.2)
  lite/src/zll_icons_8.c    every 8x8 icon as its own array   (linked only when used)
  lite/src/zll_icons_16.c   every 16x16 icon as its own array (linked only when used)
  lite/src/zll_icons.h      names, sizes and the ZLL_ICON8() / ZLL_ICON16() helpers
  screenshots/lite-icons-8.png, lite-icons-16.png   sheets with the names (needs Pillow)
Run from the repository top:  python3 lite/tools/icons.py"""
import math, os, sys

# ------------------------------------------------------------------ 8x8, as text
I8 = []
def i8(name, *rows):
    assert len(rows) == 8 and all(len(r) == 8 for r in rows), name
    I8.append((name, [[c == '#' for c in r] for r in rows]))

# the 20 symbols of 0.2 (zll_symbol), same order
i8('wifi',    '........', '.######.', '#......#', '..####..', '.#....#.', '...##...', '........', '...##...')
i8('bt',      '...#....', '...##...', '.#.#.#..', '..###...', '..###...', '.#.#.#..', '...##...', '...#....')
i8('bell',    '...##...', '..####..', '.######.', '.######.', '.######.', '########', '........', '...##...')
i8('home',    '...##...', '..####..', '.######.', '########', '.#....#.', '.#.##.#.', '.#.##.#.', '.######.')
i8('gear',    '...##...', '.#.##.#.', '..####..', '###..###', '###..###', '..####..', '.#.##.#.', '...##...')
i8('lock',    '..####..', '.#....#.', '.#....#.', '########', '###..###', '###..###', '########', '........')
i8('heart',   '........', '.##..##.', '########', '########', '.######.', '..####..', '...##...', '........')
i8('sun',     '...#....', '.#...#..', '...#....', '#.###.#.', '..###...', '.#...#..', '...#....', '........')
i8('drop',    '...#....', '...#....', '..###...', '.#####..', '.#####..', '.##.##..', '..###...', '........')
i8('temp',    '..##....', '..#.#...', '..##....', '..#.#...', '..##....', '.####...', '.####...', '..##....')
i8('bolt',    '....##..', '...##...', '..##....', '.######.', '....##..', '...##...', '..##....', '.##.....')
i8('alarm',   '.#....#.', '..####..', '.#..#.#.', '#...#..#', '#...##.#', '#......#', '.#....#.', '..####..')
i8('mail',    '........', '########', '##....##', '#.#..#.#', '#..##..#', '#......#', '########', '........')
i8('ok',      '........', '.......#', '......##', '.#...##.', '.##.##..', '..###...', '...#....', '........')
i8('no',      '........', '.#....#.', '..#..#..', '...##...', '...##...', '..#..#..', '.#....#.', '........')
i8('warn',    '...##...', '...##...', '..#..#..', '..#..#..', '.#.##.#.', '.#....#.', '#..##..#', '########')
i8('play',    '........', '.#......', '.###....', '.#####..', '.#####..', '.###....', '.#......', '........')
i8('pause',   '........', '.##..##.', '.##..##.', '.##..##.', '.##..##.', '.##..##.', '.##..##.', '........')
i8('music',   '....####', '....#..#', '....#..#', '....#..#', '..###.##', '.####.##', '.####...', '..##....')
i8('fan',     '..##....', '..###...', '...##.##', '..#..###', '###..#..', '##.##...', '...###..', '....##..')
N_SYMBOLS = len(I8)
# more 8x8
up = ['...##...', '..####..', '.######.', '########', '...##...', '...##...', '...##...', '...##...']
i8('up', *up)
i8('down', *up[::-1])
left = [''.join(up[c][r] for c in range(8)) for r in range(8)]
i8('left', *left)
i8('right', *[r[::-1] for r in left])
i8('back',    '..#.....', '.##.....', '#######.', '.##....#', '..#....#', '.......#', '..######', '........')
i8('menu',    '........', '########', '........', '########', '........', '########', '........', '........')
i8('search',  '.###....', '#...#...', '#...#...', '#...#...', '.###....', '....#...', '.....#..', '......##')
i8('plus',    '........', '...##...', '...##...', '.######.', '.######.', '...##...', '...##...', '........')
i8('minus',   '........', '........', '........', '.######.', '.######.', '........', '........', '........')
i8('power',   '...##...', '.#.##.#.', '#..##..#', '#..##..#', '#......#', '#......#', '.#....#.', '..####..')
i8('batt_full','........', '#######.', '#.###.##', '#.###.##', '#.###.##', '#######.', '........', '........')
i8('batt_low', '........', '#######.', '#.#...##', '#.#...##', '#.#...##', '#######.', '........', '........')
i8('plug',    '..#..#..', '..#..#..', '.######.', '.######.', '..####..', '...##...', '...##...', '...##...')
i8('cloud',   '........', '...##...', '..####..', '.######.', '########', '########', '.######.', '........')
i8('rain',    '..###...', '.#####..', '#######.', '........', '#..#..#.', '.#..#..#', '........', '#..#..#.')
i8('snow',    '...#....', '#..#..#.', '.#.#.#..', '..###...', '#######.', '..###...', '.#.#.#..', '#..#..#.')
i8('moon',    '..###...', '.##.....', '##......', '##......', '##......', '.##....#', '..#####.', '........')
i8('wind',    '.....##.', '......#.', '######..', '........', '#######.', '.......#', '####..#.', '....##..')
i8('bulb',    '..####..', '.#....#.', '#......#', '#......#', '.#....#.', '..####..', '..####..', '...##...')
i8('motor',   '..####..', '.#....#.', '#.#..#.#', '#.####.#', '#.#..#.#', '#.#..#.#', '.#....#.', '..####..')
i8('key',     '........', '.##.....', '#..#....', '#..#####', '#..#.#.#', '.##.....', '........', '........')
i8('unlock',  '..####..', '.#....#.', '.#......', '########', '###..###', '###..###', '########', '........')
i8('user',    '...##...', '..####..', '..####..', '...##...', '........', '.######.', '########', '########')
i8('camera',  '........', '..###...', '########', '#..##..#', '#.#..#.#', '#..##..#', '########', '........')
i8('mic',     '..###...', '..###...', '..###...', '#.###.#.', '.#...#..', '..###...', '...#....', '.#####..')
i8('speaker', '...#....', '..##.#..', '####..#.', '####..#.', '####..#.', '..##.#..', '...#....', '........')
i8('mute',    '...#....', '..##....', '####.#.#', '####..#.', '####.#.#', '..##....', '...#....', '........')
i8('phone',   '##......', '###.....', '.#......', '.##.....', '..##....', '...##.##', '....####', '.....##.')
i8('star',    '...#....', '...#....', '..###...', '#######.', '.#####..', '..###...', '.##.##..', '.#...#..')
i8('flag',    '#.......', '#####...', '#######.', '#####...', '#.......', '#.......', '#.......', '#.......')
i8('folder',  '........', '###.....', '########', '#......#', '#......#', '#......#', '########', '........')
i8('file',    '#####...', '#...##..', '#...###.', '#.....#.', '#.###.#.', '#.....#.', '#.###.#.', '#######.')
i8('trash',   '...##...', '########', '.######.', '.#.##.#.', '.#.##.#.', '.#.##.#.', '.#.##.#.', '.######.')
i8('edit',    '......##', '.....###', '....###.', '...###..', '..###...', '.###....', '##......', '#.......')
i8('save',    '#######.', '#.###.##', '#.###..#', '#......#', '#.####.#', '#.####.#', '#.####.#', '########')
i8('refresh', '..####..', '.#....##', '#....###', '#.......', '#.......', '#......#', '.#....#.', '..####..')
i8('download','...##...', '...##...', '...##...', '.######.', '..####..', '...##...', '#......#', '########')
i8('upload',  '...##...', '..####..', '.######.', '...##...', '...##...', '...##...', '#......#', '########')
i8('calendar','.#....#.', '########', '#......#', '########', '#.#.#..#', '#......#', '#.#.#..#', '########')
i8('smile',   '..####..', '.#....#.', '#.#..#.#', '#......#', '#.#..#.#', '#..##..#', '.#....#.', '..####..')
i8('sad',     '..####..', '.#....#.', '#.#..#.#', '#......#', '#..##..#', '#.#..#.#', '.#....#.', '..####..')
i8('game',    '........', '.######.', '#.#....#', '###..#.#', '#.#.#..#', '#......#', '.##..##.', '........')
i8('car',     '........', '..####..', '.#....#.', '########', '########', '########', '.##..##.', '........')
i8('leaf',    '.....###', '...#####', '..###.##', '.###.###', '.##.###.', '..####..', '.#......', '#.......')
i8('fire',    '...#....', '..##....', '..###.#.', '.#####..', '.##.###.', '##..####', '##...###', '.######.')
i8('pin',     '..####..', '.##..##.', '.#....#.', '.##..##.', '..####..', '..####..', '...##...', '...##...')
i8('hourglass','########', '.#....#.', '..#..#..', '...##...', '...##...', '..#..#..', '.######.', '########')

# ------------------------------------------------------------------ 16x16, drawn with small steps
class C:
    def __init__(s): s.p = [[False] * 16 for _ in range(16)]
    def px(s, x, y, v=True):
        if 0 <= x < 16 and 0 <= y < 16: s.p[y][x] = v
    def rect(s, x, y, w, h, fill=True, v=True):
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                if fill or yy in (y, y + h - 1) or xx in (x, x + w - 1): s.px(xx, yy, v)
    def ring(s, cx, cy, r0, r1, v=True, a0=None, a1=None):   # r1 <= dist < r0; angles: 0 = up, clockwise
        for y in range(16):
            for x in range(16):
                dx, dy = x + .5 - cx, y + .5 - cy
                d = math.hypot(dx, dy)
                if r1 <= d < r0:
                    if a0 is not None:
                        a = math.degrees(math.atan2(dx, -dy)) % 360
                        if not ((a0 <= a <= a1) if a0 <= a1 else (a >= a0 or a <= a1)): continue
                    s.px(x, y, v)
    def disc(s, cx, cy, r, v=True): s.ring(cx, cy, r, -1, v)
    def line(s, x0, y0, x1, y1, w=1, v=True):
        n = max(abs(x1 - x0), abs(y1 - y0)) * 2 + 1
        for i in range(n + 1):
            x = x0 + (x1 - x0) * i / n; y = y0 + (y1 - y0) * i / n
            for a in range(w):
                for b in range(w): s.px(int(round(x)) + a - w // 2, int(round(y)) + b - w // 2, v)
    def poly(s, pts, v=True):
        for y in range(16):
            for x in range(16):
                px, py, inside = x + .5, y + .5, False
                for i in range(len(pts)):
                    (ax, ay), (bx, by) = pts[i], pts[i - 1]
                    if (ay > py) != (by > py) and px < (bx - ax) * (py - ay) / (by - ay) + ax: inside = not inside
                if inside: s.px(x, y, v)
    def rows(s, *r):
        assert len(r) == 16 and all(len(x) == 16 for x in r)
        for y in range(16):
            for x in range(16):
                if r[y][x] == '#': s.px(x, y)

I16 = []
def i16(name):
    def deco(f):
        c = C(); f(c); I16.append((name, c.p)); return f
    return deco

@i16('home')
def _(c): c.poly([(8, 1), (15.5, 8), (.5, 8)]); c.rect(2, 8, 12, 7, False); c.rect(3, 8, 10, 1, True, False); c.rect(6, 10, 4, 5)
@i16('menu')
def _(c): [c.rect(1, y, 14, 2) for y in (3, 7, 11)]
@i16('gear')
def _(c):
    c.disc(8, 8, 5.5)
    for k in range(8):
        a = math.radians(k * 45); x, y = 8 + 6.3 * math.sin(a), 8 - 6.3 * math.cos(a)
        c.disc(x, y, 1.8)
    c.disc(8, 8, 2.2, False)
@i16('back')
def _(c): c.poly([(1, 8), (7, 2), (7, 6), (15, 6), (15, 10), (7, 10), (7, 14)])
@i16('forward')
def _(c): c.poly([(15, 8), (9, 2), (9, 6), (1, 6), (1, 10), (9, 10), (9, 14)])
@i16('search')
def _(c): c.ring(6.5, 6.5, 5.5, 3.5); c.line(10, 10, 14, 14, 2)
@i16('user')
def _(c): c.disc(8, 5, 3.5); c.ring(8, 17, 8, -1); c.rect(0, 9, 16, 1, True, False)
@i16('users')
def _(c): c.disc(5, 5, 2.6); c.disc(11, 5, 2.6); c.ring(5, 15, 5, -1, True); c.ring(11, 15, 5, -1, True); c.rect(0, 9, 16, 1, True, False)
@i16('wifi')
def _(c):
    for r0, r1 in ((14, 12), (10, 8), (6, 4)): c.ring(8, 14.5, r0, r1, True, 315, 45)
    c.disc(8, 14, 1.6)
@i16('bt')
def _(c): c.rows('.......#........', '.......##.......', '.......#.#......', '...#...#..#.....', '....#..#...#....', '.....#.#..#.....', '......###.......', '.......#........',
                 '......###.......', '.....#.#..#.....', '....#..#...#....', '...#...#..#.....', '.......#.#......', '.......##.......', '.......#........', '................')
@i16('signal')
def _(c): [c.rect(1 + i * 4, 13 - i * 3, 3, 3 + i * 3) for i in range(4)]
@i16('battery_full')
def _(c): c.rect(0, 4, 14, 8, False); c.rect(14, 6, 2, 4); c.rect(2, 6, 10, 4)
@i16('battery_half')
def _(c): c.rect(0, 4, 14, 8, False); c.rect(14, 6, 2, 4); c.rect(2, 6, 5, 4)
@i16('battery_low')
def _(c): c.rect(0, 4, 14, 8, False); c.rect(14, 6, 2, 4); c.rect(2, 6, 2, 4)
@i16('charging')
def _(c): c.rect(0, 4, 14, 8, False); c.rect(14, 6, 2, 4); c.poly([(8, 5), (4, 8.5), (7, 8.5), (6, 11), (10, 7.5), (7, 7.5)])
@i16('plug')
def _(c): c.rect(5, 1, 2, 4); c.rect(9, 1, 2, 4); c.rect(3, 5, 10, 4); c.poly([(3, 9), (13, 9), (10, 12), (6, 12)]); c.rect(7, 12, 2, 4)
@i16('power')
def _(c): c.ring(8, 8.5, 7, 5, True, 35, 325); c.rect(7, 1, 2, 7)
@i16('bulb')
def _(c): c.ring(8, 6.5, 6, 4.5); c.rect(5, 11, 6, 1); c.rect(5, 13, 6, 1); c.rect(6, 15, 4, 1); c.rect(6, 9, 1, 2); c.rect(9, 9, 1, 2)
@i16('bulb_on')
def _(c):
    c.disc(8, 7, 4.5); c.rect(6, 11, 4, 1); c.rect(6, 13, 4, 1); c.rect(7, 15, 2, 1)
    for k in range(-2, 3):
        a = math.radians(k * 40); c.line(int(8 + 6.5 * math.sin(a)), int(7 - 6.5 * math.cos(a)), int(8 + 7.8 * math.sin(a)), int(7 - 7.8 * math.cos(a)))
@i16('fan')
def _(c):
    for k in range(3):
        a = math.radians(k * 120); c.disc(8 + 3.8 * math.sin(a), 8 - 3.8 * math.cos(a), 3.2)
    c.disc(8, 8, 1.5, False); c.ring(8, 8, 8, 7)
@i16('motor')
def _(c): c.ring(8, 8, 7.5, 6); c.rows('................', '................', '................', '................', '....#.....#.....', '....##...##.....', '....#.#.#.#.....', '....#..#..#.....',
                                          '....#.....#.....', '....#.....#.....', '....#.....#.....', '................', '................', '................', '................', '................'); c.rect(15, 7, 1, 2)
@i16('lock')
def _(c): c.ring(8, 6.5, 5, 3, True, 270, 90); c.rect(3, 6, 2, 1); c.rect(11, 6, 2, 1); c.rect(2, 7, 12, 8); c.rect(7, 9, 2, 4, True, False)
@i16('unlock')
def _(c): c.ring(8, 4.5, 5, 3, True, 270, 90); c.rect(11, 4, 2, 3); c.rect(2, 7, 12, 8); c.rect(7, 9, 2, 4, True, False)
@i16('key')
def _(c): c.ring(4.5, 8, 4, 2); c.rect(8, 7, 8, 2); c.rect(12, 9, 2, 3); c.rect(15, 9, 1, 2)
@i16('bell')
def _(c): c.disc(8, 7, 5); c.rect(3, 7, 10, 5); c.rect(1, 12, 14, 2); c.rect(7, 1, 2, 1); c.disc(8, 15, 1.6)
@i16('mail')
def _(c): c.rect(0, 3, 16, 11, False); c.line(0, 3, 8, 9); c.line(15, 3, 8, 9)
@i16('chat')
def _(c): c.rect(1, 2, 14, 9, False); c.poly([(4, 10.5), (8, 10.5), (4, 15)]); [c.rect(x, 6, 2, 2) for x in (4, 7, 10)]
@i16('phone')
def _(c): c.rect(4, 0, 8, 16, False); c.rect(5, 1, 6, 1, True, False); c.rect(5, 2, 6, 10, False); c.rect(7, 13, 2, 2)
@i16('camera')
def _(c): c.rect(0, 4, 16, 11, False); c.rect(5, 2, 6, 2); c.ring(8, 9.5, 4, 2.5); c.rect(12, 6, 2, 1)
@i16('music')
def _(c): c.disc(4, 12.5, 2.6); c.disc(12, 10.5, 2.6); c.rect(6, 2, 1, 11); c.rect(14, 1, 1, 10); c.poly([(6, 1.5), (15, 0), (15, 3), (6, 4.5)])
@i16('play')
def _(c): c.poly([(4, 2), (14, 8), (4, 14)])
@i16('pause')
def _(c): c.rect(3, 2, 4, 12); c.rect(9, 2, 4, 12)
@i16('stop')
def _(c): c.rect(3, 3, 10, 10)
@i16('next')
def _(c): c.poly([(2, 3), (9, 8), (2, 13)]); c.poly([(7, 3), (14, 8), (7, 13)]); c.rect(14, 3, 1, 10)
@i16('volume')
def _(c): c.poly([(1, 5.5), (4, 5.5), (8, 2), (8, 14), (4, 10.5), (1, 10.5)]); c.ring(8, 8, 4.5, 3.5, True, 45, 135); c.ring(8, 8, 7.5, 6.5, True, 40, 140)
@i16('sun')
def _(c):
    c.disc(8, 8, 3.6)
    for k in range(8):
        a = math.radians(k * 45); c.line(int(round(8 + 5.2 * math.sin(a) - .5)), int(round(8 - 5.2 * math.cos(a) - .5)), int(round(8 + 7 * math.sin(a) - .5)), int(round(8 - 7 * math.cos(a) - .5)))
def cloud(c, y=0): c.disc(5, 9 + y, 3.5); c.disc(10, 7 + y, 4.5); c.rect(2, 9 + y, 12, 4); c.disc(13, 10.5 + y, 2.5)
@i16('cloud')
def _(c): cloud(c, 1)
@i16('rain')
def _(c): cloud(c, -3); [c.line(x, 12, x - 1, 15) for x in (4, 8, 12)]
@i16('snow')
def _(c):
    for a in (0, 60, 120):
        r = math.radians(a); c.line(int(round(7.5 - 7 * math.sin(r))), int(round(7.5 - 7 * math.cos(r))), int(round(7.5 + 7 * math.sin(r))), int(round(7.5 + 7 * math.cos(r))))
    c.disc(8, 8, 1.6, False); c.ring(8, 8, 1.6, 0.6)
@i16('storm')
def _(c):
    cloud(c, -4)
    bolt = [(10, 6), (5, 11.5), (8, 11.5), (6, 16), (12, 9.5), (9, 9.5), (11, 6)]
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1): c.poly([(x + dx, y + dy) for x, y in bolt], False)
    c.poly(bolt)
@i16('moon')
def _(c): c.disc(8, 8, 7); c.disc(11.5, 5.5, 6, False)
@i16('thermometer')
def _(c): c.ring(8, 12, 3.5, 2.5, True); c.disc(8, 12, 1.6); c.rect(6, 1, 1, 9); c.rect(10, 1, 1, 9); c.rect(7, 0, 3, 1); c.rect(7, 5, 2, 6); [c.rect(12, y, 2, 1) for y in (2, 5, 8)]
@i16('humidity')
def _(c): c.poly([(8, 0), (13, 8), (3, 8)]); c.disc(8, 10, 5); c.disc(10, 10, 1.2, False); c.line(5, 12, 7, 14, 1, False)
@i16('plant')
def _(c): c.poly([(4, 11), (12, 11), (11, 16), (5, 16)]); c.rect(7, 5, 2, 6); c.poly([(8, 7), (3, 2), (1, 5)]); c.poly([(8, 6), (13, 0), (15, 4)])
@i16('fire')
def _(c): c.disc(8, 10.5, 5); c.poly([(3.3, 9.5), (8, 0), (12.7, 9.5)]); c.disc(8, 12, 2.3, False); c.poly([(6.5, 11.5), (8, 8), (9.5, 11.5)], False)
@i16('clock')
def _(c): c.ring(8, 8, 8, 6.6); c.rect(7, 3, 2, 6); c.line(8, 8, 11, 11, 2)
@i16('alarm')
def _(c): c.ring(8, 9, 7, 5.6); c.rect(7, 5, 2, 5); c.line(8, 9, 10, 11); c.disc(2.5, 2.5, 2.2); c.disc(13.5, 2.5, 2.2); c.line(3, 15, 5, 13); c.line(13, 15, 11, 13)
@i16('calendar')
def _(c):
    c.rect(0, 2, 16, 14, False); c.rect(0, 2, 16, 4); c.rect(3, 0, 2, 4); c.rect(11, 0, 2, 4)
    for y in (8, 11):
        for x in (3, 7, 11): c.rect(x, y, 2, 2)
@i16('heart')
def _(c): c.disc(4.7, 5.5, 3.8); c.disc(11.3, 5.5, 3.8); c.poly([(1.2, 7), (14.8, 7), (8, 14.5)])
@i16('star')
def _(c): c.poly([(8 + 7.6 * math.sin(math.radians(k * 36)) * (1 if k % 2 == 0 else .42), 8.5 - 7.6 * math.cos(math.radians(k * 36)) * (1 if k % 2 == 0 else .42)) for k in range(10)])
def face(c): c.ring(8, 8, 8, 6.7)
@i16('smile')
def _(c): face(c); c.rect(5, 5, 2, 2); c.rect(9, 5, 2, 2); c.ring(8, 7, 5, 3.9, True, 110, 250)
@i16('laugh')
def _(c): face(c); c.line(4, 6, 6, 4); c.line(6, 4, 7, 6); c.line(9, 6, 10, 4); c.line(10, 4, 12, 6); c.poly([(4, 9), (12, 9), (10.5, 12.5), (5.5, 12.5)])
@i16('sad')
def _(c): face(c); c.rect(5, 5, 2, 2); c.rect(9, 5, 2, 2); c.ring(8, 14, 5, 3.9, True, 300, 60)
@i16('wink')
def _(c): face(c); c.rect(4, 6, 3, 1); c.rect(9, 5, 2, 2); c.ring(8, 7, 5, 3.9, True, 110, 250)
@i16('love')
def _(c):
    face(c)
    for ex in (5, 11): c.disc(ex - .9, 5.3, 1.3); c.disc(ex + .9, 5.3, 1.3); c.poly([(ex - 2.2, 5.8), (ex + 2.2, 5.8), (ex, 8.3)])
    c.ring(8, 8, 5, 3.9, True, 115, 245)
@i16('angry')
def _(c): face(c); c.line(4, 4, 6, 5); c.line(12, 4, 10, 5); c.rect(5, 6, 2, 2); c.rect(9, 6, 2, 2); c.rect(5, 11, 6, 1)
@i16('robot')
def _(c): c.rect(7, 0, 2, 2); c.rect(7, 2, 2, 2); c.rect(2, 4, 12, 10, False); c.rect(5, 7, 2, 2); c.rect(9, 7, 2, 2); c.rect(5, 11, 6, 1); c.rect(0, 7, 2, 4); c.rect(14, 7, 2, 4)
@i16('car')
def _(c): c.poly([(3, 7), (5, 3), (11, 3), (13, 7)]); c.rect(0, 7, 16, 5); c.rect(6, 4, 4, 3, True, False); c.disc(4, 12.5, 2.4); c.disc(12, 12.5, 2.4); c.disc(4, 12.5, 1, False); c.disc(12, 12.5, 1, False)
@i16('rocket')
def _(c): c.poly([(8, 0), (11, 4), (11, 11), (5, 11), (5, 4)]); c.poly([(5, 8), (2, 12), (5, 12)]); c.poly([(11, 8), (14, 12), (11, 12)]); c.disc(8, 6, 1.5, False); c.rect(6, 12, 1, 3); c.rect(9, 12, 1, 3); c.rect(7, 12, 2, 4)
@i16('game')
def _(c): c.disc(4, 9, 4); c.disc(12, 9, 4); c.rect(4, 5, 8, 8); c.rect(2, 8, 5, 1, True, False); c.rect(4, 6, 1, 5, True, False); c.disc(11, 7.5, 1, False); c.disc(13, 10, 1, False)
@i16('trophy')
def _(c): c.poly([(3, 1), (13, 1), (12, 6), (9, 9), (7, 9), (4, 6)]); c.ring(3, 4.5, 3, 2, True, 180, 360); c.ring(13, 4.5, 3, 2, True, 0, 180); c.rect(7, 9, 2, 3); c.rect(4, 12, 8, 3)
@i16('gift')
def _(c): c.rect(1, 6, 14, 3); c.rect(2, 9, 12, 7, False); c.rect(7, 6, 2, 10); c.ring(5, 4, 2.6, 1.3); c.ring(11, 4, 2.6, 1.3)
@i16('folder')
def _(c): c.rect(0, 2, 7, 2); c.rect(0, 4, 16, 11, False); c.rect(0, 4, 16, 2)
@i16('file')
def _(c): c.rows('..########......', '..#......##.....', '..#......#.#....', '..#......#..#...', '..#......####...', '..#.........#...', '..#.######..#...', '..#.........#...',
                 '..#.######..#...', '..#.........#...', '..#.######..#...', '..#.........#...', '..#.####....#...', '..#.........#...', '..###########...', '................')
@i16('trash')
def _(c): c.rect(6, 0, 4, 2, False); c.rect(1, 2, 14, 2); c.rect(3, 5, 10, 11, False); [c.rect(x, 7, 1, 7) for x in (5, 8, 10)]
@i16('check')
def _(c): c.line(2, 8, 6, 12, 2); c.line(6, 12, 14, 3, 2)
@i16('cross')
def _(c): c.line(3, 3, 13, 13, 2); c.line(13, 3, 3, 13, 2)
@i16('warning')
def _(c): c.poly([(8, 0), (16, 15), (0, 15)]); c.rect(7, 5, 2, 6, True, False); c.rect(7, 12, 2, 2, True, False)
@i16('info')
def _(c): c.disc(8, 8, 8); c.rect(7, 3, 2, 2, True, False); c.rect(7, 6, 2, 7, True, False)
@i16('question')
def _(c):
    c.disc(8, 8, 8)
    q = C(); q.rows('................', '................', '................', '......####......', '.....##..##.....', '.........##.....', '........##......', '.......##.......',
                    '.......##.......', '................', '.......##.......', '.......##.......', '................', '................', '................', '................')
    for y in range(16):
        for x in range(16):
            if q.p[y][x]: c.px(x, y, False)
@i16('location')
def _(c): c.disc(8, 6, 5.5); c.poly([(3, 8), (13, 8), (8, 15.5)]); c.disc(8, 6, 2, False)
@i16('settings')
def _(c):
    for y, x in ((3, 10), (8, 4), (13, 8)): c.rect(1, y, 14, 1); c.rect(x - 1, y - 2, 3, 5)
@i16('refresh')
def _(c): c.ring(8, 8, 7, 5, True, 30, 300); c.poly([(10, 0), (15, 3), (10, 6)])
@i16('download')
def _(c): c.rect(7, 0, 2, 8); c.poly([(3, 7), (13, 7), (8, 12)]); c.rect(0, 14, 16, 2); c.rect(0, 11, 2, 3); c.rect(14, 11, 2, 3)
@i16('upload')
def _(c): c.rect(7, 5, 2, 8); c.poly([(3, 6), (13, 6), (8, 1)]); c.rect(0, 14, 16, 2); c.rect(0, 11, 2, 3); c.rect(14, 11, 2, 3)
@i16('cpu')
def _(c):
    c.rect(3, 3, 10, 10, False); c.rect(6, 6, 4, 4)
    for k in (5, 8, 11): c.rect(k - 1, 0, 1, 3); c.rect(k - 1, 13, 1, 3); c.rect(0, k - 1, 3, 1); c.rect(13, k - 1, 3, 1)

# ------------------------------------------------------------------ output
def cols(bits, w, h):     # column bytes, page after page, bit 0 = top
    out = []
    for p in range((h + 7) // 8):
        for x in range(w):
            b = 0
            for k in range(8):
                y = p * 8 + k
                if y < h and bits[y][x]: b |= 1 << k
            out.append(b)
    return out

top = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
src = os.path.join(top, 'lite', 'src')
N_HAND16 = len(I16)
# More 16x16: the set of the full edition (tools/icon-set.txt, also drawn for zerolag-ui), as
# one-bit line icons. Left out: what is above under another name, and what needs gray to be read.
import importlib.util
_s = importlib.util.spec_from_file_location('draw_icons', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'draw-icons.py'))
_d = importlib.util.module_from_spec(_s); _s.loader.exec_module(_d)
_d.TINT = 0
SAME = 'bluetooth battery help ok close flame sprout chip gamepad'.split()
GRAY = 'bell_off eye_off wifi_off antenna waves layers shower rotate'.split()
_all = _d.load(); _steps = {n: st for n, _, st in _all}; _have = {n for n, _ in I16}
for n, _, _ in _all:
    if n in _have or n in SAME or n in GRAY: continue
    p = _d.draw(n, 16, _steps)
    I16.append((n, [[p[y * 16 + x] >= 8 for x in range(16)] for y in range(16)]))

names8 = [n for n, _ in I8]; names16 = [n for n, _ in I16]
assert len(set(names8)) == len(names8) and len(set(names16)) == len(names16)

h = ["/* zll_icons.h: zerolag-ui-lite icons, drawn by hand for this project (tools/icons.py).",
     " * %d icons of 8x8 and %d icons of 16x16. Each icon is its own array in flash, so a sketch" % (len(I8), len(I16)),
     " * only pays for the icons it uses (8 bytes for 8x8, 32 bytes for 16x16).",
     " *   zll_icon(&o, x, y, ZLL_ICON16(home));        16x16",
     " *   zll_icon(&o, x, y, ZLL_ICON8(wifi));         8x8",
     " *   zll_icon_big(&o, x, y, ZLL_ICON16(smile), 2); 32x32 (scale 2, 3 or 4) */",
     "#ifndef ZLL_ICONS_H", "#define ZLL_ICONS_H", '#include "zl_lite.h"', "#ifdef __cplusplus", 'extern "C" {', "#endif", "",
     "#define ZLL_ICON8(name) zll_i8_##name, 8, 8", "#define ZLL_ICON16(name) zll_i16_##name, 16, 16", ""]
for n in names8: h.append("extern const uint8_t zll_i8_%s[8] ZLL_PROGMEM;" % n)
h.append("")
for n in names16: h.append("extern const uint8_t zll_i16_%s[32] ZLL_PROGMEM;" % n)
h += ["", "#ifdef __cplusplus", "}", "#endif", "#endif"]
open(os.path.join(src, 'zll_icons.h'), 'w').write("\n".join(h) + "\n")

def arr(name, b): return "const uint8_t %s[%d] ZLL_PROGMEM = { %s };" % (name, len(b), ", ".join("0x%02x" % v for v in b))
c8 = ["/* zll_icons_8.c: zerolag-ui-lite 8x8 icons, drawn by hand (tools/icons.py). Column bytes, bit 0 = top. */", '#include "zll_icons.h"', ""]
c8 += [arr("zll_i8_" + n, cols(b, 8, 8)) for n, b in I8]
open(os.path.join(src, 'zll_icons_8.c'), 'w').write("\n".join(c8) + "\n")
c16 = ["/* zll_icons_16.c: zerolag-ui-lite 16x16 icons, drawn by hand (tools/icons.py).", " * Two pages of 16 column bytes (top half, then bottom half), bit 0 = top. */", '#include "zll_icons.h"', ""]
c16 += [arr("zll_i16_" + n, cols(b, 16, 16)) for n, b in I16]
open(os.path.join(src, 'zll_icons_16.c'), 'w').write("\n".join(c16) + "\n")
sym = ["/* zll_icons.c: the 20 symbols of zll_symbol() (ZLL_SYM_*), drawn by hand (tools/icons.py).",
       " * One table, linked only when zll_symbol() is used. The same pictures, and many more, are",
       " * also in zll_icons.h as single icons. */", '#include "zl_lite.h"', "", "const uint8_t zll_icons8[ZLL_SYM_COUNT][8] ZLL_PROGMEM = {"]
for n, b in I8[:N_SYMBOLS]: sym.append("  { " + ", ".join("0x%02x" % v for v in cols(b, 8, 8)) + " },  /* " + n.upper() + " */")
sym.append("};")
open(os.path.join(src, 'zll_icons.c'), 'w').write("\n".join(sym) + "\n")
tab = ["/* icon_tables.h: every icon in one list, for the PC gallery only (made by tools/icons.py).",
       " * Not for sketches: a list like this links every icon. */", '#include "zl_lite.h"',
       "static const uint8_t *const all_i8[] = { " + ", ".join("zll_i8_" + n for n in names8) + " };",
       "static const uint8_t *const all_i16[] = { " + ", ".join("zll_i16_" + n for n in names16) + " };",
       "#define N_I8 %d" % len(names8), "#define N_I16 %d" % len(names16)]
open(os.path.join(top, 'lite', 'sim', 'icon_tables.h'), 'w').write("\n".join(tab) + "\n")
print("icons: %d of 8x8, %d of 16x16" % (len(I8), len(I16)))

try:
    from PIL import Image, ImageDraw
except ImportError:
    sys.exit(0)
def sheet(items, size, scale, path, per_row):
    cw, ch = max(size * scale + 16, 92), size * scale + 26
    rows = (len(items) + per_row - 1) // per_row
    im = Image.new('RGB', (per_row * cw + 8, rows * ch + 8), (12, 16, 24)); d = ImageDraw.Draw(im)
    for i, (n, b) in enumerate(items):
        ox, oy = 4 + (i % per_row) * cw + (cw - size * scale) // 2, 4 + (i // per_row) * ch + 4
        for y in range(size):
            for x in range(size):
                if b[y][x]: d.rectangle([ox + x * scale, oy + y * scale, ox + x * scale + scale - 2, oy + y * scale + scale - 2], fill=(150, 200, 255))
        tw = d.textlength(n)
        d.text((4 + (i % per_row) * cw + (cw - tw) / 2, oy + size * scale + 4), n, fill=(210, 215, 225))
    im.save(path, optimize=True)
shots = os.path.join(top, 'screenshots')
sheet(I8, 8, 6, os.path.join(shots, 'lite-icons-8.png'), 10)
sheet(I16, 16, 4, os.path.join(shots, 'lite-icons-16.png'), 16)
