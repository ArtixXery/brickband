// lrb - the game's side of the launcher's controllers (src/pad_relay.h, src/pad_relay.cpp).

#pragma once

namespace rex::system {
class IInputSystem;
}

namespace lrb {

// Adds the launcher's controllers to the game's, if the launcher offers them. Before the window is attached.
void AddPadRelay(rex::system::IInputSystem* input);

}  // namespace lrb
