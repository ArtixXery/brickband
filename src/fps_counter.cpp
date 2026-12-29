// lrb - the frame rate over the game: lrb_fps_counter ("fps", or "full" with the frame's time, the slowest frames and
// a graph), in the corner lrb_fps_corner names. Counted in the game's main loop, so it is the game's own rate with either
// renderer.

#include "fps_counter.h"

#include <rex/cvar.h>
#include <rex/ui/imgui_dialog.h>
#include <rex/ui/imgui_drawer.h>

#include <imgui.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

REXCVAR_DEFINE_STRING(lrb_fps_counter, "off", "LRB",
                      "The frame rate over the game: off, fps, or full (the frame's time, the slowest 1 % and a graph)");
REXCVAR_DEFINE_STRING(lrb_fps_corner, "top_left", "LRB", "Where the frame rate is: top_left, top_right, bottom_left, bottom_right");

namespace {

using Clock = std::chrono::steady_clock;

constexpr size_t kFrames = 512;

std::mutex mutex;
std::array<float, kFrames> times{};  // ms, a ring
size_t count = 0;
Clock::time_point last{};

class FpsCounter : public rex::ui::ImGuiDialog {
 public:
  explicit FpsCounter(rex::ui::ImGuiDrawer* drawer) : ImGuiDialog(drawer) {}
  bool WantsContinuousPaint() override { return false; }

 protected:
  void OnDraw(ImGuiIO& io) override {
    const std::string mode = REXCVAR_GET(lrb_fps_counter);
    if (mode != "fps" && mode != "full") return;
    const auto now = Clock::now();
    if (now - refreshed_ > std::chrono::milliseconds(250)) {
      refreshed_ = now;
      Measure();
    }
    if (frames_.empty()) return;
    const bool full = mode == "full";
    const float scale = std::max(1.0f, io.DisplaySize.y / 720.0f);
    ImFont* font = ImGui::GetFont();
    const float large = 22.0f * scale, fine = 13.0f * scale, pad = 7.0f * scale;
    char rate[32], detail[64];
    std::snprintf(rate, sizeof(rate), "%.0f FPS", fps_);
    std::snprintf(detail, sizeof(detail), "%.1f ms   1%%: %.0f", 1000.0 / std::max(fps_, 0.1), low_);
    const ImVec2 rate_size = font->CalcTextSizeA(large, 4096.0f, 0.0f, rate);
    const ImVec2 detail_size = font->CalcTextSizeA(fine, 4096.0f, 0.0f, detail);
    const float graph = 34.0f * scale;
    const float width = (full ? std::max({rate_size.x, detail_size.x, 150.0f * scale}) : rate_size.x) + 2 * pad;
    const float height = rate_size.y + 2 * pad + (full ? detail_size.y + graph + pad : 0.0f);
    const std::string corner = REXCVAR_GET(lrb_fps_corner);
    const float margin = 10.0f * scale;
    const float x = corner.find("right") != std::string::npos ? io.DisplaySize.x - margin - width : margin;
    const float y = corner.find("bottom") != std::string::npos ? io.DisplaySize.y - margin - height : margin;
    ImDrawList* draw = ImGui::GetForegroundDrawList();
    draw->AddRectFilled(ImVec2(x, y), ImVec2(x + width, y + height), IM_COL32(10, 10, 14, 185), 3.0f * scale);
    draw->AddRectFilled(ImVec2(x, y), ImVec2(x + 3.0f * scale, y + height), IM_COL32(255, 213, 0, 255));
    draw->AddText(font, large, ImVec2(x + pad + scale, y + pad), IM_COL32(255, 213, 0, 255), rate);
    if (!full) return;
    draw->AddText(font, fine, ImVec2(x + pad + scale, y + pad + rate_size.y), IM_COL32(225, 225, 232, 255), detail);
    // The last frames' times: a bar each, the line at the average.
    const float left = x + pad + scale, right = x + width - pad, bottom = y + height - pad;
    const size_t bars = std::min<size_t>(frames_.size(), 90);
    const float top_ms = std::max(1.0f, 2.0f * float(1000.0 / std::max(fps_, 0.1)));
    const float step = (right - left) / 90.0f;
    for (size_t i = 0; i < bars; ++i) {
      const float ms = frames_[frames_.size() - bars + i];
      const float h = std::min(1.0f, ms / top_ms) * graph;
      const float bx = right - step * float(bars - i);
      draw->AddRectFilled(ImVec2(bx, bottom - h), ImVec2(bx + std::max(1.0f, step - 1.0f), bottom),
                          ms > top_ms * 0.75f ? IM_COL32(230, 70, 60, 255) : IM_COL32(47, 174, 91, 255));
    }
  }

 private:
  void Measure() {
    {
      std::lock_guard<std::mutex> lock(mutex);
      const size_t n = std::min(count, kFrames);
      frames_.resize(n);
      for (size_t i = 0; i < n; ++i) frames_[i] = times[(count - n + i) % kFrames];
    }
    if (frames_.empty()) return;
    // The rate over the last half second at least, the slowest 1 % over all of them.
    double sum = 0;
    size_t used = 0;
    for (size_t i = frames_.size(); i-- > 0 && (sum < 500.0 || used < 10);) sum += frames_[i], ++used;
    fps_ = sum > 0 ? 1000.0 * double(used) / sum : 0;
    std::vector<float> sorted = frames_;
    const size_t slow = std::max<size_t>(1, sorted.size() / 100);
    std::partial_sort(sorted.begin(), sorted.begin() + ptrdiff_t(slow), sorted.end(), std::greater<float>());
    double worst = 0;
    for (size_t i = 0; i < slow; ++i) worst += sorted[i];
    low_ = worst > 0 ? 1000.0 * double(slow) / worst : 0;
  }

  Clock::time_point refreshed_{};
  std::vector<float> frames_;
  double fps_ = 0, low_ = 0;
};

}  // namespace

namespace lrb {

void CountFrame() {
  const auto now = Clock::now();
  std::lock_guard<std::mutex> lock(mutex);
  if (last != Clock::time_point{}) {
    times[count % kFrames] = std::chrono::duration<float, std::milli>(now - last).count();
    ++count;
  }
  last = now;
}

std::unique_ptr<rex::ui::ImGuiDialog> CreateFpsCounter(rex::ui::ImGuiDrawer* drawer) {
  return std::make_unique<FpsCounter>(drawer);
}

}  // namespace lrb
