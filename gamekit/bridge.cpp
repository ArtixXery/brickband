// Written by scripts/make_bridge.py: do not edit.
// The game's side of the bridge (gamekit/README.md).

#include "lrb_pch.h"

#include <cmath>

extern "C" {
BrickBandHost brickband_host{};
__declspec(dllexport) extern const char brickband_kit[] = "dea78abcc4c29014";
int _fltused = 1;
double __cdecl fma(double a, double b, double c) { return brickband_host.fma(a, b, c); }
float __cdecl log2f(float x) { return brickband_host.log2f(x); }
double __cdecl sqrt(double x) { return _mm_cvtsd_f64(_mm_sqrt_pd(_mm_set_sd(x))); }
float __cdecl sqrtf(float x) { return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(x))); }
#pragma clang optimize off
void* __cdecl memcpy(void* __restrict to, const void* __restrict from, size_t n) {
  void* d = to;
  asm volatile("rep movsb" : "+D"(d), "+S"(from), "+c"(n) : : "memory");
  return to;
}
void* __cdecl memset(void* to, int value, size_t n) {
  void* d = to;
  asm volatile("rep stosb" : "+D"(d), "+c"(n) : "a"(value) : "memory");
  return to;
}
void* __cdecl memmove(void* to, const void* from, size_t n) {
  char* t = static_cast<char*>(to);
  const char* f = static_cast<const char*>(from);
  if (t < f || t >= f + n) return memcpy(to, from, n);
  while (n--) t[n] = f[n];
  return to;
}
int __cdecl memcmp(const void* a, const void* b, size_t n) {
  const unsigned char *x = static_cast<const unsigned char*>(a), *y = static_cast<const unsigned char*>(b);
  for (size_t i = 0; i < n; ++i) {
    if (x[i] != y[i]) return x[i] < y[i] ? -1 : 1;
  }
  return 0;
}
#pragma clang optimize on
}

