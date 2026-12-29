# The songs' audio keys

**Status: fixed (2026-12-28).** A song loaded and was played from start to end, with its sound right.

**Symptom.** After a song is chosen the game stays on its loading screen for good. The menus' sound plays.

**Cause.** As in Rock Band 2 (`reference/rb2/docs/song-audio-key.md`). A song's `.mogg` is encrypted. Of the disc's
files 2,403 are of version 11 (one fixed key), 10 of version 12 and 46 of version 14, the songs. For 12 and 14 the game
gives the console's hypervisor a key (`XeKeysSetKey`) and decrypts the file's own key with it (`XeKeysAesCbc`), but the
hypervisor derives another key from the one it is given. The SDK uses it as given, so the audio is garbage.

**Fix.** `src/song_key.cpp` hooks `sub_823CC180`, the only caller of both, and gives it the keys the console ends up with,
as RB2Recomp does for its version 12.

**The keys are sealed.** The source holds a block of 40 bytes, not the keys: they are under a keystream made with SHA-256
from the whole of the player's own `default.xex`, which this project does not have or give. The game opens them in memory
at each start (`[song key] the songs' keys opened with this copy of the game`) and writes them nowhere. With another version
of the executable they do not open, and the log says so. `python scripts/seal_keys.py assets/default.xex --check` tells
whether they open; for another version of the disc, its first form makes a new block.
