# The songs' audio keys

**Status: fixed (2026-12-28).** A song loaded and was played from start to end, with its sound right.

**Symptom.** After a song is chosen the game stays on its loading screen for good. The menus' sound plays.

**Cause.** As in Rock Band 2 (`reference/rb2/docs/song-audio-key.md`). A song's `.mogg` is encrypted. Of the disc's
files 2,403 are of version 11 (one fixed key), 10 of version 12 and 46 of version 14, the songs. For 12 and 14 the game
gives the console's hypervisor a key (`XeKeysSetKey`) and decrypts the file's own key with it (`XeKeysAesCbc`), but the
hypervisor derives another key from the one it is given. The SDK uses it as given, so the audio is garbage.

**Fix.** `src/song_key.cpp` hooks `sub_823CC180`, the only caller of both, and gives it the keys the console ends up
with. The first is RB2Recomp's; the second, version 14's, is the one xenia-edge's pull request 341 lists for the very
bytes this executable has at `0x8275EF18`.

**Turning it off.** There is no switch: without it no song can be played.
