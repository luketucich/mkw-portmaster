#pragma once
#include <cstdint>

namespace rgsp {
// Only the verified RMCE01 paired mode uses this return site in
// EGG::AsyncDisplay::beginFrame. One game frame spans two VI interrupts.
// The first is mid-work. Holding it would stall the game every frame.
class PairedRetrace {
    std::uint32_t frame = 0;
    bool valid = false;
public:
    static constexpr std::uint32_t wait_site = 0x8020fdb0;
    static constexpr std::uint64_t grace_ns = 10000000;
    template<class Load32, class Load8>
    bool eligible(Load32 word, Load8 byte) {
        constexpr std::uint32_t display = 0x804250cc;
        if (word(0x8029fd4c) != display || word(display + 4) != 0x8029e3a0 ||
            byte(display + 8) != 2 || byte(0x8029fd69) != 2) {
            valid = false;
            return false;
        }
        const auto current = word(display + 0x10);
        const bool same = valid && current == frame;
        frame = current;
        valid = true;
        return same;
    }
};
}
