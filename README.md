<p align="center"><img src="docs/images/logo.png" width="420" alt="Brick Band"></p>

<p align="center">
  <a href="https://github.com/ArtixXery/brickband/releases/latest"><img alt="Download for Windows" src="https://img.shields.io/github/v/release/ArtixXery/brickband?style=for-the-badge&label=Download%20for%20Windows&color=d01012"></a>
  <a href="https://github.com/ArtixXery/brickband/releases"><img alt="Downloads" src="https://img.shields.io/github/downloads/ArtixXery/brickband/total?style=for-the-badge&label=Downloads&color=30363d"></a>
  <a href="https://recomplauncher.com/game/brickband"><img alt="Steam Deck: compatible" src="https://img.shields.io/badge/Steam%20Deck-Compatible-2EA44F?style=for-the-badge&logo=steamdeck&logoColor=white"></a>
  <a href="https://ko-fi.com/artix04"><img alt="Buy me a coffee on Ko-fi" src="https://img.shields.io/badge/Ko--fi-Buy%20me%20a%20coffee-FF5E5B?style=for-the-badge&logo=kofi&logoColor=white"></a>
</p>

<p align="center">
  <a href="https://recomplauncher.com/game/brickband"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>
</p>

<p align="center">
  <b>Play LRB on your PC, natively.</b><br>
  The 2009 Xbox 360 music game, recompiled: no emulator to set up. Sharp graphics, wide screens, high frame rates,<br>
  and your guitar, your controller or your keyboard.
</p>

<p align="center">English · <a href="README.es.md">Español</a></p>

<p align="center"><img src="docs/images/song-1.jpg" alt="A song at the train station"></p>

> [!IMPORTANT]
> **You need your own copy of the game.** None of its files or code are here, and none will be.
> - An Xbox 360 copy that you own, as a disc image (`.iso`) or as an extracted folder with `default.xex`.
> - Please do not ask for the game's files, and do not share them or links to them.
>
> This is an unofficial fan project, not affiliated with or endorsed by the game's publishers, developers or trademark owners.

**Brick Band** is this project and its launcher. **LRB** is the code name used here for the original game (title ID `575207F0`).

## Start playing

**You need** Windows 10 or 11 (64-bit), a graphics card with Vulkan 1.3 and up-to-date drivers, and some 7 GB free. Nothing else has
to be installed.

There are two ways to install it. Both compile the game on your computer from your own copy: about half a minute on a processor with
20 threads, a few minutes on a modest one.

### With RecompLauncher

