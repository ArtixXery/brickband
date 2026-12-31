// The launcher's first run (install.h).

#include "install.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#include <objbase.h>
#include <shlobj.h>

#include <algorithm>
#include <cstdlib>
#include <cwctype>
#include <fstream>
#include <memory>
#include <string_view>
#include <vector>

#include "builder/builder.h"
#include "builder/pack.h"
#include "game.h"

namespace launcher {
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

std::string Utf8(const std::wstring& text) {
  if (text.empty()) return {};
  int length = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), int(text.size()), nullptr, 0, nullptr, nullptr);
  std::string out(size_t(length), '\0');
  WideCharToMultiByte(CP_UTF8, 0, text.c_str(), int(text.size()), out.data(), length, nullptr, nullptr);
  return out;
}

std::string SystemMessage(unsigned long code) {
  wchar_t* buffer = nullptr;
  DWORD length = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                                nullptr, DWORD(code), 0, reinterpret_cast<wchar_t*>(&buffer), 0, nullptr);
  std::wstring text = length ? std::wstring(buffer, length) : L"Error " + std::to_wstring(code);
  LocalFree(buffer);
  while (!text.empty() && (text.back() == L'\n' || text.back() == L'\r' || text.back() == L'.')) text.pop_back();
  return Utf8(text);
}

std::filesystem::path FromUtf8(const std::string& path) {
  return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(path.data()), path.size()));
}

struct Handle {
  HANDLE h = INVALID_HANDLE_VALUE;
  ~Handle() {
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
  }
};

}  // namespace

std::filesystem::path GameFilesFolder(const std::filesystem::path& exe_dir) {
  std::error_code ec;
  if (std::filesystem::exists(exe_dir / "assets" / game::kDiscExecutable, ec)) return exe_dir / "assets";
#ifdef LAUNCHER_DEFAULT_GAME_ROOT
  // A development build run from the repository: the game falls back to the repository's assets\ (src/startup.cpp,
  // DefaultGameRoot). A package or an installation asks for the ISO, even on the machine that built it.
  std::filesystem::path repository(LAUNCHER_DEFAULT_GAME_ROOT);
  if (InsideRepository(exe_dir, repository) && std::filesystem::exists(repository / game::kDiscExecutable, ec)) {
    return repository;
  }
#endif
  return {};
}

std::filesystem::path GameDataRoot(const std::filesystem::path& exe_dir) {
  // The SDK's forms: --game_data_root=<folder> and --game_data_root <folder>.
  int count = 0;
  LPWSTR* arguments = CommandLineToArgvW(GetCommandLineW(), &count);
  std::filesystem::path root;
  for (int i = 1; arguments && i < count; ++i) {
    std::wstring_view argument(arguments[i]);
    constexpr std::wstring_view kName = L"--game_data_root";
    if (argument.rfind(kName, 0) != 0) continue;
    if (argument.size() > kName.size() && argument[kName.size()] == L'=') {
      root = std::wstring(argument.substr(kName.size() + 1));
    } else if (argument.size() == kName.size() && i + 1 < count) {
      root = arguments[i + 1];
    }
  }
  LocalFree(arguments);
  if (root.empty()) return GameFilesFolder(exe_dir);
  return root.is_absolute() ? root : exe_dir / root;
}

bool GameInstalled(const std::filesystem::path& exe_dir) {
  return !GameFilesFolder(exe_dir).empty() ||
         std::wstring(GetCommandLineW()).find(L"--game_data_root") != std::wstring::npos;
}

bool LibraryReady(const std::filesystem::path& exe_dir) {
  return builder::IsBuilt(exe_dir, GameDataRoot(exe_dir) / game::kDiscExecutable);
}

