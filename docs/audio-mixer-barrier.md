# The audio mixer's barrier

**Status: ported (2026-12-28), the defect not seen here.** From RB2Recomp, where it was found and tested
(`reference/rb2/docs/audio-mixer-barrier.md`).

**Symptom (Rock Band 2).** At some point two threads go to 100 % for good, the sound stops, and a song never ends.

**Cause.** A race in XAudio2, linked into the executable: its two mixing threads meet at a barrier (`sub_8247FAB8`,
called by `sub_824805D0`) that a thread held up by Windows can miss. This game's barrier has the same algorithm and
offsets (+304, +308 and the two barriers at +356 and +364; the processor at +268 of the PCR).

**Fix.** `src/audio_barrier.cpp` counts the barrier's rounds instead.

**Turning it off.** `lrb_audio_barrier_rounds = false`.