1. Open [Brick Band's page](https://recomplauncher.com/game/brickband) in [RecompLauncher](https://recomplauncher.com) and install it.
2. Choose your `.iso`, or the game's folder, and press **Set Up**.
3. Press **Play**. Brick Band Launcher opens: create your profile and press **Play** there.

RecompLauncher keeps the game up to date.

### With Brick Band Launcher

1. **Download** the zip of the [latest release](https://github.com/ArtixXery/brickband/releases/latest), extract it and open
   `Brick Band Launcher.exe`.
2. **Choose your game**: the `.iso` or the `default.xex`. The launcher checks that it is the right one.
3. **Choose where to install it** and press **Install**.
4. **Open it**, create your profile and press **Play**. The zip and its folder can be deleted now.

**To update**, extract the new zip over the installed game. The launcher compiles the game again by itself; your saves and settings
stay.

### The first time in the game

Press Start (Enter on the keyboard), let the game create its save, and calibrate the audio when it offers to, so that the notes match
what you hear.

## Controls

| | Green | Red | Yellow | Blue | Orange | Overdrive | Whammy bar | Pause |
|---|---|---|---|---|---|---|---|---|
| **Controller** | LT | LB | RB | RT | A | Back or the D-pad | Either stick | Start |
| **Keyboard** | D | F | J | K | L | Space | Right arrow | Enter |

**There is no strum:** press the fret as its note reaches the line, as on a controller in Guitar Hero III. To strum with the D-pad
instead, choose **Guitar · Xbox 360** as the play style in **Controls**.

- **Guitars** for the Xbox 360 play as on the console.
- **The keyboard** is off until you turn it on in **Controls**. Every button can be changed there.
- **To quit**, choose **Exit Game** in the main menu or the pause menu.

## What it adds to the original

**It looks better**
- **Native graphics:** drawn with Vulkan at your screen's resolution, or above it, with SMAA or FXAA.
- **Upscaling:** AMD FSR 3.1, NVIDIA DLSS and DLAA, FSR 1 and NIS, for 4K screens or modest cards.
- **High frame rates:** from 60 to 240 FPS, the band and the stage in every frame.
- **Wide screens:** the stage fills 21:9 and 16:10 screens; the note highway and the menus keep their shape.
- **Ambient occlusion**, 16x texture filtering and [texture packs](docs/textures.md).
- **A switch for each screen effect:** film grain, bloom, depth of field, color looks and trails.

<p align="center">
  <img src="docs/images/ultrawide.jpg" alt="A song on a 21:9 screen"><br>
  <sub>A song at 21:9</sub>
</p>

<p align="center">
  <img src="docs/images/comparison.jpg" alt="The same character in both renderers"><br>
  <sub>The console's 1280x720 (left) and Brick Band (right), on the same 1080p window</sub>
</p>

**It feels at home on PC**
- **Steam Deck:** fully compatible. It plays through Proton with the Deck's own controls, on its whole screen.
- **Any controller** or the keyboard, besides the console's guitars.
- **Profiles and achievements**, and a frame rate counter, simple or with a graph.
- **Five languages:** English, French, German, Italian and Spanish.
- **A way out:** Exit Game in the game's own menus.

**Fixed on the way:** songs that never finished loading, a processor core kept busy for nothing, and a race that could stop the sound
for good.

<table>
  <tr>
    <td><img src="docs/images/song-2.jpg" alt="The drummer up close"></td>
    <td><img src="docs/images/song-3.jpg" alt="Overdrive notes"></td>
  </tr>
</table>

## Brick Band Launcher

Everything is set up here, with the mouse, the keyboard or a controller. The launcher comes back when you quit the game. The blue
brick at the top right changes its language.

<p align="center"><img src="docs/images/launcher-home.jpg" alt="The launcher's home page"></p>

<details>
<summary><b>More pictures</b></summary>

<table>
  <tr>
    <td><img src="docs/images/launcher-graphics.jpg" alt="Graphics options"></td>
    <td><img src="docs/images/launcher-effects.jpg" alt="Screen effects"></td>
  </tr>
</table>

</details>

## Status

**100% playable.**

**Not tested yet:** microphone and drums.

## Tips

- **"Windows protected your PC"?** The programs are not signed. Click **More info**, then **Run anyway**.
- **The image looks wrong?** Try **Settings > Graphics > Renderer > Xenos**, slower, which emulates the console.
- **A hitch the first time an effect shows** is its shader being compiled. It does not happen again.
- **The launcher does not accept your copy?** It needs the version of the disc whose `default.xex` has CRC32 `690A0CF1`. Other
  versions do not work yet.

## Found a problem?

Open an [issue](https://github.com/ArtixXery/brickband/issues) with:
- where in the game it happened, and a screenshot if you can;
- your graphics card and its driver's version;
- the latest files of the `logs` folder beside the game, with the `crash_…` ones if it closed by itself.

## Under the hood

Brick Band is a *static recompilation*: the game's Xbox 360 code is translated to C++ and compiled for the PC, on top of the
[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk). The download has none of that code. It brings the tools that translate and
compile it on your computer, from your copy ([how](gamekit/README.md)).

<details>
<summary><b>Building the project</b></summary>

Only to work on it. You need some 25 GB free, [Git](https://git-scm.com/), [CMake](https://cmake.org/) 3.25 or later,
[Ninja](https://ninja-build.org/), [LLVM/Clang](https://github.com/llvm/llvm-project/releases), Python 3, and Visual Studio's Build
Tools 2022 with *Desktop development with C++* and *C++ ATL*.

```powershell
git clone --recursive https://github.com/ArtixXery/brickband.git
cd brickband
python scripts/fix_symlinks.py
```

Extract your game into `assets`, so that `assets/default.xex` exists. Then:

```powershell
cmake --preset win-amd64-release
cmake --build --preset win-amd64-release
```

The launcher is in `out/build/win-amd64-release/`; `python scripts/package.py` makes the release's zip.

| Path | What it is |
|---|---|
| `src/`, `lrb_*.toml` | The host and this game's patches; the code generator's input |
| `builder/`, `gamekit/` | What compiles the game on the player's computer |
| `launcher/`, `recomp_launcher/` | The launcher: this game's profile and art, and its code |
| `native_x_renderer/` | The Vulkan renderer, a copy of [NativeXRenderer](https://github.com/ElGuslml/NativeXRenderer) with changes |
| `scripts/` | Build, tests and investigation tools |
| `reference/rb2/` | RB2Recomp's patches still to be ported: not built |

</details>

**Technical notes:** [Renderer](docs/native-x-renderer.md) · [Frame rate](docs/frame-rate.md) · [Wide screens](docs/ultrawide.md) ·
[Screen effects](docs/screen-effects.md) · [Leaving the game](docs/menus.md) · [Controllers](docs/controllers.md) ·
[Textures](docs/textures.md) · [Launcher](docs/launcher.md) · [DLC](docs/dlc.md) · [Song audio](docs/song-audio-key.md) ·
[CPU](docs/cpu-gpu-waits.md) · [Audio mixer](docs/audio-mixer-barrier.md)

## Thanks

- [@ElGuslml](https://github.com/ElGuslml): this project started from RB2Recomp, and uses its launcher and
  [NativeXRenderer](https://github.com/ElGuslml/NativeXRenderer).
- The [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk), whose runtime comes from [Xenia](https://xenia.jp).
- [RecompLauncher](https://recomplauncher.com), for having the game in its catalog.
- Everyone who tests the game and reports what they find.

Everyone whose work is here: [CREDITS.md](CREDITS.md).

## License

[MIT](LICENSE). The other components keep their own licenses: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). The original game, its
music and its trademarks belong to their owners.
