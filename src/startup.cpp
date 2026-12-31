// lrb - startup (see startup.h).

#include "startup.h"

#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/logging.h>
#include <rex/system/flags.h>

#include <algorithm>
#include <cwctype>
#include <array>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <toml++/toml.hpp>

#include "project.h"
#include "profile_store.h"
#include "song_key.h"

REXCVAR_DEFINE_STRING(lrb_dump_image, "", "LRB", "Write the unpacked executable to this file at startup (scripts/find_gaps.py)");

namespace lrb {
namespace {

// Whether `folder` is inside the repository the build was made from (the parent of its assets\ folder): a
// development build run from out\build\. A copy anywhere else (a release package, an installation) is not, even
// on the machine that built it.
bool InsideRepository(const std::filesystem::path& folder, const std::filesystem::path& repository_assets) {
  std::error_code ec;
  auto normal = [&ec](const std::filesystem::path& p) {
    std::wstring s = std::filesystem::weakly_canonical(p, ec).generic_wstring();
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return wchar_t(std::towlower(c)); });
    if (!s.empty() && s.back() != L'/') s += L'/';
    return s;
  };
  std::wstring root = normal(repository_assets.parent_path());
  std::wstring inside = normal(folder);
  return root.size() > 1 && inside.compare(0, root.size(), root) == 0;
}

// CRC32 of the default.xex this code was recompiled from (8,761,344 bytes, title ID 575207F0, version 0.0.0.1,
// media ID 33C15E17, XDK 2.0.8276).
constexpr uint32_t kGameExecutableCrc32 = 0x690A0CF1;

// The GPU settings KameoRecomp, GRAWRecomp and POTCAWERecomp share, none shown to be needed by this game yet:
// when something draws wrong, try the SDK default of each one from the command line first. Each comment says what
// the setting does and what the other value gives back.
constexpr const char kDefaultConfig[] =
    R"(# LRBRecomp.exe runtime configuration, loaded at startup. The game recreates this file with these
# defaults if it is missing, and adds the settings an existing file lacks. Brick Band Launcher saves its choices to
# lrb_options.toml, which is loaded after this file; command line options (--name=value) win over both.
log_level = "info"
# Do not wait at the end of the frame for new D3D12 pipelines (a stutter the first time an effect
# appears): the object appears a few frames later. false = wait.
gpu_async_pipelines_no_frame_wait = true
# Translate the shaders' control flow with if blocks instead of a switch. In POTCAWERecomp the
# switch (the SDK's default) made the pixel shader body re-execute under GPU load and lit objects
# turned into flat saturated colors. true = the SDK default.
dxbc_switch = false
# Clears drawn through a surface with another MSAA mode or pitch than the scene: without these
# settings the SDK copies the render target into that alias and back around each clear. Run the
# vertex shader of unclipped draws on the CPU to know how much EDRAM they use (the Xenia default;
# the SDK default is false)...
execute_unclipped_draw_vs_on_cpu = true
# ...and skip the copy into a render target when the draw replaces every sample of it.
render_target_skip_transfers_on_overwrite = true
# Write constant full-coverage draws (clears) straight into the render targets that hold that
# memory. Off: in KameoRecomp it removed all the geometry from a cinematic (a bug not found yet).
render_target_draw_clears = false
# Keep the GPU copies of memory the CPU uploaded valid across frames. With the SDK default (true)
# every page uploaded by the CPU is re-uploaded the next frame even if it did not change. false is
# the original Xenia behavior (true is a hack for one game).
clear_memory_page_state = false
# Anisotropic filtering for textures with mipmaps, sharper at oblique angles: 5 = 16x, 4 = 8x,
# 3 = 4x (the SDK default), 2 = 2x, 0 = off, -1 = only what the game asks. Brick Band Launcher's
# "Anisotropic filtering" row sets it.
anisotropic_override = 5
# Audio frames queued for the sound device (5.3 ms each): 4 is the least the SDK allows for the shared output, 21 ms
# less between the game's sound and the speakers than the SDK's 8 (measured on 2026-11-27 in a song: 90.9 -> 70.0 ms
# from the game's frame to Windows' mix, a Focusrite Scarlett; local_docs/20, docs/audio-latency.md). 8 = the SDK's.
audio_maxqframes = 4
# Brick Band Launcher's "Low latency audio" (audio_wasapi_exclusive, off by default) takes the output device in
# exclusive mode, past Windows' audio engine: 10 ms kept in the device's buffer and 2 of the game's frames queued, about
# 21 ms from the game's frame to the driver playing it (no gap in a song). Without it these do nothing.
audio_wasapi_exclusive_buffer_ms = 10
audio_wasapi_exclusive_queue = 2
# Copy each render-to-texture result (resolve) back into the game's memory as soon as it is done.
# The game draws the characters' faces into textures on the GPU and reads them back on the CPU:
# without it they came out as a mosaic of other data (docs/character-faces.md). About 0.1 core more
# in a song, 60 FPS kept. "none" = off (the SDK default).
readback_resolve = "full"
# The renderer: NativeXRenderer, also when the game is started without Brick Band Launcher (from RecompLauncher).
# false = the emulated Xbox 360 GPU, slower and at 1280x720.
native_x_renderer = true

