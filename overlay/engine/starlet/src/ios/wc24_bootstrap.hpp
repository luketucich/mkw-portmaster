// SPDX-License-Identifier: GPL-2.0-or-later
// Dolphin Emulator's default WiiConnect24 bootstrap tree (Data/Sys/Wii/shared2/wc24).
#pragma once
#include <cstddef>
#include <cstdint>

namespace starlet::ios {
struct BootstrapFile {
    const char* nand_path;
    const std::uint8_t* data;
    std::size_t size;
};
const BootstrapFile* wc24_bootstrap_files(std::size_t& count);
} // namespace starlet::ios
