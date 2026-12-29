# LRBRecomp

Static recompilation of **LEGO Rock Band** (Xbox 360, 2009) to native Windows, on the
[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk). **Status: playable.** Whole songs in quickplay and the story's first
song have been played without problems, on the Xenos path at the console's 1280x720. Most of the game is still untested.

You need your own copy of the game. This project does not include any of the game's files. It is not affiliated with or
endorsed by the game's publishers or developers.

## Building

Needs Git, CMake 3.25+, Ninja, LLVM/Clang, the Visual C++ build tools with the Windows SDK, and Python 3.

1. `git submodule update --init --recursive`, then `python scripts/fix_symlinks.py` (Windows without Developer Mode).
2. Put your disc's files in `assets/` ([how](assets/README.md)).
3. `python scripts/xex_info.py assets/default.xex` identifies your version.
4. `cmake --preset win-amd64-release`
5. `cmake --build --preset win-amd64-release`

## Layout

| Path | What it is |
|---|---|
| `src/` | The host: startup, settings, the app |
| `lrb_manifest.toml`, `lrb_functions*.toml` | The code generator's input and corrections |
| `reference/rb2/` | RB2Recomp's patches, launcher profile and notes: not built, ported from here one by one |
| `native_x_renderer/`, `recomp_launcher/` | Submodules, not built yet |

## Credit

Based on [RB2Recomp](https://github.com/ElGuslml/RB2Recomp) by Gustavo Garcia (MIT, see [LICENSE](LICENSE)), whose
history this repository keeps.