namespace {

// The game's files in a folder, as an image's. False: something it needs is missing.
bool ReadFolder(const std::filesystem::path& folder, iso::Image& image) {
  std::error_code ec;
  for (const char* required : game::kDiscRequired) {
    if (!std::filesystem::is_regular_file(folder / required, ec)) return false;
  }
  auto add = [&](const std::filesystem::path& path) {
    std::error_code e;
    const uint64_t size = std::filesystem::file_size(path, e);
    const std::u8string relative = path.lexically_relative(folder).generic_u8string();
    image.files.push_back({std::string(relative.begin(), relative.end()), 0, size});
    image.total_bytes += size;
  };
  for (const char* entry : game::kDiscEntries) {
    const std::filesystem::path path = folder / entry;
    if (std::filesystem::is_regular_file(path, ec)) add(path);
    if (!std::filesystem::is_directory(path, ec)) continue;
    for (const auto& file : std::filesystem::recursive_directory_iterator(path, ec)) {
      if (file.is_regular_file(ec)) add(file.path());
    }
  }
  return true;
}

}  // namespace

IsoCheck CheckIso(const std::filesystem::path& path) {
  IsoCheck check;
  check.path = path;
  std::error_code ec;
  std::vector<uint8_t> data;
  const bool directory = std::filesystem::is_directory(path, ec);
  if (directory || _wcsicmp(path.extension().c_str(), L".xex") == 0) {
    check.folder = directory ? path : path.parent_path();
    const std::filesystem::path executable = directory ? path / game::kDiscExecutable : path;
    std::ifstream in(executable, std::ios::binary);
    if (!in) {
      check.result = directory ? IsoCheck::Result::kNoExecutable : IsoCheck::Result::kUnreadable;
      return check;
    }
    data.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    if (!ReadFolder(check.folder, check.image)) check.result = IsoCheck::Result::kIncomplete;
    check.file_size = check.image.total_bytes;
  } else {
    check.file_size = std::filesystem::file_size(path, ec);
    switch (iso::Read(path, check.image)) {
      case iso::Status::kOk:
        break;
      case iso::Status::kNotXdvdfs:
        check.result = IsoCheck::Result::kNotXbox;
        return check;
      default:
        check.result = IsoCheck::Result::kUnreadable;
        return check;
    }
    auto xex = std::find_if(check.image.files.begin(), check.image.files.end(), [](const iso::File& f) {
      return _stricmp(f.path.c_str(), game::kDiscExecutable) == 0;
    });
    if (xex == check.image.files.end()) {
      check.result = IsoCheck::Result::kNoExecutable;
      return check;
    }
    if (!iso::ReadFile(path, *xex, data)) {
      check.result = IsoCheck::Result::kUnreadable;
      return check;
    }
  }
  check.title_id = iso::XexTitleId(data);
  check.crc = iso::Crc32(data.data(), data.size());
  if (check.title_id != game::kTitleId) {
    check.result = IsoCheck::Result::kOtherGame;
  } else if (check.crc != game::kExecutableCrc32) {
    check.result = IsoCheck::Result::kOtherVersion;
  } else if (check.result != IsoCheck::Result::kIncomplete) {
    check.result = IsoCheck::Result::kValid;
  }
  return check;
}

bool FixedInstallFolder() { return _wgetenv(L"RECOMPLAUNCHER") != nullptr; }

std::filesystem::path DefaultInstallFolder(const std::filesystem::path& exe_dir) {
  if (FixedInstallFolder()) return exe_dir;
  PWSTR local = nullptr;
  std::filesystem::path folder = exe_dir;
  if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local))) {
    folder = std::filesystem::path(local) / L"Programs" / GAME_TITLE;
  }
  CoTaskMemFree(local);
  return folder;
}

bool SameFolder(const std::filesystem::path& a, const std::filesystem::path& b) {
  std::error_code ec;
  return _wcsicmp((std::filesystem::weakly_canonical(a, ec) / L"").c_str(),
                  (std::filesystem::weakly_canonical(b, ec) / L"").c_str()) == 0;
}

