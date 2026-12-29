// brickband-build.exe: the game's library from a console, for this project's own build and for tests.
//   brickband-build <folder of LRBRecomp.exe> <default.xex> [--force] [--jobs N]
// Prints "progress <percent> <what>" lines.

#include "builder.h"

#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>

int wmain(int argc, wchar_t** argv) {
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
        const char* names[] = {"Translating the game", "Compiling the game", "Joining it"};
        std::printf("progress %.2f %s\n", fraction, names[int(stage)]);
        std::fflush(stdout);
      },
      cancel, error);
  if (!ok) std::printf("error: %s\n", error.c_str());
  return ok ? 0 : 1;
}
