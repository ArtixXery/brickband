// The controllers given to the game while it runs (pad_relay.h).

#include "pad_relay.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstring>
#include <cwchar>
#include <string>

#include "../src/pad_relay.h"
#include "controllers.h"
#include "launcher_log.h"

namespace launcher {
namespace {

HANDLE g_mapping = nullptr;
lrb::PadRelay* g_relay = nullptr;
SDL_JoystickID g_slots[lrb::kPadRelayPads] = {};
uint32_t g_rumble[lrb::kPadRelayPads] = {};

// --launcher_relay_pads=test: a controller only this process has, pressing Start and A by turns (the Deck's case, on a
// computer without a controller).
SDL_JoystickID g_test_pad = 0;
bool g_test = false;

uint8_t Subtype(SDL_JoystickID id) {
  const SDL_GUID guid = SDL_GetJoystickGUIDForID(id);
  // SDL's XInput driver signs its GUIDs 'x', followed by the controller's subtype.
  return guid.data[14] == 'x' && guid.data[15] ? guid.data[15] : 1;
}

int16_t Up(int16_t down) { return int16_t(~down); }  // SDL's sticks point down, XInput's up

lrb::RelayedPad ReadPad(SDL_Gamepad* gamepad, SDL_JoystickID id) {
  constexpr struct {
    SDL_GamepadButton from;
    uint16_t to;
  } kButtons[] = {{SDL_GAMEPAD_BUTTON_DPAD_UP, 0x0001},       {SDL_GAMEPAD_BUTTON_DPAD_DOWN, 0x0002},
                  {SDL_GAMEPAD_BUTTON_DPAD_LEFT, 0x0004},     {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, 0x0008},
                  {SDL_GAMEPAD_BUTTON_START, 0x0010},         {SDL_GAMEPAD_BUTTON_BACK, 0x0020},
                  {SDL_GAMEPAD_BUTTON_LEFT_STICK, 0x0040},    {SDL_GAMEPAD_BUTTON_RIGHT_STICK, 0x0080},
                  {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, 0x0100}, {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, 0x0200},
                  {SDL_GAMEPAD_BUTTON_SOUTH, 0x1000},         {SDL_GAMEPAD_BUTTON_EAST, 0x2000},
                  {SDL_GAMEPAD_BUTTON_WEST, 0x4000},          {SDL_GAMEPAD_BUTTON_NORTH, 0x8000}};
  lrb::RelayedPad pad;
  pad.connected = 1;
  pad.subtype = Subtype(id);
  for (const auto& button : kButtons) {
    if (SDL_GetGamepadButton(gamepad, button.from)) pad.buttons |= button.to;
  }
  auto trigger = [&](SDL_GamepadAxis axis) {
    return uint8_t(std::max<int>(SDL_GetGamepadAxis(gamepad, axis), 0) >> 7);
  };
  pad.left_trigger = trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
  pad.right_trigger = trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
  pad.lx = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX);
  pad.ly = Up(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY));
  pad.rx = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTX);
  pad.ry = Up(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTY));
  return pad;
}

void Write(int slot, const lrb::RelayedPad& pad, const char* name) {
  lrb::PadRelay::Slot& to = g_relay->slots[slot];
  if (std::memcmp(&to.pad, &pad, sizeof(pad)) == 0) return;
  const uint32_t version = to.version.load(std::memory_order_relaxed);
  to.version.store(version + 1, std::memory_order_relaxed);
  std::atomic_thread_fence(std::memory_order_release);
  std::memcpy(&to.pad, &pad, sizeof(pad));
  if (name) SDL_strlcpy(to.name, name, sizeof(to.name));
  to.version.store(version + 2, std::memory_order_release);
}

void PressTestPad() {
  SDL_Joystick* joystick = SDL_GetJoystickFromID(g_test_pad);
  if (!joystick) return;
  const Uint64 beat = SDL_GetTicks() / 1000;
  const bool held = SDL_GetTicks() % 1000 < 150;
  SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_START, held && beat % 4 == 0);
  SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_SOUTH, held && beat % 4 == 2);
}

}  // namespace

