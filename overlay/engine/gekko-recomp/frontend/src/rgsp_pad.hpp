#pragma once
#include <starlet/host/pad.hpp>

namespace rgsp {
inline bool quit_pressed(const starlet::host::Gamepad& pad) {
    using namespace starlet::host;
    return pad.connected && (pad.buttons & bit(Input::start)) &&
           (pad.buttons & (bit(Input::back) | bit(Input::guide)));
}

// Without a left stick the D-pad is the stick; Select makes it the D-pad again.
inline void dpad_as_stick(starlet::host::Gamepad& pad) {
    using starlet::host::bit;
    using starlet::host::Input;
    pad.left_x = pad.left_y = 0;
    if (pad.buttons & bit(Input::back)) return;
    const auto held = [&](Input input) { return pad.buttons & bit(input) ? 1 : 0; };
    const int x = held(Input::dpad_right) - held(Input::dpad_left), y = held(Input::dpad_down) - held(Input::dpad_up);
    pad.buttons &= ~(bit(Input::dpad_up) | bit(Input::dpad_down) | bit(Input::dpad_left) | bit(Input::dpad_right));
    if (!x && !y) return;
    const int reach = x && y ? 23170 : 32767;
    pad.left_x = std::int16_t(x * reach);
    pad.left_y = std::int16_t(y * reach);
}
} // namespace rgsp
