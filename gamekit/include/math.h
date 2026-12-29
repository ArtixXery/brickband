// Brick Band - gamekit: what the generated code needs of this header, and no more (gamekit/README.md).
#pragma once
extern "C" {
double __cdecl fma(double, double, double);
double __cdecl sqrt(double);
float __cdecl sqrtf(float);
float __cdecl log2f(float);
}
#define NAN __builtin_nanf("")
#define INFINITY __builtin_inff()
#define HUGE_VAL __builtin_huge_val()
#define isnan(x) __builtin_isnan(x)
#define isinf(x) __builtin_isinf(x)
