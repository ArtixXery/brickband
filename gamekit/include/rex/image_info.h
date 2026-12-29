// Brick Band - gamekit: what the generated code needs of this header, and no more (gamekit/README.md).
#pragma once
#include <rex/types.h>
struct PPCFuncMapping;
namespace rex {
struct PPCCodegenFlags {
  bool skip_lr, ctr_as_local, xer_as_local, reserved_as_local, skip_msr, cr_as_local, non_argument_as_local,
      non_volatile_as_local, non_volatile_vectors_as_local;
};
struct PPCImageInfo {
  u32 code_base, code_size, image_base, image_size;
  const PPCFuncMapping* func_mappings;
  bool rexcrt_heap = false;
  void (*register_modules)(void*) = nullptr;
  PPCCodegenFlags codegen_flags{};
};
}  // namespace rex
