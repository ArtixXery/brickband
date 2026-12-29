// The launcher's first run: what a disc image is for this game, and extracting its files next to the
// launcher (assets\) on a thread of its own. The screens are page_install.cpp.

#pragma once

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "iso.h"

namespace launcher {

// The game's files are installed: assets\default.xex next to the launcher, the repository's assets\ of a
// development build (the path the game itself falls back to), or a --game_data_root on the command line.
bool GameInstalled(const std::filesystem::path& exe_dir);
// The folder of the game's files: assets\ next to the launcher, or the repository's of a development build; empty if
// neither has them.
std::filesystem::path GameFilesFolder(const std::filesystem::path& exe_dir);
// The game files the game reads (launcher next, the base of the mod packs' patches): a --game_data_root on the
// launcher's command line, which Play passes on to the game (relative to the launcher's folder, the game's working
// folder), else GameFilesFolder.
std::filesystem::path GameDataRoot(const std::filesystem::path& exe_dir);

// The game's library, built from this copy for this version of the program (builder/); false after an update.
bool LibraryReady(const std::filesystem::path& exe_dir);

struct IsoCheck {
  enum class Result {
    kValid,
    kUnreadable,    // cannot be opened, or a damaged image
    kNotXbox,       // no Xbox game partition
    kNoExecutable,  // no default.xex at its root
    kOtherGame,     // another title ID
    kIncomplete,    // a folder with the executable but not the rest of the game
    kOtherVersion,  // this game, another executable (another region or version)
  };
  Result result = Result::kUnreadable;
  std::filesystem::path path;
  uint64_t file_size = 0;
  std::filesystem::path folder;  // the game's files already out of their disc; empty: `path` is an ISO
  iso::Image image;              // a folder's files too (their offsets unused)
  uint32_t title_id = 0;
  uint32_t crc = 0;
};

// An ISO, a default.xex or the folder it is in. Reads the image and its executable (a few MB). Slow on a slow disk: run it off the UI thread.
IsoCheck CheckIso(const std::filesystem::path& path);

// Where the first run proposes to install: the user's programs folder; `exe_dir` under RecompLauncher, which has a
// folder of its own for each game.
std::filesystem::path DefaultInstallFolder(const std::filesystem::path& exe_dir);
bool FixedInstallFolder();
// A folder the player chose: itself when it is empty, new or has this program; else a folder of ours inside it.
std::filesystem::path InstallFolderIn(const std::filesystem::path& chosen, const std::filesystem::path& exe_dir);
bool SameFolder(const std::filesystem::path& a, const std::filesystem::path& b);

// Free bytes on the volume of `path` (it may not exist yet), or 0 if unknown.
uint64_t FreeSpace(const std::filesystem::path& path);

// The installation, on a thread of its own: this program copied to another folder if asked, the game's files, and its
// code compiled for this machine (builder/).
class Extraction {
 public:
  enum class State { kIdle, kRunning, kDone, kFailed, kCancelled };
  enum class Stage { kProgram, kFiles, kBuild };
  struct Job {
    IsoCheck game;                      // valid; with an empty `path`, only the library is built
    std::filesystem::path exe_dir;      // this program
    std::filesystem::path destination;  // where it goes: `exe_dir`, or another folder
    bool shortcuts = false;             // on the desktop and in the Start menu
  };
  struct Progress {
    State state = State::kIdle;
    Stage stage = Stage::kFiles;
    // Of the stage: bytes, or millionths of the build.
    uint64_t done = 0;
    uint64_t total = 0;
    std::string current;  // the file being written, relative, UTF-8
    std::string error;    // with kFailed: the system's message
    std::string error_path;
  };

  ~Extraction();
  // The disc executable is the last file copied, each one written as name.part and renamed when complete. A cancelled
  // installation removes what it wrote, and so does one that fails before the build; after a failed build the files
  // stay, for another try.
  void Start(const Job& job);
  // Stops the extraction and waits for its thread.
  void Cancel();
  Progress Get() const;

 private:
  void Run(Job job);
  bool CopyProgram(const Job& job);
  bool CopyGame(const Job& job);
  bool BuildLibrary(const Job& job);
  // Copies `size` bytes of an open file, from where it is, to `target`.
  bool CopyBytes(void* source, const std::filesystem::path& source_path, uint64_t size, const std::filesystem::path& target);
  void SetStage(Stage stage, uint64_t total);
  bool Fail(const std::string& path, unsigned long code);
  bool FailText(const std::string& path, const std::string& message);
  void Undo();

  std::vector<std::filesystem::path> written_;      // by this run, for Undo
  std::vector<std::filesystem::path> directories_;  // made by this run

  std::thread worker_;
  mutable std::mutex mutex_;
  Progress progress_;
  std::atomic<bool> cancel_{false};
};

}  // namespace launcher
