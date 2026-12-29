"""List the Xbox 360 packages of a folder: python scripts/dlc_info.py <folder>"""
import collections
import os
import struct
import sys

rows, other = [], []
for d, _, fs in os.walk(sys.argv[1]):
    for f in fs:
        p = os.path.join(d, f)
        with open(p, "rb") as h:
            b = h.read(0x1800)
        if b[:4] not in (b"LIVE", b"PIRS", b"CON "):
            other.append((os.path.getsize(p), p))
            continue
        kind, = struct.unpack_from(">I", b, 0x344)
        title, = struct.unpack_from(">I", b, 0x360)
        name = b[0x411:0x511].decode("utf-16-be", "ignore").split("\0")[0]
        rows.append((b[:4].decode(), f"{kind:08X}", f"{title:08X}", os.path.getsize(p), name, p))
print(collections.Counter(r[:3] for r in rows), len(other), "other files")
for r in sorted(rows, key=lambda r: (r[2], r[4]))[: int(sys.argv[2]) if len(sys.argv) > 2 else 40]:
    print(*r[:3], f"{r[3] / 1e6:8.1f} MB ", r[4], "|", os.path.basename(r[5])[:44])
for o in other[:15]:
    print("other", *o)
