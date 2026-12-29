// lrb - the game's post-processing effects, each of which can be turned off (docs/screen-effects.md). From RB2Recomp's
// src/screen_fx.cpp, with this game's functions.
//
// Milo's RndPostProc holds a look's settings; the venues switch between looks during a song. Every frame NgPostProc hands
// the selected one to the shaders (sub_8270B568, its PostProcessor::DoPost: slot 2 of the table at 0x82098718). The hook
// gives that call neutral values for the effects turned off and puts the look's own back when it returns. The depth of
// field is a PostProcessor of its own (NgDOFProc, sub_82443F88, its table at 0x8203837C): with its byte at +4 clear it
// skips its passes.

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>

REXCVAR_DECLARE(bool, lrb_fx_low_fps);

REXCVAR_DEFINE_BOOL(lrb_fx_bloom, true, "LRB",
                    "Screen effects: the bloom, the glow around lights and bright surfaces; false = off");
REXCVAR_DEFINE_BOOL(lrb_fx_depth_of_field, true, "LRB",
                    "Screen effects: the depth of field, the background blurred in some camera shots; false = off");
REXCVAR_DEFINE_BOOL(lrb_fx_color, true, "LRB",
                    "Screen effects: the venues' color looks (black and white, sepia, negative, photocopy, posterize, "
                    "tints and contrast), the grey image while the band is failing and Overdrive's look; false = off");
REXCVAR_DEFINE_BOOL(lrb_fx_grain, true, "LRB", "Screen effects: the film grain over the image; false = off");
REXCVAR_DEFINE_BOOL(lrb_fx_trails, true, "LRB",
                    "Screen effects: the trails, ghost images left behind what moves (the venues' video looks); "
                    "false = off");
REXCVAR_DEFINE_INT32(lrb_fx_depth_of_field_strength, 100, "LRB",
                     "Screen effects: the depth of field's strength in percent (100, 75, 50 or 25 in the launcher): "
                     "how much the camera shots blur what is out of focus; 100 = as on the console");

namespace {

uint32_t LoadWord(const uint8_t* base, uint32_t address) {
  uint32_t value;
  std::memcpy(&value, base + address, 4);
  return __builtin_bswap32(value);
}

void StoreWord(uint8_t* base, uint32_t address, uint32_t value) {
  value = __builtin_bswap32(value);
  std::memcpy(base + address, &value, 4);
}

uint32_t FloatBits(float value) {
  uint32_t bits;
  std::memcpy(&bits, &value, 4);
  return bits;
}

// The fields a call is given, and the look's own values to put back.
class Overrides {
 public:
  Overrides(uint8_t* base, uint32_t object) : base_(base), object_(object) {}
  ~Overrides() {
    while (count_ > 0) {
      --count_;
      StoreWord(base_, object_ + saved_[count_].offset, saved_[count_].value);
    }
  }
  void Set(uint32_t offset, uint32_t value) {
    if (count_ == saved_.size()) return;
    saved_[count_++] = {offset, LoadWord(base_, object_ + offset)};
    StoreWord(base_, object_ + offset, value);
  }
  void SetFloat(uint32_t offset, float value) { Set(offset, FloatBits(value)); }

