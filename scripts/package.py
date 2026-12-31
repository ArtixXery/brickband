"""Make the release: python scripts/package.py  (after scripts/build.sh)

out/release/BrickBand-v<version>-Windows-x64.zip: the program, the launcher and the kit that builds the game's library
from the player's disc. Nothing of the game is in it: the script stops if something is.
"""
import glob
import lzma
import os
import re
import struct
import sys
import zipfile
import zlib

root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
build = os.path.join(root, "out", "build", "win-amd64-release")
version = re.search(r'RECOMP_VERSION_STR "([\d.]+)"', open(os.path.join(root, "res", "version.h"), encoding="utf-8").read()).group(1)
name = f"BrickBand-v{version}-Windows-x64"
out = os.path.join(root, "out", "release")
files = {}  # in the zip: on disk


def add(target, source):
    assert os.path.isfile(source), "missing: " + source
    files[target.replace("\\", "/")] = source


for f in glob.glob(os.path.join(build, "*.exe")) + glob.glob(os.path.join(build, "*.dll")):
    if os.path.basename(f) != "lrb_game.dll":
        add(os.path.basename(f), f)
for f in glob.glob(os.path.join(build, "kit", "**", "*"), recursive=True):
    if os.path.isfile(f):
        add(os.path.relpath(f, build), f)
# The shaders seen while playing, by their hashes: the launcher prepares them before the first song.
add("575207F0.pipelines.list", os.path.join(root, "res", "575207F0.pipelines.list"))
# The Visual C++ runtime beside the programs, as its license allows: nothing for the player to install.
redist = sorted(glob.glob(r"C:\Program Files*\Microsoft Visual Studio\*\*\VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT"))
assert redist, "the Visual C++ redistributable files are missing"
for f in ("msvcp140.dll", "msvcp140_1.dll", "msvcp140_atomic_wait.dll", "vcruntime140.dll", "vcruntime140_1.dll"):
    add(f, os.path.join(redist[-1], f))
    add("kit/bin/" + f, os.path.join(redist[-1], f))
for f in ("README.md", "README.es.md", "LICENSE", "CREDITS.md", "THIRD_PARTY_NOTICES.md", "recomplauncher.json"):
    add(f, os.path.join(root, f))
for f in glob.glob(os.path.join(root, "licenses", "*")):
    add("licenses/" + os.path.basename(f), f)

# Nothing of the game, and nothing personal.
image = open(os.path.join(root, "assets", "default.xex"), "rb").read() if os.path.exists(os.path.join(root, "assets", "default.xex")) else b""
blocks = [image[i:i + 64] for i in range(0x10000, len(image) - 64, 0x40000)]
user = os.path.basename(os.path.expanduser("~")).encode()
for target, source in files.items():
    assert not re.search(r"\.(ark|hdr|xex|bik|iso|pdb|log)$|lrb_recomp|lrb_game", target), "not for a release: " + target
    data = open(source, "rb").read()
    assert not any(len(set(b)) > 16 and b in data for b in blocks), "part of the game's executable in " + target
    for home in (b"\\Users\\" + user, b"/Users/" + user):
        if home.lower() in data.lower():
            sys.exit("a path of this user's folder in " + target)

os.makedirs(out, exist_ok=True)
path = os.path.join(out, name + ".zip")
# The program and its kit in brickband.pack (builder/pack.h), which the launcher opens once: one LZMA2 stream, the ones
# alike together (the compiler and the linker share much of their code). Outside it, what opens it and what is read.
outside = {"Brick Band Launcher.exe", "brickband-build.exe", "msvcp140.dll", "msvcp140_1.dll", "msvcp140_atomic_wait.dll", "vcruntime140.dll", "vcruntime140_1.dll"}
inner = [t for t in files if t not in outside and ("/" not in t or t.startswith("kit/")) and os.path.splitext(t)[1] not in (".md", ".json") and t != "LICENSE"]
first = ["kit/bin/clang++.exe", "kit/bin/lld-link.exe", "kit/bin/rexruntime.dll", "rexruntime.dll", "LRBRecomp.exe"]
inner.sort(key=lambda t: (first.index(t) if t in first else len(first), os.path.splitext(t)[1] not in (".exe", ".dll"), os.path.splitext(t)[1], os.path.basename(t), t))
contents = [open(files[t], "rb").read() for t in inner]
listing = struct.pack("<I", len(inner)) + b"".join(struct.pack("<H", len(t.encode())) + t.encode() + struct.pack("<QI", len(d), zlib.crc32(d)) for t, d in zip(inner, contents))
filters = [{"id": lzma.FILTER_X86}, {"id": lzma.FILTER_LZMA2, "preset": 9, "dict_size": 1 << 28, "nice_len": 128}]
pack = os.path.join(out, "brickband.pack")
with open(pack, "wb") as f:
    f.write(b"BBPACK1\n" + struct.pack("<I", len(listing)) + listing + bytes([32]))  # 32: a dictionary of 256 MB
    f.write(lzma.compress(b"".join(contents), format=lzma.FORMAT_RAW, filters=filters))
total = sum(os.path.getsize(f) for f in files.values())
count = len(files)
for t in inner:
    del files[t]
files["brickband.pack"] = pack
with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as z:
    for target in sorted(files):
        z.write(files[target], target, zipfile.ZIP_STORED if target == "brickband.pack" else None)
    z.writestr("package.txt", "".join(t + "\n" for t in sorted(files) + ["package.txt"]))
os.remove(pack)
print(f"{path}: {count} files, {os.path.getsize(path) / 1e6:.0f} MB ({total / 1e6:.0f} MB unpacked)")
