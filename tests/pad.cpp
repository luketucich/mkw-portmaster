#include "controls_cfg.hpp"
#include "launcher_cfg.hpp"
#include "rgsp_pad.hpp"

#include <cassert>
#include <iostream>

using namespace starlet::host;
namespace gc = starlet::host::pad_button;

int main(int argc, char** argv) {
    assert(argc == 2);
    gcrt::ControlsConfig cfg;
    gcrt::LauncherConfig launcher;
    std::string warning;
    assert(gcrt::load_launcher_config("rgsp/mkw/launcher.cfg", launcher, warning));
    assert(warning.empty() && launcher.draw_rate == 30 && !launcher.show_launcher && launcher.efb_height == 480);
    assert(launcher.render_scale == 50 && !launcher.show_fps && !launcher.copy_sync && !launcher.copy_diag);
    launcher.render_scale = 100;
    assert(gcrt::save_launcher_config(argv[1], launcher, warning));
    gcrt::LauncherConfig restored;
    assert(gcrt::load_launcher_config(argv[1], restored, warning));
    assert(warning.empty() && restored.render_scale == 100 && restored.draw_rate == 30);
    assert(gcrt::load_controls_config("rgsp/mkw/controls.cfg", true, cfg, warning));
    assert(warning.empty() && cfg.dpad_as_stick == gcrt::DpadStickMode::on);
    auto sample = [&](unsigned buttons, int l2=0, int r2=0) {
        Gamepad p{};
        p.connected = true;
        p.buttons = buttons;
        p.left_trigger = l2;
        p.right_trigger = r2;
        p.left_x = 12345; // stray axis on the stickless model
        rgsp::dpad_as_stick(p);
        return to_gamecube(p, cfg.mapping);
    };
    auto a = sample(bit(Input::east) | bit(Input::dpad_left), 32767);
    assert(a.buttons == (gc::a | gc::up) && a.stick_x < -90 && !a.trigger_left);
    auto b = sample(bit(Input::dpad_right) | bit(Input::right_shoulder) | bit(Input::left_shoulder));
    assert(b.buttons == (gc::r | gc::l) && b.stick_x > 90 && b.trigger_left == 255 && b.trigger_right == 255);
    auto c = sample(bit(Input::south), 0, 32767);
    assert(c.buttons == (gc::b | gc::down) && !c.trigger_right);
    assert(sample(bit(Input::west)).buttons == gc::up);
    assert(sample(bit(Input::north)).buttons == gc::z);
    auto d = sample(bit(Input::back) | bit(Input::dpad_left));
    assert(d.buttons == gc::left && !d.stick_x);
    assert(sample(bit(Input::back) | bit(Input::dpad_down)).buttons == gc::down);
    assert(!sample(0).stick_x);
    Gamepad p{};
    p.connected = true;
    p.buttons = bit(Input::start);
    assert(!rgsp::quit_pressed(p));
    p.buttons |= bit(Input::back);
    assert(rgsp::quit_pressed(p));
    p.buttons = bit(Input::start) | bit(Input::guide);
    assert(rgsp::quit_pressed(p));
    std::cout << "RG SP controls and preset OK\n";
}
