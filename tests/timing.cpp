#include "rgsp_timing.hpp"
#include <initializer_list>
#include <cassert>
#include <cstdio>

int main() {
    using Mode = rgsp::KartTiming;
    constexpr auto digest = "1b367209919fcc225c74a155dc46f29c5d64b9a2";
    assert(Mode::supports("RMCE01", 0, digest));
    assert(!Mode::supports("RMCP01", 0, digest));
    assert(!Mode::supports("RMCE01", 1, digest));
    assert(!Mode::supports("RMCE01", 0, "different executable"));

    Mode mode;
    unsigned writes = 0;
    std::uint32_t pointer = 0, table = 0;
    std::uint8_t interval = 1, paired = 0;
    auto word = [&](unsigned a) {
        if (a == 0x8029fd4c) return pointer;
        assert(a == 0x804250cc && pointer == a);
        return table;
    };
    auto byte = [&](unsigned a) -> std::uint8_t& {
        assert(a == 0x8029fd69 || a == 0x804250d4);
        return a == 0x8029fd69 ? paired : interval;
    };
    auto store = [&](unsigned a, unsigned b) { ++writes; byte(a) = b; };
    auto tick = [&] { return mode.tick(word, byte, store); };
    for (auto p : {0u, 0x804250c8u, 0x914250ccu, 0xffffffffu}) {
        pointer = p;
        assert(!tick());
    }
    pointer = 0x804250cc;
    for (auto t : {0u, 0x8029fd00u, 0x80298521u, 0xffffffffu}) {
        table = t;
        assert(!tick());
    }
    table = 0x80298520;
    interval = 0; assert(!tick());
    interval = 3; assert(!tick());
    interval = 1; paired = 99; assert(!tick());
    assert(writes == 0 && interval == 1);
    paired = 0;
    assert(tick() && paired == 2 && interval == 2 && writes == 2);
    for (int i = 0; i < 36000; ++i) assert(tick());
    assert(writes == 2);
    paired = 0;
    assert(tick() && writes == 3 && paired == 2);
    interval = 1;
    assert(tick() && writes == 4 && interval == 2);
    pointer = 0;
    assert(!tick() && writes == 4);
    std::puts("Kart timing guards, startup, transitions, steady state and teardown OK");
}
