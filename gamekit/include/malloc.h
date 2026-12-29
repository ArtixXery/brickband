// Brick Band - gamekit: declared for Clang's mm_malloc.h, never called (gamekit/README.md).
#pragma once
#include <stddef.h>
extern "C" {
void* __cdecl _aligned_malloc(size_t, size_t);
void __cdecl _aligned_free(void*);
void* __cdecl malloc(size_t);
void __cdecl free(void*);
}
