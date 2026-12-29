"""Write the two sides of the bridge between the program and the game's library (gamekit/README.md):

  gamekit/bridge.cpp    built on the player's machine with the game's code, into lrb_game.dll
  src/game_bridge.inc   built into LRBRecomp.exe

Read from src/: REX_HOOK_RAW(sub_X) and NATIVE_X_RENDERER_HOOK(X, ...) replace a function of the game, REX_EXTERN(sub_X)
calls one; and the [[midasm_hook]]s of lrb_functions.toml. CMake runs it when it configures.
"""
import glob
import hashlib
import os
import re
import tomllib

root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
read = lambda p: open(os.path.join(root, p), encoding="utf-8").read()
hooks, calls = set(), set()
for p in glob.glob(os.path.join(root, "src", "*.cpp")):
    s = re.sub(r"//[^\n]*", "", open(p, encoding="utf-8").read())
    hooks |= set(re.findall(r"REX_HOOK_RAW\(sub_([0-9A-F]{8})\)", s)) | set(re.findall(r"NATIVE_X_RENDERER_HOOK\(([0-9A-F]{8}),", s))
    calls |= set(re.findall(r"REX_EXTERN\(sub_([0-9A-F]{8})\)", s))
hooks, calls = sorted(hooks), sorted(calls - hooks)
midasm = {}
for h in tomllib.loads(read("lrb_functions.toml")).get("midasm_hook", []):
    kinds = ["PPCRegister&" for _ in h.get("registers", [])]
    assert all(re.fullmatch(r"[rf]\d+", r) for r in h.get("registers", [])), f"{h['name']}: only r and f registers so far"
    midasm[h["name"]] = ("bool" if "jump_address_on_true" in h else "void", kinds)

kit = hashlib.sha256()
for p in ["lrb_functions.toml", "lrb_functions_auto.toml", "scripts/make_bridge.py", "builder/builder.cpp"] + sorted(
        os.path.relpath(f, root) for f in glob.glob(os.path.join(root, "gamekit", "include", "**", "*"), recursive=True) if os.path.isfile(f)):
    kit.update(p.replace("\\", "/").encode() + b"\0" + read(p).encode())
kit.update(repr((hooks, calls, sorted(midasm.items()))).encode())
kit = kit.hexdigest()[:16]

note = "// Written by scripts/make_bridge.py: do not edit.\n"
args = lambda kinds: ", ".join(f"{k} a{i}" for i, k in enumerate(kinds))
names = lambda kinds: ", ".join(f"a{i}" for i in range(len(kinds)))
g = note + '''// The game's side of the bridge (gamekit/README.md).

#include "lrb_pch.h"

#include <cmath>

extern "C" {
BrickBandHost brickband_host{};
''' + f'__declspec(dllexport) extern const char brickband_kit[] = "{kit}";\n' + '''int _fltused = 1;
double __cdecl fma(double a, double b, double c) { return brickband_host.fma(a, b, c); }
float __cdecl log2f(float x) { return brickband_host.log2f(x); }
double __cdecl sqrt(double x) { return _mm_cvtsd_f64(_mm_sqrt_pd(_mm_set_sd(x))); }
float __cdecl sqrtf(float x) { return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(x))); }
#pragma clang optimize off
void* __cdecl memcpy(void* __restrict to, const void* __restrict from, size_t n) {
  void* d = to;
  asm volatile("rep movsb" : "+D"(d), "+S"(from), "+c"(n) : : "memory");
  return to;
}
void* __cdecl memset(void* to, int value, size_t n) {
  void* d = to;
  asm volatile("rep stosb" : "+D"(d), "+c"(n) : "a"(value) : "memory");
  return to;
}
void* __cdecl memmove(void* to, const void* from, size_t n) {
  char* t = static_cast<char*>(to);
  const char* f = static_cast<const char*>(from);
  if (t < f || t >= f + n) return memcpy(to, from, n);
  while (n--) t[n] = f[n];
  return to;
}
int __cdecl memcmp(const void* a, const void* b, size_t n) {
  const unsigned char *x = static_cast<const unsigned char*>(a), *y = static_cast<const unsigned char*>(b);
  for (size_t i = 0; i < n; ++i) {
    if (x[i] != y[i]) return x[i] < y[i] ? -1 : 1;
  }
  return 0;
}
#pragma clang optimize on
}

// The functions the program replaces: each calls `hook`, the original until the program sets it.
struct BrickBandHook {
  uint32_t address;
  PPCFunc* original;
  PPCFunc* hook;
};
'''
for a in hooks:
    g += f"REX_EXTERN(__imp__sub_{a});\n"
