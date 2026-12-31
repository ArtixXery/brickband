// brickband-build.exe: the game's library from a console, for this project's own build and for tests.
//   brickband-build <folder of LRBRecomp.exe> <default.xex> [--force] [--jobs N]
//   brickband-build --prepare [--game=<ISO, default.xex or its folder>]
// The second is the first run without its screens, in this program's folder: the game's files, then the library
// (recomplauncher.json). Without a game, the files already there. Both print "progress <0 to 1> <what>" lines.

#include "builder.h"

#include "install.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
#include <thread>

namespace {

int Prepare(const std::filesystem::path& game) {
  using launcher::Extraction;
  using Result = launcher::IsoCheck::Result;
  wchar_t path[4096] = {};
  GetModuleFileNameW(nullptr, path, 4096);
  const std::filesystem::path folder = std::filesystem::path(path).parent_path();
  const bool installed = !launcher::GameFilesFolder(folder).empty();
  if (installed && launcher::LibraryReady(folder)) {
    std::puts("progress 1 Already built");
    return 0;
  }
  Extraction::Job job{.exe_dir = folder, .destination = folder};
  if (!installed) {
    job.game = launcher::CheckIso(game);
    const char* reason = nullptr;
    switch (job.game.result) {
      case Result::kValid: break;
      case Result::kNotXbox: reason = "That file is not an Xbox 360 disc image."; break;
      case Result::kNoExecutable: reason = "There is no default.xex in it."; break;
      case Result::kIncomplete: reason = "That folder lacks the game's gen files: choose the whole game's folder."; break;
      case Result::kOtherGame: reason = "That is another game."; break;
      case Result::kOtherVersion: reason = "That is another version of the game: the disc's own default.xex is needed (CRC 690A0CF1)."; break;
      default: reason = "That file cannot be read."; break;
    }
    if (reason) {
      std::printf("wrong-input game %s\n", reason);
      return 1;
    }
  }
  Extraction installation;
  installation.Start(job);
  for (int last = -1;;) {
    const Extraction::Progress p = installation.Get();
    if (p.state == Extraction::State::kDone) break;
    if (p.state != Extraction::State::kRunning) {
      std::printf("%s\n%s\n", p.error_path.c_str(), p.error.c_str());
      return 1;
    }
    const double part = p.total ? double(p.done) / double(p.total) : 0.0;
    const bool build = p.stage == Extraction::Stage::kBuild;
    const double all = build ? 0.4 + 0.6 * part : 0.4 * part;
    if (int(all * 200) != last) {
      last = int(all * 200);
      std::printf("progress %.3f %s\n", all, build ? "Compiling the game for this computer" : "Copying the game's files");
      std::fflush(stdout);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
  }
  std::puts("progress 1 Ready");
  return 0;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
  SetConsoleOutputCP(CP_UTF8);
  if (argc >= 2 && std::wstring(argv[1]) == L"--prepare") {
    const std::wstring game = argc >= 3 ? argv[2] : L"";
    return Prepare(game.starts_with(L"--game=") ? game.substr(7) : L"");
  }
  if (argc < 3) {
    std::puts("brickband-build <folder of LRBRecomp.exe> <default.xex> [--force] [--jobs N]");
    return 2;
  }
  builder::Options options{.program = std::filesystem::absolute(argv[1]), .xex = std::filesystem::absolute(argv[2])};
  bool force = false;
  for (int i = 3; i < argc; ++i) {
    const std::wstring a = argv[i];
    if (a == L"--force") force = true;
    if (a == L"--jobs" && i + 1 < argc) options.jobs = _wtoi(argv[++i]);
  }
  if (!force && builder::IsBuilt(options.program, options.xex)) {
    std::puts("progress 1 Already built");
    return 0;
  }
  const std::atomic<bool> cancel{false};
  std::string error;
  int last = -1;
  const bool ok = builder::Build(
      options,
      [&](builder::Stage stage, double fraction) {
        const int percent = int(fraction * 100);
        if (percent == last) return;
        last = percent;
        const char* names[] = {"Unpacking Brick Band", "Translating the game", "Compiling the game", "Joining it"};
        std::printf("progress %.2f %s\n", fraction, names[int(stage)]);
        std::fflush(stdout);
      },
      cancel, error);
  if (!ok) std::printf("error: %s\n", error.c_str());
  return ok ? 0 : 1;
}
