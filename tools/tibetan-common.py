#!/usr/bin/env python3
"""tibetan-common.py: every letter stack that Tibetan and Dzongkha spelling allows, with all vowels, and the
usual Sanskrit ones (mantras), one per line. make-script-font.py --text takes it, so that the Tibetan font of
src/fonts holds these and not the thousands of stacks of old texts.   tibetan-common.py > /tmp/tibt.txt"""
L = "ཀཁགངཅཆཇཉཏཐདནཔཕབམཙཚཛཝཞཟའཡརལཤསཧཨ"; SUB = {c: chr(ord(c) + 0x50) for c in L}
st = set(L) | set("ཊཋཌཎཥ")
heads = {"ར": "ཀགངཇཉཏདནབམཙཛ", "ལ": "ཀགངཅཇཏདཔབཧ", "ས": "ཀགངཉཏདནཔབམཙ"}
sup = {h + SUB[c] for h, cs in heads.items() for c in cs}; st |= sup
YA, RA, LA, WA = "ྱྲླྭ"
st |= {c + YA for c in "ཀཁགཔཕབམཧདཏཐནཙཤསཅ"} | {c + RA for c in "ཀཁགཏཐདནཔཕབམཤསཧཛཝ"} | {c + LA for c in "ཀགབཟརསཨཔཧ"} | {c + WA for c in "ཀཁགཅཉཏདཙཚཞཟརལཤསཧནཛབམཨ"}
st |= {a + "ྱ" for a in ("རྐ", "རྒ", "རྨ", "སྐ", "སྒ", "སྤ", "སྦ", "སྨ")} | {a + "ྲ" for a in ("སྐ", "སྒ", "སྤ", "སྦ", "སྨ", "སྣ", "སྟ")} | {"གྲྭ", "ཕྱྭ", "རྩྭ", "སྭ"}
st |= {"གྷ", "ཌྷ", "དྷ", "བྷ", "ཛྷ", "ཀྵ", "དྨ", "དྡྷ", "ཏྟ", "ཏྨ", "ནྟ", "ནྡ", "ནྡྲ", "མྦྷ", "ཉྩ", "ཛྲ", "ཛྙ", "ཥྚ", "ཎྜ", "ཎྚ", "ཙྪ", "སྟྲ", "ཏྲ", "ཤྲ", "རྨྨ", "རྦྦ", "རྟྟ", "ཧྨ", "ཨྠ", "ཏྠ", "སྠ", "པྟ", "ཀྟ", "མྱ", "རྱ", "ལྱ", "ཁྱ", "དྱ", "དྷྱ", "ཧྲ", "བྷྱ", "བྷྲ", "ཀྐ", "དྭ", "ཤྭ", "ཧྭ", "ཏྭ"}
vow = ["", "ི", "ུ", "ེ", "ོ", "ཱ", "ཱི", "ཱུ", "ཻ", "ཽ", "ྀ"]
for s in sorted(st):
    print(" ".join(s + v for v in vow)); print(" ".join(s + v + m for v in vow for m in "ཾཿྃ"))
print('༠༡༢༣༤༥༦༧༨༩ ༄༅༎ །༏༑༔ ༼ ༽ ྾ ྿ ༀ ཨོཾ ཧཱུྃ ཧྲཱིཿ ༴ ཧ྄ ཀ༹ ཕ༹ ཚ༹ ་ ༌ ྂ ྅ ཀྐ༵ ༷ ༈ ཊ ཋ ཌ ཎ ཥ '+' '.join(chr(c) for c in range(0x0F90, 0x0FBD) if c != 0x0F98))
