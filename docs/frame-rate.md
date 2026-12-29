# The frame rate

**Status: fixed (2026-12-28).** The band and the stage move smoothly in a song.

**Symptom.** In a song the band and the stage move in steps while the note highway is smooth.

**Cause.** The game's own choice: a venue's look can set `emulate_fps` (30 in the first one seen), and the main loop
(`sub_82369830`) then draws the stage only that many times a second.

**Fix.** `src/screen_fx.cpp`, a hook at `0x823698B0`, reads it as 0: the stage is drawn in every frame.
`lrb_fx_low_fps = true` gives the console's back.

**Above 60 (experimental).** `--lrb_frame_rate=120` or `240`, or the launcher's row: the game presents on every emulated vertical blank.
Measured in the intro: 120 and 237-240 frames a second. Rock Band 2 needed corrections for what counts frames instead of
time (hair and hanging things, the camera shake, the menus' button legend: `reference/rb2/docs/frame-rate.md`); none is
ported yet.

**Measuring.** `--lrb_log_fps=true` logs `[fps] game N, stage N` every 5 seconds.

**The counter.** Settings > Display, or `lrb_fps_counter = "fps"` or `"full"` and `lrb_fps_corner` (`src/fps_counter.cpp`): the game's own
main loop, with either renderer.
