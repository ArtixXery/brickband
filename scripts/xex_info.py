"""Identify an Xbox 360 executable: python -I scripts/xex_info.py <default.xex>

Reads only the XEX2 header, which is never encrypted: title ID, media ID, versions, original name, CRC32 and the XDK
libraries linked in (their build number says which D3D and XAudio the game has).
"""
import struct
import sys
import zlib

KNOWN = {0x45410869: "Rock Band 2", 0x454108B1: "The Beatles: Rock Band"}


def version(v):
    return f"{v >> 28}.{(v >> 24) & 15}.{(v >> 8) & 0xFFFF}.{v & 0xFF}"


def main(path):
    with open(path, "rb") as f:
        data = f.read()
    if data[:4] != b"XEX2":
        sys.exit(f"{path}: not a XEX2 file (starts with {data[:4]!r})")
    u32 = lambda at: struct.unpack_from(">I", data, at)[0]
    headers = {u32(24 + 8 * i): u32(28 + 8 * i) for i in range(u32(20))}
    print(f"file:        {len(data):,} bytes, CRC32 {zlib.crc32(data):08X}")
    if 0x40006 in headers:
        at = headers[0x40006]
        title = u32(at + 12)
        print(f"title ID:    {title:08X} {KNOWN.get(title, '')}")
        print(f"media ID:    {u32(at):08X}")
        print(f"version:     {version(u32(at + 4))} (base {version(u32(at + 8))})")
        print(f"disc:        {data[at + 18]} of {data[at + 19]}")
    if 0x183FF in headers:
        at = headers[0x183FF]
        print("name:       ", data[at + 4:at + u32(at)].split(b"\0")[0].decode("latin-1"))
    if 0x10100 in headers:
        print(f"entry point: {headers[0x10100]:08X}")
    if 0x200FF in headers:
        at = headers[0x200FF]
        print("libraries:")
        for p in range(at + 4, at + u32(at), 16):
            name = data[p:p + 8].rstrip(b"\0").decode("latin-1")
            major, minor, build, qfe = struct.unpack_from(">4H", data, p + 8)
            print(f"  {name:<9} {major}.{minor}.{build}.{qfe & 0xFF}")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