bool RelaysPads() {
  static const bool relays = [] {
    if (const wchar_t* option = std::wcsstr(GetCommandLineW(), L"--launcher_relay_pads")) {
      g_test = std::wcsncmp(option, L"--launcher_relay_pads=test", 26) == 0;
      return true;
    }
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    return ntdll && GetProcAddress(ntdll, "wine_get_version") != nullptr;
  }();
  return relays;
}

void StartPadRelay() {
  StopPadRelay();
  const std::wstring name = L"Local\\BrickBandPads" + std::to_wstring(GetCurrentProcessId());
  g_mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(lrb::PadRelay), name.c_str());
  void* view = g_mapping ? MapViewOfFile(g_mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(lrb::PadRelay)) : nullptr;
  if (!view) {
    Log("the controllers' relay did not start (%lu)", GetLastError());
    StopPadRelay();
    return;
  }
  g_relay = static_cast<lrb::PadRelay*>(view);  // zeros, as Windows gives it
  // Read while the game's window has the focus.
  SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
  if (g_test && !g_test_pad) {
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    desc.name = "Test controller";
    g_test_pad = SDL_AttachVirtualJoystick(&desc);
    OpenControllers();
  }
  RelayPads();
  g_relay->magic = lrb::kPadRelayMagic;
  SetEnvironmentVariableW(lrb::kPadRelayVariable, name.c_str());
  Log("the controllers are read here for the game");
}

void RelayPads() {
  if (!g_relay) return;
  if (g_test_pad) PressTestPad();
  SDL_UpdateGamepads();
  int count = 0;
  SDL_JoystickID* pads = Gamepads(&count);
  // A controller keeps its place while it is connected.
  for (int slot = 0; slot < lrb::kPadRelayPads; ++slot) {
    if (g_slots[slot] && std::find(pads, pads + count, g_slots[slot]) == pads + count) {
      Log("controller %d of the game's is gone", slot);
      g_slots[slot] = 0;
      Write(slot, lrb::RelayedPad{}, nullptr);
    }
  }
  for (int i = 0; i < count; ++i) {
    if (std::find(std::begin(g_slots), std::end(g_slots), pads[i]) != std::end(g_slots)) continue;
    auto* free_slot = std::find(std::begin(g_slots), std::end(g_slots), SDL_JoystickID(0));
    if (free_slot == std::end(g_slots)) break;
    if (!SDL_GetGamepadFromID(pads[i])) OpenControllers();
    if (!SDL_GetGamepadFromID(pads[i])) continue;
    *free_slot = pads[i];
    const char* name = SDL_GetGamepadNameForID(pads[i]);
    Log("controller %d of the game's: %s", int(free_slot - g_slots), name ? name : "?");
  }
  SDL_free(pads);
  for (int slot = 0; slot < lrb::kPadRelayPads; ++slot) {
    SDL_Gamepad* gamepad = g_slots[slot] ? SDL_GetGamepadFromID(g_slots[slot]) : nullptr;
    if (!gamepad) continue;
    const char* name = SDL_GetGamepadName(gamepad);
    Write(slot, ReadPad(gamepad, g_slots[slot]), name ? name : "Controller");
    const uint32_t rumble = g_relay->slots[slot].rumble;
    if (rumble != g_rumble[slot]) {
      g_rumble[slot] = rumble;
      SDL_RumbleGamepad(gamepad, Uint16(rumble >> 16), Uint16(rumble), rumble ? 10'000 : 0);
    }
  }
}

void StopPadRelay() {
  if (g_relay) {
    for (SDL_JoystickID id : g_slots) {
      if (SDL_Gamepad* gamepad = id ? SDL_GetGamepadFromID(id) : nullptr) SDL_RumbleGamepad(gamepad, 0, 0, 0);
    }
    UnmapViewOfFile(g_relay);
    g_relay = nullptr;
    SDL_ResetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS);
  }
  if (g_mapping) CloseHandle(g_mapping);
  g_mapping = nullptr;
  if (g_test_pad) SDL_DetachVirtualJoystick(g_test_pad);
  g_test_pad = 0;
  std::fill(std::begin(g_slots), std::end(g_slots), 0);
  std::fill(std::begin(g_rumble), std::end(g_rumble), 0);
  SetEnvironmentVariableW(lrb::kPadRelayVariable, nullptr);
}

}  // namespace launcher
