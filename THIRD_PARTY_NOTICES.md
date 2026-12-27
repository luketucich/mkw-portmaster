# Third-Party Notices

`mkw-portmaster` is licensed under the **GNU General Public License v3.0 (GPL-3.0)** (see [`LICENSE`](LICENSE)), matching the upstream projects it is primarily based on. It contains **no Nintendo code, keys, firmware, or game assets**.

---

## Upstream projects & references

### `kirklandsig/h700-ports` — GPL-3.0
- Repository: <https://github.com/kirklandsig/h700-ports>
- Base commit pinned by `scripts/build.sh`: `17fbc35adef038b93b2e5f7c02e809c15cf0af4d`
- Provides the integrated `gekko-recomp` + `Starlet` engine, AArch64 sysroot helper, and SDL2/GLES 3.1 frontend (`patches/h700-ports.patch` patches this tree).

### `Producdevity/gekko-recomp` & `Producdevity/starlet` — GPL-3.0
- `gekko-recomp`: <https://github.com/Producdevity/gekko-recomp>
- `Starlet`: <https://github.com/Producdevity/starlet>
- Core PowerPC-to-AArch64 translator, GameCube/Wii runtime, GLES 3.1 GX renderer, DSP/AX audio, and IOS framework (included via `h700-ports`).

### `patchzyy/WiiCompiled` — GPL-3.0
- Repository: <https://github.com/patchzyy/Wiicompiled>
- Reference commit: `8f0997b1de2a3d459a675395c36cfb3f33757040`
- Referenced for Mario Kart Wii USA (`RMCE01`) memory/module layout metadata, Retro Rewind target addresses (`Code.pul`), and offline IOS behavior (`/dev/sha`, `/dev/net/kd/time`, `/dev/net/kd/request`, `/dev/net/ncd/manage`, FaceLib `RFL_Res.dat` disc seeding).

### Dolphin Emulator Project — GPL-2.0-or-later
- Repository: <https://github.com/dolphin-emu/dolphin>
- `overlay/engine/starlet/src/ios/wc24_bootstrap.cpp` embeds Dolphin's unmodified default WiiConnect24 bootstrap tree (`Data/Sys/Wii/shared2/wc24`), Copyright (c) 2003+ Dolphin Emulator Project, redistributed under GPL-2.0-or-later (compatible with GPL-3.0). It contains placeholder account fields and Dolphin's default task list only — no Nintendo executable code, keys, or user data.
- Verified SHA-256 hashes of the 11 embedded files:

| NAND path | SHA-256 |
| --- | --- |
| `/shared2/wc24/misc.bin` | `13DD5B6B2682DEFD3B23AFD8E2983D00EDC25BD4DC28A8389380DEE0EC45A4A5` |
| `/shared2/wc24/nwc24dl.bin` | `057B6F840C19B41CE080318BC7E717E2B910965CE72AB781A7E319017636C38E` |
| `/shared2/wc24/nwc24fl.bin` | `ED94AF416C47ED3BC2C944EBCD1D734B8935D9697FEB0F7039D8FEA3EC514C18` |
| `/shared2/wc24/nwc24fls.bin` | `C3A4A5649D6ED2322A0DE98D2258B96A6A1D3C0179854FD21E9835D529736822` |
| `/shared2/wc24/nwc24msg.cbk` | `7AFEBF33EEB0035397CC74E15E892E700CD2903641D26562F5D46CFBB6171109` |
| `/shared2/wc24/nwc24msg.cfg` | `7AFEBF33EEB0035397CC74E15E892E700CD2903641D26562F5D46CFBB6171109` |
| `/shared2/wc24/mbox/Readme.txt` | `E5A888912968050C6C1D46D1C364C324684E1D15AAA62CFE36CF7FCE2C687B21` |
| `/shared2/wc24/mbox/wc24recv.ctl` | `EFA39268E7071941E4FE429D49C86D73BEE952DF95D91D7909C478DD1BC9050A` |
| `/shared2/wc24/mbox/wc24recv.mbx` | `DD2AD8C9FB38884523459963BFAEC5D5AEAA5FD20EFCDC209764D461E690E435` |
| `/shared2/wc24/mbox/wc24send.ctl` | `430C3795F1A0AEB198BF626A4A2FF6D123321D453807DD7B904DC3B74DB35D13` |
| `/shared2/wc24/mbox/wc24send.mbx` | `C248DC031CE09F7BE1E55956B6F173E79D6A47D913C22A16593C4687325692B7` |


### `facebook/zstd` — BSD-3-Clause
- Repository: <https://github.com/facebook/zstd>
- Linked statically via Starlet's submodule for `.rvz`/`.wia` decompression.
