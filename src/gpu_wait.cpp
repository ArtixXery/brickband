// lrb - the game's waits for the GPU without spinning (docs/cpu-gpu-waits.md). From TBRBRecomp's src/gpu_wait.cpp.
//
// The XDK's D3D library (2.0.8276) waits for the GPU in six loops (sub_824AEDB8, sub_824AB440, sub_824AC918,
// sub_824AC880, sub_824AF3A8, sub_824ACFB8). Each calls sub_8249BB50 for every check while its condition is still false
// (a delay of 32 db16cyc, then a hang check: no progress for 5000 ticks). On the console that costs nothing; here the
// thread keeps a core busy. The hook at its entry spins briefly (a short wait is unchanged) and then sleeps in slices.

#include <rex/cvar.h>
#include <rex/thread.h>

#include <immintrin.h>

#include <algorithm>
#include <chrono>

REXCVAR_DEFINE_INT32(lrb_gpu_wait_sleep_us, 200, "LRB",
                     "Game waiting for the GPU: sleep this many microseconds per check once the wait is longer "
                     "than lrb_gpu_wait_spin_us (0 = busy wait, as on the console)");
REXCVAR_DEFINE_INT32(lrb_gpu_wait_spin_us, 100, "LRB",
                     "Game waiting for the GPU: busy-wait this long before sleeping");

namespace {

using Clock = std::chrono::steady_clock;

// A check that comes more than this long after the previous one on the same thread starts a new wait: the loop
// ended and the thread did other work in between.
constexpr auto kNewWaitGap = std::chrono::milliseconds(1);

struct WaitState {
  Clock::time_point start;
  Clock::time_point last;
};

thread_local WaitState t_gpu_wait;

}  // namespace

// [[midasm_hook]] at the entry of sub_8249BB50: a check of a D3D wait for the GPU whose condition is still false.
void LRBGpuWaitHook() {
  const int32_t sleep_us = REXCVAR_GET(lrb_gpu_wait_sleep_us);
  if (sleep_us <= 0) {
    return;
  }
  WaitState& state = t_gpu_wait;
  const Clock::time_point now = Clock::now();
  if (now - state.last > kNewWaitGap) {
    state.start = now;
  }
  state.last = now;
  const int32_t spin_us = std::max(0, REXCVAR_GET(lrb_gpu_wait_spin_us));
  if (now - state.start < std::chrono::microseconds(spin_us)) {
    _mm_pause();
    return;
  }
  rex::thread::PreciseSleep(std::chrono::microseconds(sleep_us));
  state.last = Clock::now();
}
