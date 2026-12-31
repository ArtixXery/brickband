// lrb - the log's record of the game's pauses: when one happens, where, and what was being done.
#pragma once

namespace lrb {

// One frame of the game's main loop began (its main thread).
void WatchForPauses();

}  // namespace lrb
