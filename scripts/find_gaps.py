"""Find the functions the analyzer missed: code no generated function covers, split at blr / bctr / b.

  LRBRecomp.exe --lrb_dump_image=out/image.bin      (once per executable)
  python scripts/find_gaps.py out/image.bin         (writes lrb_functions_auto.toml; run the build again after it)

Coverage is read from the generated C++ (each instruction is one comment line). A gap is taken only if its first word is
an instruction and something points to it: a word of the image (vtables, callback tables), a lis + addi pair, or a
branch. The rest is listed, not written.
"""
import array
import glob
import os
import re
import sys

BASE, CODE_START, CODE_END = 0x82000000, 0x820E0000, 0x82748224
root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
words = array.array("I", open(sys.argv[1], "rb").read())
words.byteswap()
word = lambda a: words[(a - BASE) >> 2]
s16 = lambda v: v - 0x10000 if v & 0x8000 else v

covered, starts = set(), set()
for path in glob.glob(os.path.join(root, "generated", "default", "lrb_recomp.*.cpp")):
    at = None
    for line in open(path, encoding="utf-8"):
        if m := re.match(r"DEFINE_REX_FUNC\((\w+)\)", line):
            m = re.search(r"([0-9A-F]{8})$", m[1])
            at = int(m[1], 16) if m else None
        elif m := re.match(r"loc_([0-9A-F]{8}):", line):
            at = int(m[1], 16)
        elif at is not None and re.match(r"\t// [a-z]", line):
            covered.add(at)
            at += 4
for line in open(os.path.join(root, "generated", "default", "lrb_init.cpp"), encoding="utf-8"):
    if m := re.match(r"\t\{ 0x([0-9A-F]{8}), (\w+)", line):
        starts.add(int(m[1], 16))

pointers, branches = set(), {}
for i, w in enumerate(words):
    if CODE_START <= w < CODE_END and not w & 3:
        pointers.add(w)
hi = {}
for a in range(CODE_START, CODE_END, 4):
    w = word(a)
    op, d, r, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
    if op == 15 and r == 0:
        hi[d] = (a, imm << 16)
    elif op == 14 and r in hi and a - hi[r][0] < 128:
        pointers.add((hi[r][1] + s16(imm)) & 0xFFFFFFFF)
    elif op == 18 and not w & 2:
        off = w & 0x3FFFFFC
        branches.setdefault((a + (off - 0x4000000 if off & 0x2000000 else off)) & 0xFFFFFFFF, a)

VALID = {7, 8, 10, 11, 12, 13, 14, 15, 16, 18, 19, 20, 21, 23, 24, 25, 26, 27, 28, 29, 30, 31, *range(32, 56), 58, 59, 62, 63}
taken, rest = [], []
a, previous = CODE_START, CODE_START
while a < CODE_END:
    if a in covered or a in starts:
        previous = a if a in starts else previous
        a += 4
        continue
    if word(a) == 0:
        a += 4
        continue
    begin, ended = a, False
    while a < CODE_END and a not in covered and a not in starts:
        w = word(a)
        a += 4
        if w in (0x4E800020, 0x4E800420) or (w >> 26 == 18 and not w & 1):
            ended = True
            break
    why = "pointed to" if begin in pointers else f"branch from {branches[begin]:08X}" if begin in branches else ""
    good = ended and why and word(begin) >> 26 in VALID
    (taken if good else rest).append((begin, a - begin, why, previous, word(begin)))

old = {}
out = os.path.join(root, "lrb_functions_auto.toml")
for line in open(out, encoding="utf-8"):
    if m := re.match(r"0x([0-9A-F]{8}) = (.*)", line):
        old[int(m[1], 16)] = line.strip()
for begin, size, why, prev, _ in taken:
    old[begin] = f"0x{begin:08X} = {{}}   # {size} bytes, gap after sub_{prev:08X}, {why}"
with open(out, "w", encoding="utf-8", newline="\n") as f:
    f.write("# lrb_functions_auto.toml - written by scripts/find_gaps.py (do not edit by hand): functions reached only through\n"
            "# pointers or tail calls, which the analyzer did not assign.\n\n[functions]\n")
    f.writelines(old[k] + "\n" for k in sorted(old))
print(f"{len(starts)} functions, {len(covered)} instructions covered; {len(taken)} gaps taken, {len(rest)} not:")
for begin, size, why, prev, w in rest:
    print(f"  {begin:08X} {size:5} bytes, first word {w:08X}, after sub_{prev:08X} {why}")
