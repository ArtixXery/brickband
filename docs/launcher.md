# Brick Band Launcher

**Status: first version (2026-12-28).** `Brick Band Launcher.exe`, beside `LRBRecomp.exe`: the options, the profiles,
the achievements, the DLC folder, the controllers, and Play, which starts the game and brings the launcher back when it
closes. `LRBRecomp.exe` alone starts the game at once with the saved options.

Its code is in `recomp_launcher/`: RecompLauncher by Gustavo Garcia as RB2Recomp pins it (MIT; its later versions are GPL
3.0), with a look of its own since 2026-12-28: the game's menus and toy bricks. This game's side:

| File | What it has |
|---|---|
| `launcher/game.h`, `launcher/game.cpp` | Names, the disc, which rows are shown, their texts |
| `launcher/palette.h`, `launcher/art/`, `res/icon.ico` | The look; `launcher/art/make_art.py` draws the art, the emblem and the icon, with no game assets |
| `src/options.cpp`, `src/startup.cpp` | The game reads `lrb_options.toml` and the profile |

Left out until their patches are ported: NativeXRenderer's rows, ultrawide, the microphone, the note highway's and the
gameplay's mods, Guitar Hero III's controller layout. The DLC page is shown and not tried yet. No updates are looked for
(`kReleasesApi` is empty).

The profiles live in `%APPDATA%\LRBRecomp`. The first time, it
offers to copy the saves of `userdata\` there; the originals stay.

`sh scripts/launcher_shots.sh` takes pictures of its pages, with a profile store and options of its own.

**Languages.** English, Spanish, French, German and Italian. It starts in Windows' language; the blue brick beside the profile
takes the next one, and Settings > Game has the list, with the game's own language apart.
