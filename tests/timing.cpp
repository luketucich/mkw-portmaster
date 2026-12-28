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
        // Layout observed on a live RMCE01 display. Reading the flags
        // as a vtable used to silently disable the mode during every race.
        assert(pointer == 0x804250cc);
        if (a == pointer) return 0x01000000u;
        assert(a == 0x804250d0);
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
    for (auto t : {0u, 0x8029fd00u, 0x80298521u, 0x80298520u, 0x8029e3a4u, 0xffffffffu}) {
        table = t;
        assert(!tick());
    }
    table = 0x8029e3a0;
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
    std::uint32_t race = 0, type = 0, stage = 0;
    auto sample = [&](unsigned a) {
        if (a == 0x809b8f70) return race;
        assert(race == 0x8111516c);
        if (a == race) return type;
        if (a == race + 0x28) return stage;
        assert(a == race + 0x20);
        return 1116u;
    };
    for (auto bad : {0u, 0x8111516du, 0x817fffd8u, 0x90000100u, 0xffffffffu}) {
        race = bad;
        assert(!Mode::race_ticks(sample));
    }
    race = 0x8111516c;
    stage = 2;
    assert(!Mode::race_ticks(sample));
    type = 0x808aeca0;
    assert(Mode::race_ticks(sample) == 1116);
    for (auto n : {0u, 1u, 3u, 4u}) {
        stage = n;
        assert(!Mode::race_ticks(sample));
    }
    std::puts("Kart timing guards, startup, transitions, steady state and teardown OK");
}
