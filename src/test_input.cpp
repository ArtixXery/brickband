// lrb - scripted buttons for tests (--lrb_test_input): the first player's controller presses them by the clock, with no
// keyboard and no window in front (scripts/game_shots.ps1).
//
// "13:start 4:a 4:down": wait 13 s from the game's first look at the controller, press Start for 0.12 s, wait 4 s...
// Buttons: start back a b x y lb up down left right.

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
  double at;
  uint16_t button;
  std::string name;
};

uint16_t ButtonNamed(std::string_view name) {
  constexpr std::pair<std::string_view, uint16_t> kButtons[] = {
      {"up", 0x1},    {"down", 0x2},  {"left", 0x4}, {"right", 0x8}, {"start", 0x10}, {"back", 0x20},
      {"lb", 0x100},  {"a", 0x1000},  {"b", 0x2000}, {"x", 0x4000},  {"y", 0x8000}};
  for (const auto& [n, b] : kButtons) {
    if (n == name) return b;
  }
  return 0;
}

const std::vector<Press>& Script() {
  static const std::vector<Press> script = [] {
    std::vector<Press> out;
    std::istringstream in(REXCVAR_GET(lrb_test_input));
    double at = 0;
    for (std::string step; in >> step;) {
      const size_t colon = step.find(':');
      if (colon == std::string::npos) continue;
      at += std::atof(step.substr(0, colon).c_str());
      out.push_back({at, ButtonNamed(std::string_view(step).substr(colon + 1)), step.substr(colon + 1)});
    }
    return out;
  }();
  return script;
}

}  // namespace

// XInputGetState(r3 = the user, r4 = the state: the packet's number, then the buttons).
REX_HOOK_RAW(sub_826D83E0) {
  const uint32_t user = ctx.r3.u32;
  const uint32_t state = ctx.r4.u32;
  __imp__sub_826D83E0(ctx, base);
  if (user != 0 || ctx.r3.u32 != 0 || Script().empty()) return;
  using Clock = std::chrono::steady_clock;
  static const Clock::time_point start = Clock::now();
  const double now = std::chrono::duration<double>(Clock::now() - start).count();
  static size_t logged = 0;
  for (size_t i = 0; i < Script().size(); ++i) {
    const Press& press = Script()[i];
    if (now < press.at || now >= press.at + kHeld) continue;
    if (logged <= i) {
      logged = i + 1;
      REXLOG_INFO("[test input] {:.1f} s: {}", now, press.name);
    }
    base[state + 4] |= uint8_t(press.button >> 8);
    base[state + 5] |= uint8_t(press.button);
    base[state + 3] ^= 0x55;  // another packet
  }
}
