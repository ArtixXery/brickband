// lrb - a controller (or the keyboard) playing guitar as in Guitar Hero III, on the game's own joypad guitar controller
// (docs/controllers.md). From LRBRecomp's src/controller_layout.cpp, with this game's functions.
//
// Milo still has the joypad guitar of Harmonix's Guitar Hero days: the frets on LT, LB, RB, RT and A, and a fret pressed
// strums. The game never picks it on this console. sub_821DA4C0(out, mapping, user) gives a player's controller type; for
// a pad on this layout whose type is a guitar's the hook answers joypad_guitar, and the game builds that controller
// (sub_826F7FB0) with the same note rules as a guitar's (sub_8215DB10). Its whammy bar (sub_826F85E8) is read from
// whichever stick is pushed furthest. The runtime's song buttons act only while a song runs: while the time given to the
// track watchers' poll (sub_82160DB8) moves; it stands still in the pause menu.

#include "controller_layout.h"

#include "game_menus.h"

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/input/input_system.h>
#include <rex/input/tap_strum.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xmemory.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string_view>

REXCVAR_DEFINE_BOOL(lrb_log_whammy, false, "LRB", "For tests: write the whammy bar the game is given to the log");

namespace {

using Clock = std::chrono::steady_clock;

// "joypad_guitar" in the image (sub_826F7FB0 and sub_8215DB10 compare the mapping's answer with it).
constexpr uint32_t kJoypadGuitarName = 0x82012244;
// The controller types that beatmatcher.dta maps to the guitar's controller (GuitarController).
constexpr std::array<std::string_view, 6> kGuitarTypes = {"guitar",        "ro_guitar_xbox", "hx_guitar_ps3",
                                                          "ro_guitar_ps3", "wii_guitar",     "wii_roguitar"};
// JoypadData's sticks (floats): left X, left Y, right X, right Y.
constexpr uint32_t kJoypadSticks = 12;
// The game's controller ports.
constexpr int32_t kPorts = 4;

// The pad of the player whose controller type sub_821DA4C0 is finding (-1: none, a remote player), from its mid-hook.
thread_local int32_t t_pad = -1;

// The interned Symbol of "joypad_guitar" (0 until first made; Milo never frees a symbol).
std::atomic<uint32_t> g_joypad_guitar{0};

// Each port's last answer, for the log: -1 not asked yet.
std::array<std::atomic<int>, kPorts> g_logged = {-1, -1, -1, -1};

// The song's time at the last guitar watcher's poll, and when it last moved (steady clock ticks, 0 never).
std::atomic<double> g_song_time{0.0};
std::atomic<int64_t> g_song_moved{0};

const uint8_t* GuestBase() {
  auto* kernel = rex::system::kernel_state();
  return kernel && kernel->memory() ? kernel->memory()->virtual_membase() : nullptr;
}

uint32_t Load32(const uint8_t* base, uint32_t address) {
  uint32_t value;
  std::memcpy(&value, base + address, sizeof(value));
  return __builtin_bswap32(value);
}

void Store32(uint8_t* base, uint32_t address, uint32_t value) {
  value = __builtin_bswap32(value);
  std::memcpy(base + address, &value, sizeof(value));
}

float LoadFloat(const uint8_t* base, uint32_t address) {
  const uint32_t bits = Load32(base, address);
  float value;
  std::memcpy(&value, &bits, sizeof(value));
  return value;
}

// A Symbol's text (a guest C string), up to 32 characters; empty for none.
std::string_view SymbolText(const uint8_t* base, uint32_t symbol) {
  if (symbol == 0) return {};
  const char* text = reinterpret_cast<const char*>(base + symbol);
  return std::string_view(text, strnlen(text, 32));
}

bool SongMoves() {
  const int64_t moved = g_song_moved.load(std::memory_order_relaxed);
  return moved != 0 && Clock::now().time_since_epoch().count() - moved <
                           std::chrono::duration_cast<Clock::duration>(std::chrono::milliseconds(250)).count();
}

// Whether a controller has its song's buttons now. The song's time still moves on the score and on the choice of what to
// play next, which come over the stage: there the menus' buttons are back.
bool InSong() {
  const bool song = SongMoves() && !lrb::SongIsOver();
  static std::atomic<bool> logged{false};
  if (logged.exchange(song, std::memory_order_relaxed) != song) {
    REXLOG_INFO("[controller layout] the song's buttons {} on {}", song ? "on" : "off", lrb::CurrentScreen());
  }
  return song;
}

}  // namespace

REX_EXTERN(__imp__sub_821DA4C0);
REX_EXTERN(sub_824038D8);  // Symbol::Symbol(const char*): r3 the symbol, r4 the text

namespace {

// The Symbol of "joypad_guitar", made by the game's own constructor once, on the guest stack below the caller's frame.
uint32_t JoypadGuitarSymbol(PPCContext& ctx, uint8_t* base) {
  if (const uint32_t cached = g_joypad_guitar.load(std::memory_order_acquire)) return cached;
  const uint64_t sp = ctx.r1.u64;
  const uint32_t slot = uint32_t(sp) - 0x10;
  ctx.r1.u64 = sp - 0x100;
  Store32(base, slot, 0);
  ctx.r3.u64 = slot;
  ctx.r4.u64 = kJoypadGuitarName;
  sub_824038D8(ctx, base);
  ctx.r1.u64 = sp;
  const uint32_t symbol = Load32(base, slot);
  if (SymbolText(base, symbol) != "joypad_guitar") {
    REXLOG_WARN("[controller layout] the game's symbol of joypad_guitar is not that: the guitar's controller kept");
    return 0;
  }
  g_joypad_guitar.store(symbol, std::memory_order_release);
  return symbol;
}

}  // namespace

