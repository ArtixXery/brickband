// lrb - files out of the game's ARK archives (gen/main_xbox.hdr and gen/main_xbox_N.ark).
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace lrb {

// Reads the file `path` (as the header names it: "<folder>/<name>", "./xbox_shaders" for one at the root) out of the
// game's archives under `game_data_root`, stored as it is (not compressed). False if the header, the entry or its data
// cannot be read.
bool ReadArkFile(const std::filesystem::path& game_data_root, std::string_view path, std::vector<uint8_t>& data);

// The archives' cipher, its own inverse: `data` after its first 4 bytes, the key. Also a parsed script's (.dtb).
std::vector<uint8_t> ArkCipher(const std::vector<uint8_t>& data);

struct ArkChange {
  std::string path;
  std::vector<uint8_t> data;
};
// The archives' table with one archive more, `name`, holding the changed files: `table` in the place of
// gen/main_xbox.hdr, `archive` of `name`.
bool ChangeArkTable(const std::filesystem::path& game_data_root, std::string_view name, const std::vector<ArkChange>& changes,
                    std::vector<uint8_t>& table, std::vector<uint8_t>& archive);

}  // namespace lrb
