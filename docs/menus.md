# Leaving the game

**Status: working (2026-12-30), from both menus.**

The console's game has no way out. Now **Exit Game** is the last row of its main menu, under Music Store, and of its pause menu, with the game's own
confirmation, and B on the title screen asks too. The window closes and the launcher comes back.

**How** (`src/game_menus.cpp`). The menus are scripts in the archives. At each start the program reads the player's own, adds the
option as data, and lays the result over them (`game_data_overlays`): an archive with the 12 changed files and a table that points
to it, in `cache/menus`. The player's files are not touched, and nothing of the game is distributed.
- The pause menu shows a list of commands on seven buttons, five in use: the option is one more.
- The main menu's scene has a button for each row. Its script makes one more when the menu opens: a copy of Music Store's, one row
  below it. It is placed in every frame, since the menu's entrance moves the rows, and the logo and the rows go a third of a row
  higher to make room for it.
- The script's `{exit}` (`sub_82306428`) is hooked. The executable knows its scripts' SHA-1 and shows a disc error for one that
  differs (`sub_8221C410`): only the changed files are let through.

**Off.** `lrb_exit_option = false`. If a file is not as expected, the menus stay as they were and the log says so.

# When the game ends by itself

`logs/crash_<date>.txt` says where, and the `.dmp` beside it has the threads' stacks (`src/crash_report.cpp`).
