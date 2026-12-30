// lrb - files out of the game's ARK archives (ark.h).
//
// gen/main_xbox.hdr is the archives' table, encrypted: its first 4 bytes are a key (little-endian), and every byte after
// them is XORed with the low byte of a Park-Miller sequence started from it (16807 x mod 2^31 - 1). Decrypted (version 5,
// little-endian): the version, the archive count, the size count and the archives' sizes, the path count and their
// paths ("gen/main_xbox_0.ark"..., each an int32 length and the bytes), a string table (its size, then the bytes), the
// string offsets (a count, then int32 each), and the entries (a count, then 24 bytes each: the int64 offset in the
// archives taken end to end, the file name's and the folder's string indexes, the size, the inflated size, 0 for a file
// stored as it is). 13,251 entries on the disc.

#include "ark.h"

#include <rex/logging.h>

#include <algorithm>
#include <cstring>
#include <fstream>
#include <string>

namespace lrb {
namespace {

bool ReadWhole(const std::filesystem::path& path, std::vector<uint8_t>& data) {
  std::ifstream in(path, std::ios::binary | std::ios::ate);
  if (!in) return false;
  const std::streamoff size = in.tellg();
  if (size <= 0) return false;
  data.resize(size_t(size));
  in.seekg(0);
  return bool(in.read(reinterpret_cast<char*>(data.data()), size));
}

// The header's keystream: Park-Miller's minimal standard generator (Schrage's method, as the game computes it).
int32_t NextKey(int32_t key) {
  const int64_t k = key;
  int64_t next = (k % 127773) * 16807 - (k / 127773) * 2836;
  if (next <= 0) next += 0x7FFFFFFF;
  return int32_t(next);
}

class Reader {
 public:
  explicit Reader(const std::vector<uint8_t>& data) : data_(data) {}
  bool I32(int32_t& value) {
    if (pos_ + 4 > data_.size()) return false;
    std::memcpy(&value, data_.data() + pos_, 4);
    pos_ += 4;
    return true;
  }
  bool Skip(size_t bytes) {
    if (bytes > data_.size() - pos_) return false;
    pos_ += bytes;
    return true;
  }
  size_t pos() const { return pos_; }

