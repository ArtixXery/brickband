"""Make the release: python scripts/package.py  (after scripts/build.sh)

out/release/BrickBand-v<version>-Windows-x64.zip: the program, the launcher and the kit that builds the game's library
from the player's disc. Nothing of the game is in it: the script stops if something is.
"""
import glob
import os
import re
import shutil
import sys
import zipfile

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
with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as z:
    for target in sorted(files):
        z.write(files[target], target)
    z.writestr("package.txt", "".join(t + "\n" for t in sorted(files) + ["package.txt"]))
total = sum(os.path.getsize(f) for f in files.values())
print(f"{path}: {len(files)} files, {os.path.getsize(path) / 1e6:.0f} MB ({total / 1e6:.0f} MB unpacked)")
