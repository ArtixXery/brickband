// brickband.pack (pack.h). All numbers little-endian:
//   "BBPACK1\n", uint32 the list's size, the list, uint8 the LZMA2 dictionary's property, the LZMA2 stream
//   the list: uint32 files; for each, uint16 its path's length, the path (UTF-8, with /), uint64 its size, uint32 its CRC-32
// The stream is every file end to end, through the x86 filter.

#include "pack.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <sstream>

#include "lzma/Bra.h"
#include "lzma/Lzma2Dec.h"

namespace pack {
namespace {

namespace fs = std::filesystem;

constexpr const wchar_t* kName = L"brickband.pack";
constexpr const wchar_t* kList = L"package.txt";
constexpr char kMagic[] = "BBPACK1\n";

struct File {
  std::string name;
  fs::path path;
  uint64_t size = 0;
  uint32_t crc = 0;
};

const std::array<uint32_t, 256>& CrcTable() {
  static const std::array<uint32_t, 256> table = [] {
    std::array<uint32_t, 256> t{};
    for (uint32_t i = 0; i < 256; ++i) {
      uint32_t c = i;
      for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
      t[i] = c;
    }
    return t;
  }();
  return table;
}

uint32_t Crc32(const uint8_t* data, size_t size) {
  const auto& table = CrcTable();
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < size; ++i) crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
  return crc ^ 0xFFFFFFFFu;
}

template <typename T>
bool Read(std::istream& in, T& value) {
  return bool(in.read(reinterpret_cast<char*>(&value), sizeof(value)));
}

// A path that stays inside the program's folder.
bool Safe(const fs::path& path) {
  return !path.empty() && path.is_relative() && !path.has_root_name() && !path.has_root_directory() &&
         std::none_of(path.begin(), path.end(), [](const fs::path& part) { return part == L".." || part == L"."; });
}

// The stream's place is where `in` is left.
bool ReadList(std::istream& in, std::vector<File>& files) {
  char magic[sizeof(kMagic) - 1];
  uint32_t size = 0, count = 0;
  if (!in.read(magic, sizeof(magic)) || std::memcmp(magic, kMagic, sizeof(magic)) != 0 || !Read(in, size) || size > (16u << 20)) {
    return false;
  }
  std::string text(size, '\0');
  if (!in.read(text.data(), size)) return false;
  std::istringstream list(text);
  if (!Read(list, count) || count > 100'000) return false;
  for (uint32_t i = 0; i < count; ++i) {
    File file;
    uint16_t length = 0;
    if (!Read(list, length)) return false;
    file.name.resize(length);
    if (!list.read(file.name.data(), length) || !Read(list, file.size) || !Read(list, file.crc)) return false;
    file.path = fs::path(std::u8string(file.name.begin(), file.name.end())).make_preferred();
    if (!Safe(file.path)) return false;
    files.push_back(std::move(file));
  }
  return !files.empty();
}

std::string SystemMessage(DWORD code) {
  wchar_t* text = nullptr;
  FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, code, 0,
                 reinterpret_cast<wchar_t*>(&text), 0, nullptr);
  const std::u8string utf8 = fs::path(text ? text : L"").u8string();
  LocalFree(text);
  std::string out(utf8.begin(), utf8.end());
  while (!out.empty() && (out.back() == '\n' || out.back() == '\r')) out.pop_back();
  return out;
}

bool WriteWhole(const fs::path& path, const uint8_t* data, uint64_t size) {
  HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) return false;
  bool ok = true;
  while (ok && size) {
    DWORD wrote = 0;
    const DWORD chunk = DWORD(std::min<uint64_t>(size, 8u << 20));
    ok = WriteFile(file, data, chunk, &wrote, nullptr) && wrote == chunk;
    data += chunk;
    size -= chunk;
  }
  const DWORD code = GetLastError();
  CloseHandle(file);
  SetLastError(code);
  return ok;
}

void* Allocate(ISzAllocPtr, size_t size) { return std::malloc(size); }
void Free(ISzAllocPtr, void* address) { std::free(address); }

struct Memory {
  uint8_t* data;
  explicit Memory(size_t size) : data(static_cast<uint8_t*>(VirtualAlloc(nullptr, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE))) {}
  ~Memory() { VirtualFree(data, 0, MEM_RELEASE); }
};

}  // namespace

bool Pending(const fs::path& program) {
  std::error_code ec;
  return fs::is_regular_file(program / kName, ec);
}

std::vector<fs::path> Files(const fs::path& program) {
  std::ifstream in(program / kName, std::ios::binary);
  std::vector<File> files;
  std::vector<fs::path> paths;
  if (ReadList(in, files)) {
    for (const File& file : files) paths.push_back(file.path);
  }
  return paths;
}

