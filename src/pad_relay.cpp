// lrb - the controllers Brick Band Launcher reads, given to the game while it finds none itself (src/pad_relay.h).

#include "pad_relay_driver.h"

#include "pad_relay.h"

#include <rex/input/input.h>
#include <rex/input/input_driver.h>
#include <rex/input/input_system.h>
#include <rex/logging.h>

#include <windows.h>
#include <xinput.h>

#include <chrono>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace lrb {
namespace {

using namespace rex;
using namespace rex::input;
using Clock = std::chrono::steady_clock;

constexpr uint32_t kFirstId = 0x42425000;  // "BBP": no other driver's

// The game's own controllers come first: how long they have to appear.
constexpr auto kPatience = std::chrono::seconds(2);

class PadRelayDriver final : public InputDriver {
 public:
  PadRelayDriver(InputSystem* system, const PadRelay* relay)
      : InputDriver(nullptr, 0), system_(system), relay_(const_cast<PadRelay*>(relay)) {}
  ~PadRelayDriver() override { UnmapViewOfFile(relay_); }

  X_STATUS Setup() override { return X_STATUS_SUCCESS; }

  // Called with the input system's lock held, before each of the game's reads.
  void EnumerateDevices(std::vector<DeviceInfo>& out) override {
    const Clock::time_point now = Clock::now();
    if (first_ == Clock::time_point()) first_ = now;
    const bool own = GameHasItsOwn();
    if (own || now - first_ < kPatience) {
      if (own && used_) REXLOG_INFO("[pad relay] the game found a controller itself: the launcher's are left out");
      if (own) used_ = false;
      return;
    }
    if (!reported_) {
      reported_ = true;
      ReportWhatWindowsSees();
    }
    for (int i = 0; i < kPadRelayPads; ++i) {
      char name[sizeof(PadRelay::Slot::name)];
      const RelayedPad pad = Read(i, name);
      if (bool(pad.connected) != seen_[i]) {
        seen_[i] = pad.connected;
        REXLOG_INFO("[pad relay] controller {} from the launcher {}: \"{}\", XInput subtype {}", i,
                    pad.connected ? "connected" : "gone", name, pad.subtype);
      }
      if (!pad.connected) continue;
      used_ = true;
      DeviceInfo info;
      info.id = static_cast<DeviceId>(kFirstId + i);
      info.name = name;
      info.subtype = pad.subtype;
      out.push_back(info);
    }
  }

  X_RESULT GetDeviceState(DeviceId id, X_INPUT_STATE* out_state) override {
    const int i = SlotOf(id);
    if (i < 0) return X_ERROR_DEVICE_NOT_CONNECTED;
    uint32_t version = 0;
    const RelayedPad pad = Read(i, nullptr, &version);
    if (!pad.connected) return X_ERROR_DEVICE_NOT_CONNECTED;
    if (out_state) {
      std::memset(out_state, 0, sizeof(*out_state));
      out_state->packet_number = version;
      Fill(pad, out_state->gamepad);
    }
    return X_ERROR_SUCCESS;
  }

  X_RESULT GetDeviceCapabilities(DeviceId id, uint32_t, X_INPUT_CAPABILITIES* out_caps) override {
    const int i = SlotOf(id);
    if (i < 0) return X_ERROR_DEVICE_NOT_CONNECTED;
    const RelayedPad pad = Read(i);
    if (!pad.connected) return X_ERROR_DEVICE_NOT_CONNECTED;
    if (out_caps) {
      std::memset(out_caps, 0, sizeof(*out_caps));
      out_caps->type = XINPUT_DEVTYPE_GAMEPAD;
      out_caps->sub_type = pad.subtype;
      out_caps->gamepad.buttons = 0xF3FF;
      out_caps->gamepad.left_trigger = 0xFF;
      out_caps->gamepad.right_trigger = 0xFF;
      out_caps->gamepad.thumb_lx = int16_t(0x7FFF);
      out_caps->gamepad.thumb_ly = int16_t(0x7FFF);
      out_caps->gamepad.thumb_rx = int16_t(0x7FFF);
      out_caps->gamepad.thumb_ry = int16_t(0x7FFF);
      out_caps->vibration.left_motor_speed = 0xFFFF;
      out_caps->vibration.right_motor_speed = 0xFFFF;
    }
    return X_ERROR_SUCCESS;
  }

  X_RESULT SetDeviceVibration(DeviceId id, X_INPUT_VIBRATION* vibration) override {
    const int i = SlotOf(id);
    if (i < 0 || !vibration) return X_ERROR_DEVICE_NOT_CONNECTED;
    relay_->slots[i].rumble = (uint32_t(uint16_t(vibration->left_motor_speed)) << 16) |
                              uint16_t(vibration->right_motor_speed);
    return X_ERROR_SUCCESS;
  }

  X_RESULT GetDeviceKeystroke(DeviceId id, uint32_t, X_INPUT_KEYSTROKE*) override {
    return SlotOf(id) < 0 ? X_ERROR_DEVICE_NOT_CONNECTED : X_ERROR_EMPTY;
  }

 private:
  static int SlotOf(DeviceId id) {
    const uint32_t slot = static_cast<uint32_t>(id) - kFirstId;
    return slot < kPadRelayPads ? int(slot) : -1;
  }