// The functions the program replaces: each calls `hook`, the original until the program sets it.
struct BrickBandHook {
  uint32_t address;
  PPCFunc* original;
  PPCFunc* hook;
};
REX_EXTERN(__imp__sub_82160DB8);
REX_EXTERN(__imp__sub_82193CB0);
REX_EXTERN(__imp__sub_821DA4C0);
REX_EXTERN(__imp__sub_8221C410);
REX_EXTERN(__imp__sub_82270838);
REX_EXTERN(__imp__sub_82306428);
REX_EXTERN(__imp__sub_82325DF8);
REX_EXTERN(__imp__sub_82369830);
REX_EXTERN(__imp__sub_823CC180);
REX_EXTERN(__imp__sub_82443E30);
REX_EXTERN(__imp__sub_82443F88);
REX_EXTERN(__imp__sub_8247FAB8);
REX_EXTERN(__imp__sub_82495D60);
REX_EXTERN(__imp__sub_82495E20);
REX_EXTERN(__imp__sub_82496D50);
REX_EXTERN(__imp__sub_82496DA0);
REX_EXTERN(__imp__sub_82496F20);
REX_EXTERN(__imp__sub_82498110);
REX_EXTERN(__imp__sub_82498E90);
REX_EXTERN(__imp__sub_82499C18);
REX_EXTERN(__imp__sub_82499EA0);
REX_EXTERN(__imp__sub_8249E830);
REX_EXTERN(__imp__sub_8249E928);
REX_EXTERN(__imp__sub_8249EA48);
REX_EXTERN(__imp__sub_8249F060);
REX_EXTERN(__imp__sub_8249F190);
REX_EXTERN(__imp__sub_8249F4E0);
REX_EXTERN(__imp__sub_824A0970);
REX_EXTERN(__imp__sub_824A0A98);
REX_EXTERN(__imp__sub_824A0B68);
REX_EXTERN(__imp__sub_824A1000);
REX_EXTERN(__imp__sub_824A1048);
REX_EXTERN(__imp__sub_824A1560);
REX_EXTERN(__imp__sub_824A1950);
REX_EXTERN(__imp__sub_824A36D0);
REX_EXTERN(__imp__sub_824A37A8);
REX_EXTERN(__imp__sub_824A3A68);
REX_EXTERN(__imp__sub_824A3C28);
REX_EXTERN(__imp__sub_824A3DF8);
REX_EXTERN(__imp__sub_824A3F80);
REX_EXTERN(__imp__sub_824A8BC0);
REX_EXTERN(__imp__sub_824A8D30);
REX_EXTERN(__imp__sub_824A90A0);
REX_EXTERN(__imp__sub_824A9D28);
REX_EXTERN(__imp__sub_824AB010);
REX_EXTERN(__imp__sub_824AB440);
REX_EXTERN(__imp__sub_824AD2D0);
REX_EXTERN(__imp__sub_824ADD98);
REX_EXTERN(__imp__sub_824AE548);
REX_EXTERN(__imp__sub_826D83E0);
REX_EXTERN(__imp__sub_8270B568);
extern "C" __declspec(dllexport) BrickBandHook brickband_hooks[] = {
    {0x82160DB8, __imp__sub_82160DB8, __imp__sub_82160DB8},
    {0x82193CB0, __imp__sub_82193CB0, __imp__sub_82193CB0},
    {0x821DA4C0, __imp__sub_821DA4C0, __imp__sub_821DA4C0},
    {0x8221C410, __imp__sub_8221C410, __imp__sub_8221C410},
    {0x82270838, __imp__sub_82270838, __imp__sub_82270838},
    {0x82306428, __imp__sub_82306428, __imp__sub_82306428},
    {0x82325DF8, __imp__sub_82325DF8, __imp__sub_82325DF8},
    {0x82369830, __imp__sub_82369830, __imp__sub_82369830},
    {0x823CC180, __imp__sub_823CC180, __imp__sub_823CC180},
    {0x82443E30, __imp__sub_82443E30, __imp__sub_82443E30},
    {0x82443F88, __imp__sub_82443F88, __imp__sub_82443F88},
    {0x8247FAB8, __imp__sub_8247FAB8, __imp__sub_8247FAB8},
    {0x82495D60, __imp__sub_82495D60, __imp__sub_82495D60},
    {0x82495E20, __imp__sub_82495E20, __imp__sub_82495E20},
    {0x82496D50, __imp__sub_82496D50, __imp__sub_82496D50},
    {0x82496DA0, __imp__sub_82496DA0, __imp__sub_82496DA0},
    {0x82496F20, __imp__sub_82496F20, __imp__sub_82496F20},
    {0x82498110, __imp__sub_82498110, __imp__sub_82498110},
    {0x82498E90, __imp__sub_82498E90, __imp__sub_82498E90},
    {0x82499C18, __imp__sub_82499C18, __imp__sub_82499C18},
    {0x82499EA0, __imp__sub_82499EA0, __imp__sub_82499EA0},
    {0x8249E830, __imp__sub_8249E830, __imp__sub_8249E830},
    {0x8249E928, __imp__sub_8249E928, __imp__sub_8249E928},
    {0x8249EA48, __imp__sub_8249EA48, __imp__sub_8249EA48},
    {0x8249F060, __imp__sub_8249F060, __imp__sub_8249F060},
    {0x8249F190, __imp__sub_8249F190, __imp__sub_8249F190},
    {0x8249F4E0, __imp__sub_8249F4E0, __imp__sub_8249F4E0},
    {0x824A0970, __imp__sub_824A0970, __imp__sub_824A0970},
    {0x824A0A98, __imp__sub_824A0A98, __imp__sub_824A0A98},
    {0x824A0B68, __imp__sub_824A0B68, __imp__sub_824A0B68},
    {0x824A1000, __imp__sub_824A1000, __imp__sub_824A1000},
    {0x824A1048, __imp__sub_824A1048, __imp__sub_824A1048},
    {0x824A1560, __imp__sub_824A1560, __imp__sub_824A1560},
    {0x824A1950, __imp__sub_824A1950, __imp__sub_824A1950},
    {0x824A36D0, __imp__sub_824A36D0, __imp__sub_824A36D0},
    {0x824A37A8, __imp__sub_824A37A8, __imp__sub_824A37A8},
    {0x824A3A68, __imp__sub_824A3A68, __imp__sub_824A3A68},
    {0x824A3C28, __imp__sub_824A3C28, __imp__sub_824A3C28},
    {0x824A3DF8, __imp__sub_824A3DF8, __imp__sub_824A3DF8},
    {0x824A3F80, __imp__sub_824A3F80, __imp__sub_824A3F80},
    {0x824A8BC0, __imp__sub_824A8BC0, __imp__sub_824A8BC0},
    {0x824A8D30, __imp__sub_824A8D30, __imp__sub_824A8D30},
    {0x824A90A0, __imp__sub_824A90A0, __imp__sub_824A90A0},
    {0x824A9D28, __imp__sub_824A9D28, __imp__sub_824A9D28},
    {0x824AB010, __imp__sub_824AB010, __imp__sub_824AB010},
    {0x824AB440, __imp__sub_824AB440, __imp__sub_824AB440},
    {0x824AD2D0, __imp__sub_824AD2D0, __imp__sub_824AD2D0},
    {0x824ADD98, __imp__sub_824ADD98, __imp__sub_824ADD98},
    {0x824AE548, __imp__sub_824AE548, __imp__sub_824AE548},
    {0x826D83E0, __imp__sub_826D83E0, __imp__sub_826D83E0},
    {0x8270B568, __imp__sub_8270B568, __imp__sub_8270B568},
    {0, nullptr, nullptr}};
