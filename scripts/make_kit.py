"""Gather the game kit: the tools and headers that build lrb_game.dll on the player's machine (gamekit/README.md).

  python scripts/make_kit.py --llvm <clang++.exe> --rexglue <rexglue.exe> --runtime <rexruntime.dll> --out <folder>
"""
import argparse
import glob
import os
import re
import shutil
import subprocess

p = argparse.ArgumentParser()
for a in ("llvm", "rexglue", "runtime", "out"):
    p.add_argument("--" + a, required=True)
a = p.parse_args()
root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sdk = os.path.join(root, "thirdparty", "rexglue-sdk")
llvm = os.path.dirname(os.path.realpath(a.llvm))


def copy(source, target):
    target = os.path.join(a.out, target)
    os.makedirs(os.path.dirname(target), exist_ok=True)
    if not os.path.exists(target) or os.path.getmtime(target) != os.path.getmtime(source) or os.path.getsize(target) != os.path.getsize(source):
        shutil.copy2(source, target)


copy(os.path.join(llvm, "clang++.exe"), "bin/clang++.exe")
copy(os.path.join(llvm, "lld-link.exe"), "bin/lld-link.exe")
copy(a.rexglue, "bin/rexglue.exe")
copy(a.runtime, "bin/rexruntime.dll")
# Clang's own headers: the x86 ones.
resource = subprocess.run([a.llvm, "-print-resource-dir"], capture_output=True, text=True, check=True).stdout.strip()
skip = re.compile(r"(arm|riscv|hexagon|hvx|ppc|altivec|vec|s390|wasm|amdgpu|cuda|opencl|hlsl|openmp|velintrin|loongarch|lasx|lsx|sifive|andes|msa|spirv|gpu|nvptx|nvidia|htm|lsxintrin|bfloat|larch)", re.I)
for f in glob.glob(os.path.join(resource, "include", "*.h")):
    if not skip.match(os.path.basename(f).lstrip("_")):
        copy(f, "lib/clang/" + os.path.basename(resource) + "/include/" + os.path.basename(f))
# This project's headers, then the ones taken as they are from the SDK and simde.
for f in glob.glob(os.path.join(root, "gamekit", "include", "**", "*"), recursive=True):
    if os.path.isfile(f):
        copy(f, "include/" + os.path.relpath(f, os.path.join(root, "gamekit", "include")))
for f in ("ppc/context.h", "ppc/func.h", "ppc/intrinsics.h", "platform/fpscr.h"):
    copy(os.path.join(sdk, "include", "rex", f), "include/rex/" + f)
simde = os.path.join(sdk, "thirdparty", "simde")
for f in glob.glob(os.path.join(simde, "simde", "*.h")) + [os.path.join(simde, "simde", "x86", n + ".h") for n in ("mmx", "sse", "sse2", "sse3", "ssse3", "sse4.1", "sse4.2", "avx", "avx2", "fma", "f16c", "clmul")]:
    if os.path.exists(f):
        copy(f, "include/" + os.path.relpath(f, simde))
copy(os.path.join(root, "gamekit", "bridge.cpp"), "bridge.cpp")
for f in ("lrb_functions.toml", "lrb_functions_auto.toml"):
    copy(os.path.join(root, f), f)
os.makedirs(os.path.join(a.out, "licenses"), exist_ok=True)
copy(os.path.join(sdk, "LICENSE"), "licenses/rexglue-sdk.txt")
copy(os.path.join(simde, "COPYING"), "licenses/simde.txt")
copy(os.path.join(root, "gamekit", "LLVM-LICENSE.txt"), "licenses/llvm.txt")

# An import library with the console's functions rexruntime.dll gives, and nothing else.
exports = subprocess.run([os.path.join(llvm, "llvm-readobj.exe"), "--coff-exports", a.runtime], capture_output=True, text=True, check=True).stdout
names = sorted(set(re.findall(r"Name: (__imp__\w+)", exports)))
assert len(names) > 100, "rexruntime.dll exports no console functions"
definition = os.path.join(a.out, "rexruntime.def")
with open(definition, "w", newline="\n") as f:
    f.write("LIBRARY rexruntime.dll\nEXPORTS\n" + "".join(f"    {n}\n" for n in names))
subprocess.run([os.path.join(llvm, "lld-link.exe"), "/lib", "/machine:x64", "/def:" + definition, "/out:" + os.path.join(a.out, "rexruntime.lib")], check=True)
os.remove(definition)
size = sum(os.path.getsize(os.path.join(d, f)) for d, _, fs in os.walk(a.out) for f in fs)
print(f"kit: {len(names)} console functions, {size / 1e6:.0f} MB")
