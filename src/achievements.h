// lrb - the game's achievements reported to RecompLauncher (src/achievements.cpp).
#pragma once

#include <memory>

namespace rex::system {
class KernelState;
}
namespace rex::ui {
class AchievementNotificationDialog;
class ImGuiDrawer;
}  // namespace rex::ui

namespace lrb {

// Before the game starts: its list, the unlocks the profile already had, and each new one from then on.
void ReportAchievements(rex::system::KernelState* kernel);
// Once a frame: the launcher's messages, and what waited for it.
void AchievementsFrame();
// The game's own notice of an unlock, kept quiet while RecompLauncher shows its own.
std::unique_ptr<rex::ui::AchievementNotificationDialog> QuietWithLauncher(
    rex::ui::ImGuiDrawer* drawer, std::unique_ptr<rex::ui::AchievementNotificationDialog> own);

}  // namespace lrb
