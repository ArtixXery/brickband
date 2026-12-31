// lrb - the controllers the launcher reads, for a game that sees none: memory both processes share.
//
// On the Steam Deck (Proton) SDL finds the controller in Brick Band Launcher's process and none in the game's, nor does
// XInput there, once the launcher has let go of it as the game starts. While the launcher keeps it open the game finds it
// itself (a player's Deck, 2026-12-30), and this memory is for when it still does not. So under Wine the launcher keeps the controllers open while the game runs and writes their state here;
// the game takes them as controllers of its own while it finds none by itself (src/pad_relay.cpp).

#pragma once

#include <atomic>
#include <cstdint>
#include <type_traits>

namespace lrb {

// The shared memory's name, passed by the launcher in this environment variable. Without it: no relay.
inline constexpr wchar_t kPadRelayVariable[] = L"BRICKBAND_PADS";
inline constexpr uint32_t kPadRelayMagic = 0x31504242;  // "BBP1": another one is another layout
inline constexpr int kPadRelayPads = 4;

struct RelayedPad {
  uint8_t connected = 0;
  uint8_t subtype = 1;  // XINPUT_DEVSUBTYPE_*
  uint16_t buttons = 0;  // XINPUT_GAMEPAD_*
  uint8_t left_trigger = 0, right_trigger = 0;
  int16_t lx = 0, ly = 0, rx = 0, ry = 0;  // up and right positive, as XInput's
};
static_assert(sizeof(RelayedPad) == 14 && std::is_trivially_copyable_v<RelayedPad>);

struct PadRelay {
  std::atomic<uint32_t> magic;
  struct Slot {
    std::atomic<uint32_t> version;  // odd while the launcher writes
    RelayedPad pad;
    char name[64];
    std::atomic<uint32_t> rumble;  // the game's: the low-frequency motor above, the high-frequency one below
  } slots[kPadRelayPads];
};
static_assert(std::atomic<uint32_t>::is_always_lock_free);

}  // namespace lrb
