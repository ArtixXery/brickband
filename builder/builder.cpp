// Brick Band - see builder.h.

#include "builder.h"

#include "pack.h"

#include "kit_id.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <mutex>
#include <sstream>
#include <thread>
#include <vector>

namespace builder {
namespace {

namespace fs = std::filesystem;

constexpr const wchar_t* kLibrary = L"lrb_game.dll";
constexpr const wchar_t* kStamp = L"lrb_game.txt";

// The compiler's flags: no header nor library of the system's, only the kit's.
constexpr const wchar_t* kFlags =
    L" --target=x86_64-pc-windows-msvc -fms-compatibility-version=19.44 -nostdlibinc -std=gnu++23 -O3 -DNDEBUG"
    L" -march=x86-64-v2 -msse4.1 -fno-exceptions -fno-rtti -fno-threadsafe-statics -mno-stack-arg-probe -w";

std::string Utf8(const fs::path& path) {
  const std::u8string text = path.generic_u8string();
  return std::string(text.begin(), text.end());
}

std::wstring Quote(const fs::path& path) { return L"\"" + path.wstring() + L"\""; }

uint32_t Crc32(const fs::path& path) {
  static const auto table = [] {
    std::vector<uint32_t> t(256);
    for (uint32_t i = 0; i < 256; ++i) {
      uint32_t c = i;
      for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
      t[i] = c;
    }
    return t;
  }();
  std::ifstream in(path, std::ios::binary);
  if (!in) return 0;
  std::vector<char> data(1 << 20);
  uint32_t crc = 0xFFFFFFFFu;
  while (in.read(data.data(), std::streamsize(data.size())) || in.gcount() > 0) {
    for (std::streamsize i = 0; i < in.gcount(); ++i) crc = table[(crc ^ uint8_t(data[size_t(i)])) & 0xFF] ^ (crc >> 8);
  }
  return crc ^ 0xFFFFFFFFu;
}

std::string StampFor(const fs::path& xex) {
  std::ostringstream out;
  out << "kit " BRICKBAND_KIT "\nexecutable " << std::hex << Crc32(xex) << "\n";
  return out.str();
}

std::string ReadText(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// Every tool belongs to a job that ends with it: none is left behind if the launcher is closed.
class Job {
 public:
  Job() : handle_(CreateJobObjectW(nullptr, nullptr)) {
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};
    info.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(handle_, JobObjectExtendedLimitInformation, &info, sizeof(info));
  }
  ~Job() { CloseHandle(handle_); }
  Job(const Job&) = delete;
  Job& operator=(const Job&) = delete;

  // Runs a command in `folder`, its output in `output`; its exit code, or -1 when it could not run or was cancelled.
  int Run(std::wstring command, const fs::path& folder, const fs::path& output, const std::atomic<bool>& cancel) const {
    SECURITY_ATTRIBUTES inherit{sizeof(inherit), nullptr, TRUE};
    HANDLE file = CreateFileW(output.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    HANDLE none = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit, OPEN_EXISTING, 0, nullptr);
    // Only these two handles go to the tool: another thread's would keep its files open.
    STARTUPINFOEXW startup{};
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdInput = none;
    startup.StartupInfo.hStdOutput = startup.StartupInfo.hStdError = file;
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    std::vector<char> storage(size);
    startup.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
    HANDLE handles[] = {file, none};
    InitializeProcThreadAttributeList(startup.lpAttributeList, 1, 0, &size);
    UpdateProcThreadAttribute(startup.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, handles, sizeof(handles), nullptr,
                              nullptr);
    PROCESS_INFORMATION process{};
    const BOOL started = CreateProcessW(
        nullptr, command.data(), nullptr, nullptr, TRUE,
        CREATE_NO_WINDOW | CREATE_SUSPENDED | BELOW_NORMAL_PRIORITY_CLASS | EXTENDED_STARTUPINFO_PRESENT, nullptr,
        folder.c_str(), &startup.StartupInfo, &process);
    DeleteProcThreadAttributeList(startup.lpAttributeList);
    CloseHandle(file);
    CloseHandle(none);
    if (!started) return -1;
    AssignProcessToJobObject(handle_, process.hProcess);
    ResumeThread(process.hThread);
    CloseHandle(process.hThread);
    while (WaitForSingleObject(process.hProcess, 100) == WAIT_TIMEOUT) {
      if (cancel) TerminateProcess(process.hProcess, 1);
    }
    DWORD code = DWORD(-1);
    GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(process.hProcess);
    return cancel ? -1 : int(code);
  }

 private:
  HANDLE handle_;
};

int DefaultJobs() {
  MEMORYSTATUSEX memory{sizeof(memory)};
  GlobalMemoryStatusEx(&memory);
  const int by_memory = int(memory.ullAvailPhys / (500ull << 20));  // a compiler takes up to some 400 MB
  return std::clamp(int(std::thread::hardware_concurrency()), 1, std::max(1, by_memory));
}

}  // namespace

bool IsBuilt(const fs::path& program, const fs::path& xex) {
  std::error_code ec;
  return !pack::Pending(program) && fs::is_regular_file(program / kLibrary, ec) && fs::is_regular_file(xex, ec) &&
         ReadText(program / kStamp) == StampFor(xex);
}

bool Build(const Options& options, const Progress& report, const std::atomic<bool>& cancel, std::string& error) {
  const fs::path kit = options.program / L"kit";
  const fs::path work = options.program / L"kit_work";
  const fs::path log = options.program / L"logs" / L"build.log";
  std::error_code ec;
  auto fail = [&](const std::string& what, const fs::path& output) {
    error = what;
    std::ofstream out(log, std::ios::binary | std::ios::app);
    out << "\n" << what << "\n" << (output.empty() ? std::string() : ReadText(output)) << "\n";
    out.close();
    fs::remove_all(work, ec);
    return false;
  };
  fs::create_directories(log.parent_path(), ec);
  std::ofstream(log, std::ios::binary | std::ios::trunc) << "kit " BRICKBAND_KIT ", " << Utf8(options.xex) << "\n";
  // The release's inner package first (pack.h), after an installation or an update.
  constexpr double kPackPart = 0.12;
  const bool packed = pack::Pending(options.program);
  const Progress progress = [&](Stage stage, double fraction) {
    report(stage, packed ? kPackPart + (1.0 - kPackPart) * fraction : fraction);
  };
  if (packed) {
    std::string what;
    if (!pack::Open(options.program, [&](double part) { report(Stage::kUnpack, kPackPart * part); }, cancel, what)) {
      return fail(what, {});
    }
    if (IsBuilt(options.program, options.xex)) return true;
  }
  for (const wchar_t* tool : {L"bin/clang++.exe", L"bin/lld-link.exe", L"bin/rexglue.exe", L"bridge.cpp", L"rexruntime.lib"}) {
    if (!fs::is_regular_file(kit / tool, ec)) return fail("missing: kit/" + Utf8(tool), {});
  }
  fs::remove_all(work, ec);
  fs::create_directories(work / L"obj", ec);
  if (ec) return fail("cannot write in " + Utf8(options.program) + ": " + ec.message(), {});
  Job job;

  // 1. The game's PowerPC code to C++.
  progress(Stage::kTranslate, 0.0);
  {
    std::ofstream manifest(work / L"lrb_manifest.toml", std::ios::binary);
    manifest << "[project]\nname = \"lrb\"\nsdk_version = \"0.10.0\"\ngame_root = \".\"\n\n[entrypoint]\nfile_path = \"default.xex\"\n"
                "out_directory_path = \"generated/default\"\nincludes = [\"lrb_functions.toml\", \"lrb_functions_auto.toml\"]\n";
  }
  fs::copy_file(options.xex, work / L"default.xex", ec);
  if (ec) return fail("cannot copy " + Utf8(options.xex) + ": " + ec.message(), {});
  for (const wchar_t* f : {L"lrb_functions.toml", L"lrb_functions_auto.toml"}) fs::copy_file(kit / f, work / f, ec);
  const fs::path translated = work / L"translate.txt";
  if (job.Run(Quote(kit / L"bin/rexglue.exe") + L" codegen lrb_manifest.toml", work, translated, cancel) != 0) {
    if (cancel) return fail("cancelled", {});
    return fail("the game's code could not be translated", translated);
  }

  // 2. Each file compiled, the largest first.
  std::vector<fs::path> sources;
  for (const auto& entry : fs::directory_iterator(work / L"generated/default", ec)) {
    if (entry.path().extension() == L".cpp" && entry.path().stem() != L"lrb_register") sources.push_back(entry.path());
  }
  if (sources.size() < 10) return fail("the translation left no code", translated);
  std::sort(sources.begin(), sources.end(), [&](const fs::path& a, const fs::path& b) {
    std::error_code e;
    return fs::file_size(a, e) > fs::file_size(b, e);
  });
  sources.push_back(kit / L"bridge.cpp");
  uint64_t total = 0;
  for (const fs::path& s : sources) total += fs::file_size(s, ec);
  std::atomic<size_t> next{0};
  std::atomic<bool> stop{false};
  std::mutex mutex;
  uint64_t done = 0;
  fs::path failed;
  auto worker = [&] {
    for (size_t i; !stop && !cancel && (i = next++) < sources.size();) {
      const std::wstring name = sources[i].stem().wstring();
      const fs::path output = work / L"obj" / (name + L".txt");
      const std::wstring command = Quote(kit / L"bin/clang++.exe") + kFlags + L" -I" + Quote(kit / L"include") + L" -I" +
                                   Quote(work / L"generated/default") + L" -c " + Quote(sources[i]) + L" -o " +
                                   Quote(work / L"obj" / (name + L".obj"));
      const int code = job.Run(command, work, output, cancel);
      std::lock_guard<std::mutex> lock(mutex);
      if (code != 0) {
        if (failed.empty()) failed = output;
        stop = true;
        return;
      }
      std::error_code e;
      done += fs::file_size(sources[i], e);
      progress(Stage::kCompile, 0.08 + 0.89 * double(done) / double(total));
    }
  };
  progress(Stage::kCompile, 0.08);
  std::vector<std::thread> threads;
  const int jobs = options.jobs > 0 ? options.jobs : DefaultJobs();
  for (int i = 0; i < jobs; ++i) threads.emplace_back(worker);
  for (std::thread& t : threads) t.join();
  if (cancel) return fail("cancelled", {});
  if (stop) return fail("the game's code could not be compiled", failed);

  // 3. The library.
  progress(Stage::kLink, 0.97);
  {
    std::ofstream list(work / L"objects.txt", std::ios::binary);
    for (const fs::path& s : sources) list << "\"obj/" << Utf8(s.stem()) << ".obj\"\n";
  }
  const fs::path linked = work / L"link.txt";
  if (job.Run(Quote(kit / L"bin/lld-link.exe") + L" /dll /noentry /nodefaultlib /noimplib /opt:ref /out:lrb_game.dll @objects.txt " +
                  Quote(kit / L"rexruntime.lib"),
              work, linked, cancel) != 0) {
    if (cancel) return fail("cancelled", {});
    return fail("the game's library could not be linked", linked);
  }
  fs::remove(options.program / kStamp, ec);
  fs::copy_file(work / kLibrary, options.program / kLibrary, fs::copy_options::overwrite_existing, ec);
  if (ec) return fail("cannot write lrb_game.dll (is the game running?): " + ec.message(), {});
  std::ofstream(options.program / kStamp, std::ios::binary) << StampFor(options.xex);
  fs::remove_all(work, ec);
  progress(Stage::kLink, 1.0);
  return true;
}

}  // namespace builder
