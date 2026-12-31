// Written by scripts/make_bridge.py: do not edit.
// The program's side of the bridge (src/game_library.cpp includes it).

constexpr char kKit[] = "23f9831de7c9e09a";
PPCFunc* original_82160DB8 = nullptr;
PPCFunc* original_82193CB0 = nullptr;
PPCFunc* original_821DA4C0 = nullptr;
PPCFunc* original_8221C410 = nullptr;
PPCFunc* original_82270838 = nullptr;
PPCFunc* original_82306428 = nullptr;
PPCFunc* original_82325DF8 = nullptr;
PPCFunc* original_82369830 = nullptr;
PPCFunc* original_823CC180 = nullptr;
PPCFunc* original_82443E30 = nullptr;
PPCFunc* original_82443F88 = nullptr;
PPCFunc* original_8247FAB8 = nullptr;
PPCFunc* original_82495D60 = nullptr;
PPCFunc* original_82495E20 = nullptr;
PPCFunc* original_82496D50 = nullptr;
PPCFunc* original_82496DA0 = nullptr;
PPCFunc* original_82496F20 = nullptr;
PPCFunc* original_82498110 = nullptr;
PPCFunc* original_82498E90 = nullptr;
PPCFunc* original_82499C18 = nullptr;
PPCFunc* original_82499EA0 = nullptr;
PPCFunc* original_8249E830 = nullptr;
PPCFunc* original_8249E928 = nullptr;
PPCFunc* original_8249EA48 = nullptr;
PPCFunc* original_8249F060 = nullptr;
PPCFunc* original_8249F190 = nullptr;
PPCFunc* original_8249F4E0 = nullptr;
PPCFunc* original_824A0970 = nullptr;
PPCFunc* original_824A0A98 = nullptr;
PPCFunc* original_824A0B68 = nullptr;
PPCFunc* original_824A1000 = nullptr;
PPCFunc* original_824A1048 = nullptr;
PPCFunc* original_824A1560 = nullptr;
PPCFunc* original_824A1950 = nullptr;
PPCFunc* original_824A36D0 = nullptr;
PPCFunc* original_824A37A8 = nullptr;
PPCFunc* original_824A3A68 = nullptr;
PPCFunc* original_824A3C28 = nullptr;
PPCFunc* original_824A3DF8 = nullptr;
PPCFunc* original_824A3F80 = nullptr;
PPCFunc* original_824A8BC0 = nullptr;
PPCFunc* original_824A8D30 = nullptr;
PPCFunc* original_824A90A0 = nullptr;
PPCFunc* original_824A9D28 = nullptr;
PPCFunc* original_824AB010 = nullptr;
PPCFunc* original_824AB440 = nullptr;
PPCFunc* original_824AD2D0 = nullptr;
PPCFunc* original_824ADD98 = nullptr;
PPCFunc* original_824AE548 = nullptr;
PPCFunc* original_826D83E0 = nullptr;
PPCFunc* original_8270B568 = nullptr;
PPCFunc* call_82193718 = nullptr;
PPCFunc* call_824038D8 = nullptr;

}  // namespace