extern "C" REX_FUNC(sub_82160DB8) { brickband_hooks[0].hook(ctx, base); }
extern "C" REX_FUNC(sub_82193CB0) { brickband_hooks[1].hook(ctx, base); }
extern "C" REX_FUNC(sub_821DA4C0) { brickband_hooks[2].hook(ctx, base); }
extern "C" REX_FUNC(sub_8221C410) { brickband_hooks[3].hook(ctx, base); }
extern "C" REX_FUNC(sub_82270838) { brickband_hooks[4].hook(ctx, base); }
extern "C" REX_FUNC(sub_82306428) { brickband_hooks[5].hook(ctx, base); }
extern "C" REX_FUNC(sub_82325DF8) { brickband_hooks[6].hook(ctx, base); }
extern "C" REX_FUNC(sub_82369830) { brickband_hooks[7].hook(ctx, base); }
extern "C" REX_FUNC(sub_823CC180) { brickband_hooks[8].hook(ctx, base); }
extern "C" REX_FUNC(sub_82443E30) { brickband_hooks[9].hook(ctx, base); }
extern "C" REX_FUNC(sub_82443F88) { brickband_hooks[10].hook(ctx, base); }
extern "C" REX_FUNC(sub_8247FAB8) { brickband_hooks[11].hook(ctx, base); }
extern "C" REX_FUNC(sub_82495D60) { brickband_hooks[12].hook(ctx, base); }
extern "C" REX_FUNC(sub_82495E20) { brickband_hooks[13].hook(ctx, base); }
extern "C" REX_FUNC(sub_82496D50) { brickband_hooks[14].hook(ctx, base); }
extern "C" REX_FUNC(sub_82496DA0) { brickband_hooks[15].hook(ctx, base); }
extern "C" REX_FUNC(sub_82496F20) { brickband_hooks[16].hook(ctx, base); }
extern "C" REX_FUNC(sub_82498110) { brickband_hooks[17].hook(ctx, base); }
extern "C" REX_FUNC(sub_82498E90) { brickband_hooks[18].hook(ctx, base); }
extern "C" REX_FUNC(sub_82499C18) { brickband_hooks[19].hook(ctx, base); }
extern "C" REX_FUNC(sub_82499EA0) { brickband_hooks[20].hook(ctx, base); }
extern "C" REX_FUNC(sub_8249E830) { brickband_hooks[21].hook(ctx, base); }
extern "C" REX_FUNC(sub_8249E928) { brickband_hooks[22].hook(ctx, base); }
extern "C" REX_FUNC(sub_8249EA48) { brickband_hooks[23].hook(ctx, base); }
extern "C" REX_FUNC(sub_8249F060) { brickband_hooks[24].hook(ctx, base); }
extern "C" REX_FUNC(sub_8249F190) { brickband_hooks[25].hook(ctx, base); }
extern "C" REX_FUNC(sub_8249F4E0) { brickband_hooks[26].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A0970) { brickband_hooks[27].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A0A98) { brickband_hooks[28].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A0B68) { brickband_hooks[29].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A1000) { brickband_hooks[30].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A1048) { brickband_hooks[31].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A1560) { brickband_hooks[32].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A1950) { brickband_hooks[33].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A36D0) { brickband_hooks[34].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A37A8) { brickband_hooks[35].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A3A68) { brickband_hooks[36].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A3C28) { brickband_hooks[37].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A3DF8) { brickband_hooks[38].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A3F80) { brickband_hooks[39].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A8BC0) { brickband_hooks[40].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A8D30) { brickband_hooks[41].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A90A0) { brickband_hooks[42].hook(ctx, base); }
extern "C" REX_FUNC(sub_824A9D28) { brickband_hooks[43].hook(ctx, base); }
extern "C" REX_FUNC(sub_824AB010) { brickband_hooks[44].hook(ctx, base); }
extern "C" REX_FUNC(sub_824AB440) { brickband_hooks[45].hook(ctx, base); }
extern "C" REX_FUNC(sub_824AD2D0) { brickband_hooks[46].hook(ctx, base); }
extern "C" REX_FUNC(sub_824ADD98) { brickband_hooks[47].hook(ctx, base); }
extern "C" REX_FUNC(sub_824AE548) { brickband_hooks[48].hook(ctx, base); }
extern "C" REX_FUNC(sub_826D83E0) { brickband_hooks[49].hook(ctx, base); }
extern "C" REX_FUNC(sub_8270B568) { brickband_hooks[50].hook(ctx, base); }