 private:
  const std::vector<uint8_t>& data_;
  size_t pos_ = 0;
};

}  // namespace

std::vector<uint8_t> ArkCipher(const std::vector<uint8_t>& data) {
  int32_t key;
  std::memcpy(&key, data.data(), 4);
  std::vector<uint8_t> out(data.size() - 4);
  for (size_t i = 0; i < out.size(); ++i) {
    key = NextKey(key);
    out[i] = data[4 + i] ^ uint8_t(key);
  }
  return out;
}

bool ReadArkFile(const std::filesystem::path& game_data_root, std::string_view path, std::vector<uint8_t>& data) {
  std::vector<uint8_t> raw;
  if (!ReadWhole(game_data_root / "gen" / "main_xbox.hdr", raw) || raw.size() < 8) {
    REXLOG_WARN("[ark] gen/main_xbox.hdr not read");
    return false;
  }
  const std::vector<uint8_t> hdr = ArkCipher(raw);

  Reader r(hdr);
  int32_t version, arks, size_count;
  if (!r.I32(version) || !r.I32(arks) || !r.I32(size_count) || version != 5 || size_count <= 0 || size_count > 64) {
    REXLOG_WARN("[ark] main_xbox.hdr: not a version 5 header");
    return false;
  }
  std::vector<uint64_t> sizes;
  for (int32_t i = 0; i < size_count; ++i) {
    int32_t size;
    if (!r.I32(size)) return false;
    sizes.push_back(uint32_t(size));
  }
  int32_t path_count;
  if (!r.I32(path_count) || path_count != size_count) return false;
  std::vector<std::string> paths;
  for (int32_t i = 0; i < path_count; ++i) {
    int32_t length;
    if (!r.I32(length) || length <= 0 || length > 260) return false;
    const size_t at = r.pos();
    if (!r.Skip(size_t(length))) return false;
    paths.emplace_back(reinterpret_cast<const char*>(hdr.data() + at), size_t(length));
  }
  int32_t table_size;
  if (!r.I32(table_size) || table_size <= 0) return false;
  const size_t table = r.pos();
  if (!r.Skip(size_t(table_size))) return false;
  int32_t offset_count;
  if (!r.I32(offset_count) || offset_count <= 0) return false;
  const size_t offsets = r.pos();
  if (!r.Skip(size_t(offset_count) * 4)) return false;
  int32_t entry_count;
  if (!r.I32(entry_count) || entry_count <= 0) return false;
  const size_t entries = r.pos();
  if (!r.Skip(size_t(entry_count) * 24)) return false;

  auto string = [&](int32_t index) -> std::string_view {
    if (index < 0 || index >= offset_count) return {};
    int32_t offset;
    std::memcpy(&offset, hdr.data() + offsets + 4 * size_t(index), 4);
    if (offset < 0 || offset >= table_size) return {};
    const char* begin = reinterpret_cast<const char*>(hdr.data() + table + size_t(offset));
    const size_t limit = size_t(table_size - offset);
    return std::string_view(begin, strnlen(begin, limit));
  };
  const size_t slash = path.rfind('/');
  const std::string_view folder = slash == std::string_view::npos ? std::string_view(".") : path.substr(0, slash);
  const std::string_view name = slash == std::string_view::npos ? path : path.substr(slash + 1);
  for (int32_t i = 0; i < entry_count; ++i) {
    const uint8_t* e = hdr.data() + entries + 24 * size_t(i);
    int32_t file_index, folder_index;
    uint32_t size, inflated;
    int64_t offset;
    std::memcpy(&offset, e, 8);
    std::memcpy(&file_index, e + 8, 4);
    std::memcpy(&folder_index, e + 12, 4);
    std::memcpy(&size, e + 16, 4);
    std::memcpy(&inflated, e + 20, 4);
    if (string(file_index) != name || string(folder_index) != folder) continue;
    if (inflated != 0 || offset < 0) {
      REXLOG_WARN("[ark] {}: compressed in the archive, not read", path);
      return false;
    }
    // The archives taken end to end: which one, and where in it.
    uint64_t at = uint64_t(offset);
    size_t ark = 0;
    while (ark < sizes.size() && at >= sizes[ark]) at -= sizes[ark++];
    if (ark >= paths.size() || at + size > sizes[ark]) return false;
    std::ifstream in(game_data_root / paths[ark], std::ios::binary);
    if (!in) {
      REXLOG_WARN("[ark] {} not opened", paths[ark]);
      return false;
    }
    data.resize(size);
    in.seekg(std::streamoff(at));
    if (!in.read(reinterpret_cast<char*>(data.data()), std::streamsize(size))) return false;
    return true;
  }
  REXLOG_WARN("[ark] {}: not in the archives' table", path);
  return false;
}

bool ChangeArkTable(const std::filesystem::path& game_data_root, std::string_view name, const std::vector<ArkChange>& changes,
                    std::vector<uint8_t>& table, std::vector<uint8_t>& archive) {
  std::vector<uint8_t> raw;
  if (!ReadWhole(game_data_root / "gen" / "main_xbox.hdr", raw) || raw.size() < 8) return false;
  const std::vector<uint8_t> hdr = ArkCipher(raw);
  Reader r(hdr);
  int32_t version, arks, size_count, path_count;
  if (!r.I32(version) || !r.I32(arks) || !r.I32(size_count) || version != 5 || size_count <= 0 || size_count > 64) return false;
  uint64_t end = 0;  // of the archives, end to end: where the new one starts
  for (int32_t i = 0; i < size_count; ++i) {
    int32_t size;
    if (!r.I32(size)) return false;
    end += uint32_t(size);
  }
  const size_t sizes_end = r.pos();
  if (!r.I32(path_count)) return false;
  for (int32_t i = 0; i < path_count; ++i) {
    int32_t length;
    if (!r.I32(length) || length <= 0 || !r.Skip(size_t(length))) return false;
  }
  const size_t paths_end = r.pos();
  int32_t table_size, offset_count, entry_count;
  if (!r.I32(table_size) || table_size <= 0) return false;
  const size_t strings = r.pos();
  if (!r.Skip(size_t(table_size)) || !r.I32(offset_count) || offset_count <= 0) return false;
  const size_t offsets = r.pos();
  if (!r.Skip(size_t(offset_count) * 4) || !r.I32(entry_count) || entry_count <= 0) return false;
  const size_t entries = r.pos();
  if (!r.Skip(size_t(entry_count) * 24)) return false;

  std::vector<uint8_t> rest(hdr.begin() + std::ptrdiff_t(paths_end), hdr.end());
  auto string = [&](int32_t index) -> std::string_view {
    int32_t offset;
    if (index < 0 || index >= offset_count) return {};
    std::memcpy(&offset, hdr.data() + offsets + 4 * size_t(index), 4);
    if (offset < 0 || offset >= table_size) return {};
    const char* begin = reinterpret_cast<const char*>(hdr.data() + strings + size_t(offset));
    return std::string_view(begin, strnlen(begin, size_t(table_size - offset)));
  };
  archive.clear();
  for (const ArkChange& change : changes) {
    const size_t slash = change.path.rfind('/');
    bool found = false;
    const int64_t offset = int64_t(end + archive.size());
    const uint32_t size = uint32_t(change.data.size());
    for (int32_t i = 0; i < entry_count; ++i) {  // a file may be there more than once: the game reads the nearest
      const size_t at = entries + 24 * size_t(i);
      int32_t file, folder;
      std::memcpy(&file, hdr.data() + at + 8, 4);
      std::memcpy(&folder, hdr.data() + at + 12, 4);
      if (string(file) != std::string_view(change.path).substr(slash + 1) ||
          string(folder) != std::string_view(change.path).substr(0, slash)) {
        continue;
      }
      found = true;
      std::memcpy(rest.data() + (at - paths_end), &offset, 8);
      std::memcpy(rest.data() + (at - paths_end) + 16, &size, 4);
    }
    if (!found) return false;
    archive.insert(archive.end(), change.data.begin(), change.data.end());
    archive.resize((archive.size() + 2047) / 2048 * 2048);  // each on a sector, as the console reads
  }

  table.assign(raw.begin(), raw.begin() + 4);
  auto number = [&](int32_t value) {
    const auto* bytes = reinterpret_cast<const uint8_t*>(&value);
    table.insert(table.end(), bytes, bytes + 4);
  };
  number(version);
  number(arks + 1);
  number(size_count + 1);
  table.insert(table.end(), hdr.begin() + 12, hdr.begin() + std::ptrdiff_t(sizes_end));
  number(int32_t(archive.size()));
  number(path_count + 1);
  table.insert(table.end(), hdr.begin() + std::ptrdiff_t(sizes_end) + 4, hdr.begin() + std::ptrdiff_t(paths_end));
  number(int32_t(name.size()));
  table.insert(table.end(), name.begin(), name.end());
  table.insert(table.end(), rest.begin(), rest.end());
  const std::vector<uint8_t> coded = ArkCipher(table);
  std::copy(coded.begin(), coded.end(), table.begin() + 4);
  return true;
}

}  // namespace lrb