 private:
  struct Saved {
    uint32_t offset, value;
  };
  uint8_t* base_;
  uint32_t object_;
  std::array<Saved, 32> saved_{};
  size_t count_ = 0;
};

// RndPostProc fields (above).
constexpr uint32_t kBloomIntensity = 68;
constexpr uint32_t kLuminanceMapObject = 80;
constexpr uint32_t kHue = 84, kSaturation = 88, kLightness = 92, kContrast = 96, kBrightness = 100;
constexpr uint32_t kInLo = 104, kInHi = 120, kOutLo = 136, kOutHi = 152;
constexpr uint32_t kPosterizeLevels = 232;
constexpr uint32_t kNoiseIntensity = 292;
constexpr uint32_t kHallOfTimeRate = 352;
// NgPostProc's PostProcessor part (sub_8270B568's this).
constexpr uint32_t kPostProcessorOffset = 40;
// NgDOFProc's PostProcessor (sub_82443F88's this): the depth of field on.
constexpr uint32_t kDofEnabled = 4;

void LogSettings() {
  static std::atomic<bool> logged{false};
  if (logged.exchange(true)) return;
  std::string off;
  auto add = [&](bool on, const char* name) {
    if (!on) off += off.empty() ? name : std::string(", ") + name;
  };
  add(REXCVAR_GET(lrb_fx_bloom), "bloom");
  add(REXCVAR_GET(lrb_fx_depth_of_field), "depth of field");
  add(REXCVAR_GET(lrb_fx_color), "color looks");
  add(REXCVAR_GET(lrb_fx_grain), "grain");
  add(REXCVAR_GET(lrb_fx_trails), "trails");
  add(REXCVAR_GET(lrb_fx_low_fps), "low frame rate");
  REXLOG_INFO("[screen fx] {}", off.empty() ? std::string("every effect on") : "off: " + off);
}

}  // namespace

REX_EXTERN(__imp__sub_8270B568);
REX_EXTERN(__imp__sub_82443F88);

// NgPostProc's DoPost: the selected look handed to the shader manager.
REX_HOOK_RAW(sub_8270B568) {
  LogSettings();
  const uint32_t look = ctx.r3.u32 - kPostProcessorOffset;
  Overrides overrides(base, look);
  if (!REXCVAR_GET(lrb_fx_bloom)) overrides.SetFloat(kBloomIntensity, 0.0f);
  if (!REXCVAR_GET(lrb_fx_grain)) overrides.SetFloat(kNoiseIntensity, 0.0f);
  if (!REXCVAR_GET(lrb_fx_trails)) overrides.SetFloat(kHallOfTimeRate, 0.0f);
  if (!REXCVAR_GET(lrb_fx_color)) {
    // The identity the game tests for: no hue, saturation, lightness, contrast or brightness change, the levels
    // from black to white in and out; no posterize, no luminance map.
    for (uint32_t offset : {kHue, kSaturation, kLightness, kContrast, kBrightness}) overrides.SetFloat(offset, 0.0f);
    for (uint32_t i = 0; i < 3; ++i) {
      overrides.SetFloat(kInLo + 4 * i, 0.0f);
      overrides.SetFloat(kInHi + 4 * i, 1.0f);
      overrides.SetFloat(kOutLo + 4 * i, 0.0f);
      overrides.SetFloat(kOutHi + 4 * i, 1.0f);
    }
    overrides.SetFloat(kPosterizeLevels, 0.0f);
    overrides.Set(kLuminanceMapObject, 0);
  }
  __imp__sub_8270B568(ctx, base);
}

// NgDOFProc's DoPost: the depth of field's passes.
REX_HOOK_RAW(sub_82443F88) {
  const uint32_t dof = ctx.r3.u32;
  if (REXCVAR_GET(lrb_fx_depth_of_field) || base[dof + kDofEnabled] == 0) {
    __imp__sub_82443F88(ctx, base);
    return;
  }
  const uint8_t enabled = base[dof + kDofEnabled];
  base[dof + kDofEnabled] = 0;
  __imp__sub_82443F88(ctx, base);
  base[dof + kDofEnabled] = enabled;
}

REX_EXTERN(__imp__sub_82443E30);

// NgDOFProc::Set (r3 the object, r4 the camera, f1 focal distance, f2 blur depth, f3 max_blur, f4 min_blur): the
// strength scales the blur.
REX_HOOK_RAW(sub_82443E30) {
  const int32_t strength = std::clamp(REXCVAR_GET(lrb_fx_depth_of_field_strength), 0, 100);
  if (strength != 100) {
    const double scale = strength / 100.0;
    ctx.f3.f64 *= scale;
    ctx.f4.f64 *= scale;
  }
  __imp__sub_82443E30(ctx, base);
}
