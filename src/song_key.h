// lrb - the songs' audio keys (src/song_key.cpp).
#pragma once

#include <cstddef>

namespace lrb {

// Opens the songs' sealed keys with the player's executable, before the guest starts. False: another version of it.
bool OpenSongKeys(const void* executable, size_t size);

}  // namespace lrb
