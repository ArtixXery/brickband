# The waits for the GPU without a busy core

**Status: fixed and measured in the intro (2026-12-28); a song still to be measured.**

**Symptom.** One CPU core busy all the time.

**Cause.** The game's Direct3D library waits for the GPU in six loops that call `sub_8249BB50` on every check, without
ever giving up the processor.

**Fix.** `src/gpu_wait.cpp`, a hook at that function's entry: a wait spins for its first 100 µs, then sleeps in slices of
200 µs. From RB2Recomp and TBRBRecomp.

| 14 s from the 12th second on, 1280x720, Xenos path | Before | After |
|---|---|---|
| Whole process | 1.15 cores | 0.30 |
| Busiest thread | 99 % | 12 % |

**Turning it off.** `lrb_gpu_wait_sleep_us = 0`.
