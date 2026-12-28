#include "rgsp_refresh.hpp"
#include "gcrt/rgsp_retrace.hpp"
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
    assert(!mode.tick(word, byte, store, false));
    assert(interval == 1 && paired == 0 && writes == 6);
    // Never undo a 30 FPS mode selected by the game itself.
    interval = paired = 2;
    assert(tick());
    assert(!mode.tick(word, byte, store, false) && writes == 6);
    pointer = 0;
    assert(!tick() && writes == 6);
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
    std::uint32_t manager = 0, section = 0;
    auto menu = [&](unsigned a) {
        if (a == 0x809bd508) return manager;
        assert(a == 0x81118000);
        return section;
    };
    for (auto bad : {0u, 0x80000000u, 0x81118001u, 0x81800000u, 0xffffffffu}) {
        manager = bad;
        assert(!Mode::menu_live(menu));
    }
    manager = 0x81118000;
    assert(!Mode::menu_live(menu));
    section = 0x81008000;
    assert(Mode::menu_live(menu));

    rgsp::PairedRetrace retrace;
    static_assert(rgsp::PairedRetrace::grace_ns < 16683350);
    std::uint32_t frame = 0xffffffffu;
    auto eligible = [&]() {
        return retrace.eligible([&](unsigned a) {
            if (a == Mode::display + 0x10) return frame;
            return word(a);
        }, byte);
    };
    assert(!eligible()); // no display
    pointer = Mode::display;
    assert(!eligible() && eligible());
    for (int n=0; n<1800; ++n) {
        ++frame;  // includes wrap
        assert(!eligible()); // allow the first field through
        assert(eligible());  // second may wait for unfinished work
    }
    interval = 1;
    assert(!eligible());
    interval = 2;
    assert(!eligible() && eligible());
    paired = 0;
    assert(!eligible());
    paired = 2;
    table = 0;
    assert(!eligible());
    table = 0x8029e3a0;
    assert(!eligible() && eligible());

    rgsp::Refresh refresh;
    std::uint64_t now = 0, drawn = 0;
    Mode::Race scene{};
    auto step = [&](unsigned frames, unsigned ticks, bool live=true) {
        now += 250000000;
        drawn += frames;
        scene.ticks += ticks;
        return refresh.update(now, drawn, scene, live);
    };
    for (int n=0; n<32; ++n) assert(!step(2,0,false)); // loading
    for (int n=0; n<50; ++n) assert(!step(15,0));
    assert(!step(4,0) && !step(4,0) && !step(15,0));
    assert(!step(10,0) && !step(10,0) && step(10,0));
    assert(!step(0,0,false) && !step(15,0)); // new menu can recover
    scene.instance = 0x8111516c;
    for (int n=0; n<50; ++n) assert(step(8,0));
    for (int n=0; n<34; ++n) assert(step(7,15));
    assert(!step(8,15)); // fourth stable sample at or after tick 480
    for (int n=0; n<100; ++n) assert(!step(15,15));
    now += 30000000000ull;
    assert(!step(0,0));
    assert(!step(13,13) && !step(15,15));
    assert(step(15,10)); // race clock slows even though frames look healthy
    for (int n=0; n<31; ++n) assert(step(8,15));
    assert(!step(8,15));
    assert(!step(12,12) && step(12,12));
    for (int n=0; n<500; ++n) assert(step(8,15));
    scene.ticks = 0;
    assert(step(8,0));
    for (int n=0; n<34; ++n) assert(step(7,15));
    assert(!step(8,15));
    for (int n=0; n<3; ++n) assert(!step(13,15));
    assert(step(13,15));
    for (int n=0; n<32; ++n) assert(step(7,14));
    for (int n=0; n<31; ++n) assert(step(8,15));
    assert(!step(8,15));
    scene.ticks = 0;
    assert(step(8,0));
    for (int n=0; n<34; ++n) assert(step(7,15));
    assert(!step(8,15));
    assert(step(8,8));
    for (int n=0; n<100; ++n) assert(step(8,15));
    scene = {};
    assert(!step(15,0));

    struct Limits {
        int aspect_width = 4, aspect_height = 3;
        struct {
            unsigned unready_link_ms = 67;
            struct { unsigned request_workers = 1; } builder_policy;
        } direct;
    } limits;
    rgsp::tune_display(limits,640,480);
    assert(limits.aspect_width == 4 && limits.aspect_height == 3);
    rgsp::tune_display(limits,720,480);
    assert(480 * limits.aspect_width / limits.aspect_height == 720);
    assert(limits.direct.unready_link_ms == 0 && limits.direct.builder_policy.request_workers == 2);
    std::puts("Kart timing guards, startup, transitions, steady state and teardown OK");
}