# NativeXRenderer's ambient occlusion (Brick Band Launcher's Graphics row, off by default) computed at half the 3D
# view's width and height and enlarged onto it by depth (its D184): the game's own 720 lines at 1440, as in GH Warriors of
# Rock (Ultra 1.36 -> 0.41 ms of the GPU a frame there). "full" = at the view's resolution.
native_x_renderer_ao_resolution = "half"
# The ambient occlusion's denoise (NativeXRenderer D187): without DLSS or FSR 3.1 its noise is not accumulated away, so
# four edge-aware passes instead of two, each blurring more (the pixel's own weight 0.5 instead of XeGTAO's 1.2): the
# grain on the characters' skin gone in a song. Above 60 FPS src/options.cpp also has
# the noise change every frame.
native_x_renderer_ao_denoise = 4
native_x_renderer_ao_denoise_blur = 0.5
# The ambient occlusion's strength: 1.5 (an exponent on its multiplier; 1 as computed).
native_x_renderer_ao_strength = 1.5
# Report a controller (and the keyboard's emulated one) as a guitar: the game gives a plain gamepad
# the vocals, which need a microphone (usb_microphone_1, Brick Band Launcher's Microphone). A real
# guitar or drum kit keeps its own kind; the launcher's Instrument row sets a controller to sing or
# drum (gamepad_device_subtypes). 8 = drum kit, 0 = the SDK default (a gamepad).
gamepad_subtype = 6
# An Xbox 360 guitar reads its whammy bar half pressed until the bar first moves: at rest until then.
guitar_whammy_rest = true
# A controller or the keyboard playing guitar: the whammy bar at rest while the right stick is centred
# (or its keys are up), and pressed as far as the stick goes from the centre (a Rock Band guitar's bar
# rests at one end of the right stick's X; the stick's own 0 would be the bar held half way).
gamepad_whammy_rest = true
# A controller playing guitar plays a song as in Guitar Hero III (the launcher's Play style; the SDK's change 112),
# on the game's own joypad guitar controller (src/controller_layout.cpp): the frets on LT (green), LB (red), RB
# (yellow), RT (blue) and A (orange), a fret pressed strums (letting one go never does), Overdrive on the D-pad or
# Back, the whammy bar on either stick. The menus and the pause menu keep the guitar's buttons (A, B, the D-pad).
# "guitar": an Xbox 360 guitar's, frets on A, B, Y, X and LB, strumming on the D-pad.
gamepad_guitar_layout = "gh3"
# The keyboard playing guitar the same (keyboard_guitar_layout, the SDK's change 125): in a song a fret key pressed
# strums and the arrows do nothing, Overdrive on Back's keys, the whammy bar on the right stick's key; the menus keep
# the keys as they are. "guitar": the arrows strum.
keyboard_guitar_layout = "gh3"
# Start pressed on a second controller: the game asks that controller to sign in, and only the first
# has a profile. The sign-in UI closes as when the player cancels it (the Guitar Hero games waited for
# that controller's profile forever with the SDK default).
signin_ui_cancel = true
# The other controllers are the profile's guests, as on the console (Name (1)): signed in, with no
# saves or settings of their own.
signin_guests = true
# The keyboard as a guitar (with mnk_mode; Brick Band Launcher's Keyboard page changes them): the
# frets on D, F, J, K and L (green, red, yellow, blue, orange: A, B, Y, X, LB), strumming on the up and
# down arrows (the D-pad), Overdrive on Space or Backspace (Back), Start on Enter or X, the whammy bar
# on the right arrow (the right stick). The sticks' other keys are off: W A S D, F and K would move them
# with the frets.
keybind_a = "D"
keybind_b = "F"
keybind_y = "J"
keybind_x = "K"
keybind_left_shoulder = "L"
keybind_dpad_up = "Up"
keybind_dpad_down = "Down"
keybind_back = "Space,Backspace"
keybind_start = "Return,X"
keybind_rstick_right = "Right"
keybind_rstick_up = ""
keybind_rstick_down = ""
keybind_rstick_left = ""
keybind_rstick_press = ""
keybind_lstick_up = ""
keybind_lstick_down = ""
keybind_lstick_left = ""
keybind_lstick_right = ""
keybind_lstick_press = ""
# The keyboard's frets strum as they are pressed with mnk_tap_target = "dpad_down" (the launcher's
# switch, for the guitar's play style), frets pressed within mnk_tap_window_ms of each other making one
# chord: one strum; only while a song runs (src/controller_layout.cpp). Empty: off, the arrows strum.
mnk_tap_sources = "a,b,y,x,lb"
mnk_tap_target = ""
# The same for a controller playing guitar (its frets A, B, Y, X and LB) with gamepad_tap_target =
# "dpad_down" (the launcher's switch on the controller's page).
gamepad_tap_sources = "a,b,y,x,lb"
gamepad_tap_target = ""
# The SDK's developer keys (F3 the debug overlay, F4 its settings window, ` the console) do nothing, so
# that the keyboard can play with them.
debug_hotkeys = false
)";

