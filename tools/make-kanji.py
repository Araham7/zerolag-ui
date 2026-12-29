#!/usr/bin/env python3
"""Kana -> kanji and words, for the Japanese keyboard: src/w_kb_kanji.c
Part of zerolag-ui. (c) 2026 Araham Abeddin
Only characters that zl_ui_font_jpan_16 has. Needs dictionary00.txt to dictionary09.txt and id.def of Mozc's
open dictionary (src/data/dictionary_oss) and single_kanji.tsv (src/data/single_kanji) in one folder.
Run: tools/make-kanji.py FOLDER [number of words, 7000]"""
import re, sys, os, collections
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
DIR = sys.argv[1]; N = int(sys.argv[2]) if len(sys.argv) > 2 else 7000
src = open(os.path.join(ROOT, 'src/fonts/script_jpan.c')).read()
have = {chr(int(x, 0)) for x in re.search(r'_cp\[\d+\] = \{(.*?)\}', src, re.S).group(1).replace('\n', ' ').replace(' ', '').split(',') if x}
kanji = lambda c: '\u4e00' <= c <= '\u9fff' or c == '々'
kana = lambda w: all('\u3041' <= c <= '\u3094' or c == 'ー' for c in w)
name = {}
for l in open(os.path.join(DIR, 'id.def'), encoding='utf8'):
    i, d = l.rstrip('\n').split(' ', 1); name[i] = d
skip = {i for i, d in name.items() if re.search('人名|組織|フィラー|記号|接尾,地域', d) or d.startswith(('BOS', '助詞', '助動詞'))}
place = {i for i, d in name.items() if '固有名詞' in d}
# the small set of kana that a reading has, one byte each (two that C does not like in a text are left out)
CODE = {chr(0x3041 + i): i for i in range(84)}; CODE['ー'] = 84
def code(r):
    o = ''
    for c in r:
        v = CODE[c] + 0x23
        if v >= 0x3F: v += 1
        if v >= 0x5C: v += 1
        o += chr(v)
    return o
best = {}
for k in range(10):
    for l in open(os.path.join(DIR, 'dictionary0%d.txt' % k), encoding='utf8'):
        r, a, b, cost, w = l.rstrip('\n').split('\t')[:5]
        if a in skip or not kana(r) or len(r) > 9 or not any(map(kanji, w)) or not all(c in have for c in w): continue
        c = int(cost) + (2600 if a in place else 0) + (400 if '名詞' in name[a] and '数' in name[a] else 0)
        # an entry that is a sentence piece (…って, …ちゃ) is rarely what one wants
        if len(w) > 6: continue
        if (r, w) not in best or c < best[r, w]: best[r, w] = c
# words of talk and of machines first
MORE = '温度 速度 圧力 湿度 電圧 電流 電力 開始 停止 設定 運転 警告 異常 確認 取消 保存 戻る 次へ 送信 接続 切断 自動 手動 時間 時刻 日付 今日 明日 昨日 日本 日本語 言語 画面 音量 明るさ 電源 照明 天気 部屋 玄関 台所 水位 流量 回転 電池 充電 履歴 詳細 更新 削除 追加 編集 検索 終了 再起動 暗証番号 鍵 開く 閉じる 有効 無効 正常 故障 修理 点検 測定 平均 最大 最小 合計 単位 番号 名前 住所 電話 会社 学校 先生 学生 私 食べる 飲む 行く 来る 見る 聞く 話す 読む 書く 買う 有難う 御飯 東京 大阪 京都 漢字'.split()
pick = sorted(((c + 250 * len(r), r, w) for (r, w), c in best.items() if len(w) > 1))
top, seen = [], set()
for c, r, w in pick:
    if w in MORE and (r, w) not in seen: top.append((c - 9000, r, w)); seen.add((r, w))
for c, r, w in pick:
    if len(top) >= N: break
    if (r, w) not in seen: top.append((c, r, w)); seen.add((r, w))
g = collections.defaultdict(list)
ONES = collections.defaultdict(list)
for k in best:
    if len(k[1]) == 1: ONES[k[0]].append(k)
for c, r, w in sorted(top): g[r].append((c, w))
for r in g:                                                    # a single kanji that is used more stands before (私, 渡し)
    lo = min(c for c, w in g[r])
    g[r] += sorted((c - (9000 if w in MORE else 0), w) for (q, w), c in ((k, best[k]) for k in ONES.get(r, ())) if c - (9000 if w in MORE else 0) < lo)[:3]
    g[r] = [w for c, w in sorted(g[r])]
one = collections.defaultdict(list)
for (r, w), c in best.items():
    if len(w) == 1: one[r].append((c, w))
one = {r: [w for c, w in sorted(l)] for r, l in one.items()}
for l in open(os.path.join(DIR, 'single_kanji.tsv'), encoding='utf8'):
    r, ks = l.rstrip('\n').split('\t')[:2]
    if not kana(r) or len(r) > 9: continue
    o = one.setdefault(r, [])
    for c in ks:
        if c in have and kanji(c) and c not in o: o.append(c)
one = {r: l[:40] for r, l in one.items() if l}
chars = {c for l in one.values() for c in l}
esc = lambda s: s
o = ['/* w_kb_kanji.c: Japanese keyboard with kanji: %d words, %d kanji. The tables are made by' % (len(top), len(chars)),
     ' * tools/make-kanji.py from the open dictionary of Mozc (IPAdic; licenses in LICENSE-kanji.txt); do not edit', ' * them. A reading is written with one byte for a kana: 0x23 = U+3041 (3F and 5C are left out).',
     ' * Part of zerolag-ui. (c) 2026 Araham Abeddin */', '#include "zl_ui_int.h"', '#include <stdio.h>', '#include <string.h>', '', '/* sorted; a space between a reading and what it can be */', 'static const char *const ONE[] = {']
o += ['\t"%s %s",' % (code(r), ''.join(l)) for r, l in sorted(one.items(), key=lambda t: code(t[0]))]
o += ['};', 'static const char *const WORDS[] = {'] + ['\t"%s %s",' % (code(r), ' '.join(l)) for r, l in sorted(g.items(), key=lambda t: code(t[0]))] + ['};', '']
txt = '\n'.join(o) + open(os.path.join(ROOT, 'tools/kb_kanji.in')).read()
open(os.path.join(ROOT, 'src/w_kb_kanji.c'), 'w').write(txt)
n = sum(len(x.encode()) + 1 - 4 for x in o if x.startswith('\t"'))
print(len(top), 'words', len(g), 'readings,', len(one), 'readings of', len(chars), 'kanji; font has', sum(map(kanji, have)), 'kanji; about', n // 1024, 'KB and', (len(one) + len(g)) * 4 // 1024, 'KB of pointers')
for t in ('おんど', 'わたし', 'たべる', 'きかい', 'ていし', 'にほんご', 'かんじ', 'は', 'いく', 'とうきょう', 'ありがとう', 'せってい'): print(t, g.get(t), one.get(t, [])[:12])
