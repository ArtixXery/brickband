// Brick Band - gamekit: what the generated code needs of this header, and no more (gamekit/README.md).
#pragma once
namespace rex::runtime {
struct MMIOHandler {
  static MMIOHandler* global_handler() { return nullptr; }
  bool CheckStore(uint32_t address, uint32_t value) { return ::brickband_host.mmio_store(address, value); }
  bool CheckLoad(uint32_t address, uint32_t* value) { return ::brickband_host.mmio_load(address, value); }
};
inline void (*ResolveIndirectFunction(uint32_t address))(PPCContext&, uint8_t*) { return ::brickband_host.resolve_indirect(address); }
}  // namespace rex::runtime
