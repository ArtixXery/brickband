# Controllers and the keyboard

**Status: working (2026-12-28), with scripted buttons: notes on LT and RT score. Chords and the feel are to be tried by hand.**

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

**Two things were wrong until 0.1.1.** The joypad guitar tells the note judge (`sub_82161EF8`) that its swing is not a strum, and
this game's judge then takes only notes that need none: frets lit, nothing scored. A hook at `0x826F8308` says it is one. And the
game reads a guitar's trigger travel as its pickup selector, so LT and RT opened the effects' menu: in a song the game now gets
them pressed or not, with no travel (`SongTriggers`).

**Off.** `gamepad_guitar_layout = "guitar"`, `keyboard_guitar_layout = "guitar"`.

**The whammy bar's sign (1.1.1).** This game reads the bar from 0 at rest to -1 all the way: a real guitar's axis, -1 to 1, becomes
`(bar + 1) * -0.5` (`sub_826F9698`), and both controllers' functions return the lower of it and 0. The hook gave 0 to 1, as Rock Band 2 wants, so
until 1.1.1 a controller's sticks did nothing.

**Menus (1.1.1).** The game moves a guitar through its menus with the D-pad alone, and believes a controller is one. Outside a song the left stick
is the D-pad (`lrb::MenuStick`). The song's buttons end with the song: its time still moves on the score and on the choice of what to play next
(`lrb::SongIsOver`).
