# Brick Band

A native Windows recompilation of **LRB**, a 2009 Xbox 360 music game, on the
[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk). **Status: playable.** Whole songs in quickplay and the story's first
song have been played without problems, and it draws at the
screen's own resolution, up to 240 FPS ([docs/native-x-renderer.md](docs/native-x-renderer.md)). Most of the game is still untested.

**Brick Band** is this project and its launcher; **LRB** is the code name used here for the original game (title ID
`575207F0`) and in the code (`LRBRecomp.exe`, `lrb_*`).

You need your own copy of the game. This project does not include any of the game's files. It is not affiliated with or
endorsed by the game's publishers or developers.

## Building

Needs Git, CMake 3.25+, Ninja, LLVM/Clang, the Visual C++ build tools with ATL and the Windows SDK, and Python 3.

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
| `launcher/`, `recomp_launcher/` | The launcher: this game's profile, and its code ([docs/launcher.md](docs/launcher.md)) |
| `native_x_renderer/` | The Vulkan renderer (a submodule) |

## Credit

Started from RB2Recomp by [@ElGuslml](https://github.com/ElGuslml) (MIT). Everyone whose work is here: [CREDITS.md](CREDITS.md).
The license is MIT: [LICENSE](LICENSE).
