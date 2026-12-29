// Brick Band - gamekit: what the generated code needs of this header, and no more (gamekit/README.md).
#pragma once
#include <string_view>
#define REXCPU_DEBUG(format, text) ::brickband_host.trap(20, (text).s_, (text).n_)
#define REXCPU_WARN(format, type) ::brickband_host.trap(type, nullptr, 0)
