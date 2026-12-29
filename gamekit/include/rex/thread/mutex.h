// Brick Band - gamekit: what the generated code needs of this header, and no more (gamekit/README.md).
#pragma once
namespace rex::thread {
struct global_critical_region {
  struct Mutex {
    void lock() { ::brickband_host.lock(); }
    void unlock() { ::brickband_host.unlock(); }
  };
  struct Held {
    Held() { ::brickband_host.lock(); }
    ~Held() { ::brickband_host.unlock(); }
  };
  static Mutex mutex() { return {}; }
  static Held AcquireDirect() { return {}; }
};
}  // namespace rex::thread