bool Open(const fs::path& program, const std::function<void(double)>& progress, const std::atomic<bool>& cancel,
          std::string& error) {
  std::error_code ec;
  auto fail = [&](const std::string& what) {
    error = what;
    return false;
  };
  const std::string damaged = "brickband.pack is damaged: download the program again";
  std::vector<File> files;
  uint64_t total = 0;
  std::ifstream in(program / kName, std::ios::binary);
  uint8_t property = 0;
  if (!ReadList(in, files) || !Read(in, property)) return fail(damaged);
  for (const File& file : files) {
    if (file.size > (1ull << 31)) return fail(damaged);
    total += file.size;
  }
  if (total > (2ull << 30)) return fail(damaged);

  // Read whole: the decoder's window is as large as the program anyway.
  Memory out{size_t(total)};
  if (!out.data) return fail("not enough memory to open brickband.pack");
  CLzma2Dec decoder;
  Lzma2Dec_CONSTRUCT(&decoder);
  const ISzAlloc allocator{Allocate, Free};
  if (Lzma2Dec_AllocateProbs(&decoder, property, &allocator) != SZ_OK) return fail("not enough memory to open brickband.pack");
  decoder.decoder.dic = out.data;
  decoder.decoder.dicBufSize = SizeT(total);
  Lzma2Dec_Init(&decoder);
  std::vector<uint8_t> input(1u << 20);
  ELzmaStatus status = LZMA_STATUS_NOT_SPECIFIED;
  bool ok = true, finished = false;
  while (ok && !finished && !cancel) {
    in.read(reinterpret_cast<char*>(input.data()), std::streamsize(input.size()));
    const SizeT got = SizeT(in.gcount());
    if (!got) break;
    for (SizeT used = 0; ok && used < got && !finished;) {
      SizeT size = got - used;
      ok = Lzma2Dec_DecodeToDic(&decoder, SizeT(total), input.data() + used, &size, LZMA_FINISH_END, &status) == SZ_OK;
      used += size;
      finished = status == LZMA_STATUS_FINISHED_WITH_MARK;
      if (!size && !finished) ok = false;
    }
    progress(0.8 * double(decoder.decoder.dicPos) / double(total));
  }
  const bool whole = finished && decoder.decoder.dicPos == total;
  Lzma2Dec_FreeProbs(&decoder, &allocator);
  if (cancel) return fail("cancelled");
  if (!ok || !whole) return fail(damaged);
  UInt32 state = Z7_BRANCH_CONV_ST_X86_STATE_INIT_VAL;
  z7_BranchConvSt_X86_Dec(out.data, SizeT(total), 0, &state);
  uint64_t at = 0;
  for (const File& file : files) {
    if (Crc32(out.data + at, size_t(file.size)) != file.crc) return fail(damaged);
    at += file.size;
  }

  // Each file beside its place first, then all of them into it.
  auto beside = [&](const File& file) {
    fs::path path = program / file.path;
    path += L".new";
    return path;
  };
  auto clean = [&] {
    for (const File& file : files) fs::remove(beside(file), ec);
  };
  at = 0;
  for (const File& file : files) {
    fs::create_directories((program / file.path).parent_path(), ec);
    if (cancel || !WriteWhole(beside(file), out.data + at, file.size)) {
      const DWORD code = GetLastError();
      clean();
      return fail(cancel ? "cancelled" : "cannot write " + file.name + ": " + SystemMessage(code));
    }
    at += file.size;
    progress(0.8 + 0.18 * double(at) / double(total));
  }
  for (const File& file : files) {
    if (!MoveFileExW(beside(file).c_str(), (program / file.path).c_str(), MOVEFILE_REPLACE_EXISTING)) {
      const DWORD code = GetLastError();
      clean();
      return fail("cannot write " + file.name + " (is the game running?): " + SystemMessage(code));
    }
  }
  // The program's list of its own files, for a copy to another folder: these instead of the package.
  std::vector<std::string> names;
  {
    std::ifstream list(program / kList);
    for (std::string line; std::getline(list, line);) {
      while (!line.empty() && line.back() == '\r') line.pop_back();
      if (!line.empty() && line != "brickband.pack") names.push_back(line);
    }
  }
  if (!names.empty()) {
    for (const File& file : files) {
      if (std::find(names.begin(), names.end(), file.name) == names.end()) names.push_back(file.name);
    }
    std::ofstream list(program / kList, std::ios::binary | std::ios::trunc);
    for (const std::string& name : names) list << name << "\n";
  }
  in.close();
  fs::remove(program / kName, ec);
  if (ec) return fail("cannot remove brickband.pack: " + SystemMessage(DWORD(ec.value())));
  progress(1.0);
  return true;
}

}  // namespace pack
