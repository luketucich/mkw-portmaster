# Third-Party Notices

This experimental Mario Kart Wii (USA/NTSC-U `RMCE01`) PortMaster package is distributed under the **GNU General Public License v3.0 (GPL-3.0)** and contains no Nintendo code, assets, or disc data.

Components and references:
- **gekko-recomp** (GPL-3.0): https://github.com/Producdevity/gekko-recomp (with modifications from https://github.com/kirklandsig/h700-ports).
- **Starlet** (GPL-3.0): https://github.com/Producdevity/starlet (with modifications from https://github.com/kirklandsig/h700-ports, plus offline `/dev/sha` and `/dev/net/kd/*`, `/dev/net/ncd/manage` services added for this build).
- **Zstandard** (BSD-3-Clause): https://github.com/facebook/zstd (linked statically via Starlet for `.rvz`/`.wia` decompression).
- **WiiCompiled** (GPL-3.0): https://github.com/patchzyy/Wiicompiled (referenced for Mario Kart Wii USA `RMCE01` layout metadata and offline NWC24/KD/NCD/`/dev/sha` IOS behavior).
- **Dolphin Emulator Project** (GPL-2.0-or-later): https://github.com/dolphin-emu/dolphin (`Data/Sys/Wii/shared2/wc24` unmodified default WiiConnect24 bootstrap tree embedded for first-run NAND seeding; no Nintendo code, keys, or game assets).
