# Achievements in RecompLauncher

**Status: built (2026-12-31); tested with a stand-in for RecompLauncher, not yet with the real one.**

**Symptom.** Achievements unlocked in the game never reached RecompLauncher ("Waiting on games first unlock").

**Cause.** Without a library in the game it watches `userdata/achievements/575207F0.toml`. Here the unlocks are the profile's
(`profile_root`), so that file is never written.

**Fix.** `src/achievements.cpp` reports them with RecompLauncher's own library
([Recomp Achievements](https://github.com/elripalda/RecompAchievements), `thirdparty/recomp-achievements/`, commit `ff85149`), over the
pipe named in `RL_SESSION`: the game's list, the unlocks the profile already had (they count as Casual) and each new one. The
game's own notice stays quiet while RecompLauncher shows its own. Started any other way, nothing changes.

**Testing.** `--lrb_test_achievement=13` unlocks one 600 frames after the start (the game's go from 13 to 63). The log has
`[achievements]` lines.
