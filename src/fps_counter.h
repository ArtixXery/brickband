// lrb - the frame rate over the game (src/fps_counter.cpp).
#pragma once

#include <memory>

namespace rex::ui {
class ImGuiDialog;
class ImGuiDrawer;
}  // namespace rex::ui

namespace lrb {

// One frame of the game's main loop began (its main thread).
void CountFrame();
// The counter, for the whole session (rex::ReXApp::OnCreateDialogs).
std::unique_ptr<rex::ui::ImGuiDialog> CreateFpsCounter(rex::ui::ImGuiDrawer* drawer);

}  // namespace lrb
