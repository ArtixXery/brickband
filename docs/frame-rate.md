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

**In step with the display (V-Sync).** The game's vertical blank follows the display's (`vblank_follows_display`, in the SDK).
Windows reports one late now and then, a few times a minute on a busy desktop. Up to 1.1.1 the game waited for it, up to three
refreshes, and then left the display's rhythm for a second: a small stutter in the note highway, more often the faster the
display. Now a late one is reckoned from the last one reported, and the game stays in step. With one held back 15 ms every
2 s, at 120 FPS: frames more than 1 ms from their place 16.8 % before, 0.7 % after. The log counts them
(`[vblank] N ... came late`).

**V-Sync off.** The game ran on a timer 0.25 % under the display's rate, right for a display that follows its frames (G-Sync,
FreeSync). One that keeps its own rate was crossed every few seconds, and frames were dropped or shown twice in runs: the
note highway juddered while everything measured even. The display is now measured for about 5 s (at the start, 20 s in, and when the
window changes) and followed when it keeps its own rate, with V-Sync still off (`vblank_follows_fixed_display`, in the SDK).
Frames off their refresh on a 240 Hz display: 14.3 % to 1.0 % at 240 FPS, 6.3 % to 1.0 % at 120. Not under Wine. The log says
which it was (`[vblank] V-Sync off: ...`).

**Measuring.** `--lrb_log_fps=true` logs `[fps] game N, stage N` every 5 seconds.

**The counter.** Settings > Display, or `lrb_fps_counter = "fps"` or `"full"` and `lrb_fps_corner` (`src/fps_counter.cpp`): the game's own
main loop, with either renderer.
