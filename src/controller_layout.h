// lrb - a controller or the keyboard playing guitar as in Guitar Hero III (src/controller_layout.cpp).
#pragma once

namespace lrb {

// Before the guest starts: the runtime's song buttons and its strum on each fret only while a song runs.
void InitializeControllerLayout();
void NoteGuitarPoll(double now);

}  // namespace lrb
