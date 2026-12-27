#pragma once
#include <cstdint>

namespace rgsp {
// GX ticks arrive after each display copy. Repeated 33 ms ticks can be the real
// cadence of a race: discarding every other image then turns 30 Hz into 15 Hz.
// Only coalesce a short catch-up burst following a stall. Never touch the VI
// timer, guest code, controller polling or the next normally spaced frame.
class Pacing {
    std::uint64_t last = 0;
    bool recovering = false;
public:
    bool next(std::uint64_t now) {
        if (!last || now <= last || now - last >= 250000000) {
            last = now;
            recovering = false;
            return true;
        }
        const auto elapsed = now - last;
        last = now;
        const bool burst = recovering && elapsed < 10000000;
        recovering = elapsed > 25000000;
        return !burst;
    }
};
}
