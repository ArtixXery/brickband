// lrb - scripted buttons for tests (--lrb_test_input): the first player's controller presses them by the clock, with no
// keyboard and no window in front (scripts/game_shots.ps1).
//
// "13:start 4:a 4:down": wait 13 s from the game's first look at the controller, press Start for 0.12 s, wait 4 s...
// "@main_screen": wait until the game is on that screen (each one it goes to is in the log).
// Buttons: start back a b x y lb rb lt rt up down left right; several at once with "+" (lt+rt).

#include "controller_layout.h"
#include "game_menus.h"

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

REXCVAR_DEFINE_STRING(lrb_test_input, "", "LRB", "Buttons pressed by the clock, for tests: \"13:start 4:a 4:down\"");

REX_EXTERN(__imp__sub_826D83E0);

namespace {

constexpr double kHeld = 0.12;

struct Press {
  double at;  // seconds after the step before
  uint32_t button;  // the pad's bits, and the triggers above them
  std::string name;
  bool screen = false;  // a screen to wait for, `name`
};

constexpr uint32_t kLeftTrigger = 0x10000, kRightTrigger = 0x20000;

uint32_t ButtonNamed(std::string_view name) {
  if (const size_t plus = name.find('+'); plus != std::string_view::npos) {
    return ButtonNamed(name.substr(0, plus)) | ButtonNamed(name.substr(plus + 1));
  }
  constexpr std::pair<std::string_view, uint32_t> kButtons[] = {
      {"up", 0x1},    {"down", 0x2},  {"left", 0x4}, {"right", 0x8}, {"start", 0x10}, {"back", 0x20},
      {"lb", 0x100},  {"rb", 0x200}, {"lt", kLeftTrigger}, {"rt", kRightTrigger}, {"a", 0x1000},  {"b", 0x2000}, {"x", 0x4000},  {"y", 0x8000}};
  for (const auto& [n, b] : kButtons) {
    if (n == name) return b;
  }
  return 0;
}

const std::vector<Press>& Script() {
  static const std::vector<Press> script = [] {
    std::vector<Press> out;
    std::istringstream in(REXCVAR_GET(lrb_test_input));
    for (std::string step; in >> step;) {
      if (step[0] == '@') {
        out.push_back({0, 0, step.substr(1), true});
        continue;
      }
      const size_t colon = step.find(':');
      if (colon == std::string::npos) continue;
      out.push_back({std::atof(step.substr(0, colon).c_str()), ButtonNamed(std::string_view(step).substr(colon + 1)), step.substr(colon + 1)});
    }
    return out;
  }();
  return script;
}

}  // namespace

namespace {

void PressScripted(PPCContext& ctx, uint8_t* base, uint32_t user, uint32_t state) {
  if (user != 0 || ctx.r3.u32 != 0 || Script().empty()) return;
  using Clock = std::chrono::steady_clock;
  static const Clock::time_point start = Clock::now();
  static size_t next = 0;      // the step waited for
  static double since = 0;     // when the one before began
  static const Press* held = nullptr;
  static std::string shown;
  const double now = std::chrono::duration<double>(Clock::now() - start).count();
  const std::string screen = lrb::CurrentScreen();
  if (!screen.empty() && screen != shown) {
    shown = screen;
    REXLOG_INFO("[test input] {:.1f} s: on {}", now, screen);
  }
  if (next < Script().size()) {
    const Press& step = Script()[next];
    if (step.screen ? screen == step.name : now >= since + step.at) {
      since = now;
      ++next;
      held = nullptr;
      if (!step.screen) {
        held = &step;
        REXLOG_INFO("[test input] {:.1f} s: {}", now, step.name);
      }
    }
  }
  if (held && now < since + kHeld) {
    const Press& press = *held;
    if (press.name == "crash") *reinterpret_cast<volatile int*>(16) = 1;  // the crash report's own test
    base[state + 4] |= uint8_t(press.button >> 8);
    base[state + 5] |= uint8_t(press.button);
    if (press.button & kLeftTrigger) base[state + 6] = 0xFF;
    if (press.button & kRightTrigger) base[state + 7] = 0xFF;
    base[state + 3] ^= 0x55;  // another packet
  }
}

}  // namespace

// XInputGetState(r3 = the user, r4 = the state: the packet's number, then the buttons).
REX_HOOK_RAW(sub_826D83E0) {
  const uint32_t user = ctx.r3.u32;
  const uint32_t state = ctx.r4.u32;
  __imp__sub_826D83E0(ctx, base);
  PressScripted(ctx, base, user, state);
  if (ctx.r3.u32 == 0) lrb::SongTriggers(user, base + state + 6);
}
