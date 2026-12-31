// The controllers given to the game while it runs, under Wine or Proton only (the game's src/pad_relay.h says why).

#pragma once

namespace launcher {

// Whether this computer needs it: Wine, or --launcher_relay_pads.
bool RelaysPads();
// Before the game starts: the shared memory, and its name in the environment the game inherits.
void StartPadRelay();
// The controllers' state now, for the game; call it every few milliseconds while the game runs.
void RelayPads();
// The game ended.
void StopPadRelay();

}  // namespace launcher
