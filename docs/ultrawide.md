# Screens that are not 16:9

**Status: working (2026-12-30) in a 21:9 window: the menus and a song. Not tried on a 21:9 or 32:9 screen.**

**Before.** The image was 16:9 with bars at the sides.

**Now.** NativeXRenderer renders at the screen's own aspect ratio, and the game's cameras are widened by the same factor
(`src/widescreen.cpp`, a hook at `0x82325E74` in `sub_82325DF8`, a camera's projection): a song shows more of the stage at the
sides, and nothing is stretched. The HUD and the menus keep their proportions in the middle.

**Bars in the menus.** Their art ends where a 16:9 screen does, so outside a song the sides are black. `lrb_menu_bars = false` removes
the bars. A song is told by its screen's name (`test_game_screen`, in the UI manager at `0x827A3698`).

**Taller screens** (16:10 such as the Steam Deck's, 4:3; since 1.1.0). The image has the screen's shape too: a camera's vertical field of
view opens as much as the screen is taller (`sub_82325DF8` in `src/widescreen.cpp`), so everything keeps its proportions and more shows above
and below. The menus' art and the opening video reach a 16:10 screen's edges; at 4:3 the video has bars. In the pause menu the dark
layer ends where a 16:9 screen does: a thin strip above and below is lighter.

**Off.** Image format 16:9 in the launcher, or `native_x_renderer_fill_screen = false`.
