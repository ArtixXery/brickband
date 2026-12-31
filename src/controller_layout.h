// lrb - a controller or the keyboard playing guitar as in Guitar Hero III (src/controller_layout.cpp).
#pragma once

#include <cstdint>

namespace lrb {

// The two triggers of a state the game has just read, for a pad on this layout in a song: pressed or not, with no travel.
// The game takes a guitar's trigger travel for its pickup selector: each fret changed the effect and opened its menu.
void SongTriggers(uint32_t user, uint8_t* triggers);

// Before the guest starts: the runtime's song buttons and its strum on each fret only while a song runs.
void InitializeControllerLayout();
// Outside a song, a controller's left stick as the D-pad: `pad` is the guest's XINPUT_GAMEPAD, big-endian.
void MenuStick(uint32_t user, uint8_t* pad);
void NoteGuitarPoll(double now);

}  // namespace lrb
