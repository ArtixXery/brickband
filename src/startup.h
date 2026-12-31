// lrb - startup: default configuration and game files.

#pragma once

#include <filesystem>

namespace lrb {

// Game files folder when --game_data_root is not given: assets/ next to LRBRecomp.exe (release
// layout) if it holds the game, otherwise the repository's assets/ (LRB_DEFAULT_GAME_ROOT, set in
// CMake); if neither does, assets/ next to the executable, so the "files not found" message names
// that folder.
std::filesystem::path DefaultGameRoot();

// User data (profile, saves, achievements, shader cache) in userdata\ next to the executable, so the
// whole game lives in one folder. Left as the SDK default (Documents\lrb) when --user_data_root
// was given or that folder cannot be written (for example under Program Files).
// user_data_root / cache_root: the SDK's defaults on entry (rex::PathConfig), updated in place.
void ConfigureUserData(std::filesystem::path& user_data_root, std::filesystem::path& cache_root);

// The launcher's profile the game runs with (profile_store.h): its folder and name as the SDK's profile_root and
// profile_name, unless --profile_root was given. None while this installation has saves the launcher has not copied yet:
// the game then keeps them in user_data_root.
void ConfigureProfile(const std::filesystem::path& user_data_root);

// Writes config_path (lrb.toml) with the built-in defaults if it does not exist: the settings
// this game needs must not depend on a file that can go missing.
// A mistake in it costs only its own line, written to the log by LogConfigRepair once there is one.
void EnsureDefaultConfig(const std::filesystem::path& config_path);
void LogConfigRepair();

// The game before the other programs for the processor, and never slowed to save power (lrb_priority).
void RaisePriority();

// Checks that game_root holds the executable (GAME_XEX) the code was recompiled from. Missing file: error
// message, returns false (quit). Different version: warning, the user decides whether to go on.
bool CheckGameFiles(const std::filesystem::path& game_root);

}  // namespace lrb