std::filesystem::path InstallFolderIn(const std::filesystem::path& chosen, const std::filesystem::path& exe_dir) {
  std::error_code ec;
  if (SameFolder(chosen, exe_dir) || !std::filesystem::exists(chosen, ec) ||
      std::filesystem::exists(chosen / game::kRecompExecutable, ec)) {
    return chosen;
  }
  const bool empty = std::filesystem::is_empty(chosen, ec) && !ec && chosen.has_relative_path();
  return empty ? chosen : chosen / GAME_TITLE;
}

uint64_t FreeSpace(const std::filesystem::path& path) {
  std::error_code ec;
  std::filesystem::path existing = path;
  while (!std::filesystem::exists(existing, ec) && existing.has_relative_path()) existing = existing.parent_path();
  ULARGE_INTEGER available;
  return GetDiskFreeSpaceExW(existing.c_str(), &available, nullptr, nullptr) ? available.QuadPart : 0;
}

namespace {

// This program's own files, relative: package.txt's (scripts/package.py), or what a development build has.
std::vector<std::filesystem::path> ProgramFiles(const std::filesystem::path& exe_dir) {
  std::vector<std::filesystem::path> files;
  std::error_code ec;
  if (std::ifstream list(exe_dir / L"package.txt"); list) {
    for (std::string line; std::getline(list, line);) {
      while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
      if (!line.empty()) files.push_back(FromUtf8(line));
    }
    return files;
  }
  for (const auto& entry : std::filesystem::directory_iterator(exe_dir, ec)) {
    const std::wstring extension = entry.path().extension().wstring();
    if ((extension == L".exe" || extension == L".dll") && entry.path().filename() != L"lrb_game.dll") {
      files.push_back(entry.path().filename());
    }
  }
  for (const auto& entry : std::filesystem::recursive_directory_iterator(exe_dir / L"kit", ec)) {
    if (entry.is_regular_file(ec)) files.push_back(entry.path().lexically_relative(exe_dir));
  }
  return files;
}

void MakeShortcuts(const std::filesystem::path& folder) {
  const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  IShellLinkW* link = nullptr;
  if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&link)))) {
    link->SetPath((folder / game::kLauncherExecutable).c_str());
    link->SetWorkingDirectory(folder.c_str());
    IPersistFile* file = nullptr;
    if (SUCCEEDED(link->QueryInterface(IID_PPV_ARGS(&file)))) {
      for (const KNOWNFOLDERID& place : {FOLDERID_Desktop, FOLDERID_Programs}) {
        PWSTR path = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(place, 0, nullptr, &path))) {
          file->Save((std::filesystem::path(path) / GAME_TITLE ".lnk").c_str(), TRUE);
        }
        CoTaskMemFree(path);
      }
      file->Release();
    }
    link->Release();
  }
  if (SUCCEEDED(com)) CoUninitialize();
}

}  // namespace

Extraction::~Extraction() { Cancel(); }

void Extraction::Start(const Job& job) {
  Cancel();
  cancel_ = false;
  written_.clear();
  directories_.clear();
  {
    std::lock_guard lock(mutex_);
    progress_ = {};
    progress_.state = State::kRunning;
  }
  worker_ = std::thread(&Extraction::Run, this, job);
}

void Extraction::Cancel() {
  cancel_ = true;
  if (worker_.joinable()) worker_.join();
}

Extraction::Progress Extraction::Get() const {
  std::lock_guard lock(mutex_);
  return progress_;
}

bool Extraction::FailText(const std::string& path, const std::string& message) {
  std::lock_guard lock(mutex_);
  progress_.state = State::kFailed;
  progress_.error_path = path;
  progress_.error = message;
  return false;
}

bool Extraction::Fail(const std::string& path, unsigned long code) { return FailText(path, SystemMessage(code)); }

void Extraction::SetStage(Stage stage, uint64_t total) {
  std::lock_guard lock(mutex_);
  progress_.stage = stage;
  progress_.done = 0;
  progress_.total = total;
  progress_.current.clear();
}

