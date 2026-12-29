<p align="center"><img src="docs/images/logo.png" width="420" alt="Brick Band"></p>

<p align="center"><b>A 2009 Xbox 360 music game, running natively on Windows. No emulator.</b><br>
English · <a href="README.es.md">Español</a></p>

<p align="center"><img src="docs/images/song-1.jpg" alt="A song at the train station"></p>

**Brick Band** is this project and its launcher. **LRB** is the code name used here for the original game (title ID
`575207F0`). The game's own code is translated to C++ with the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) and
compiled for the PC.

> **You need your own copy of the game.** None of its files are here, and none will be: please do not ask for them. This is
> an unofficial fan project, not affiliated with or endorsed by the game's publishers, developers or trademark owners.

**Status: playable.** Whole songs in quickplay and the story's first song were played without problems. Most of the story,
drums, several players and downloaded songs are still to be tried.

## What it adds to the original

| | Xbox 360 | Brick Band |
|---|---|---|
| Resolution | 1280x720 | Your screen's, lower for modest cards, or up to twice its lines (supersampling) |
| Frame rate | 60, the band and the stage at 30 in many looks | 60 to 240, the band and the stage in every frame |
| Edges | | SMAA, FXAA, or the upscalers' own |
| Upscaling | | AMD FSR 3.1, NVIDIA DLSS, FSR 1, NIS, each with its quality |
| Shadows between objects | | Ambient occlusion, four levels |
| Textures | | 16x filtering, sharper detail levels, [texture packs](docs/textures.md) |
| Film grain, bloom, blur, color looks, trails | Always on | A switch each |
| Controllers | Instruments | Instruments, any controller and the keyboard, [playing as in Guitar Hero III](docs/controllers.md) |
| On screen | | A frame rate counter, simple or with a graph |
| Outside the game | | A launcher in five languages: options, profiles, achievements, DLC folder |

Fixed on the way: songs that never finished loading, a processor core kept busy for nothing, and a race that could stop the
sound for good.

<table>
  <tr><td><img src="docs/images/song-2.jpg" alt="The drummer up close"></td><td><img src="docs/images/song-3.jpg" alt="Overdrive notes"></td></tr>
</table>

**The console's 1280x720 (left) and Brick Band (right), on the same 1080p window:**

<img src="docs/images/comparison.jpg" alt="The same character in both renderers">

## The launcher

<img src="docs/images/launcher-home.jpg" alt="The launcher's home page">

<table>
  <tr><td><img src="docs/images/launcher-graphics.jpg" alt="Graphics options"></td><td><img src="docs/images/launcher-effects.jpg" alt="Screen effects"></td></tr>
</table>

The blue brick at the top right changes its language.

## Playing for the first time

**You need** Windows 10 or 11 (64-bit), a graphics card with Vulkan, some 7 GB free and your copy of the game for Xbox 360: its
`.iso`, or its extracted folder with `default.xex`. Nothing else has to be installed.

1. **Download** `BrickBand-v…-Windows-x64.zip` from Releases, extract it and open `Brick Band Launcher.exe`.
2. **Choose your game**: the `.iso` or the `default.xex`. The launcher checks that it is the right one (CRC32 `690A0CF1`; other
   versions of the disc do not work yet).
3. **Choose where to install it** and press **Install**. It copies the files and compiles the game for your computer: half a minute
   on a processor with 20 threads, some minutes on a modest one.
4. **Open it**, make your profile, look over the settings and press **Play**. The zip and its folder can go now.
5. **In the game**, press Start (Enter on the keyboard), let it create its save and calibrate the audio when it offers to.

The download has nothing of the game, neither files nor code: the code is translated and compiled on your computer, from your disc
([how](gamekit/README.md)).

**With a controller:** in a song the frets are LT, LB, RB, RT and A, and pressing one plays its note: there is no strum.
**With the keyboard:** turn it on in **Controls**; the frets are D, F, J, K and L. Both can be changed there.

### If something goes wrong

| | |
|---|---|
| The image looks wrong | Settings > Graphics > Renderer: **Xenos**, the slower one that emulates the console |
| A hitch the first time an effect shows | Its shader is being compiled; it does not happen again |
| Songs stay on the loading screen | The log says whether your `default.xex` is the expected one |
| Hair or the camera move too fast | Above 60 FPS is experimental: go back to 60 |

The logs are in the `logs` folder beside the program.

### Building the project

Only to work on it. You need some 25 GB free, [Git](https://git-scm.com/), [CMake](https://cmake.org/) 3.25 or later,
[Ninja](https://ninja-build.org/), [LLVM/Clang](https://github.com/llvm/llvm-project/releases), Python 3, and Visual Studio's Build
Tools 2022 with *Desktop development with C++* and *C++ ATL*. With your game extracted into `assets` (`assets/default.xex`):

```powershell
git clone --recursive <this repository's address> BrickBand
cd BrickBand
python scripts/fix_symlinks.py
cmake --preset win-amd64-release
cmake --build --preset win-amd64-release
```

The launcher is in `out/build/win-amd64-release/`; `python scripts/package.py` makes the release's zip.

## Not there yet

Singing with a microphone, ultrawide screens, frame generation, and FSR 4, which AMD offers for Direct3D 12 only (this
renderer is Vulkan's). DLSS is built in but was not tried: it needs an NVIDIA RTX card.

## Documentation

[Renderer](docs/native-x-renderer.md) · [Frame rate](docs/frame-rate.md) · [Screen effects](docs/screen-effects.md) ·
[Controllers](docs/controllers.md) · [Textures](docs/textures.md) · [Launcher](docs/launcher.md) · [DLC](docs/dlc.md) ·
[Song audio](docs/song-audio-key.md) · [CPU](docs/cpu-gpu-waits.md) · [Audio mixer](docs/audio-mixer-barrier.md)

| Path | What it is |
|---|---|
| `src/`, `lrb_*.toml` | The host and this game's patches; the code generator's input |
| `launcher/`, `recomp_launcher/` | The launcher: this game's profile and art, and its code |
| `native_x_renderer/`, `patches/` | The Vulkan renderer (a submodule) and the changes made to it |
| `scripts/` | Build, tests and investigation tools |
| `reference/rb2/` | RB2Recomp's patches still to be ported: not built |

## Credit

Started from RB2Recomp by [@ElGuslml](https://github.com/ElGuslml), whose launcher and NativeXRenderer are used here too.
Everyone whose work is here: [CREDITS.md](CREDITS.md). License: [MIT](LICENSE).
