// Brick Band - gamekit: what the generated code needs of this header, and no more (gamekit/README.md).
#pragma once
// What the game's code asks of the program that runs it: a table the program fills when it opens the game's library
// (src/game_library.cpp). Both sides are compiled apart: only C types, and kVersion raised with every change.
#include <stddef.h>
#include <stdint.h>

struct PPCContext;

struct BrickBandHost {
  static constexpr uint32_t kVersion = 1;
  uint32_t version;
  void (*(*resolve_indirect)(uint32_t guest_address))(PPCContext&, uint8_t*);
  uint64_t (*query_timebase)();
  bool (*mmio_store)(uint32_t address, uint32_t value);
  bool (*mmio_load)(uint32_t address, uint32_t* value);
  void (*lock)();
  void (*unlock)();
  void (*trap)(uint32_t type, const char* text, size_t size);
  double (*fma)(double, double, double);
  float (*log2f)(float);
};
extern "C" BrickBandHost brickband_host;