REX_EXTERN(sub_82160DB8);
extern "C" REX_FUNC(__imp__sub_82160DB8) { original_82160DB8(ctx, base); }
REX_EXTERN(sub_82193CB0);
extern "C" REX_FUNC(__imp__sub_82193CB0) { original_82193CB0(ctx, base); }
REX_EXTERN(sub_821DA4C0);
extern "C" REX_FUNC(__imp__sub_821DA4C0) { original_821DA4C0(ctx, base); }
REX_EXTERN(sub_8221C410);
extern "C" REX_FUNC(__imp__sub_8221C410) { original_8221C410(ctx, base); }
REX_EXTERN(sub_82270838);
extern "C" REX_FUNC(__imp__sub_82270838) { original_82270838(ctx, base); }
REX_EXTERN(sub_82306428);
extern "C" REX_FUNC(__imp__sub_82306428) { original_82306428(ctx, base); }
REX_EXTERN(sub_82325DF8);
extern "C" REX_FUNC(__imp__sub_82325DF8) { original_82325DF8(ctx, base); }
REX_EXTERN(sub_82369830);
extern "C" REX_FUNC(__imp__sub_82369830) { original_82369830(ctx, base); }
REX_EXTERN(sub_823CC180);
extern "C" REX_FUNC(__imp__sub_823CC180) { original_823CC180(ctx, base); }
REX_EXTERN(sub_82443E30);
extern "C" REX_FUNC(__imp__sub_82443E30) { original_82443E30(ctx, base); }
REX_EXTERN(sub_82443F88);
extern "C" REX_FUNC(__imp__sub_82443F88) { original_82443F88(ctx, base); }
REX_EXTERN(sub_8247FAB8);
extern "C" REX_FUNC(__imp__sub_8247FAB8) { original_8247FAB8(ctx, base); }
REX_EXTERN(sub_82495D60);
extern "C" REX_FUNC(__imp__sub_82495D60) { original_82495D60(ctx, base); }
REX_EXTERN(sub_82495E20);
extern "C" REX_FUNC(__imp__sub_82495E20) { original_82495E20(ctx, base); }
REX_EXTERN(sub_82496D50);
extern "C" REX_FUNC(__imp__sub_82496D50) { original_82496D50(ctx, base); }
REX_EXTERN(sub_82496DA0);
extern "C" REX_FUNC(__imp__sub_82496DA0) { original_82496DA0(ctx, base); }
REX_EXTERN(sub_82496F20);
extern "C" REX_FUNC(__imp__sub_82496F20) { original_82496F20(ctx, base); }
REX_EXTERN(sub_82498110);
extern "C" REX_FUNC(__imp__sub_82498110) { original_82498110(ctx, base); }
REX_EXTERN(sub_82498E90);
extern "C" REX_FUNC(__imp__sub_82498E90) { original_82498E90(ctx, base); }
REX_EXTERN(sub_82499C18);
extern "C" REX_FUNC(__imp__sub_82499C18) { original_82499C18(ctx, base); }
REX_EXTERN(sub_82499EA0);
extern "C" REX_FUNC(__imp__sub_82499EA0) { original_82499EA0(ctx, base); }
REX_EXTERN(sub_8249E830);
extern "C" REX_FUNC(__imp__sub_8249E830) { original_8249E830(ctx, base); }
REX_EXTERN(sub_8249E928);
extern "C" REX_FUNC(__imp__sub_8249E928) { original_8249E928(ctx, base); }
REX_EXTERN(sub_8249EA48);
extern "C" REX_FUNC(__imp__sub_8249EA48) { original_8249EA48(ctx, base); }
REX_EXTERN(sub_8249F060);
extern "C" REX_FUNC(__imp__sub_8249F060) { original_8249F060(ctx, base); }
REX_EXTERN(sub_8249F190);
extern "C" REX_FUNC(__imp__sub_8249F190) { original_8249F190(ctx, base); }
REX_EXTERN(sub_8249F4E0);
extern "C" REX_FUNC(__imp__sub_8249F4E0) { original_8249F4E0(ctx, base); }
REX_EXTERN(sub_824A0970);
extern "C" REX_FUNC(__imp__sub_824A0970) { original_824A0970(ctx, base); }
REX_EXTERN(sub_824A0A98);
extern "C" REX_FUNC(__imp__sub_824A0A98) { original_824A0A98(ctx, base); }
REX_EXTERN(sub_824A0B68);
extern "C" REX_FUNC(__imp__sub_824A0B68) { original_824A0B68(ctx, base); }
REX_EXTERN(sub_824A1000);
extern "C" REX_FUNC(__imp__sub_824A1000) { original_824A1000(ctx, base); }
REX_EXTERN(sub_824A1048);
extern "C" REX_FUNC(__imp__sub_824A1048) { original_824A1048(ctx, base); }
REX_EXTERN(sub_824A1560);
extern "C" REX_FUNC(__imp__sub_824A1560) { original_824A1560(ctx, base); }
REX_EXTERN(sub_824A1950);
extern "C" REX_FUNC(__imp__sub_824A1950) { original_824A1950(ctx, base); }
REX_EXTERN(sub_824A36D0);
extern "C" REX_FUNC(__imp__sub_824A36D0) { original_824A36D0(ctx, base); }
REX_EXTERN(sub_824A37A8);
extern "C" REX_FUNC(__imp__sub_824A37A8) { original_824A37A8(ctx, base); }
REX_EXTERN(sub_824A3A68);
extern "C" REX_FUNC(__imp__sub_824A3A68) { original_824A3A68(ctx, base); }
REX_EXTERN(sub_824A3C28);
extern "C" REX_FUNC(__imp__sub_824A3C28) { original_824A3C28(ctx, base); }
REX_EXTERN(sub_824A3DF8);
extern "C" REX_FUNC(__imp__sub_824A3DF8) { original_824A3DF8(ctx, base); }
REX_EXTERN(sub_824A3F80);
extern "C" REX_FUNC(__imp__sub_824A3F80) { original_824A3F80(ctx, base); }
REX_EXTERN(sub_824A8BC0);
extern "C" REX_FUNC(__imp__sub_824A8BC0) { original_824A8BC0(ctx, base); }
REX_EXTERN(sub_824A8D30);
extern "C" REX_FUNC(__imp__sub_824A8D30) { original_824A8D30(ctx, base); }
REX_EXTERN(sub_824A90A0);
extern "C" REX_FUNC(__imp__sub_824A90A0) { original_824A90A0(ctx, base); }
REX_EXTERN(sub_824A9D28);
extern "C" REX_FUNC(__imp__sub_824A9D28) { original_824A9D28(ctx, base); }
REX_EXTERN(sub_824AB010);
extern "C" REX_FUNC(__imp__sub_824AB010) { original_824AB010(ctx, base); }
REX_EXTERN(sub_824AB440);
extern "C" REX_FUNC(__imp__sub_824AB440) { original_824AB440(ctx, base); }
REX_EXTERN(sub_824AD2D0);
extern "C" REX_FUNC(__imp__sub_824AD2D0) { original_824AD2D0(ctx, base); }
REX_EXTERN(sub_824ADD98);
extern "C" REX_FUNC(__imp__sub_824ADD98) { original_824ADD98(ctx, base); }
REX_EXTERN(sub_824AE548);
extern "C" REX_FUNC(__imp__sub_824AE548) { original_824AE548(ctx, base); }
REX_EXTERN(sub_826D83E0);
extern "C" REX_FUNC(__imp__sub_826D83E0) { original_826D83E0(ctx, base); }
REX_EXTERN(sub_8270B568);
extern "C" REX_FUNC(__imp__sub_8270B568) { original_8270B568(ctx, base); }
extern "C" REX_FUNC(sub_82193718) { call_82193718(ctx, base); }
extern "C" REX_FUNC(sub_824038D8) { call_824038D8(ctx, base); }
void LRBGpuWaitHook();
void LRBLowFpsHook(PPCRegister&);
void LRBControllerPadHook(PPCRegister&);
void LRBJoypadWhammyHook(PPCRegister&, PPCRegister&);
void LRBJoypadStrumHook(PPCRegister&);
void LRBShakeKickHook(PPCRegister&);
void LRBShakeStepHook(PPCRegister&);
void LRBCameraAspectHook(PPCRegister&, PPCRegister&);

