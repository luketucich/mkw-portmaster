# Adding PortMaster & EmulationStation Metadata

This package intentionally ships **without** bundled metadata (`gameinfo.xml`, `port.json`, `cover.jpg`, `screenshot.png`, or `licenses/`) so you can customize or add your own cleanly. Follow the steps below to add metadata on your handheld (e.g. **dArkOS**, **ArkOS**, **ROCKNIX**, **muOS**).

---

## 1. Create `ports/mkw/gameinfo.xml`

EmulationStation and PortMaster read `gameinfo.xml` inside `ports/mkw/` to display the title, description, cover art, release date, and genre.

Save the following as `ports/mkw/gameinfo.xml`:

```xml
<?xml version="1.0" encoding="utf-8"?>
<gameList>
  <game>
    <path>./Mario Kart Wii.sh</path>
    <name>Mario Kart Wii</name>
    <desc>Native AArch64 static recompilation port of Mario Kart Wii (USA / NTSC-U, RMCE01) built with gekko-recomp + Starlet (OpenGL ES 3.1) and offline Wii IOS services. Supply your own legally dumped USA RMCE01 disc converted to Zstandard .rvz in ports/mkw/baserom/.</desc>
    <image>./mkw/cover.jpg</image>
    <thumbnail>./mkw/cover.jpg</thumbnail>
    <releasedate>20080427T000000</releasedate>
    <developer>Nintendo EAD</developer>
    <publisher>Nintendo</publisher>
    <genre>Racing</genre>
    <players>1-4</players>
    <lang>en</lang>
    <region>us</region>
  </game>
</gameList>
```

> If you use a PNG instead of a JPG, update `<image>` and `<thumbnail>` to `./mkw/cover.png`.

---

## 2. Add Cover Art (`ports/mkw/cover.jpg` or `cover.png`)

1. Pick or create your own cover artwork.
   - *(Optional inspiration / community custom cover: [Mario Kart Wii custom cover by ZestyRoachArt on DeviantArt](https://www.deviantart.com/zestyroachart/art/Mario-Kart-Wii-custom-cover-984524776) — download directly from the artist for personal use.)*
2. For standard PortMaster compatibility, resize it to **640×480** and keep it **under 100 KB** (JPG quality ~80–85 works well for photos/renders):
   ```bash
   python3 -c '
   from PIL import Image
   im = Image.open("input.png").convert("RGB").resize((640, 480), Image.Resampling.LANCZOS)
   im.save("cover.jpg", "JPEG", quality=84, optimize=True)
   '
   ```
   *(Most EmulationStation themes on dArkOS also display square or vertical covers directly if you only use it locally.)*
3. Place the file at `ports/mkw/cover.jpg` (matching `<image>` in `gameinfo.xml`).

---

## 3. Add a Real Screenshot (`ports/mkw/screenshot.png`, optional)

Per PortMaster guidelines, `screenshot.png` should be captured from the port running on real hardware:
- Exact size: **640×480** (`.png` or `.jpg`), **under 100 KB**.
- Place it at `ports/mkw/screenshot.png`.

---

## 4. Create `ports/mkw/port.json` (PortMaster v4)

If you want PortMaster GUI to recognize the folder metadata, save the following as `ports/mkw/port.json`:

```json
{
  "version": 4,
  "name": "mkw.zip",
  "items": [
    "Mario Kart Wii.sh",
    "mkw"
  ],
  "items_opt": [],
  "attr": {
    "title": "Mario Kart Wii",
    "porter": "squanto00",
    "desc": "Native AArch64 static recompilation port of Mario Kart Wii (USA / NTSC-U, RMCE01) powered by gekko-recomp + Starlet (OpenGL ES 3.1) with offline Wii IOS services. Includes a built-in fullscreen Handheld Launcher, live button remapper, and Input Test. Bring your own legally dumped USA RMCE01 disc converted to Zstandard .rvz.",
    "desc_md": null,
    "inst": "Convert your legally dumped USA (RMCE01) Mario Kart Wii ISO to RVZ (Zstandard compression) in Dolphin and copy it into ports/mkw/baserom/ as disc.rvz. See ports/mkw/README.md for controls, Launcher options, and troubleshooting.",
    "inst_md": null,
    "genres": [
      "racing"
    ],
    "image": "cover.jpg",
    "rtr": false,
    "exp": true,
    "runtime": [],
    "store": [],
    "availability": "free",
    "reqs": [
      "power"
    ],
    "arch": [
      "aarch64"
    ],
    "min_glibc": ""
  }
}
```

- Set `"image"` to `"screenshot.png"` or `"cover.jpg"` depending on the filename you placed in `ports/mkw/`.

---

## 5. License Folder for PortMaster Submissions (optional)

If preparing a package for a PortMaster repository (`PortMaster-MV`), copy `LICENSE` and `THIRD_PARTY_NOTICES.md` into `ports/mkw/licenses/`:

```bash
mkdir -p ports/mkw/licenses
cp ports/mkw/LICENSE ports/mkw/licenses/LICENSE.mkw-portmaster.txt
cp ports/mkw/THIRD_PARTY_NOTICES.md ports/mkw/licenses/THIRD_PARTY_NOTICES.txt
```

---

## 6. Refresh Your Ports List

After copying the files to your SD card (`/roms/ports/mkw/` or `/roms2/ports/mkw/`):
- **dArkOS / ArkOS / EmulationStation:** Press **Start → Game Settings → Update Gamelists** (or restart EmulationStation). If your theme uses a top-level `ports/gamelist.xml`, either let PortMaster import `gameinfo.xml` or add the `<game>` block from step 1 into `ports/gamelist.xml` (do **not** overwrite other ports' entries!).
