"""Read an Xbox 360 package (LIVE, PIRS, CON): python scripts/stfs.py <package> [--extract <path in it> <out>]"""
import struct
import sys


class Package:
    def __init__(self, path):
        self.f = open(path, "rb")
        h = self.f.read(0x400)
        self.base = (struct.unpack_from(">I", h, 0x340)[0] + 0xFFF) & ~0xFFF
        self.shift = 0 if h[0x37B] & 1 else 1  # one hash table each, or two (a CON's)
        self.tables = 1 << self.shift
        count = struct.unpack_from("<H", h, 0x37C)[0]
        first = int.from_bytes(h[0x37E:0x381], "little")
        raw, self.files, folders = self.chain(first, count * 0x1000), {}, {}
        for i in range(0, len(raw), 0x40):
            e = raw[i:i + 0x40]
            n = e[0x28] & 0x3F
            if not n:
                continue
            parent = struct.unpack_from(">h", e, 0x32)[0]
            name = folders.get(parent, "") + e[:n].decode("latin-1")
            if e[0x28] & 0x80:
                folders[i // 0x40] = name + "/"
            else:
                self.files[name] = (int.from_bytes(e[0x2F:0x32], "little"), struct.unpack_from(">I", e, 0x34)[0], bool(e[0x28] & 0x40))

    def data_at(self, n):
        """A data block's place: after the hash tables before it (one per 0xAA blocks, per 0x70E4, per 0x4AF768)."""
        b = n + ((n + 0xAA) // 0xAA << self.shift)
        if n >= 0xAA:
            b += (n + 0x70E4) // 0x70E4 << self.shift
        if n >= 0x70E4:
            b += 1 << self.shift
        return self.base + b * 0x1000

    def next(self, n):
        first = n - n % 0xAA
        self.f.seek(self.data_at(first) - self.tables * 0x1000 + (n % 0xAA) * 0x18 + 0x15)
        return int.from_bytes(self.f.read(3), "big")

    def chain(self, block, size, whole=False):
        out = bytearray()
        while len(out) < size:
            self.f.seek(self.data_at(block))
            out += self.f.read(0x1000)
            block = block + 1 if whole else self.next(block)
        return bytes(out[:size])

    def read(self, name, limit=None):
        block, size, whole = self.files[name]
        return self.chain(block, min(size, limit or size), whole)


if __name__ == "__main__":
    p = Package(sys.argv[1])
    if "--extract" in sys.argv:
        open(sys.argv[-1], "wb").write(p.read(sys.argv[-2]))
    else:
        for name, (_, size, _) in p.files.items():
            print(f"{size:12,} {name}")