// Its hooks in the middle of a function, set by the program before the game starts.
extern "C" __declspec(dllexport) void* brickband_midasm[9] = {};
void LRBGpuWaitHook() { reinterpret_cast<void (*)()>(brickband_midasm[0])(); }
void LRBLowFpsHook(PPCRegister& a0) { reinterpret_cast<void (*)(PPCRegister&)>(brickband_midasm[1])(a0); }
void LRBControllerPadHook(PPCRegister& a0) { reinterpret_cast<void (*)(PPCRegister&)>(brickband_midasm[2])(a0); }
void LRBJoypadWhammyHook(PPCRegister& a0, PPCRegister& a1) { reinterpret_cast<void (*)(PPCRegister&, PPCRegister&)>(brickband_midasm[3])(a0, a1); }
void LRBJoypadStrumHook(PPCRegister& a0) { reinterpret_cast<void (*)(PPCRegister&)>(brickband_midasm[4])(a0); }
void LRBShakeKickHook(PPCRegister& a0) { reinterpret_cast<void (*)(PPCRegister&)>(brickband_midasm[5])(a0); }
void LRBShakeStepHook(PPCRegister& a0) { reinterpret_cast<void (*)(PPCRegister&)>(brickband_midasm[6])(a0); }
void LRBCameraAspectHook(PPCRegister& a0, PPCRegister& a1) { reinterpret_cast<void (*)(PPCRegister&, PPCRegister&)>(brickband_midasm[7])(a0, a1); }

#pragma comment(linker, "/export:brickband_host,DATA")
#pragma comment(linker, "/export:?PPCImageConfig@@3UPPCImageInfo@rex@@B,DATA")
