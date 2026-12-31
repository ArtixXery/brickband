// lrb - the game's screen effects (docs/frame-rate.md). From RB2Recomp's src/screen_fx.cpp, the film frame rate; the
// others are in src/screen_effects.cpp.
//
// A look (RndPostProc, the selected one at [0x8279F054]) can carry an emulate_fps (+336). The main loop asks
// sub_82369830 what to draw in a frame; with a rate set, the stage is drawn once every 120 / fps half frames and held in
// between, while the note highway goes on at the full rate. Read as 0, the stage is drawn in every frame.

#include "achievements.h"
#include "fps_counter.h"
#include "pause_log.h"

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>

#include <atomic>
#include <chrono>

REXCVAR_DEFINE_BOOL(lrb_fx_low_fps, false, "LRB",
                    "The looks' film frame rate, as on the console: the stage and the band drawn some 24 times a second. "
                    "Off: in every frame, as the note highway");

REXCVAR_DEFINE_INT32(lrb_frame_rate, 60, "LRB",
                     "Frame rate: 60 as on the console, or up to 240: the emulated vertical blank runs at that rate "
                     "(video_mode_refresh_rate, set by src/options.cpp) and the game presents on every one");

REXCVAR_DEFINE_BOOL(lrb_log_fps, false, "LRB",
                    "Log every 5 seconds the frames the game ran and the ones that drew the stage, a second");

REX_EXTERN(__imp__sub_82369830);

// What the main loop draws in this frame: r3 = 3 everything, 1 the world, 2 the characters and the effects, 0 neither.
REX_HOOK_RAW(sub_82369830) {
  __imp__sub_82369830(ctx, base);
  lrb::CountFrame();
  lrb::WatchForPauses();
  lrb::AchievementsFrame();
  if (!REXCVAR_GET(lrb_log_fps)) return;
  using Clock = std::chrono::steady_clock;
  static Clock::time_point start = Clock::now();  // the game's main thread only
  static uint32_t frames = 0, stage = 0;
  ++frames;
  if (ctx.r3.u32 & 1) ++stage;
  const double seconds = std::chrono::duration<double>(Clock::now() - start).count();
  if (seconds < 5.0) return;
  REXLOG_INFO("[fps] game {:.1f}, stage {:.1f}", frames / seconds, stage / seconds);
  start = Clock::now();
  frames = stage = 0;
}

// [[midasm_hook]] at 0x823698B0, after lfs f0,336(r11): the selected look's emulate_fps.
void LRBLowFpsHook(PPCRegister& f0) {
  static std::atomic<bool> logged{false};
  if (f0.f64 > 0.0 && !logged.exchange(true)) {
    REXLOG_INFO("[screen fx] a look asks for the stage at {:.0f} frames a second: {}", f0.f64,
                REXCVAR_GET(lrb_fx_low_fps) ? "as asked" : "drawn in every frame instead");
  }
  if (!REXCVAR_GET(lrb_fx_low_fps)) {
    f0.f64 = 0.0;
    return;
  }
  const double rate = rex::cvar::Query<double>("video_mode_refresh_rate");
  if (f0.f64 > 0.0 && rate > 60.0) f0.f64 *= 60.0 / rate;  // counted in frames: 24 a second at any rate
}
