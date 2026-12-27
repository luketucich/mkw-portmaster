// Editable GameCube control mapping loader/saver (controls.cfg) for gcrt frontends.
#pragma once

#include <starlet/host/pad.hpp>

#include <cstdint>
#include <string>

namespace gcrt {

enum class DpadStickMode : std::uint8_t {
    auto_mode,  // Follow ANALOG_STICKS=0 or unbound left stick (default)
    on,         // Always map D-pad to the main stick (Select restores D-pad)
    off,        // Never map D-pad to the main stick
};

enum class AnalogMode : std::uint8_t {
    auto_mode,  // L: full when pressed; R: full if a non-R2 input is bound
    full,       // Analog trigger reads 255 whenever its digital button is held
    axis,       // Analog trigger comes only from the hardware trigger axis
};

struct ControlsConfig {
    starlet::host::GameCubeMapping mapping{};
    DpadStickMode dpad_as_stick = DpadStickMode::auto_mode;
    AnalogMode l_analog = AnalogMode::auto_mode;
    AnalogMode r_analog = AnalogMode::auto_mode;
    float stick_deadzone = 0.12f;
    std::int16_t trigger_threshold = 24000;
    bool loaded_from_file = false;
    std::string path = "controls.cfg";
};

// Build default mapping matching frontend.cpp's standard or gamecube_by_label layout.
ControlsConfig default_controls_config(bool by_label);

// Recompute dead_zone, trigger_threshold, and trigger_left/right flags from the fields above.
void apply_controls_derived(ControlsConfig& cfg);

// Canonical short name for a single handheld input (e.g. "east", "l1", "r2", "dpup").
const char* input_token(starlet::host::Input input);

// Human-friendly name for on-screen display (e.g. "EAST(A)", "L1", "R2", "D-UP").
const char* input_label(starlet::host::Input input);

// Format a bitmask of Input values as a comma-separated list (or "none").
std::string format_inputs(std::uint32_t mask);

// Compact single-line summary for log.txt.
std::string controls_summary(const ControlsConfig& cfg);

// Load controls.cfg into out (starting from defaults). Returns true if the file existed.
// Unknown tokens are skipped and reported in warning (non-fatal).
bool load_controls_config(const std::string& path, bool by_label, ControlsConfig& out, std::string& warning);

// Atomically save controls.cfg (writes path + ".tmp" then renames).
bool save_controls_config(const std::string& path, const ControlsConfig& cfg, std::string& error);

// Access a GameCube button bitmask by index 0..11:
// A, B, X, Y, L, R, Z, START, D-UP, D-DOWN, D-LEFT, D-RIGHT.
std::uint32_t& button_slot(starlet::host::GameCubeMapping& m, int index);
std::uint32_t button_slot(const starlet::host::GameCubeMapping& m, int index);

// Logical menu actions derived from the active ControlsConfig (with safe fallbacks when unbound).
struct MenuNav {
    std::uint32_t confirm = 0;
    std::uint32_t back = 0;
    std::uint32_t clear = 0;
    std::uint32_t save = 0;
    std::uint32_t up = 0;
    std::uint32_t down = 0;
    std::uint32_t left = 0;
    std::uint32_t right = 0;
};

MenuNav menu_nav_from_config(const ControlsConfig& cfg);
const char* short_input_label(starlet::host::Input input);
std::string short_bind_label(std::uint32_t mask);

} // namespace gcrt
