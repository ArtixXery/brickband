// lrb - the game's code (see game_library.h).

#include "game_library.h"

#include "project.h"

#include <rex/chrono/clock.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc.h>
#include <rex/system/mmio_handler.h>
#include <rex/thread/mutex.h>

#include "../gamekit/include/rex/host.h"

#include <cmath>
#include <cstring>
#include <string>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace {

struct BrickBandHook {  // gamekit/bridge.cpp's
  uint32_t address;
  PPCFunc* original;
  PPCFunc* hook;
};

#include "game_bridge.inc"

PPCFunc* Resolve(uint32_t address) { return rex::runtime::ResolveIndirectFunction(address); }
uint64_t Timebase() { return rex::chrono::Clock::QueryGuestTickCount(); }
bool MmioStore(uint32_t address, uint32_t value) {
  return rex::runtime::MMIOHandler::global_handler()->CheckStore(address, value);
}
bool MmioLoad(uint32_t address, uint32_t* value) {
  return rex::runtime::MMIOHandler::global_handler()->CheckLoad(address, value);
}
void Lock() { rex::thread::global_critical_region::mutex().lock(); }
void Unlock() { rex::thread::global_critical_region::mutex().unlock(); }
void Trap(uint32_t type, const char* text, size_t size) {
  if (text) {
    REXCPU_DEBUG("(service trap) {}", std::string_view(text, size));
  } else {
    REXCPU_WARN("tw/td trap hit (type {})", type);
  }
}
double Fma(double a, double b, double c) { return std::fma(a, b, c); }
float Log2(float x) { return std::log2(x); }

[[noreturn]] void Stop(const wchar_t* why) {
  MessageBoxW(nullptr, (std::wstring(why) + L"\n\nOpen \"" GAME_LAUNCHER "\" and it will be prepared from your copy of the game.").c_str(),
              L"" GAME_TITLE, MB_OK | MB_ICONERROR);
  ExitProcess(3);
}

template <typename T>
T* Symbol(HMODULE library, const char* name) {
  return reinterpret_cast<T*>(GetProcAddress(library, name));
}

}  // namespace

namespace lrb {

const rex::PPCImageInfo& OpenGameLibrary() {
  static const rex::PPCImageInfo* image = [] {
    wchar_t path[MAX_PATH * 4] = {};
    GetModuleFileNameW(nullptr, path, DWORD(std::size(path)));
    std::wstring file(path);
    file = file.substr(0, file.find_last_of(L'\\') + 1) + L"lrb_game.dll";
    HMODULE library = LoadLibraryW(file.c_str());
    if (!library) Stop(L"The game's library, lrb_game.dll, is missing or cannot be opened.");
    const char* kit = Symbol<const char>(library, "brickband_kit");
    auto* host = Symbol<BrickBandHost>(library, "brickband_host");
    auto* hooks = Symbol<BrickBandHook>(library, "brickband_hooks");
    auto** midasm = Symbol<void*>(library, "brickband_midasm");
    auto* info = Symbol<const rex::PPCImageInfo>(library, "?PPCImageConfig@@3UPPCImageInfo@rex@@B");
    if (!kit || !host || !hooks || !midasm || !info || std::strcmp(kit, kKit) != 0) {
      Stop(L"The game's library, lrb_game.dll, was made for another version of this program.");
    }
    *host = {BrickBandHost::kVersion, Resolve, Timebase, MmioStore, MmioLoad, Lock, Unlock, Trap, Fma, Log2};
    for (size_t i = 0; i < std::size(kHooks); ++i) {
      if (hooks[i].address != kHooks[i].address) Stop(L"The game's library does not match this program.");
      *kHooks[i].original = hooks[i].original;
      hooks[i].hook = kHooks[i].hook;
    }
    for (const HookEntry& call : kCalls) {
      for (const PPCFuncMapping* f = info->func_mappings; f->guest != 0; ++f) {
        if (f->guest == call.address) *call.original = f->host;
      }
      if (!*call.original) Stop(L"The game's library lacks a function this program calls.");
    }
    for (size_t i = 0; i < std::size(kMidasm); ++i) midasm[i] = kMidasm[i];
    return info;
  }();
  return *image;
}

}  // namespace lrb