g += 'extern "C" __declspec(dllexport) BrickBandHook brickband_hooks[] = {\n' + "".join(f"    {{0x{a}, __imp__sub_{a}, __imp__sub_{a}}},\n" for a in hooks) + "    {0, nullptr, nullptr}};\n"
for i, a in enumerate(hooks):
    g += f'extern "C" REX_FUNC(sub_{a}) {{ brickband_hooks[{i}].hook(ctx, base); }}\n'
g += "\n// Its hooks in the middle of a function, set by the program before the game starts.\n"
g += f'extern "C" __declspec(dllexport) void* brickband_midasm[{len(midasm) + 1}] = {{}};\n'
for i, (n, (ret, kinds)) in enumerate(midasm.items()):
    g += f"{ret} {n}({args(kinds)}) {{ {'return ' if ret == 'bool' else ''}reinterpret_cast<{ret} (*)({', '.join(kinds)})>(brickband_midasm[{i}])({names(kinds)}); }}\n"
g += "\n#pragma comment(linker, \"/export:brickband_host,DATA\")\n"
g += "#pragma comment(linker, \"/export:?PPCImageConfig@@3UPPCImageInfo@rex@@B,DATA\")\n"

h = note + '''// The program's side of the bridge (src/game_library.cpp includes it).

'''
h += f'constexpr char kKit[] = "{kit}";\n'
for a in hooks:
    h += f"PPCFunc* original_{a} = nullptr;\n"
for a in calls:
    h += f"PPCFunc* call_{a} = nullptr;\n"
h += "\n}  // namespace\n\n"
for a in hooks:
    h += f'REX_EXTERN(sub_{a});\nextern "C" REX_FUNC(__imp__sub_{a}) {{ original_{a}(ctx, base); }}\n'
for a in calls:
    h += f'extern "C" REX_FUNC(sub_{a}) {{ call_{a}(ctx, base); }}\n'
for n, (ret, kinds) in midasm.items():
    h += f"{ret} {n}({', '.join(kinds)});\n"
h += "\nnamespace {\n\nstruct HookEntry {\n  uint32_t address;\n  PPCFunc** original;\n  PPCFunc* hook;\n};\nconst HookEntry kHooks[] = {\n"
h += "".join(f"    {{0x{a}, &original_{a}, sub_{a}}},\n" for a in hooks) + "};\nconst HookEntry kCalls[] = {\n"
h += "".join(f"    {{0x{a}, &call_{a}, nullptr}},\n" for a in calls) + "};\nvoid* const kMidasm[] = {\n"
h += "".join(f"    reinterpret_cast<void*>(&{n}),\n" for n in midasm) + "};\n"


def write(path, text):
    path = os.path.join(root, path)
    if not os.path.exists(path) or open(path, encoding="utf-8").read() != text:
        open(path, "w", encoding="utf-8", newline="\n").write(text)


write("gamekit/bridge.cpp", g)
write("src/game_bridge.inc", h)
write("builder/kit_id.h", note + f'#pragma once\n#define BRICKBAND_KIT "{kit}"\n')
print(f"bridge: {len(hooks)} hooks, {len(calls)} calls, {len(midasm)} mid-function hooks, kit {kit}")
