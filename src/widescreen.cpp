// lrb - displays that are not 16:9 (widescreen.h, docs/ultrawide.md). From RB2Recomp's src/widescreen.cpp.
//
// The game renders a 1280x720 frame. NativeXRenderer renders it at the screen's own aspect ratio
// (native_x_renderer_fill_screen), and the game's cameras are widened by the same factor: they see more at the sides and
// keep their proportions, and the culling follows, built from the same numbers. sub_82325DF8 updates a camera's
// projection: f31 = its view's height over its width; at 0x82325E74 it builds the frustum and the projection from it.
// LRBCameraAspectHook divides f31 there, for the perspective cameras that draw to the screen.
//
// The bars (lrb_menu_bars): the menus' art was made for 16:9 and ends before the sides. Outside a song a dialog of the
// SDK's ImGui layer covers what is beside the image's 16:9 middle.

#include "widescreen.h"

#include "game_menus.h"

#include <imgui.h>
#include <native_x_renderer/native_x_renderer.h>
#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xmemory.h>
#include <rex/ui/imgui_dialog.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>

REXCVAR_DEFINE_BOOL(lrb_ultrawide, false, "LRB",
                    "Ultrawide on the Xenos path: the game's 3D cameras see as much more at the sides as the window "
                    "is wider than 16:9 (the presenter stretches the 1280x720 image: needs present_letterbox = false, "
                    "which src/options.cpp sets). With NativeXRenderer, native_x_renderer_fill_screen does this instead");
REXCVAR_DEFINE_BOOL(lrb_menu_bars, true, "LRB",
                    "With ultrawide: black bars at the sides outside a song (the menus, the loading screens and the "
                    "videos were made for 16:9); from the song's intro the stage fills the screen");

namespace {

constexpr double kGuestAspect = 16.0 / 9.0;

// The factor the cameras are widened by (1 = unchanged).
std::atomic<double> g_aspect_factor{1.0};

uint8_t* GuestBase() {
  auto* kernel = rex::system::kernel_state();
  return kernel && kernel->memory() ? kernel->memory()->virtual_membase() : nullptr;
}

uint32_t LoadWord(const uint8_t* base, uint32_t address) {
  uint32_t value;
  std::memcpy(&value, base + address, 4);
  return __builtin_bswap32(value);
}

float LoadFloat(const uint8_t* base, uint32_t address) {
  uint32_t bits = LoadWord(base, address);
  float value;
  std::memcpy(&value, &bits, 4);
  return value;
}

void StoreFloat(uint8_t* base, uint32_t address, float value) {
  uint32_t bits;
  std::memcpy(&bits, &value, 4);
  bits = __builtin_bswap32(bits);
  std::memcpy(base + address, &bits, 4);
}

// RndCam fields (sub_82325DF8).
constexpr uint32_t kCamYFov = 700;
constexpr uint32_t kCamTargetTexture = 736;


// Black over the sides of the image, beside its 16:9 middle (as wide as the image over the factor), while no song is
// shown. The background draw list: under any dialog (the achievements' toasts, the keyboard).
class MenuBarsDialog : public rex::ui::ImGuiDialog {
 public:
  explicit MenuBarsDialog(rex::ui::ImGuiDrawer* drawer) : ImGuiDialog(drawer) {}
  bool WantsContinuousPaint() override { return false; }

 protected:
  void OnDraw(ImGuiIO& io) override {
    const double factor = g_aspect_factor.load(std::memory_order_relaxed);
    if (factor <= 1.0 || !REXCVAR_GET(lrb_menu_bars) || lrb::StageShown()) return;
    // The image as the presentation places it: as wide as the factor says, as large as fits the window (NativeXRenderer
    // may draw another aspect ratio than the window's, native_x_renderer_aspect, with bars of its own).
    const float width = io.DisplaySize.x, height = io.DisplaySize.y;
    const double image_height = std::min(double(height), double(width) / (kGuestAspect * factor));
    const float bar = std::floor(float((double(width) - image_height * kGuestAspect) * 0.5));
    if (bar <= 0.0f) return;
    ImDrawList* draw = ImGui::GetBackgroundDrawList();
    draw->AddRectFilled(ImVec2(0.0f, 0.0f), ImVec2(bar, height), IM_COL32(0, 0, 0, 255));
    draw->AddRectFilled(ImVec2(width - bar, 0.0f), ImVec2(width, height), IM_COL32(0, 0, 0, 255));
  }
};

}  // namespace

namespace lrb {

void SetOutputSize(uint32_t width, uint32_t height) {
  double factor = 1.0;
  if (native_x_renderer::Renders()) {
    // NativeXRenderer renders at the output's aspect ratio when it fills it (the profile says these hooks widen the
    // cameras): the hooks follow its factor, whatever lrb_ultrawide says. Below 1 the screen is taller than 16:9.
    factor = native_x_renderer::AspectFactor();
  } else if (REXCVAR_GET(lrb_ultrawide) && width > 0 && height > 0) {
    double aspect = double(width) / double(height);
    if (aspect > kGuestAspect) factor = aspect / kGuestAspect;
  }
  if (g_aspect_factor.exchange(factor) != factor) {
    REXLOG_INFO("[ultrawide] output {}x{}: aspect factor {:.4f}", width, height, factor);
  }
}

double AspectFactor() { return g_aspect_factor.load(std::memory_order_relaxed); }

std::unique_ptr<rex::ui::ImGuiDialog> CreateMenuBars(rex::ui::ImGuiDrawer* drawer) {
  return drawer ? std::make_unique<MenuBarsDialog>(drawer) : nullptr;
}

}  // namespace lrb

// 0x82325E74 (sub_82325DF8, a camera's projection update): r31 the camera, f31 its view's height over width, which the
// frustum and the projection are built from next.
void LRBCameraAspectHook(PPCRegister& r31, PPCRegister& f31) {
  const double factor = g_aspect_factor.load(std::memory_order_relaxed);
  if (factor == 1.0) return;
  const uint8_t* base = GuestBase();
  if (!base) return;
  const uint32_t camera = r31.u32;
  if (LoadWord(base, camera + kCamTargetTexture) != 0) return;  // renders to a texture: its own aspect ratio
  if (LoadFloat(base, camera + kCamYFov) == 0.0f) return;        // a parallel projection (2D)
  f31.f64 /= factor;
}

REX_EXTERN(__imp__sub_82325DF8);

// A camera's projection update (r3 the camera). On a screen taller than 16:9 its vertical field of view opens as much as
// the screen is taller, for as long as the update takes: with f31 divided above, the view is as wide as the game's and
// sees more above and below, and the frustum the game culls with too.
REX_HOOK_RAW(sub_82325DF8) {
  const double factor = g_aspect_factor.load(std::memory_order_relaxed);
  const uint32_t camera = ctx.r3.u32;
  const float fov = LoadFloat(base, camera + kCamYFov);
  if (factor >= 1.0 || LoadWord(base, camera + kCamTargetTexture) != 0 || !(fov > 0.0f)) {
    __imp__sub_82325DF8(ctx, base);
    return;
  }
  StoreFloat(base, camera + kCamYFov, float(2.0 * std::atan(std::tan(double(fov) * 0.5) / factor)));
  __imp__sub_82325DF8(ctx, base);
  StoreFloat(base, camera + kCamYFov, fov);
}
