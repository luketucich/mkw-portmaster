#pragma once
#include <cstdint>

namespace rgsp {
// Called at a display-copy boundary, never inside a draw. Leave the VI clock,
// controller polling and simulation alone. Drop only renderer work when late.
class Pacing {
    std::uint64_t last = 0;
    unsigned frames = 0, late = 0, healthy = 0;
    unsigned interval = 0, until_skip = 0;
public:
    bool next(std::uint64_t now) {
        if (!last || now <= last || now-last > 250000000) {
            last = now;
            frames = late = healthy = interval = until_skip = 0;
            return true;
        }
        const auto elapsed = now-last;
        last = now;
        late += elapsed > 21500000;
        if (++frames == 12) {
            // One shader stall or a little vsync jitter needn't change cadence.
            // Spend alternate frames on simulation after sustained misses.
            if (late >= 4) {
                interval = 2;
                healthy = 0;
            } else if (late <= 1 && interval && ++healthy >= 4) {
                // Probe full rate gradually when leaving a busy scene.
                interval = interval == 2 ? 4 : 0;
                healthy = 0;
            } else if (late > 1) {
                healthy = 0;
            }
            frames = late = 0;
        }
        if (!interval) return true;
        if (until_skip) {
            --until_skip;
            return true;
        }
        until_skip = interval - 1;
        return false;
    }
};
}
