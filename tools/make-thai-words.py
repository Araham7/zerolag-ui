#!/usr/bin/env python3
"""make-thai-words.py: make src/zl_ui_thai_words.c, the Thai word list that zerolag-ui uses
to break Thai lines between words (Thai writes no spaces between words).
Use: make-thai-words.py thaidict.txt > src/zl_ui_thai_words.c
thaidict.txt is ICU's Thai word list (icu4c/source/data/brkitr/dictionaries/), Unicode License V3.
Format (own): words sorted, letters stored as code point - 0x0E00 (one byte), in blocks of 16
words: the first word whole (length, letters), the next ones as (letters shared with the word
before, new letters, letters)."""
import sys
words = sorted({l.strip() for l in open(sys.argv[1], encoding="utf-8-sig")
                if l.strip() and "#" not in l and all(0x0E01 <= ord(c) <= 0x0E7F for c in l.strip())})
enc = [bytes(ord(c) - 0x0E00 for c in w) for w in words]
enc.sort()
B = 16
data, idx = bytearray(), []
for i in range(0, len(enc), B):
    blk = enc[i:i + B]
    idx.append(len(data))
    data += bytes([len(blk[0])]) + blk[0]
    for a, b in zip(blk, blk[1:]):
        k = 0
        while k < min(len(a), len(b)) and a[k] == b[k]: k += 1
        data += bytes([k, len(b) - k]) + b[k:]
print("/* zl_ui_thai_words.c: Thai word list for line breaking, made by tools/make-thai-words.py")
print(" * from ICU's thaidict.txt. Copyright (C) 2016 and later: Unicode, Inc. and others;")
print(" * Copyright (c) 2006-2015 International Business Machines Corporation, Apple Inc., and others.")
print(" * Unicode License V3, see src/LICENSE-Unicode.txt. Format: see the tool. */")
print('#include "zl_ui_int.h"')
print(f"const uint16_t zl_ui_thai_nwords = {len(enc)}, zl_ui_thai_nblocks = {len(idx)};")
print(f"const uint32_t zl_ui_thai_block[{len(idx)}] = {{")
for i in range(0, len(idx), 12): print("\t" + ",".join(str(x) for x in idx[i:i + 12]) + ",")
print("};")
print(f"const uint8_t zl_ui_thai_dict[{len(data)}] = {{")
for i in range(0, len(data), 32): print("\t" + ",".join(str(x) for x in data[i:i + 32]) + ",")
print("};")
print(f"{len(enc)} words, {len(data)} B, {len(idx)} blocks", file=sys.stderr)