namespace {

struct HookEntry {
  uint32_t address;
  PPCFunc** original;
  PPCFunc* hook;
};
const HookEntry kHooks[] = {
    {0x82160DB8, &original_82160DB8, sub_82160DB8},
    {0x82193CB0, &original_82193CB0, sub_82193CB0},
    {0x821DA4C0, &original_821DA4C0, sub_821DA4C0},
    {0x8221C410, &original_8221C410, sub_8221C410},
    {0x82270838, &original_82270838, sub_82270838},
    {0x82306428, &original_82306428, sub_82306428},
    {0x82325DF8, &original_82325DF8, sub_82325DF8},
    {0x82369830, &original_82369830, sub_82369830},
    {0x823CC180, &original_823CC180, sub_823CC180},
    {0x82443E30, &original_82443E30, sub_82443E30},
    {0x82443F88, &original_82443F88, sub_82443F88},
    {0x8247FAB8, &original_8247FAB8, sub_8247FAB8},
    {0x82495D60, &original_82495D60, sub_82495D60},
    {0x82495E20, &original_82495E20, sub_82495E20},
    {0x82496D50, &original_82496D50, sub_82496D50},
    {0x82496DA0, &original_82496DA0, sub_82496DA0},
    {0x82496F20, &original_82496F20, sub_82496F20},
    {0x82498110, &original_82498110, sub_82498110},
    {0x82498E90, &original_82498E90, sub_82498E90},
    {0x82499C18, &original_82499C18, sub_82499C18},
    {0x82499EA0, &original_82499EA0, sub_82499EA0},
    {0x8249E830, &original_8249E830, sub_8249E830},
    {0x8249E928, &original_8249E928, sub_8249E928},
    {0x8249EA48, &original_8249EA48, sub_8249EA48},
    {0x8249F060, &original_8249F060, sub_8249F060},
    {0x8249F190, &original_8249F190, sub_8249F190},
    {0x8249F4E0, &original_8249F4E0, sub_8249F4E0},
    {0x824A0970, &original_824A0970, sub_824A0970},
    {0x824A0A98, &original_824A0A98, sub_824A0A98},
    {0x824A0B68, &original_824A0B68, sub_824A0B68},
    {0x824A1000, &original_824A1000, sub_824A1000},
    {0x824A1048, &original_824A1048, sub_824A1048},
    {0x824A1560, &original_824A1560, sub_824A1560},
    {0x824A1950, &original_824A1950, sub_824A1950},
    {0x824A36D0, &original_824A36D0, sub_824A36D0},
    {0x824A37A8, &original_824A37A8, sub_824A37A8},
    {0x824A3A68, &original_824A3A68, sub_824A3A68},
    {0x824A3C28, &original_824A3C28, sub_824A3C28},
    {0x824A3DF8, &original_824A3DF8, sub_824A3DF8},
    {0x824A3F80, &original_824A3F80, sub_824A3F80},
    {0x824A8BC0, &original_824A8BC0, sub_824A8BC0},
    {0x824A8D30, &original_824A8D30, sub_824A8D30},
    {0x824A90A0, &original_824A90A0, sub_824A90A0},
    {0x824A9D28, &original_824A9D28, sub_824A9D28},
    {0x824AB010, &original_824AB010, sub_824AB010},
    {0x824AB440, &original_824AB440, sub_824AB440},
    {0x824AD2D0, &original_824AD2D0, sub_824AD2D0},
    {0x824ADD98, &original_824ADD98, sub_824ADD98},
    {0x824AE548, &original_824AE548, sub_824AE548},
    {0x826D83E0, &original_826D83E0, sub_826D83E0},
    {0x8270B568, &original_8270B568, sub_8270B568},
};
const HookEntry kCalls[] = {
    {0x82193718, &call_82193718, nullptr},
    {0x824038D8, &call_824038D8, nullptr},
};
void* const kMidasm[] = {
    reinterpret_cast<void*>(&LRBGpuWaitHook),
    reinterpret_cast<void*>(&LRBLowFpsHook),
    reinterpret_cast<void*>(&LRBControllerPadHook),
    reinterpret_cast<void*>(&LRBJoypadWhammyHook),
    reinterpret_cast<void*>(&LRBJoypadStrumHook),
    reinterpret_cast<void*>(&LRBShakeKickHook),
    reinterpret_cast<void*>(&LRBShakeStepHook),
    reinterpret_cast<void*>(&LRBCameraAspectHook),
};
