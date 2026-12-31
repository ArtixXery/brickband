// Brick Band - builds the game's library, lrb_game.dll, from the player's default.xex with the tools in kit/
// (gamekit/README.md). Used by the launcher's first run, by brickband-build.exe and by this project's own build.
#pragma once

#include <atomic>
#include <filesystem>
#include <functional>
#include <string>

namespace builder {

struct Options {
  std::filesystem::path program;  // the folder of LRBRecomp.exe, with kit/: the library goes there
  std::filesystem::path xex;      // the game's executable
  int jobs = 0;                   // compilers at once; 0: as many as the processor and the memory allow
};

enum class Stage { kUnpack, kTranslate, kCompile, kLink };
using Progress = std::function<void(Stage stage, double fraction)>;  // of the whole build, 0 to 1

// Whether the library beside the program is there, of this version and from this executable.
bool IsBuilt(const std::filesystem::path& program, const std::filesystem::path& xex);
// Builds it. On an error `error` says what failed (UTF-8) and logs/build.log has the tools' own words.
bool Build(const Options& options, const Progress& progress, const std::atomic<bool>& cancel, std::string& error);

}  // namespace builder
