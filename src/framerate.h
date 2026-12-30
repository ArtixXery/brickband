// lrb - frame rates above 60 (src/framerate.cpp, docs/frame-rate.md).
#pragma once

namespace lrb {

// The emulated vertical blanks a second: the frame rate the game runs at. Read again every second.
double VblankRate();

}  // namespace lrb
