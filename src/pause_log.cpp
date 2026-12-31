// lrb - the log's record of the game's pauses (lrb_pause_log). A player who says "it freezes at times" sends a log, and
// NativeXRenderer's own lines give only the longest frame of each 600. Here each pause has a line: when, on which screen,
// how far into the song, and what the process did meanwhile, to tell a slow disk from a slow GPU, from shaders being
// made, or from another program taking the processor.
//
// A frame of the main loop longer than lrb_pause_log ms and three times the usual one. The line waits a few frames: the
// GPU's time for that frame is known only then.

#include "pause_log.h"

#include "game_menus.h"

#include <native_x_renderer/native_x_renderer.h>
#include <rex/cvar.h>
#include <rex/logging.h>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <string>

REXCVAR_DEFINE_INT32(lrb_pause_log, 50, "LRB",
                     "Write each pause of the game this long or longer to the log, in ms, with what was being done; 0 = none")
    .range(0, 10000);

namespace lrb {
namespace {

using Clock = std::chrono::steady_clock;

double Ms(Clock::duration d) { return std::chrono::duration<double, std::milli>(d).count(); }

struct Sample {
  uint64_t read_bytes = 0, reads = 0, written_bytes = 0;
  uint64_t processor = 0;  // of every thread, in 100 ns
  native_x_renderer::Activity renderer;
};

Sample Take() {
  Sample s;
  IO_COUNTERS io{};
  if (GetProcessIoCounters(GetCurrentProcess(), &io)) {
    s.read_bytes = io.ReadTransferCount;
    s.reads = io.ReadOperationCount;
    s.written_bytes = io.WriteTransferCount;
  }
  FILETIME created, ended, kernel, user;
  if (GetProcessTimes(GetCurrentProcess(), &created, &ended, &kernel, &user)) {
    auto ticks = [](const FILETIME& t) { return (uint64_t(t.dwHighDateTime) << 32) | t.dwLowDateTime; };
    s.processor = ticks(kernel) + ticks(user);
  }
  s.renderer = native_x_renderer::GetActivity();
  return s;
}

constexpr int kFramesForGpu = 4;
constexpr int kMostLines = 400;  // of a session

struct Pause {
  bool waiting = false;
  int frames = 0;
  double ms = 0, usual_ms = 0, song_s = -1;
  std::string screen;
  Sample before, after;
  float gpu_ms = 0;
};

void Write(const Pause& p) {
  const native_x_renderer::Activity &a = p.before.renderer, &b = p.after.renderer;
  auto ms = [](uint64_t from, uint64_t to) { return double(to - from) / 1000.0; };
  const std::string song = p.song_s >= 0 ? fmt::format(", {:.0f} s into the song", p.song_s) : std::string();
  REXLOG_INFO("[pause] {:.0f} ms (usual {:.1f}) on {}{}: disk {:.2f} MB in {} reads, {:.2f} MB written; processor {:.1f} cores; "
              "GPU's longest frame {:.0f} ms; waits: {:.0f} ms for the GPU at Present, {:.0f} ms for shaders, {:.0f} ms for "
              "visibility queries; new: {} pipelines, {} textures",
              p.ms, p.usual_ms, p.screen.empty() ? "a change of screen" : p.screen, song,
              double(p.after.read_bytes - p.before.read_bytes) / 1e6, p.after.reads - p.before.reads,
              double(p.after.written_bytes - p.before.written_bytes) / 1e6,
              double(p.after.processor - p.before.processor) / 1e4 / std::max(p.ms, 0.1), p.gpu_ms,
              ms(a.present_us, b.present_us), ms(a.shaders_us, b.shaders_us), ms(a.queries_us, b.queries_us),
              b.pipelines - a.pipelines, b.textures - a.textures);
}

}  // namespace

void WatchForPauses() {
  // The game's main thread only.
  static Clock::time_point last{}, song_start{};
  static Sample before;
  static double usual = 0;
  static bool in_song = false;
  static Sample song_before;
  static uint64_t song_frames = 0;
  static int song_pauses = 0;
  static double song_longest = 0;
  static Pause pause;
  static int lines = 0;

  const bool song = StageShown();
  native_x_renderer::SetMainActivity(song);  // its summaries then measure the songs apart
  const int32_t limit = REXCVAR_GET(lrb_pause_log);
  if (limit <= 0) return;
  const Clock::time_point now = Clock::now();
  const Sample sample = Take();
  if (song && !in_song) {
    song_start = now;
    song_before = sample;
    song_frames = 0, song_pauses = 0, song_longest = 0;
  } else if (!song && in_song) {
    // Paused or over: what this stretch was like.
    const double seconds = std::chrono::duration<double>(now - song_start).count();
    if (seconds >= 1.0) {
      REXLOG_INFO("[song] {:.0f} s played: {:.1f} FPS, {} pauses, the longest frame {:.0f} ms; disk {:.1f} MB in {} reads; new: {} "
                  "pipelines, {} textures; processor {:.2f} cores",
                  seconds, double(song_frames) / seconds, song_pauses, song_longest,
                  double(sample.read_bytes - song_before.read_bytes) / 1e6, sample.reads - song_before.reads,
                  sample.renderer.pipelines - song_before.renderer.pipelines, sample.renderer.textures - song_before.renderer.textures,
                  double(sample.processor - song_before.processor) / 1e7 / seconds);
    }
  }
  const bool still_in_song = song && in_song;
  in_song = song;
  if (song) ++song_frames;
  if (pause.waiting) {
    pause.gpu_ms = std::max(pause.gpu_ms, sample.renderer.gpu_ms);
    if (++pause.frames >= kFramesForGpu) {
      Write(pause);
      pause.waiting = false;
    }
  }
  if (last != Clock::time_point{}) {
    const double ms = Ms(now - last);
    if (still_in_song) song_longest = std::max(song_longest, ms);
    if (ms >= limit && ms >= 3.0 * usual && usual > 0 && lines < kMostLines) {
      if (pause.waiting) Write(pause);
      if (still_in_song) ++song_pauses;
      pause = {true, 0, ms, usual, song ? std::chrono::duration<double>(now - song_start).count() : -1.0,
               CurrentScreen(), before, sample, sample.renderer.gpu_ms};
      if (++lines == kMostLines) REXLOG_INFO("[pause] no more pauses are written in this session");
    } else if (ms < 100.0) {
      usual = usual > 0 ? usual + (ms - usual) * 0.05 : ms;
    }
  }
  last = now;
  before = sample;
}

}  // namespace lrb
