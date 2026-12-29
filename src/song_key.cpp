// lrb - the songs' audio keys (docs/song-audio-key.md).
//
// sub_823CC180(?, r4 = the masked key, r5 = out, r6 = the file is of version 14) hands the console's hypervisor one of the
// two keys at 0x8275EF08 (XeKeysSetKey) and decrypts a song's own key with it (XeKeysAesCbc). The hypervisor does not use
// a title's key as it is given, and the SDK does: for the length of the call the game's keys are swapped for the ones the
// console ends up with. The way comes from RB2Recomp's src/song_key.cpp.
//
// Those keys are not here to be read: kSealed holds them under a keystream made from the whole of the player's own
// default.xex. Without that file the block is noise. It is opened in memory at each start, and never written anywhere.

#include "song_key.h"

#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string_view>

namespace {

constexpr uint32_t kTitleKeys = 0x8275EF08;  // two keys of 16 bytes: versions 12 and 13, then 14

// scripts/seal_keys.py: the two keys sealed, then 8 bytes that tell whether they opened.
constexpr uint8_t kSealed[40] = {
    0xED, 0x31, 0x86, 0x07, 0x9D, 0x51, 0xD3, 0xCC, 0x01, 0x47,
    0x43, 0x7A, 0x5C, 0x99, 0x14, 0xED, 0xE3, 0x2B, 0xB2, 0xE4,
    0x46, 0xB4, 0x00, 0x59, 0x3E, 0x58, 0x29, 0xA2, 0x5E, 0xED,
    0x23, 0xC9, 0xC8, 0xA2, 0x98, 0x7D, 0x16, 0xBE, 0x1A, 0x25,
};
constexpr std::string_view kSalt = "Brick Band song keys 1";

using Digest = std::array<uint8_t, 32>;

class Sha256 {
 public:
  void Add(const void* data, size_t size) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    total_ += size;
    while (size) {
      const size_t n = std::min(size, sizeof(block_) - used_);
      std::memcpy(block_ + used_, p, n);
      used_ += n;
      p += n;
      size -= n;
      if (used_ == sizeof(block_)) Block();
    }
  }
  void Add(std::string_view text) { Add(text.data(), text.size()); }
  Digest Finish() {
    const uint64_t bits = total_ * 8;
    const uint8_t one = 0x80, zero = 0;
    Add(&one, 1);
    while (used_ != 56) Add(&zero, 1);
    uint8_t length[8];
    for (int i = 0; i < 8; ++i) length[i] = uint8_t(bits >> (56 - 8 * i));
    Add(length, 8);
    Digest out;
    for (int i = 0; i < 32; ++i) out[size_t(i)] = uint8_t(state_[i / 4] >> (24 - 8 * (i % 4)));
    return out;
  }

 private:
  void Block() {
    static constexpr uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01,
        0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
        0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
        0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08,
        0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
        0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    uint32_t w[64];
    for (int i = 0; i < 16; ++i) {
      w[i] = uint32_t(block_[4 * i]) << 24 | uint32_t(block_[4 * i + 1]) << 16 | uint32_t(block_[4 * i + 2]) << 8 | block_[4 * i + 3];
    }
    for (int i = 16; i < 64; ++i) {
      const uint32_t a = w[i - 15], b = w[i - 2];
      w[i] = w[i - 16] + (std::rotr(a, 7) ^ std::rotr(a, 18) ^ (a >> 3)) + w[i - 7] + (std::rotr(b, 17) ^ std::rotr(b, 19) ^ (b >> 10));
    }
    uint32_t s[8];
    std::memcpy(s, state_, sizeof(s));
    for (int i = 0; i < 64; ++i) {
      const uint32_t t1 = s[7] + (std::rotr(s[4], 6) ^ std::rotr(s[4], 11) ^ std::rotr(s[4], 25)) + ((s[4] & s[5]) ^ (~s[4] & s[6])) + k[i] + w[i];
      const uint32_t t2 = (std::rotr(s[0], 2) ^ std::rotr(s[0], 13) ^ std::rotr(s[0], 22)) + ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
      std::memmove(s + 1, s, 7 * sizeof(uint32_t));
      s[4] += t1;
      s[0] = t1 + t2;
    }
    for (int i = 0; i < 8; ++i) state_[i] += s[i];
    used_ = 0;
  }

  uint32_t state_[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
  uint8_t block_[64] = {};
  size_t used_ = 0;
  uint64_t total_ = 0;
};

std::array<uint8_t, 32> keys;
bool opened = false;  // before the guest starts, once
std::mutex mutex;
std::atomic<uint32_t> logged{0};

}  // namespace

namespace lrb {

bool OpenSongKeys(const void* executable, size_t size) {
  Sha256 whole;
  whole.Add(kSalt);
  whole.Add(executable, size);
  const Digest digest = whole.Finish();
  Sha256 stream;
  stream.Add(digest.data(), digest.size());
  stream.Add("stream");
  const Digest mask = stream.Finish();
  for (size_t i = 0; i < keys.size(); ++i) keys[i] = kSealed[i] ^ mask[i];
  Sha256 check;
  check.Add(digest.data(), digest.size());
  check.Add("check");
  check.Add(keys.data(), keys.size());
  opened = std::memcmp(check.Finish().data(), kSealed + 32, 8) == 0;
  if (opened) {
    REXLOG_INFO("[song key] the songs' keys opened with this copy of the game");
  } else {
    REXLOG_WARN("[song key] the songs' keys do not open with this default.xex: songs will stay on the loading screen");
  }
  return opened;
}

}  // namespace lrb

REX_EXTERN(__imp__sub_823CC180);

REX_HOOK_RAW(sub_823CC180) {
  const uint32_t bit = (ctx.r6.u32 & 0xFF) != 0 ? 2 : 1;
  std::lock_guard<std::mutex> lock(mutex);
  uint8_t* in_game = base + kTitleKeys;
  uint8_t saved[32];
  std::memcpy(saved, in_game, sizeof(saved));
  if (opened) std::memcpy(in_game, keys.data(), keys.size());
  __imp__sub_823CC180(ctx, base);
  std::memcpy(in_game, saved, sizeof(saved));
  if (!(logged.fetch_or(bit) & bit)) {
    REXLOG_INFO("[song key] a version {} file's key decrypted{}", bit == 2 ? "14" : "12 or 13", opened ? "" : " with the wrong key");
  }
}
