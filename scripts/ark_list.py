"""List the files in the game's archives, or extract one: python scripts/ark_list.py [filter] [--extract <path> <out>]"""
import os
import struct
import sys

gen = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "gen")


def read():
    d = open(os.path.join(gen, "main_xbox.hdr"), "rb").read()
    k = struct.unpack_from("<i", d)[0]
    o = bytearray()
    for c in d[4:]:
        q = int(k / 0x1F31D)
        k = (k - q * 0x1F31D) * 0x41A7 - q * 0xB14
        if k <= 0:
            k += 0x7FFFFFFF
        o.append(c ^ (k & 0xFF))
    p = 0

    def i32():
        nonlocal p
        p += 4
        return struct.unpack_from("<i", o, p - 4)[0]

    ver, n = i32(), i32()
    i32()
    sizes = [i32() & 0xFFFFFFFF for _ in range(n)]
    paths = []
    if ver >= 5:
        for _ in range(i32()):
            l = i32()
            paths.append(bytes(o[p:p + l]).decode("latin-1"))
            p += l
    blob = i32()
    s = bytes(o[p:p + blob])
    p += blob
    tab = [i32() for _ in range(i32())]
    name = lambda i: s[tab[i]:s.index(b"\0", tab[i])].decode("latin-1") if i >= 0 else ""
    files = []
    for _ in range(i32()):
        at = struct.unpack_from("<q", o, p)[0]
        p += 8
        fn, dn, size, inflated = i32(), i32(), i32(), i32()
        files.append((name(dn) + "/" + name(fn), at, size, inflated))
    return ver, sizes, paths, files


def data(sizes, paths, at, size):
    out = b""
    for s, path in zip(sizes, paths):
        if at < s and size:
            with open(os.path.join(gen, "..", path), "rb") as f:
                f.seek(at)
                part = f.read(min(size, s - at))
            out += part
            size -= len(part)
            at = s
        at -= s
    return out


if __name__ == "__main__":
    ver, sizes, paths, files = read()
    if "--extract" in sys.argv:
        want, dest = sys.argv[-2:]
        f = next(f for f in files if f[0] == want)
        open(dest, "wb").write(data(sizes, paths, f[1], f[2]))
    else:
        for f in files:
            if len(sys.argv) < 2 or sys.argv[1] in f[0]:
                print(f[2], f[3], f[0])
