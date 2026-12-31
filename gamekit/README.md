# The game kit

No code of the game is in this project's program. `LRBRecomp.exe` opens `lrb_game.dll`, which is made on each player's machine
from the `default.xex` of their own disc, with the tools in `kit/`:

1. `rexglue.exe` translates the executable's PowerPC code to C++ (105 files, 112 MB).
2. `clang++.exe` compiles it: 20 seconds with 20 threads, some minutes on a modest processor.
3. `lld-link.exe` joins it into the library.

`builder/` runs them, for the launcher and for `brickband-build.exe`; this project's own build uses it too, so what is tested is
what players get.

**Nothing of Visual Studio or the Windows SDK is needed.** The generated code asks for little: `include/` has headers with
just that, in place of the standard library's and the SDK's (whose `ppc/context.h`, `func.h`, `intrinsics.h` and
`platform/fpscr.h` are taken as they are, with simde and Clang's own). An executable that calls `setjmp` would need more.

**The bridge.** `scripts/make_bridge.py` reads the hooks in `src/` and `lrb_functions.toml` and writes both of its sides:
`bridge.cpp`, built into the library, where each replaced function calls a pointer; and `src/game_bridge.inc`, built into the
program, which sets them (`src/game_library.cpp`). What the game's code asks of the program is in `include/rex/host.h`.

**Versions.** Both carry the kit's id, a hash of everything the library depends on. When they differ, or the executable is
another one, the library is made again (`lrb_game.txt` beside it says what it was made from).

## In a release

The kit and the program travel in `brickband.pack` (`builder/pack.h`, `scripts/package.py`): one LZMA2 stream, 68 MB where a zip made 126.
The launcher or `brickband-build.exe` opens it before building, in some 3 seconds and 320 MB of memory, checks every file and removes it.
