// Brick Band: what the renderer has done and waited for since the start, counted as it happens (native_x_renderer.h's
// GetActivity), for a game's own record of its pauses. The other counters are kept for a line every 600 frames.
#pragma once

#include <atomic>
#include <cstdint>

namespace native_x_renderer {

struct ActivityCounters {
  std::atomic<uint64_t> pipelines{0}, textures{0}, present_us{0}, shaders_us{0}, queries_us{0};
  std::atomic<float> gpu_ms{0.0f};
};
inline ActivityCounters g_activity;

inline void Count(std::atomic<uint64_t>& counter, uint64_t n = 1) { counter.fetch_add(n, std::memory_order_relaxed); }
inline void CountMs(std::atomic<uint64_t>& counter, double ms) {
  if (ms > 0.0) Count(counter, uint64_t(ms * 1000.0));
}

}  // namespace native_x_renderer
