"""Seal the songs' two keys with the player's own executable (src/song_key.cpp, docs/song-audio-key.md).

  python scripts/seal_keys.py assets/default.xex <64 hexadecimal digits>     prints the sealed block
  python scripts/seal_keys.py assets/default.xex --check                     whether src/song_key.cpp's block opens

The block says nothing without that very file: its keystream is SHA-256 of the whole executable.
"""
import hashlib
import os
import re
import sys

SALT = b"Brick Band song keys 1"


def digest(path):
    with open(path, "rb") as f:
        return hashlib.sha256(SALT + f.read()).digest()


def seal(d, keys):
    stream = hashlib.sha256(d + b"stream").digest()
    return bytes(a ^ b for a, b in zip(keys, stream)) + hashlib.sha256(d + b"check" + keys).digest()[:8]


def unseal(d, block):
    keys = seal(d, block[:32])[:32]
    return keys if seal(d, keys) == block else None


if __name__ == "__main__":
    d = digest(sys.argv[1])
    if sys.argv[2] == "--check":
        source = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "song_key.cpp"), encoding="utf-8").read()
        body = re.search(r"kSealed\[40\] = \{([^}]*)\}", source)[1]
        ok = unseal(d, bytes(int(x, 16) for x in re.findall(r"0x[0-9A-Fa-f]{2}", body)))
        print("opens" if ok else "does NOT open")
        sys.exit(0 if ok else 1)
    block = seal(d, bytes.fromhex(sys.argv[2]))
    print("\n".join("    " + " ".join(f"0x{b:02X}," for b in block[i:i + 10]) for i in range(0, 40, 10)))