uint32_t Crc32(const std::vector<char>& data) {
  static const std::array<uint32_t, 256> table = [] {
    std::array<uint32_t, 256> t{};
    for (uint32_t i = 0; i < 256; ++i) {
      uint32_t c = i;
      for (int k = 0; k < 8; ++k) {
        c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
      }
      t[i] = c;
    }
    return t;
  }();
  uint32_t crc = 0xFFFFFFFFu;
  for (char byte : data) {
    crc = table[(crc ^ uint8_t(byte)) & 0xFF] ^ (crc >> 8);
  }
  return crc ^ 0xFFFFFFFFu;
}

#ifdef _WIN32
// MB_* flags; returns the button pressed.
int ShowMessage(const std::wstring& text, UINT flags) {
  return MessageBoxW(nullptr, text.c_str(), L"" GAME_TITLE, flags);
}

std::wstring Hex32(uint32_t value) {
  wchar_t buffer[16];
  swprintf(buffer, 16, L"%08X", value);
  return buffer;
}
#endif

}  // namespace

std::filesystem::path DefaultGameRoot() {
  std::filesystem::path next_to_exe = rex::filesystem::GetExecutableFolder() / "assets";
  if (std::filesystem::exists(next_to_exe / GAME_XEX)) {
    return next_to_exe;
  }
  // The repository's assets\, for a development build run from the repository only: a package or an installation
  // uses its own (the launcher extracts the game there), even on the machine that built it.
  std::filesystem::path repository = LRB_DEFAULT_GAME_ROOT;
  if (InsideRepository(rex::filesystem::GetExecutableFolder(), repository) &&
      std::filesystem::exists(repository / GAME_XEX)) {
    return repository;
  }
  // Neither has the game: report the folder next to the executable (the release layout), not a path
  // of the machine the build was made on.
  return next_to_exe;
}

