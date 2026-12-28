# Mario Kart Wii for Anbernic RG SP (2026)

Experimental fork of [squanto00/mkw-portmaster](https://github.com/squanto00/mkw-portmaster) for the stickless [RG SP](https://anbernic.com/products/rg-sp), with BaseOS 1.7.2 and spruceOS 4.7.0. Targets the H700 Cortex-A53, Mali-G31 MP2, 1 GB RAM and 720×480 panel. This fork does not include a game, ROM, save, keys or unlocks.

**Test status** — Includes [upstream beta 13](https://github.com/squanto00/mkw-portmaster/releases/tag/v0.1.0-beta.13) fixes for MEM2, texture copies and license detection. No completed RG SP race has been verified. Menu FPS cannot establish race performance.

## First test

1. Extract the RG SP build artifact’s inner `mkw.zip` into `Roms/ports` on TF2. Keep the launcher next to its `mkw` directory. For an update, back up the whole existing directory first, including saves and settings.
2. Put one US Mario Kart Wii disc dump (RMCE01, RVZ with Zstandard compression) into `Roms/ports/mkw/baserom/`. The launcher checks the region. First boot compiles the game on the handheld. Leave the lid open.
3. Open **Ports → Mario Kart Wii**. The game uses its own save system. Wait for any save to finish before exiting. Back up `mkw/saves` before an upgrade. Do not assume closing the lid creates a save state.

On the four-game shelf, **A** targets 30 FPS with two game updates per picture in menus and races. **X → A** adds a live counter. **X → R1** selects the previous 30 FPS renderer with the counter. **X → L1** optionally tests adaptive 60/30 with slowdown protection. Each shortcut lasts one launch. In-game controls stay the same.

| Input | Default action |
| --- | --- |
| D-pad | Steer or navigate |
| A / B | Accelerate / brake |
| R1 / L1 | Drift / item |
| L2 or Y / R2 | Wheelie or upward trick / cancel wheelie or downward trick |
| X | Look back |
| Hold Select + D-pad | Original GameCube D-pad for directional tricks |
| Start | Pause |
| Select + Start | Request exit during gameplay |
| Hold L1 while launching | Open settings |
| Hold Select + L1 + R1 in game | Remap buttons |

The D-pad sends full steering input. It cannot provide all the angles of a physical analog stick. Use Manual drift. Original progression applies to Funky Kong and the Flame Runner.

When a phone audio receiver provides the private local transport socket, the existing **M + R1 / L1 / X** shortcuts request next, previous or play/pause through that receiver. If unavailable, the existing Connect controls still work.

## Tune and verify

On a 720×480 RG SP the renderer scales the whole 320×240 image to the panel. This stretches the picture 12.5% horizontally and keeps the HUD in view. Other displays keep their existing aspect ratio.

The default keeps a fixed cadence and never tests 60 during a race. The separate GX cap is disabled in paired mode because it discards every other picture. On the second video field of a frame, the runtime can give a late game update up to 10 ms to reach its display wait. The next interrupt stays on the original clock. The first video field runs normally.

The optional adaptive trial targets 60 FPS in menus and switches to two game updates per draw if the menu falls behind. It protects the starting grid at 30 FPS, checks for steady race progress and tries 60. If rendering or game updates fall behind, it returns to 30. After a mild slowdown it retries once after at least eight seconds of stable racing. A busy course can still slow down. The mode uses the [NTSC-U timing pair documented by Nick Reynolds](https://wiki.dolphin-emu.org/index.php?title=Mario_Kart_Wii#30_FPS_in_All_Modes) and the [RKSystem frame loop](https://github.com/riidefi/mkw/blob/78572c95c41dbf6cbb7dd251a567e538560ce1d8/src/host_system/RKSystem.cpp). It operates only on the matching retail executable and initialized display in memory. No disc or save edits are required.

Default and adaptive modes use native ARM64 matrix and vector operations, skip redundant guest cache loops, and omit race bloom to reduce texture traffic. The previous mode retains the original graphics, math and timing path. The first accelerated launch builds a separate translation cache.

On spruceOS with libjpeg.so.8, the first run builds a separate translation cache for native menu previews. The original decoder handles unsupported frames. Set `RGSP_LEGACY_VIDEO=1` to reuse the original decoder and cache. Background workers build new shaders, so some effects may appear late on a first visit.

Check `Cadence:` for target changes and `Movies so far:` for decoder counts. Look for `Race:` readings near 60 updates per second at either draw rate. They count game updates over wall time, so a pause will lower the reading. Compare 30 seconds of the race timer with a stopwatch after the countdown. Display rate alone cannot confirm game speed. Leave the separate GX frame cap on Auto to avoid dropping additional draws. Hold L1 at launch, open Settings and select **Render Quality → 1x** for 640×480. Change **Frame Rate Cap** separately. Select **Save & Back**. The game still controls simulation timing. The launcher leaves CPU and GPU policy to spruceOS.

The build also produces a separate ARM64 nsmbw executable using the unmodified H700 sources and BaseOS-compatible toolchain. It requires a US revision 2 disc and its own launcher.

Check a fresh license first. If that succeeds, use the same Time Trial course, bike and inputs for each run. Warm up once for shader compilation, then compare equal stretches of racing. Verify a trick, a wheelie and cancellation, a drift exit, audio and save persistence after a clean exit. Check `mkw/log.txt` before relaunching. The previous session is kept in `mkw/log.prev.txt`. Compare the periodic `perf:` lines for drawn FPS and fields/second, and the `pacing:` lines for stalls. A menu-only run, a clock readout or an emulator smoke test cannot establish playability.

## Build

Use the manual [build workflow](https://github.com/luketucich/mkw-portmaster/actions/workflows/build-release.yml) with the release tag **blank** for an artifact only. The workflow uses the Ubuntu 22.04 ARM64 cross libraries to match BaseOS glibc 2.35. It checks control translation, saved settings, launcher paths, ARM64 compilation, runtime symbol versions, and startup under QEMU with stub graphics libraries. The QEMU test stops at the usage message. It has no game or physical display.

The pinned H700 engine lives under `work/h700-ports` after the first build. Run `bash tests/check.sh` for host tests with the libjpeg development headers installed. Package inputs are allowlisted in `scripts/build.sh`. Never add personal game data or logs to Git.

---

<details>
<summary>Original MiniLoong documentation and credits (different build and controls)</summary>

# Mario Kart Wii — PortMaster (`gekko-recomp` + `Starlet`)

> **Status: Beta pre-release (`v0.1.0-beta.6`).** Boots on **MiniLoong Pocket 1** (RK3566, Mali-G52, 1 GB RAM, **dArkOS**), translates `main.dol` + `StaticR.rel` directly on the handheld, creates saves cleanly (`rksys.dat` / `shared2/wc24` / `RFL_Res.dat`), holds steady `59.9 fps` in menus, and ships a built-in fullscreen GLES 3.1 Launcher & button remapper whose saved mappings apply to both gameplay and menus. In-race performance and the license-creation crash are actively being diagnosed on hardware.

A native Linux AArch64 PortMaster package for **Mario Kart Wii (USA / NTSC-U, `RMCE01`)** built on **`gekko-recomp`** + **`Starlet`**, with offline IOS services and layout metadata cross-referenced with **`WiiCompiled`**.

> **Legal notice:** This repository and its releases contain **no Nintendo code, game assets, keys, BIOS dumps, or disc images**. You must supply your own legally dumped copy of Mario Kart Wii (`RMCE01`), converted to `.rvz` (Zstandard) in Dolphin.

---

## Features

- **Native AArch64 static/ahead-of-time recompilation** — translates your disc's `main.dol` (9,302 functions in ~9 s, ~74 MiB peak RSS on RK3566) and `StaticR.rel` (17,007 functions in ~12 s) directly on first launch and caches them in `ports/mkw/cache/`. No emulator or JIT at runtime.
- **Lightweight OpenGL ES 3.1 renderer (`Starlet`)** — tailored for Mali-G52 and 1 GB RAM handhelds (`960×720` native on MiniLoong Pocket 1, `AX (Wii)` ALSA audio at 32 kHz).
- **Offline Wii IOS services** — `/dev/sha` (RFC 3174 SHA-1), `/dev/net/kd/time`, `/dev/net/kd/request`, `/dev/net/ncd/manage` (reports offline cleanly), Wii NAND skeleton directory creation, automatic `RFL_Res.dat` seeding from your disc's `/contents/RFLRes01.arc`, and Dolphin's default `shared2/wc24` bootstrap tree.
- **Built-in fullscreen Handheld Launcher** (opens before booting the game):
  - **Play Mario Kart Wii** (`USA / RMCE01`)
  - **Retro Rewind** (`COMING SOON` placeholder — planned!)
  - **Controls & Remap** — remap all 12 GameCube buttons, switch between `Default` and `Comfort` (`R1=Drift`, `Y=Trick`) presets, toggle `D-Pad as Stick`, adjust stick deadzone & analog trigger modes
  - **Settings** — Frame Rate Cap (`AUTO` / `30 FPS`), EFB Height (`480` / `456`), GL Task Queue (`AUTO` / `1..4`), IOS Trace Log, and Launcher on Boot toggle (hold **L1** at boot to re-open)
  - **Input Test** — live button pills, stick crosshair, and trigger readout (hold mapped **Back** or **Start** for 0.6 s to return)
- **In-game remapper & `controls.cfg`** — hold **`Select + L1 + R1`** (0.8 s) in-game or edit `ports/mkw/controls.cfg` directly. Saved remaps apply to **both gameplay and the Launcher / Remap menus** (with dynamic on-screen button legends).
- **`baserom/` workflow** — keep your disc image neatly inside `ports/mkw/baserom/`.

---

## Install on dArkOS (PortMaster)

1. Download `mkw.zip` from [**Releases**](https://github.com/squanto00/mkw-portmaster/releases) and extract **both** `Mario Kart Wii.sh` and `mkw/` into your ports folder:
   - Single SD card: `/roms/ports/`
   - Second SD card: `/roms2/ports/`
2. Convert your legally dumped **USA (`RMCE01`, NTSC-U) Mario Kart Wii `.iso`** to **`.rvz` (Zstandard)** in [Dolphin](https://dolphin-emu.org/):
   - Right-click the game → **Convert File** → Format: **RVZ**, Compression: **Zstandard**.
   - *(Plain `.iso`, `.wbfs`, `.gcz`, `.ciso`, and `.nkit` files are not supported by `starlet::disc`.)*
3. Copy the `.rvz` into `ports/mkw/baserom/` as `disc.rvz` *(any `.rvz` or `.wia` filename in `baserom/` is detected)*.
4. Refresh your Ports list in EmulationStation and launch **Mario Kart Wii**.

First launch takes ~25–60 s while `main.dol` and `StaticR.rel` translate into `ports/mkw/cache/`. Subsequent launches skip translation.

> **Want EmulationStation / PortMaster metadata or cover art?** The release zip intentionally omits metadata files; see [`metadata_instructions.md`](metadata_instructions.md) to add `gameinfo.xml`, `port.json`, and your own cover art.

---

## Default Controls (MiniLoong Pocket 1 / GameCube layout)

| MiniLoong Button | GameCube / MKW Action |
| --- | --- |
| Analog Stick | Steer |
| D-Pad | Wheelie (`Up`) / Trick |
| **A** (`east`) | Accelerate |
| **B** (`south`) | Brake / Reverse |
| **R2** | Hop / Drift |
| **L1** or **L2** | Use / Hold Item |
| **R1** (GC `Z`) | Look Back |
| **X** (`north`) / **Y** (`west`) | Alternate / Menu buttons |
| **Start** | Pause |
| **Select + L1 + R1** (hold 0.8 s) | Open in-game Button Remapper |
| **Select + Start** (or **Menu + Start**) | Quit cleanly and save |

*(You can remap everything via the Launcher, the in-game overlay, or `ports/mkw/controls.cfg`. A built-in **Comfort** preset puts Drift on `R1` and Trick on `Y` / `D-Up`.)*

---

## Tested Hardware

| Device | SoC / GPU / RAM | CFW | Status |
| --- | --- | --- | --- |
| MiniLoong Pocket 1 | RK3566 / Mali-G52 / 1 GB | dArkOS (Debian 13) | Boots, saves, 59.9 fps menus; race FPS & Launcher overlay testing in progress |

Other RK3566 / Cortex-A55 / GLES 3.1 PortMaster handhelds (e.g., ArkOS, ROCKNIX, muOS) may also work with minor launcher adjustments — reports and PRs are welcome!

---

## Roadmap

- [ ] Collect & optimize in-race RK3566/Mali-G52 performance metrics
- [ ] **Retro Rewind** support (`Code.pul` static translation at `0x80394F60` / `0x81800000` + `RetroRewind6.xml` Riivolution overlays)
- [ ] Optional **Retro WFC** online support (`/dev/net/ip/top` + `/dev/net/ssl`) if race pacing holds steady 60 fps
- [ ] Optional PAL (`RMCP01`) / NTSC-J (`RMCJ01`) region selector in the Launcher

---

## Building from Source

Requires Ubuntu/Debian x86_64 host with `clang`, `lld`, `llvm`, `cmake`, `ninja`, `gcc-aarch64-linux-gnu`, `g++-aarch64-linux-gnu`, `git`, `python3`:

```bash
./scripts/build.sh
```

This clones [`kirklandsig/h700-ports`](https://github.com/kirklandsig/h700-ports) at pinned commit `17fbc35adef038b93b2e5f7c02e809c15cf0af4d`, initializes the `zstd` submodule, applies [`patches/h700-ports.patch`](patches/h700-ports.patch), overlays the files in [`overlay/`](overlay/), builds the AArch64 sysroot and `mkw` binary, and writes `dist/mkw.zip`.

---

## Troubleshooting

Check `ports/mkw/log.txt` after running:
- **Slow or uneven race FPS:** Open **Settings** in the Launcher and set **Frame Rate Cap** to `30 FPS` (or uncomment `export MKW_DRAW_RATE=30` in `ports/mkw/mkw.env`).
- **Stuck after updating:** Delete `ports/mkw/cache/` to force clean retranslation and shader rebuild.
- **Debugging boot hangs:** Turn on **IOS Trace Log** in **Settings** (or `export GCRT_IOS_TRACE=1` in `mkw.env`) and open an issue with `log.txt`.
- **Skipped launcher:** Hold **L1** while launching to open it again.

---

## License & Credits

Licensed under the **GNU General Public License v3.0 (GPL-3.0)** — matching `h700-ports`, `gekko-recomp`, `Starlet`, and `WiiCompiled`. See [`LICENSE`](LICENSE) and [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) for full upstream credits and licenses.

Big thanks to:
- **Producdevity** — [`gekko-recomp`](https://github.com/Producdevity/gekko-recomp) & [`Starlet`](https://github.com/Producdevity/starlet)
- **kirklandsig** — [`h700-ports`](https://github.com/kirklandsig/h700-ports) (base engine & frontend)
- **patchzyy** — [`WiiCompiled`](https://github.com/patchzyy/Wiicompiled) (`RMCE01` layout & offline IOS reference)
- **Dolphin Emulator Project** — default `Data/Sys/Wii/shared2/wc24` bootstrap tree (`GPL-2.0-or-later`)
- **Meta / Facebook** — [`zstd`](https://github.com/facebook/zstd) (`BSD-3-Clause`)
- **ZestyRoachArt** - cover art, Mario Kart Wii custom cover on DeviantArt at [_https://www.deviantart.com/zestyroachart/art/Mario-Kart-Wii-custom-cover-984524776_], edited to add the PortMaster wordmark

Not affiliated with, endorsed by, or associated with Nintendo. Mario Kart Wii is a trademark of Nintendo.

</details>
