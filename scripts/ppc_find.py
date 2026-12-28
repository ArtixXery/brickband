"""Search the generated code: functions whose instructions match every pattern (regular expressions).

  python scripts/ppc_find.py PATTERN...        lists them, with their callers
  python scripts/ppc_find.py --show NAME...    prints a function's instructions
"""
import glob
import os
import re
import sys

root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "generated", "default")
fn, cur = {}, None
for p in glob.glob(os.path.join(root, "lrb_recomp.*.cpp")):
    for line in open(p, encoding="utf-8"):
        if line.startswith("DEFINE_REX_FUNC("):
            cur = fn[line[16:line.index(")")]] = []
            at = int(m[1], 16) if (m := re.search(r"_([0-9A-F]{8})\)", line)) else 0
        elif cur is not None and line.startswith("loc_"):
            at = int(line[4:12], 16)
        elif cur is not None and line.startswith("\t// "):
            cur.append((at, line[4:].strip()))
            at += 4


def callers(name):
    target = "0x" + name[-8:].lower()
    return [f for f, b in fn.items() if any(i.endswith(target) and i.startswith("b") for _, i in b) and f != name]


if __name__ == "__main__":
    if sys.argv[1] == "--show":
        for name in sys.argv[2:]:
            print(f"== {name}, callers: {' '.join(callers(name))}")
            for at, i in fn[name]:
                print(f"{at:08X}  {i}")
    else:
        for f, b in fn.items():
            text = "\n".join(i for _, i in b)
            if all(re.search(p, text) for p in sys.argv[1:]):
                print(f, len(b), "instructions; callers:", " ".join(callers(f)[:12]))
