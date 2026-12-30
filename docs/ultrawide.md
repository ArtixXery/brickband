# Screens that are not 16:9

**Status: working (2026-12-30) in a 21:9 window: the menus and a song. Not tried on a 21:9 or 32:9 screen.**

**Before.** The image was 16:9 with bars at the sides.

**Now.** NativeXRenderer renders at the screen's own aspect ratio, and the game's cameras are widened by the same factor
(`src/widescreen.cpp`, a hook at `0x82325E74` in `sub_82325DF8`, a camera's projection): a song shows more of the stage at the
sides, and nothing is stretched. The HUD and the menus keep their proportions in the middle.

**Bars in the menus.** Their art ends where a 16:9 screen does, so outside a song the sides are black. `lrb_menu_bars = false` removes
the bars. A song is told by its screen's name (`test_game_screen`, in the UI manager at `0x827A3698`).

**Taller screens** (16:10, 4:3) keep the 16:9 image with bars above and below (`patches/native_x_renderer-taller-screens.patch`): the
cameras only widen.

**Off.** Image format 16:9 in the launcher, or `native_x_renderer_fill_screen = false`.