void ConfigureUserData(std::filesystem::path& user_data_root, std::filesystem::path& cache_root) {
  if (!rex::cvar::Query<std::string>("user_data_root").empty()) {
    return;  // chosen on the command line
  }
  std::filesystem::path portable = rex::filesystem::GetExecutableFolder() / "userdata";
  std::error_code ec;
  std::filesystem::create_directories(portable, ec);
  // Writable? Logging is not set up yet: the folder in use is logged later
  // (LrbApp::SetupEnvironment).
  std::filesystem::path probe = portable / ".write_test";
  {
    std::ofstream f(probe, std::ios::binary);
    if (!f) {
      return;
    }
  }
  std::filesystem::remove(probe, ec);
  user_data_root = portable;
  if (rex::cvar::Query<std::string>("cache_root").empty()) {
    cache_root = portable / "cache";
  }
}

void ConfigureProfile(const std::filesystem::path& user_data_root) {
  if (!REXCVAR_GET(profile_root).empty()) {
    return;  // chosen on the command line
  }
  if (std::optional<launcher::profiles::GameProfile> profile = launcher::profiles::ForGame(user_data_root)) {
    std::u8string folder = profile->folder.u8string();
    REXCVAR_SET(profile_root, std::string(folder.begin(), folder.end()));
    if (REXCVAR_GET(profile_name).empty()) {
      REXCVAR_SET(profile_name, profile->name);
    }
  }
}

static bool ReadsAsToml(const std::string& text) {
  try {
    (void)toml::parse(text);
    return true;
  } catch (const toml::parse_error&) {
    return false;
  }
}

static std::string g_config_repair;  // for the log, which starts after the settings are read

// One mistake in lrb.toml (a quote missing, a setting twice) had the SDK leave out the whole file, with nothing in the
// log: a controller was then no longer a guitar and the game asked for a microphone (a player's Steam Deck). The lines
// that do not read are turned into comments, and the file as it was kept beside it.
static void RepairConfig(const std::filesystem::path& config_path, std::string& text) {
  if (ReadsAsToml(text)) return;
  std::error_code error;
  std::filesystem::path before = config_path;
  before += ".bad";
  std::filesystem::copy_file(config_path, before, std::filesystem::copy_options::overwrite_existing, error);
  std::string repaired, left_out;
  std::istringstream lines(text);
  for (std::string line; std::getline(lines, line);) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (ReadsAsToml(repaired + line + '\n')) {
      repaired += line + '\n';
    } else {
      repaired += "# Not understood: " + line + '\n';
      left_out += (left_out.empty() ? "" : " | ") + line;
    }
  }
  if (!ReadsAsToml(repaired)) {  // not even its comments (another encoding): the defaults
    repaired.clear();
    left_out = "all of it";
  }
  text = repaired;
  std::ofstream(config_path, std::ios::binary) << text;
  g_config_repair = left_out;
}

