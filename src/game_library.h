// lrb - the game's code: lrb_game.dll, built on the player's machine from their own disc (gamekit/README.md).
#pragma once

#include <rex/image_info.h>

namespace lrb {

// Opens the library beside the executable and joins both sides. Without it, or with one of another version, says so
// and ends the program: there is nothing to run.
const rex::PPCImageInfo& OpenGameLibrary();

}  // namespace lrb
