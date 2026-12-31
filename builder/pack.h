// Brick Band - the release's inner package, brickband.pack (scripts/package.py): the program and its kit in one LZMA2
// stream, about half of what a zip makes of them. It is opened once, where the program is to be, and then removed.
#pragma once

#include <atomic>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace pack {

// Whether a package waits to be opened in the program's folder.
bool Pending(const std::filesystem::path& program);
// The files in it, relative to that folder; empty when it does not read.
std::vector<std::filesystem::path> Files(const std::filesystem::path& program);
// Opens it over what is there. Nothing is replaced before all of it is read and checked; package.txt then names its
// files. On an error `error` says what failed (UTF-8), and the package stays for another try.
bool Open(const std::filesystem::path& program, const std::function<void(double)>& progress, const std::atomic<bool>& cancel,
          std::string& error);

}  // namespace pack
