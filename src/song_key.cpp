// lrb - the songs' audio keys: the title keys as the console's hypervisor uses them (docs/song-audio-key.md).
//
// From RB2Recomp's src/song_key.cpp, with this game's addresses and its second key. sub_823CC180(?, r4 = the masked key,
// r5 = out, r6 = the file is of version 14) hands the hypervisor one of the two keys at 0x8275EF08 (XeKeysSetKey) and
// decrypts the masked key with it (XeKeysAesCbc). The hypervisor does not use a title's key as it is given, and the SDK
// does: for the length of the call the game's keys are swapped for the ones the console ends up with.

#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>

namespace {

constexpr uint32_t kTitleKeys = 0x8275EF08;  // two keys of 16 bytes: versions 12 and 13, then 14

constexpr uint8_t kInGame[32] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
constexpr uint8_t kOnConsole[32] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

std::mutex mutex;
std::atomic<uint32_t> logged{0};

}  // namespace

REX_EXTERN(__imp__sub_823CC180);

REX_HOOK_RAW(sub_823CC180) {
  const bool version14 = (ctx.r6.u32 & 0xFF) != 0;
  std::lock_guard<std::mutex> lock(mutex);
  uint8_t* keys = base + kTitleKeys;
  const bool known = std::memcmp(keys, kInGame, sizeof(kInGame)) == 0;
  if (known) std::memcpy(keys, kOnConsole, sizeof(kOnConsole));
  __imp__sub_823CC180(ctx, base);
  if (known) std::memcpy(keys, kInGame, sizeof(kInGame));
  const uint32_t bit = version14 ? 2 : 1;
  if (!(logged.fetch_or(bit) & bit)) {
    REXLOG_INFO("[song key] a version {} file's key decrypted with the {}", version14 ? "14" : "12 or 13",
                known ? "key the console uses" : "game's own key (not the one expected)");
  }
}
