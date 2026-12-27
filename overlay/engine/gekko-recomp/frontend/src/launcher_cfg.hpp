// Persistent launcher settings (launcher.cfg) for Mario Kart Wii PortMaster build.
#pragma once

#include <string>

namespace gcrt {

struct LauncherConfig {
    bool show_launcher = false;   // Show launcher menu on boot (hold L1 at boot to force open)
    bool half_resolution = true; // 320x240 internally at standard EFB height
    int draw_rate = 30;           // 0 = auto (60 FPS), 30 = cap rendered frames to 30 FPS
    int efb_height = 480;        // 480 or 456
    int queued_tasks = 0;        // 0 = auto/default, 1..4
    bool ios_trace = false;      // GCRT_IOS_TRACE=1
    std::string target = "mkw";  // Reserved for "mkw" vs future "retro_rewind"
    std::string path = "launcher.cfg";
};

LauncherConfig default_launcher_config();

// Load launcher.cfg into out (starting from defaults). Returns true if the file existed.
bool load_launcher_config(const std::string& path, LauncherConfig& out, std::string& warning);

// Atomically save launcher.cfg (writes path + ".tmp" then renames).
bool save_launcher_config(const std::string& path, const LauncherConfig& cfg, std::string& error);

} // namespace gcrt
