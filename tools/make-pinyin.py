#!/usr/bin/env python3
"""Pinyin -> characters and words, for the Chinese keyboard: src/w_kb_pinyin.c
Part of zerolag-ui. (c) 2026 Araham Abeddin
Only characters that zl_ui_font_hans_16 has. Needs the packages pypinyin and jieba (both MIT).
Run: tools/make-pinyin.py [number of words, 3000]"""
import re, sys, os, collections
from pypinyin import lazy_pinyin
from pypinyin.constants import PINYIN_DICT
import jieba
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
N = int(sys.argv[1]) if len(sys.argv) > 1 else 3000
src = open(os.path.join(ROOT, 'src/fonts/script_hans.c')).read()
have = {chr(int(x, 0)) for x in re.search(r'_cp\[\d+\] = \{(.*?)\}', src, re.S).group(1).replace('\n', ' ').replace(' ', '').split(',') if x}
have = {c for c in have if '\u4e00' <= c <= '\u9fff'}
P = lambda w: [p.replace('ü', 'v') for p in lazy_pinyin(w)]
count, words = collections.Counter(), []
for line in open(os.path.join(os.path.dirname(jieba.__file__), 'dict.txt'), encoding='utf8'):
    w, f, *t = line.split(' ')
    if not all(c in have for c in w): continue
    f, r = int(f), P(w)
    if len(r) != len(w): continue
    for s, c in zip(r, w): count[s, c] += f
    if 2 <= len(w) <= 4 and not (t and t[0].startswith('nr')): words.append((f, ''.join(r), w))
for c in have:
    if not any((s, c) in count for s in P(c)): count[P(c)[0], c] += 1
by = collections.defaultdict(list)
for (s, c), f in count.items(): by[s].append((-f, c))
tot = collections.Counter()
for (s, c), f in count.items(): tot[c] += f
by = {s: [c for f, c in sorted(l) if -f * 200 >= tot[c]] for s, l in by.items()}
by = {s: l for s, l in by.items() if l and re.fullmatch('[a-z]+', s)}
# words of talk and of machines that a word list of newspapers has too far down
MORE = '你好 您好 谢谢 再见 对不起 没关系 请问 早上好 晚上好 晚安 好的 是的 不是 温度 速度 压力 湿度 电压 电流 功率 电机 水泵 风扇 阀门 开始 停止 设置 设定 打开 关闭 确定 取消 保存 删除 返回 报警 故障 警告 正常 网络 密码 用户 登录 名称 时间 日期 语言 中文 英文 自动 手动 运行 复位 启动 测量 传感器 控制 参数 菜单 主页 蓝牙 无线 亮度 声音 屏幕'.split()
rank = {w: f for f, r, w in words}
top = sorted(words, reverse=True)[:N]
seen = {w for f, r, w in top}
top += [(rank.get(w, 1), ''.join(P(w)), w) for w in MORE if w not in seen and all(c in have for c in w)]
top.sort(key=lambda t: (-t[0] - (10 ** 7 if t[2] in MORE else 0)))
g = collections.defaultdict(list)
for f, r, w in top: g[r].append(w)
o = ['/* w_kb_pinyin.c: Chinese keyboard: %d syllables, %d characters, %d words. The tables are made by' % (len(by), len({c for l in by.values() for c in l}), N),
     ' * tools/make-pinyin.py from the word list of jieba and the readings of pypinyin (MIT license, see', ' * LICENSE-pinyin.txt); do not edit them.', ' * Part of zerolag-ui. (c) 2026 Araham Abeddin */', '#include "zl_ui_int.h"', '#include <stdio.h>', '',
     '/* sorted; a space between the letters and what they can be */', 'static const char *const SYL[] = {']
o += ['\t"%s %s",' % (s, ''.join(l)) for s, l in sorted(by.items())]
o += ['};', 'static const char *const WORDS[] = {'] + ['\t"%s %s",' % (r, ' '.join(l)) for r, l in sorted(g.items())] + ['};', '']
body = open(os.path.join(ROOT, 'tools/kb_pinyin.in')).read()
open(os.path.join(ROOT, 'src/w_kb_pinyin.c'), 'w').write('\n'.join(o) + body)
print(len(by), 'syllables', sum(map(len, by.values())), 'characters')
