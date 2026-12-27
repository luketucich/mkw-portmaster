#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <vector>

namespace rgsp {
// Only the sample region of indexed, streamed soundtrack files. Never change
// stream headers, seek tables, other sounds, the game image, or the save.
inline std::atomic<bool> quiet{false};
struct Region { std::uint64_t first, end; };
inline auto read_regions(std::istream& file) {
    std::vector<Region> regions;
    Region r{};
    while (file >> r.first >> r.end) {
        if (r.first >= r.end || (!regions.empty() && r.first < regions.back().end) ||
            regions.size() >= 256 || r.end > (1ull << 33)) return std::vector<Region>{};
        regions.push_back(r);
    }
    if (!file.eof()) regions.clear();
    return regions;
}
inline void filter(const std::vector<Region>& regions, std::uint64_t at, void* dst, std::size_t size) {
    const auto end = at + size;
    auto it = std::lower_bound(regions.begin(), regions.end(), at,
                               [](Region r, auto pos) { return r.end <= pos; });
    for (; it != regions.end() && it->first < end; ++it) {
        auto first = std::max(at, it->first);
        std::memset(static_cast<unsigned char*>(dst) + (first-at), 0, std::min(it->end,end)-first);
    }
}
inline void filter_music(std::uint64_t at, void* dst, std::size_t size) {
    if (!quiet.load(std::memory_order_relaxed)) return;
    static const auto ranges = [] { std::ifstream f("music.ranges"); return read_regions(f); }();
    filter(ranges, at, dst, size);
}
}
