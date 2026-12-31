# NativeXRenderer

**Status: draws the title, the menus and a whole song's scene right (2026-12-28); to be played through.** It draws the
game's Direct3D calls natively with Vulkan, at the window's own resolution, instead of emulating the console's GPU.

| A song, 2560x1440, SMAA, ambient occlusion high, Radeon RX 7700 XT | |
|---|---|
| Frame rate (`--lrb_frame_rate=240`) | 239 FPS, 1 % low 188 |
| Frame interval | 4.18 ms average, 5.59 ms at most |
| The process | 1.12 cores |
| Draws | 472 of 472, none failed |

**The map** (`src/native_x_renderer_lrb.cpp`). The game has the XDK 2.0.8276's Direct3D library, The Beatles: Rock Band's.
Its map was carried over: inside each object of the library every function keeps its distance to the others
(`python scripts/map_d3d.py`), and 26 of the entry points share one displacement, `0x1CAA88`. `FlushCpuRange`
(`sub_824AE548`) was found from the common unlock, which calls it.

**Checked.** The library's observer, on a frame of the lobby on the Xenos path: 155 of 155 draw calls match the rebuilt
state, with no render state, constant, texture or shader difference.

**Antialiasing and ambient occlusion.** The scene renderer resolves the 3D scene's depth at `0x823AB1F4` and its color at
`0x823AB224`, before the post-processing. SMAA, FXAA and the occlusion are applied there; the highway, the HUD and the menus
are drawn after it.

**Version.** `native_x_renderer/` is a copy of its commit `650be87`, the last one under the MIT license (later ones are GPL 3.0), so that the
project does not depend on that repository. This project's changes are marked `Brick Band:` in the source. Building it needs
the Build Tools' ATL component (`Microsoft.VisualStudio.Component.VC.ATL`).

**FSR 3.1 and DLSS.** The main 3D view is found from the draws and ends at the same copy, so the upscalers run there: FSR 3.1 in
600 of 600 frames, in the lobby. DLSS takes the same way and needs an NVIDIA RTX card: not tried. They write no alpha, and this
engine keeps in the scene's how much each pixel blooms: with 1 everywhere the whole scene glowed.
`src/upscaler.cpp` there writes their image back with the game's alpha. FSR 4 is
Direct3D 12's only.

**Resolutions.** From 360 lines to twice the screen's (`native_x_renderer_resolution_scale`, times 720 lines).

**Not done.** Ultrawide, frame generation, a list of shaders compiled before playing
(the first time an effect shows, it may come a moment late), and the fence stamps of `reference/rb2/docs/fence-stamps.md`.

**Turning it off.** The launcher's renderer row, or `--native_x_renderer=false`.

**Testing.** `scripts/game_shots.ps1` runs the game with buttons pressed by the clock (`--lrb_test_input`) and takes pictures.

## Shaders prepared before the first song

`res/575207F0.pipelines.list` names the shaders and pipelines seen while playing on 24 stages (221 and 383), by their hashes: nothing of the
game is in it. Before Play the launcher has the game prepare them for this graphics card ("Compiling shaders"), with the shaders read from the
player's own `xbox_shaders`. Without it, the first time on a stage the game stopped for 57 to 216 ms, waiting for them.

To make it again: play with `--lrb_test_stage=big_club/moon/moon.milo` (any stage, by its file), each with user data of its own, then
`--native_x_renderer_make_pipeline_list=<list> --native_x_renderer_pipeline_list_inputs=<a.pipelines>|<b.pipelines>`.
