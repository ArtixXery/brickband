// lrb - the game's achievements reported to RecompLauncher, with its library (thirdparty/recomp-achievements).
//
// RecompLauncher can also watch the file the SDK writes, userdata/achievements/<TITLEID>.toml, but here the unlocks are
// the profile's (--profile_root) and that file is never written: its page waited for a first unlock for good. The
// library talks to it over the pipe named in RL_SESSION, which the game inherits through Brick Band Launcher. Started
// without RecompLauncher it does nothing.

#include "achievements.h"

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/system/kernel_state.h>
#include <rex/ui/overlay/achievement_notification.h>

#include <rl_achievements.h>

#include <atomic>
#include <string>
#include <utility>

#include "res/version.h"

REXCVAR_DEFINE_INT32(lrb_test_achievement, 0, "LRB",
                     "For tests: the achievement with this number is unlocked 600 frames after the start");

namespace lrb {
namespace {

std::atomic<bool> g_started{false};

class QuietNotice : public rex::ui::AchievementNotificationDialog {
 public:
  QuietNotice(rex::ui::ImGuiDrawer* drawer, std::unique_ptr<rex::ui::AchievementNotificationDialog> own)
      : AchievementNotificationDialog(drawer), own_(std::move(own)) {}
  void Push(const rex::system::AchievementEvent& event) override {
    if (!g_started.load() || !rl_ach_quiet_toasts()) own_->Push(event);
  }

 protected:
  void OnDraw(ImGuiIO&) override {}  // `own_` draws itself

 private:
  std::unique_ptr<rex::ui::AchievementNotificationDialog> own_;
};

}  // namespace

void ReportAchievements(rex::system::KernelState* kernel) {
  if (!kernel || g_started.load()) return;
  auto& achievements = kernel->achievements();
  const auto list = achievements.ListAchievements();
  rl_ach_set_info("brickband", RECOMP_VERSION_STR);
  for (const auto& a : list) rl_ach_native_define(a.id, a.label.c_str(), a.description.c_str(), a.gamerscore);
  const bool connected = rl_ach_init("x360", nullptr, nullptr) != 0;
  // Those from before: the launcher records them once, as earned before (Casual).
  size_t earlier = 0;
  for (const auto& a : list) {
    if (achievements.IsUnlocked(a.id)) rl_ach_native_earlier(a.id), ++earlier;
  }
  achievements.RegisterUnlockCallback([](const rex::system::AchievementEvent& event) {
    rl_ach_native(event.achievement.id);
    REXLOG_INFO("[achievements] {} unlocked; RecompLauncher {}", event.achievement.id,
                rl_ach_connected() ? "told" : "not connected");
  });
  g_started = true;
  REXLOG_INFO("[achievements] {} in the game, {} unlocked before; RecompLauncher {}", list.size(), earlier,
              connected ? "connected" : "not connected");
}

void AchievementsFrame() {
  if (!g_started.load()) return;
  rl_ach_frame();
  static int32_t frames = 0;
  if (const int32_t id = REXCVAR_GET(lrb_test_achievement); id > 0 && ++frames == 600) {
    rex::system::kernel_state()->UnlockAchievement(uint32_t(id));
  }
}

std::unique_ptr<rex::ui::AchievementNotificationDialog> QuietWithLauncher(
    rex::ui::ImGuiDrawer* drawer, std::unique_ptr<rex::ui::AchievementNotificationDialog> own) {
  if (!own) return own;
  return std::make_unique<QuietNotice>(drawer, std::move(own));
}

}  // namespace lrb
