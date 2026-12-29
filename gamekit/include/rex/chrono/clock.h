// Brick Band - gamekit: what the generated code needs of this header, and no more (gamekit/README.md).
#pragma once
namespace rex::chrono { struct Clock { static uint64_t QueryGuestTickCount() { return ::brickband_host.query_timebase(); } }; }