  static void Fill(const RelayedPad& pad, X_INPUT_GAMEPAD& out) {
    out.buttons = pad.buttons;
    out.left_trigger = pad.left_trigger;
    out.right_trigger = pad.right_trigger;
    out.thumb_lx = pad.lx;
    out.thumb_ly = pad.ly;
    out.thumb_rx = pad.rx;
    out.thumb_ry = pad.ry;
  }

  // A copy the launcher was not writing meanwhile. It writes for well under a microsecond; one that died halfway leaves
  // the last tries' copy.
  RelayedPad Read(int slot, char* name = nullptr, uint32_t* version = nullptr) const {
    const PadRelay::Slot& from = relay_->slots[slot];
    RelayedPad pad;
    for (int tries = 0; tries < 1000; ++tries) {
      const uint32_t before = from.version.load(std::memory_order_acquire);
      std::memcpy(&pad, &from.pad, sizeof(pad));
      if (name) {
        std::memcpy(name, from.name, sizeof(from.name));
        name[sizeof(from.name) - 1] = 0;
      }
      std::atomic_thread_fence(std::memory_order_acquire);
      if (version) *version = before;
      if (!(before & 1) && from.version.load(std::memory_order_relaxed) == before) break;
      YieldProcessor();
    }
    return pad;
  }

  // Whether another driver has a real controller, by the list as the last read left it.
  bool GameHasItsOwn() const {
    for (uint32_t user = 0; user < 4; ++user) {
      const DeviceInfo device = system_->GetActiveDevice(user);
      if (device.id != DeviceId::kInvalid && !device.synthetic && SlotOf(device.id) < 0) return true;
    }
    return false;
  }

  // For a player's log: why the game finds no controller (Windows' raw input list and XInput, asked directly).
  static void ReportWhatWindowsSees() {
    UINT count = 0;
    GetRawInputDeviceList(nullptr, &count, sizeof(RAWINPUTDEVICELIST));
    std::vector<RAWINPUTDEVICELIST> list(count);
    const UINT got = count ? GetRawInputDeviceList(list.data(), &count, sizeof(RAWINPUTDEVICELIST)) : 0;
    std::string hid;
    for (UINT i = 0; got != UINT(-1) && i < got; ++i) {
      if (list[i].dwType != RIM_TYPEHID) continue;
      RID_DEVICE_INFO info = {sizeof(info)};
      UINT size = sizeof(info);
      if (GetRawInputDeviceInfoW(list[i].hDevice, RIDI_DEVICEINFO, &info, &size) == UINT(-1)) continue;
      hid += fmt::format(" {:04X}:{:04X} (usage {:X}:{:X})", info.hid.dwVendorId, info.hid.dwProductId,
                         info.hid.usUsagePage, info.hid.usUsage);
    }
    std::string xinput = " no xinput1_4.dll";
    if (HMODULE module = LoadLibraryW(L"xinput1_4.dll")) {
      if (auto capabilities = reinterpret_cast<decltype(&XInputGetCapabilities)>(
              reinterpret_cast<void*>(GetProcAddress(module, "XInputGetCapabilities")))) {
        xinput.clear();
        for (DWORD user = 0; user < XUSER_MAX_COUNT; ++user) {
          XINPUT_CAPABILITIES caps = {};
          xinput += fmt::format(" {}", capabilities(user, 0, &caps));
        }
      }
      FreeLibrary(module);
    }
    REXLOG_INFO("[pad relay] the game finds no controller; HID devices:{}; XInput's answers for its 4 slots (0 is a "
                "controller):{}",
                hid.empty() ? " none" : hid, xinput);
  }

  InputSystem* system_;
  PadRelay* relay_;
  Clock::time_point first_;
  bool reported_ = false;
  bool used_ = false;
  bool seen_[kPadRelayPads] = {};
};

}  // namespace

void AddPadRelay(rex::system::IInputSystem* input) {
  wchar_t name[128];
  const DWORD length = GetEnvironmentVariableW(kPadRelayVariable, name, DWORD(std::size(name)));
  if (!input || length == 0 || length >= std::size(name)) return;
  HANDLE mapping = OpenFileMappingW(FILE_MAP_READ | FILE_MAP_WRITE, FALSE, name);
  void* view = mapping ? MapViewOfFile(mapping, FILE_MAP_READ | FILE_MAP_WRITE, 0, 0, sizeof(PadRelay)) : nullptr;
  const DWORD error = GetLastError();
  if (mapping) CloseHandle(mapping);
  if (!view) {
    REXLOG_WARN("[pad relay] the launcher's controllers did not open ({})", error);
    return;
  }
  auto* relay = static_cast<PadRelay*>(view);
  if (relay->magic != kPadRelayMagic) {
    REXLOG_WARN("[pad relay] the launcher is of another version: its controllers are not used");
    UnmapViewOfFile(view);
    return;
  }
  auto* system = static_cast<InputSystem*>(input);
  system->AddDriver(std::make_unique<PadRelayDriver>(system, relay));
  REXLOG_INFO("[pad relay] ready: the launcher's controllers, if the game finds none itself");
}

}  // namespace lrb