// [[midasm_hook]] 0x821DA564 (sub_821DA4C0, after bl 0x82314978: r4 the player's pad, -1 for none).
void LRBControllerPadHook(PPCRegister& r4) { t_pad = r4.s32; }

// sub_821DA4C0(r3 out, r4 mapping, r5 user): the player's controller type into *out; returns out.
REX_HOOK_RAW(sub_821DA4C0) {
  const uint32_t out = ctx.r3.u32;
  t_pad = -1;
  __imp__sub_821DA4C0(ctx, base);
  const int32_t pad = t_pad;
  t_pad = -1;
  if (pad < 0 || pad >= kPorts) return;
  const std::string_view type = SymbolText(base, Load32(base, out));
  if (std::find(kGuitarTypes.begin(), kGuitarTypes.end(), type) == kGuitarTypes.end()) return;
  const bool gh3 = rex::input::PlaysGh3Layout(uint32_t(pad));
  if (g_logged[pad].exchange(gh3 ? 1 : 0) != (gh3 ? 1 : 0)) {
    REXLOG_INFO("[controller layout] port {}: {}", pad,
                gh3 ? "Guitar Hero III's layout, played by the game's joypad guitar controller (a fret pressed strums)"
                    : "played as a guitar");
  }
  if (!gh3) return;
  const uint32_t symbol = JoypadGuitarSymbol(ctx, base);
  if (symbol != 0) Store32(base, out, symbol);
  ctx.r3.u64 = out;
}

// [[midasm_hook]] 0x826F8628 (sub_826F85E8, JoypadGuitarController's whammy bar: r3 the pad's JoypadData, f13 its left
// stick's Y): the stick pushed furthest from its centre, past a sixth of the way (a stick's drift). From 0 at rest to -1 all
// the way: this game takes the lower of it and 0, and makes a real guitar's bar, -1 to 1, (bar + 1) * -0.5
// (sub_826F9698). Rock Band 2's goes up instead, and with its sign the bar never did anything here.
void LRBJoypadWhammyHook(PPCRegister& r3, PPCRegister& f13) {
  const uint8_t* base = GuestBase();
  if (!base || r3.u32 == 0) return;
  double push = 0.0;
  for (uint32_t stick = 0; stick < 2; ++stick) {
    const double x = LoadFloat(base, r3.u32 + kJoypadSticks + stick * 8);
    const double y = LoadFloat(base, r3.u32 + kJoypadSticks + stick * 8 + 4);
    if (std::isfinite(x) && std::isfinite(y)) push = std::max(push, std::sqrt(x * x + y * y));
  }
  constexpr double kDeadZone = 0.16;
  f13.f64 = -std::clamp((std::min(push, 1.0) - kDeadZone) / (1.0 - kDeadZone), 0.0, 1.0);
  if (REXCVAR_GET(lrb_log_whammy)) {
    static double last = -1.0;
    static int64_t calls = 0;
    ++calls;
    if (std::abs(f13.f64 - last) > 0.2) REXLOG_INFO("[whammy] {:.2f} after {} readings", last = f13.f64, calls);
  }
}

// [[midasm_hook]] 0x826F8308 (sub_826F81F8, JoypadGuitarController's fret pressed: r5, whether the swing is a strum). The
// game says 0, and this game's judge (sub_82161EF8) then takes only the notes that need no strum: every other one was
// missed. 1, as the real guitar's strum bar says (sub_826F9760).
void LRBJoypadStrumHook(PPCRegister& r5) { r5.u64 = 1; }

namespace lrb {

void SongTriggers(uint32_t user, uint8_t* triggers) {
  if ((triggers[0] | triggers[1]) == 0 || !InSong() || !rex::input::PlaysGh3Layout(user)) return;
  for (int i = 0; i < 2; ++i) triggers[i] = triggers[i] != 0;
}

void MenuStick(uint32_t user, uint8_t* pad) {
  // The game believes a controller is a guitar, and moves a guitar through its menus with the strum bar alone, the D-pad.
  const rex::input::DeviceInfo device = rex::input::GetActiveDevice(user);
  const bool controller = device.id != rex::input::DeviceId::kInvalid && !device.synthetic && device.subtype == 1;
  if ((!controller && !rex::input::PlaysGh3Layout(user)) || InSong()) return;
  constexpr uint8_t kDpad = 0x0F;  // up, down, left, right, in the buttons' low byte
  auto axis = [pad](int at) { return int(int16_t(uint16_t(pad[at] << 8 | pad[at + 1]))); };
  const int x = axis(4), y = axis(6);  // after the buttons and the triggers
  constexpr int kPushed = 18000;
  if (std::max(std::abs(x), std::abs(y)) < kPushed) return;
  if (!(pad[1] & kDpad)) pad[1] |= std::abs(y) >= std::abs(x) ? (y > 0 ? 0x01 : 0x02) : (x < 0 ? 0x04 : 0x08);
  std::memset(pad + 4, 0, 4);
}

void InitializeControllerLayout() { rex::input::SetTapGateFunction(InSong); }

void NoteGuitarPoll(double now) {
  if (g_song_time.exchange(now, std::memory_order_relaxed) != now) {
    g_song_moved.store(Clock::now().time_since_epoch().count(), std::memory_order_relaxed);
  }
}

}  // namespace lrb

REX_EXTERN(__imp__sub_82160DB8);

// TrackWatcherImpl::Poll (slot 5 of the watchers' tables: r3 the watcher, f1 the song's time).
REX_HOOK_RAW(sub_82160DB8) {
  lrb::NoteGuitarPoll(ctx.f1.f64);
  __imp__sub_82160DB8(ctx, base);
}