void Extraction::Undo() {
  std::error_code ec;
  for (const auto& file : written_) std::filesystem::remove(file, ec);
  // Deepest first; remove() leaves a folder that is not empty.
  std::sort(directories_.begin(), directories_.end(),
            [](const auto& a, const auto& b) { return a.native().size() > b.native().size(); });
  for (const auto& directory : directories_) std::filesystem::remove(directory, ec);
}

void Extraction::Run(Job job) {
  bool ok = CopyProgram(job) && CopyGame(job);
  const bool copied = ok;
  ok = ok && BuildLibrary(job);
  if (!ok) {
    if (!copied || cancel_) Undo();
    if (cancel_) {
      std::lock_guard lock(mutex_);
      progress_.state = State::kCancelled;
    }
    return;
  }
  if (job.shortcuts) MakeShortcuts(job.destination);
  std::lock_guard lock(mutex_);
  progress_.current.clear();
  progress_.state = State::kDone;
}

bool Extraction::CopyBytes(void* source, const std::filesystem::path& source_path, uint64_t size,
                           const std::filesystem::path& target) {
  std::error_code ec;
  for (std::filesystem::path parent = target.parent_path(); !std::filesystem::exists(parent, ec) && parent.has_relative_path();
       parent = parent.parent_path()) {
    directories_.push_back(parent);
  }
  std::filesystem::create_directories(target.parent_path(), ec);
  std::filesystem::path partial = target;
  partial += L".part";
  constexpr DWORD kChunk = 8 * 1024 * 1024;
  static thread_local std::unique_ptr<uint8_t[]> buffer(new uint8_t[kChunk]);
  bool ok = true;
  {
    Handle out;
    out.h = CreateFileW(partial.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (out.h == INVALID_HANDLE_VALUE) return Fail(Utf8(target.wstring()), GetLastError());
    while (ok && size) {
      if (cancel_) {
        ok = false;
        break;
      }
      const DWORD chunk = DWORD(std::min<uint64_t>(size, kChunk));
      DWORD read = 0, wrote = 0;
      SetLastError(ERROR_SUCCESS);
      if (!::ReadFile(source, buffer.get(), chunk, &read, nullptr) || read != chunk) {
        ok = Fail(Utf8(source_path.wstring()), GetLastError() == ERROR_SUCCESS ? ERROR_HANDLE_EOF : GetLastError());
      } else if (!WriteFile(out.h, buffer.get(), chunk, &wrote, nullptr) || wrote != chunk) {
        ok = Fail(Utf8(target.wstring()), GetLastError());
      }
      size -= chunk;
      std::lock_guard lock(mutex_);
      progress_.done += chunk;
    }
  }
  const bool existed = std::filesystem::exists(target, ec);
  if (ok && !MoveFileExW(partial.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING)) {
    ok = Fail(Utf8(target.wstring()), GetLastError());
  }
  if (!ok) {
    std::filesystem::remove(partial, ec);
    return false;
  }
  if (!existed) written_.push_back(target);
  return true;
}

bool Extraction::CopyProgram(const Job& job) {
  if (SameFolder(job.exe_dir, job.destination)) return true;
  const std::vector<std::filesystem::path> files = ProgramFiles(job.exe_dir);
  std::error_code ec;
  uint64_t total = 0;
  for (const auto& file : files) total += std::filesystem::file_size(job.exe_dir / file, ec);
  SetStage(Stage::kProgram, total);
  for (const auto& file : files) {
    {
      std::lock_guard lock(mutex_);
      progress_.current = Utf8(file.generic_wstring());
    }
    Handle source;
    source.h = CreateFileW((job.exe_dir / file).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (source.h == INVALID_HANDLE_VALUE) return Fail(Utf8(file.wstring()), GetLastError());
    if (!CopyBytes(source.h, job.exe_dir / file, std::filesystem::file_size(job.exe_dir / file, ec), job.destination / file)) {
      return false;
    }
  }
  return true;
}

bool Extraction::CopyGame(const Job& job) {
  const std::filesystem::path destination = job.destination / L"assets";
  if (job.game.path.empty() || (!job.game.folder.empty() && SameFolder(job.game.folder, destination))) return true;
  iso::Image image = job.game.image;
  // The disc executable last: assets\default.xex appears only when everything else is there.
  std::stable_sort(image.files.begin(), image.files.end(), [](const iso::File& a, const iso::File& b) {
    bool a_last = _stricmp(a.path.c_str(), game::kDiscExecutable) == 0;
    bool b_last = _stricmp(b.path.c_str(), game::kDiscExecutable) == 0;
    return a_last != b_last ? b_last : a.offset < b.offset;  // otherwise in disc order, for sequential reads
  });
  SetStage(Stage::kFiles, image.total_bytes);
  std::error_code ec;
  // All of it there from a try whose build failed: only that is left to do.
  if (std::all_of(image.files.begin(), image.files.end(), [&](const iso::File& file) {
        std::error_code e;
        return std::filesystem::file_size(destination / FromUtf8(file.path), e) == file.size && !e;
      })) {
    return true;
  }
  Handle disc;
  if (job.game.folder.empty()) {
    disc.h = CreateFileW(job.game.path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                         FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (disc.h == INVALID_HANDLE_VALUE) return Fail(Utf8(job.game.path.wstring()), GetLastError());
  }
  for (const iso::File& file : image.files) {
    {
      std::lock_guard lock(mutex_);
      progress_.current = file.path;
    }
    Handle own;
    std::filesystem::path source_path = job.game.path;
    if (job.game.folder.empty()) {
      LARGE_INTEGER position;
      position.QuadPart = LONGLONG(file.offset);
      if (!SetFilePointerEx(disc.h, position, nullptr, FILE_BEGIN)) return Fail(Utf8(source_path.wstring()), GetLastError());
    } else {
      source_path = job.game.folder / FromUtf8(file.path);
      own.h = CreateFileW(source_path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                          FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
      if (own.h == INVALID_HANDLE_VALUE) return Fail(Utf8(source_path.wstring()), GetLastError());
    }
    if (!CopyBytes(job.game.folder.empty() ? disc.h : own.h, source_path, file.size, destination / FromUtf8(file.path))) {
      return false;
    }
  }
  return true;
}

bool Extraction::BuildLibrary(const Job& job) {
  constexpr uint64_t kUnits = 1'000'000;
  SetStage(Stage::kBuild, kUnits);
  std::filesystem::path files = GameFilesFolder(job.destination);
  if (job.game.path.empty()) files = GameDataRoot(job.destination);
  const std::filesystem::path xex = files / game::kDiscExecutable;
  if (builder::IsBuilt(job.destination, xex)) return true;
  // What the release's inner package will leave in a new folder, for Undo.
  std::vector<std::filesystem::path> unpacked;
  if (!SameFolder(job.exe_dir, job.destination)) unpacked = pack::Files(job.destination);
  std::string error;
  const bool ok = builder::Build({.program = job.destination, .xex = xex},
                                 [this](builder::Stage, double fraction) {
                                   std::lock_guard lock(mutex_);
                                   progress_.done = uint64_t(fraction * double(kUnits));
                                 },
                                 cancel_, error);
  if (ok) {
    written_.push_back(job.destination / L"lrb_game.dll");
    written_.push_back(job.destination / L"lrb_game.txt");
    return true;
  }
  if (cancel_) {  // nobody needs its log then
    for (const auto& file : unpacked) {
      written_.push_back(job.destination / file);
      for (auto folder = file.parent_path(); !folder.empty(); folder = folder.parent_path()) {
        directories_.push_back(job.destination / folder);
      }
    }
    written_.push_back(job.destination / L"logs" / L"build.log");
    if (!SameFolder(job.exe_dir, job.destination)) {
      directories_.push_back(job.destination / L"logs");
      directories_.push_back(job.destination);  // only if nothing is left in it
    }
  }
  return FailText(Utf8((job.destination / L"logs" / L"build.log").wstring()), error);
}

}  // namespace launcher
