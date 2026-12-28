#pragma once
#include "rgsp_timing.hpp"

namespace rgsp {
// Pick between the two existing drawing cadences. Never change VI speed.
// Race time comes from live simulation ticks, not the FPS counter.
class Refresh {
    using U64 = std::uint64_t;
    using Race = KartTiming::Race;
    bool paired = false, tried = false;
    unsigned pressure = 0, settled = 0;
    U64 since = 0, frames = 0, previous = 0;
    std::uint32_t race = 0, ticks = 0;

public:
    bool update(U64 now, U64 drawn, Race r, bool menu_live) {
        const bool changed = race != r.instance || (ticks && r.ticks < ticks);
        if (changed) {
            race = r.instance;
            paired = race != 0;
            tried = false;
        }
        // Discard an interval spanning pause, a counter reset or a new scene.
        if (changed || (!race && !menu_live) || !previous || now <= previous || now-previous >= 500000000 ||
            drawn < frames || (r.ticks && !ticks)) {
            since = previous = now;
            ticks = r.ticks;
            frames = drawn;
            pressure = settled = 0;
            return paired;
        }
        previous = now;
        if (race && !r.ticks) return true; // intro, starting grid, finish

        const auto elapsed = now - since;
        if (elapsed < 250000000) return paired;
        const double dt = elapsed * 1e-9;
        const double fps = (drawn - frames)/dt;
        const double speed = (r.ticks - ticks)/dt;
        since = now;
        frames = drawn;
        ticks = r.ticks;

        if (paired) {
            // Protect the launch and densely packed first corner. Test 60
            // only once per race after several consecutive on-time windows.
            if (!race || tried || ticks < 480) return true;
            settled = (speed >= 54 && fps >= 26) ? settled+1 : 0;
            if (settled >= 4) {
                tried = true;
                paired = false;
                pressure = 0;
            }
        } else {
            // Ignore brief menu loading gaps. In a race, respond to one
            // bad quarter-second or two marginal windows. Latch the
            // fallback through the race instead of surging every few seconds.
            const double rate = race && speed < fps ? speed : fps;
            pressure = rate < 56 ? pressure+1 : 0;
            if (race ? (rate < 50 || pressure >= 2) : pressure >= 3) {
                paired = true;
                tried = true;
            }
        }
        return paired;
    }
};

template<class Limits>
void tune_display(Limits& limits, int width, int height) {
    if (width == 720 && height == 480) {
        limits.aspect_width = 3;
        limits.aspect_height = 2;
    }
    // A queued shader used to move to the display thread after 67 ms.
    // Keep both existing low-priority workers available for first visits.
    limits.direct.unready_link_ms = 0;
    limits.direct.builder_policy.request_workers = 2;
}
}
