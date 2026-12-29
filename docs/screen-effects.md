# Screen effects

**Status: working (2026-12-28).** Seen in a song: the grain gone with its switch, the depth of field, the bloom and the color
looks as before with theirs on. The other switches were not each looked at off, but the bloom's in the lobby.

Settings > Effects turns each off: `lrb_fx_grain`, `lrb_fx_bloom`, `lrb_fx_depth_of_field` (and its strength,
`lrb_fx_depth_of_field_strength`), `lrb_fx_color`, `lrb_fx_trails`; and `lrb_fx_low_fps`, off by default
([frame-rate.md](frame-rate.md)).

**How.** A venue switches between looks (Milo's RndPostProc) during a song, and every frame NgPostProc hands the selected one
to the shaders (`sub_8270B568`, slot 2 of the table at `0x82098718`). `src/screen_effects.cpp` gives that call neutral values for
the effects turned off and puts the look's own back after it. The depth of field is a pass of its own (`sub_82443F88`, its values
set by `sub_82443E30`). The fields are Rock Band 2's: this game's `emulate_fps` is at the same +336.

**The scene's alpha.** The engine keeps in it how much each pixel blooms. See [native-x-renderer.md](native-x-renderer.md).
