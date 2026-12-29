# Controllers and the keyboard

**Status: working (2026-12-28) with scripted buttons: the frets light and play as they are pressed. To be played by hand.**

The game gives a plain controller the vocals, so the runtime tells it every controller is a guitar. In a song, one on
**Controller · GH III** (the default Play style, Controls page) is played by the engine's own joypad guitar, left over from
Harmonix's Guitar Hero games: a fret pressed plays its note, with no strum.

| | Controller | Keyboard |
|---|---|---|
| Green, red, yellow, blue, orange | LT, LB, RB, RT, A | D, F, J, K, L |
| Overdrive | Back or the D-pad | Space or Backspace |
| Whammy bar | Either stick | Right arrow |
| Pause | Start | Enter |

The menus keep A, B and the D-pad. **Guitar · Xbox 360** is the other style: frets on A, B, Y, X and LB, strumming on the D-pad
(the arrows). Real guitars and drum kits are played as on the console. The keyboard is off until turned on in Controls.

**How.** `src/controller_layout.cpp`, from RB2Recomp. The player's controller type (`sub_821DA4C0`) is `joypad_guitar` for a pad on
that style; its whammy bar (`sub_826F85E8`) is read from either stick; the song's buttons act only while the time given to the
track watchers' poll (`sub_82160DB8`) moves, so the pause menu is not affected. A change counts from the next song.

**Off.** `gamepad_guitar_layout = "guitar"`, `keyboard_guitar_layout = "guitar"`.
