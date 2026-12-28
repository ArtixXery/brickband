// lrb - the audio mixer's barrier between its threads, without its race (docs/audio-mixer-barrier.md). From
// TBRBRecomp's src/audio_barrier.cpp.
//
// The game's audio library (XAudio2, linked into the executable) mixes on two threads. After each stage of a pass
// (sub_824805D0) they meet at a barrier, sub_8247FAB8: a thread sets its processor's byte of eight, then reads them
// until they are every mixing thread's (it clears them and goes on) or all zero (the other cleared them). A waiting
// thread has to see the zero before the other sets its byte again for the next round. On the console it has a processor
// to itself; Windows can take it away for longer than that, and then both threads spin for good and the sound stops.
//
// The hook keeps the barrier and counts its rounds: the thread that arrives last ends the round, and one that waits
// leaves when the round it arrived in has ended, however late it looks. The guest's bytes are not used.

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/ppc/context.h>

#include <immintrin.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>

REXCVAR_DEFINE_BOOL(lrb_audio_barrier_rounds, true, "LRB",
                    "The audio mixer's threads meet at their barrier by counted rounds (false: the game's own bytes, "
                    "which can leave both threads spinning for good and the audio stopped)");

namespace {

constexpr uint32_t kProcessorOfThread = 268;  // In a thread's PCR (r13): the processor it runs on.
constexpr uint32_t kEngineThreads = 304;      // How many threads mix; 0: no barrier.
constexpr uint32_t kEngineThreadOn = 308;     // Six words, one for each processor: its mixing thread, or 0.
constexpr uint32_t kProcessors = 6;

struct Barrier {
  uint32_t address = 0;            // The guest's eight bytes this one stands for (under `mutex`).
  uint32_t arrived = 0;            // The processors whose threads wait in this round (under `mutex`).
  std::atomic<uint32_t> round{0};  // Rounds ended.
};

std::mutex mutex;
std::array<Barrier, 8> barriers;  // The game has two.

uint32_t LoadWord(const uint8_t* base, uint32_t address) {
  uint32_t value;
  std::memcpy(&value, base + address, sizeof(value));
  return _byteswap_ulong(value);
}

}  // namespace

REX_EXTERN(__imp__sub_8247FAB8);

// The mixer's barrier: r3 the engine, r4 the barrier's eight bytes.
REX_HOOK_RAW(sub_8247FAB8) {
  const uint32_t engine = ctx.r3.u32;
  if (!REXCVAR_GET(lrb_audio_barrier_rounds) || LoadWord(base, engine + kEngineThreads) == 0) {
    __imp__sub_8247FAB8(ctx, base);
    return;
  }
  uint32_t everyone = 0;
  for (uint32_t i = 0; i < kProcessors; ++i) {
    if (LoadWord(base, engine + kEngineThreadOn + 4 * i) != 0) everyone |= 1u << i;
  }
  const uint32_t processor = base[ctx.r13.u32 + kProcessorOfThread];

  Barrier* barrier = nullptr;
  uint32_t round = 0;
  {
    std::lock_guard<std::mutex> lock(mutex);
    for (Barrier& candidate : barriers) {
      if (candidate.address == ctx.r4.u32 || candidate.address == 0) {
        candidate.address = ctx.r4.u32;
        barrier = &candidate;
        break;
      }
    }
    if (barrier) {
      barrier->arrived |= 1u << (processor & 31);
      if ((barrier->arrived & everyone) == everyone) {
        // The last to arrive: the round ends, and those waiting in it go on.
        barrier->arrived = 0;
        barrier->round.fetch_add(1, std::memory_order_release);
        return;
      }
      round = barrier->round.load(std::memory_order_relaxed);
    }
  }
  if (!barrier) {
    __imp__sub_8247FAB8(ctx, base);  // More barriers than the game has: its own code.
    return;
  }
  // A stage is short and these are the audio's threads: the wait spins, as the game's.
  while (barrier->round.load(std::memory_order_acquire) == round) {
    _mm_pause();
  }
}
