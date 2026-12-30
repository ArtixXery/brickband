# The frame rate

**Status: fixed (2026-12-28).** The band and the stage move smoothly in a song.

**Symptom.** In a song the band and the stage move in steps while the note highway is smooth.

**Cause.** The game's own choice: a venue's look can set `emulate_fps` (30 in the first one seen), and the main loop
(`sub_82369830`) then draws the stage only that many times a second.

**Fix.** `src/screen_fx.cpp`, a hook at `0x823698B0`, reads it as 0: the stage is drawn in every frame.
`lrb_fx_low_fps = true` gives the console's back.

**Above 60.** `--lrb_frame_rate=120` or `240`, or the launcher's row: the game presents on every emulated vertical blank. Its clocks are
real time, but some things count frames, and went as many times too fast. `src/framerate.cpp` (from RB2Recomp) gives them the
console's 60 steps a second: what hangs and sways (`sub_82193CB0`: hair, banners, the menus' ornaments), drawn between its last two
steps so that it moves in every frame; the camera shake (`sub_8242A160`); and the menus' button legend (`sub_82270838`). Measured
at 240 FPS: a quarter of the calls take a step, 240 steps a second for 4 of them and 540 for the legend's 9 slots, as at 60.

**Measuring.** `--lrb_log_fps=true` logs `[fps] game N, stage N` every 5 seconds.

**The counter.** Settings > Display, or `lrb_fps_counter = "fps"` or `"full"` and `lrb_fps_corner` (`src/fps_counter.cpp`): the game's own
main loop, with either renderer.
