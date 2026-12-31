// lrb - the app: the SDK's virtual hooks (rex::ReXApp).

#pragma once

#include <rex/rex_app.h>

#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/kernel/xam/module.h>
#include <rex/logging.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xthread.h>
#include <rex/ui/imgui_dialog.h>
#include <rex/ui/overlay/achievement_notification.h>

#include <native_x_renderer/native_x_renderer.h>

#include <fstream>
#include <memory>
#include <string>

#include "achievements.h"
#include "controller_layout.h"
#include "crash_report.h"
#include "fps_counter.h"
#include "game_library.h"
#include "game_menus.h"
#include "native_x_renderer_lrb.h"
#include "options.h"
#include "pad_relay_driver.h"
#include "project.h"
#include "startup.h"
#include "widescreen.h"

REXCVAR_DECLARE(std::string, lrb_dump_image);

class LrbApp : public rex::ReXApp {
 public:
  using rex::ReXApp::ReXApp;

  static std::unique_ptr<rex::ui::WindowedApp> Create(
      rex::ui::WindowedAppContext& ctx) {
    return std::unique_ptr<LrbApp>(new LrbApp(ctx, "lrb",
        lrb::OpenGameLibrary()));
  }

  // Other hooks the SDK offers (rex/rex_app.h): OnPostInitLogging, OnLoadXexImage, OnPostLoadXexImage.
  // Use the "xenos" GPU emulation (rexgpu-xenos.dll) unless another one was given.
  void OnPreSetup(rex::RuntimeConfig& config) override {
    if (config.gpu_plugin.empty()) {
      config.gpu_plugin = "xenos";
    }
    // On the Steam Deck the game finds no controller: the launcher's (src/pad_relay.h).
    config.input_factory = [create = config.input_factory](bool tool_mode) {
      auto input = create(tool_mode);
      if (!tool_mode) lrb::AddPadRelay(input.get());
      return input;
    };
  }

  // Game files: without --game_data_root, assets/ next to LRBRecomp.exe or the repository's assets/. User data
  // (saves, profile, shader cache): userdata/ next to the executable (src/startup.cpp).
  void OnConfigurePaths(rex::PathConfig& paths) override {
    if (paths.game_data_root.empty()) {
      paths.game_data_root = lrb::DefaultGameRoot();
    }
    lrb::ConfigureUserData(paths.user_data_root, paths.cache_root);
    lrb::ConfigureProfile(paths.user_data_root);
  }

  // lrb.toml with the built-in defaults if it is missing, then (after the SDK loads it) the game files check
  // and Brick Band Launcher's options (separate executable, launcher/): lrb_options.toml, before the window and the GPU
  // are created. The game shows no window of its own. No game files check when the launcher asks for the
  // achievements' list (--achievements_cache_only: no window, a question would wait unseen).
  bool SetupEnvironment() override {
    auto exe_dir = rex::filesystem::GetExecutableFolder();
    lrb::EnsureDefaultConfig(exe_dir / GAME_CONFIG);
    if (!rex::ReXApp::SetupEnvironment()) return false;
    lrb::InstallCrashReport(exe_dir / "logs");
    lrb::LogConfigRepair();
    REXLOG_INFO("[startup] User data: {}", user_data_root().string());
    REXLOG_INFO("[startup] {}", native_x_renderer::Describe());
    if (!rex::cvar::Query<bool>("achievements_cache_only") && !native_x_renderer::ToolModeRequested() &&
        !lrb::CheckGameFiles(game_data_root())) {
      return false;
    }
    lrb::LoadLauncherOptions(exe_dir / GAME_OPTIONS, lrb::GpuPluginPath());
    if (!rex::cvar::Query<bool>("achievements_cache_only") && !native_x_renderer::ToolModeRequested()) {
      lrb::AddExitOption(game_data_root(), cache_root());
    }
    return true;
  }

  // For scripts/find_gaps.py: the executable decrypted and unpacked, as the SDK maps it (--lrb_dump_image=<file>).
  void OnPostLoadXexImage() override {
    const std::string path = REXCVAR_GET(lrb_dump_image);
    if (path.empty() || !runtime()) return;
    const rex::PPCImageInfo& image = lrb::OpenGameLibrary();
    std::ofstream f(path, std::ios::binary);
    f.write(reinterpret_cast<const char*>(runtime()->virtual_membase() + image.image_base), image.image_size);
    REXLOG_INFO("[startup] Image {:08X}, {} bytes, written to {}", image.image_base, image.image_size, path);
  }

  // NativeXRenderer's tool modes (the shaders compiled before playing), run instead of the game.
  bool OnToolMode() override {
    if (!native_x_renderer::ToolModeRequested()) return false;
    native_x_renderer::RunToolMode(lrb::NativeXRendererProfile(), game_data_root(), cache_root());
    return true;
  }

  // Window title (the SDK sets "<app name> <SDK build stamp>").
  void OnPostSetup() override {
    lrb::RaisePriority();
    if (window()) {
      window()->SetTitle(GAME_TITLE);
    }
    // A controller or the keyboard on Guitar Hero III's layout has its song buttons only while a song runs.
    lrb::InitializeControllerLayout();
    // Its hooks are pass-throughs until this.
    native_x_renderer::Initialize(lrb::NativeXRendererProfile(), runtime() ? runtime()->graphics_system() : nullptr, window(),
                                  runtime() ? runtime()->cache_root() : std::filesystem::path());
    // "Exit game" in the pause and main menus, and B on the title screen (src/game_menus.cpp).
    lrb::InitializeGameMenus([this] {
      app_context().CallInUIThreadDeferred([this] {
        if (window()) window()->RequestClose();
      });
    });
    if (window()) lrb::SetOutputSize(window()->GetActualPhysicalWidth(), window()->GetActualPhysicalHeight());
  }

  void OnWindowPixelSizeChanged(uint32_t width, uint32_t height) override { lrb::SetOutputSize(width, height); }

  // Over the game: the frame rate (src/fps_counter.cpp), and the menus' bars on a wide screen (src/widescreen.cpp).
  void OnCreateDialogs(rex::ui::ImGuiDrawer* drawer) override {
    menu_bars_ = lrb::CreateMenuBars(drawer);
    fps_counter_ = lrb::CreateFpsCounter(drawer);
  }
  void OnShutdown() override {
    fps_counter_.reset();
    menu_bars_.reset();
  }

  // RecompLauncher's achievements (src/achievements.cpp).
  void OnPreLaunchModule() override {
    if (runtime()) lrb::ReportAchievements(runtime()->kernel_state());
  }
  std::unique_ptr<rex::ui::AchievementNotificationDialog> CreateAchievementNotificationDialog() override {
    return lrb::QuietWithLauncher(imgui_drawer(), rex::ReXApp::CreateAchievementNotificationDialog());
  }

  // On exit, log whether the game asked to launch another executable.
  void OnGuestThreadExit(rex::system::XThread* thread) override {
    (void)thread;
    auto* rt = runtime();
    if (!rt || !rt->kernel_state()) return;
    auto xam = rt->kernel_state()->GetKernelModule<rex::kernel::xam::XamModule>("xam.xex");
    if (!xam) return;
    auto& ld = xam->loader_data();
    REXLOG_INFO("[lrb] Title exited. launch_path='{}' flags=0x{:X} launch_data={} bytes",
                ld.launch_path, ld.launch_flags, ld.launch_data.size());
  }

 private:
  std::unique_ptr<rex::ui::ImGuiDialog> fps_counter_;
  std::unique_ptr<rex::ui::ImGuiDialog> menu_bars_;
};
