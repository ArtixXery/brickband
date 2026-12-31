// lrb - ways out of the game (docs/menus.md): "Exit game" in its pause and main menus, and B on its title screen.
#pragma once

#include <filesystem>
#include <functional>
#include <string>

namespace lrb {

// Before the game's files are mounted: writes under `cache_root` the archive with the changed menus, made from the
// player's own files, and lays it over them (game_data_overlays). The player's files are not touched. Without it
// (lrb_exit_option = false, or anything unexpected in them) the menus are the disc's.
void AddExitOption(const std::filesystem::path& game_data_root, const std::filesystem::path& cache_root);

// `exit` closes the window, from any thread: what the option and the title screen's question call.
void InitializeGameMenus(std::function<void()> exit);

// The name of the screen the game is on, empty while it goes from one to another.
std::string CurrentScreen();

// Whether the song has ended and its stage still shows behind the score, the failure or what to do next.
bool SongIsOver();

// Whether a song is on the screen: the stage, made for any width, and not a menu.
bool StageShown();

}  // namespace lrb
