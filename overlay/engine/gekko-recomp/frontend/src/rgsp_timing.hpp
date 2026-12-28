#pragma once
#include <cstdint>
#include <string_view>

namespace rgsp {
// RMCE01 revision 0 only. The original mode combines two calculations with
// one draw, unlike limiting the number of already submitted frames in GX.
// Timing pair documented by Nick Reynolds, Dolphin Wiki, Mario Kart Wii,
// "30 FPS in All Modes". Object layout: riidefi/mkw RKSystem and EGG::Display.
struct KartTiming {
    static constexpr std::uint32_t system = 0x8029fd00;
    static constexpr std::uint32_t display = 0x804250cc;

    static bool supports(std::string_view id, unsigned revision, std::string_view executable) {
        return id == "RMCE01" && revision == 0 &&
               executable == "1b367209919fcc225c74a155dc46f29c5d64b9a2";
    }

    // Called on the guest thread at retrace. Wait until the expected live
    // display is constructed. Never chase an arbitrary guest pointer or
    // touch a different allocation during boot, transitions or teardown.
    template<class Load32, class Load8, class Store8>
    bool tick(Load32 word, Load8 byte, Store8 store) {
        if (word(system + 0x4c) != display) return false;
        const auto table = word(display);
        if ((table & 3) || table < 0x80244d40 || table >= 0x8029fd00) return false;
        const auto interval = byte(display + 8);
        const auto paired = byte(system + 0x69);
        if ((interval != 1 && interval != 2) || paired > 2) return false;
        if (interval != 2) store(display + 8, 2);
        if (paired != 2) store(system + 0x69, 2);
        return true;
    }
};
}