// Creates lrb.toml with the defaults, or appends to an existing one the settings (with their
// comments) it does not mention, so that a setting added in a newer build takes effect without
// deleting the user's file. A setting the file has, with any value, is left alone.
void EnsureDefaultConfig(const std::filesystem::path& config_path) {
  // Logging is not initialized yet (the config sets it up): nothing to log here.
  std::string existing;
  if (std::filesystem::exists(config_path)) {
    std::ifstream in(config_path, std::ios::binary);
    existing.assign((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  } else {
    std::ofstream f(config_path, std::ios::binary);
    f << kDefaultConfig;
    return;
  }
  RepairConfig(config_path, existing);
  auto has_key = [&existing](const std::string& key) {
    size_t pos = 0;
    while ((pos = existing.find(key, pos)) != std::string::npos) {
      size_t line_start = existing.rfind('\n', pos);
      line_start = line_start == std::string::npos ? 0 : line_start + 1;
      size_t after = pos + key.size();
      bool only_spaces_before = existing.find_first_not_of(" \t", line_start) == pos;
      size_t next = existing.find_first_not_of(" \t", after);
      if (only_spaces_before && next != std::string::npos && existing[next] == '=') {
        return true;
      }
      pos = after;
    }
    return false;
  };
  std::string missing;
  std::string comments;
  std::istringstream defaults(kDefaultConfig);
  std::string line;
  while (std::getline(defaults, line)) {
    if (line.empty()) {
      comments.clear();
      continue;
    }
    if (line[0] == '#') {
      comments += line + '\n';
      continue;
    }
    size_t eq = line.find('=');
    if (eq == std::string::npos) {
      comments.clear();
      continue;
    }
    std::string key = line.substr(0, eq);
    key.erase(key.find_last_not_of(" \t") + 1);
    if (!has_key(key)) {
      missing += comments + line + '\n';
    }
    comments.clear();
  }
  if (missing.empty()) {
    return;
  }
  std::ofstream f(config_path, std::ios::binary | std::ios::app);
  if (!existing.empty() && existing.back() != '\n') {
    f << '\n';
  }
  f << missing;
}

REXCVAR_DEFINE_BOOL(lrb_priority, true, "LRB",
                    "The game gets the processor before the other programs, and Windows does not slow it to save power");

void RaisePriority() {
#ifdef _WIN32
  if (!REXCVAR_GET(lrb_priority)) return;
  const bool raised = SetPriorityClass(GetCurrentProcess(), ABOVE_NORMAL_PRIORITY_CLASS);
  PROCESS_POWER_THROTTLING_STATE state{};
  state.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
  state.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED;  // controlled, and off
  const bool full_speed = SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &state, sizeof(state));
  REXLOG_INFO("[startup] priority above the other programs: {}; power saving off: {}", raised, full_speed);
#endif
}

void LogConfigRepair() {
  if (g_config_repair.empty()) return;
  REXLOG_WARN("[startup] " GAME_CONFIG " had lines that do not read, now comments (the file as it was: " GAME_CONFIG
              ".bad): {}", g_config_repair);
}

bool CheckGameFiles(const std::filesystem::path& game_root) {
  std::filesystem::path exe = game_root / GAME_XEX;
  std::ifstream f(exe, std::ios::binary);
  if (!f) {
    REXLOG_ERROR("[startup] Game files not found: {} does not exist", exe.string());
#ifdef _WIN32
    ShowMessage(L"Game files not found.\n\n"
                L"Copy the files of your " GAME_ORIGINAL " (Xbox 360) disc into:\n" +
                    game_root.wstring() + L"\n\nso that this file exists:\n" + exe.wstring(),
                MB_OK | MB_ICONERROR);
#endif
    return false;
  }
  std::vector<char> data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  uint32_t crc = Crc32(data);
  OpenSongKeys(data.data(), data.size());
  if (crc == kGameExecutableCrc32) {
    REXLOG_INFO("[startup] {}: CRC32 {:08X} (expected version)", exe.string(), crc);
    return true;
  }
  REXLOG_WARN("[startup] {}: CRC32 {:08X}, expected {:08X}: a different version of the game",
              exe.string(), crc, kGameExecutableCrc32);
#ifdef _WIN32
  int answer = ShowMessage(L"" GAME_XEX " is not the version this build was recompiled from "
                           L"(CRC32 " + Hex32(crc) + L", expected " + Hex32(kGameExecutableCrc32) +
                               L").\nThe game will most likely crash.\n\nStart anyway?",
                           MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
  return answer == IDYES;
#else
  return true;
#endif
}

}  // namespace lrb
