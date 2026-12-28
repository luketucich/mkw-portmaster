#!/usr/bin/env bash
# Reproducible cross-compile and PortMaster packaging script for mkw-portmaster.
# Host requirements: clang, lld, llvm, cmake, ninja-build, git, python3,
#                    gcc-aarch64-linux-gnu, g++-aarch64-linux-gnu,
#                    libsdl2-dev, libgles-dev, libegl-dev, libjpeg-dev.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="${WORK:-$ROOT/work}"
DIST="${DIST:-$ROOT/dist}"
H700_COMMIT="17fbc35adef038b93b2e5f7c02e809c15cf0af4d"
SRC="$WORK/h700-ports"
SYSROOT="$SRC/build/sysroot"
BUILD="$SRC/build/mkw-rgsp"

mkdir -p "$WORK" "$DIST"

if [ ! -d "$SRC/.git" ]; then
  git clone https://github.com/kirklandsig/h700-ports.git "$SRC"
  git -C "$SRC" checkout "$H700_COMMIT"
  git -C "$SRC" submodule update --init --recursive engine/starlet/third_party/zstd
else
  echo "Using existing checkout at $SRC"
fi

if [ ! -d "$SYSROOT" ]; then
  (cd "$SRC" && bash engine/sysroot.sh "$SYSROOT")
fi

# Both Jammy and spruce ship the libjpeg v8 ABI. Only the public
# headers are needed. The optional runtime loads the handheld's library.
cp /usr/include/{jpeglib,jmorecfg,jerror}.h "$SYSROOT/usr/include/"
cp "/usr/include/$(gcc -print-multiarch)/jconfig.h" "$SYSROOT/usr/include/"
grep -Eq '^#define JPEG_LIB_VERSION[[:space:]]+80' "$SYSROOT/usr/include/jconfig.h"

GC_CLANG="${GC_CLANG:-$(command -v clang)}"
GC_CLANGXX="${GC_CLANGXX:-$(command -v clang++)}"
GC_LLD="${GC_LLD:-$(command -v ld.lld)}"

# Clang 15 on Jammy predates --no-default-config. Keep the pinned A53 flags.
toolchain="$SRC/engine/gekko-recomp/cmake/aarch64-linux.cmake"
if ! "$GC_CLANG" --no-default-config -x c -c /dev/null -o /dev/null >/dev/null 2>&1; then
  sed 's/--no-default-config //g' "$toolchain" > "$WORK/rgsp.cmake"
  toolchain="$WORK/rgsp.cmake"
fi

# Build the platformer from the pristine pinned engine. Never reuse Kart's
# controller mappings, EFB defaults or GX changes for sideways Wii Remote input.
test "$(git -C "$SRC" rev-parse HEAD)" = "$H700_COMMIT"
CLEAN="$WORK/vanilla"
mkdir -p "$CLEAN"
git -C "$SRC" archive "$H700_COMMIT" engine nsmbw | tar -x -C "$CLEAN"
cp -R "$SRC/engine/starlet/third_party/zstd/." "$CLEAN/engine/starlet/third_party/zstd/"
cmake -S "$CLEAN/nsmbw/src" -B "$WORK/nsmbw-rgsp" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$toolchain" \
  -DGC_SYSROOT="$SYSROOT" \
  -DGC_CLANG="$GC_CLANG" \
  -DGC_CLANGXX="$GC_CLANGXX" \
  -DGC_LLD="$GC_LLD" \
  -DGEKKO_DIR="$CLEAN/engine/gekko-recomp" \
  -DGC_STARLET_DIR="$CLEAN/engine/starlet"

cmake --build "$WORK/nsmbw-rgsp" --target nsmbw

aarch64-linux-gnu-strip --strip-unneeded -o "$DIST/nsmbw" "$WORK/nsmbw-rgsp/nsmbw"

if git -C "$SRC" apply --check "$ROOT/patches/h700-ports.patch" 2>/dev/null; then
  git -C "$SRC" apply "$ROOT/patches/h700-ports.patch"
else
  echo "Patch already applied (or tree modified); verifying reverse check..."
  git -C "$SRC" apply --reverse --check "$ROOT/patches/h700-ports.patch"
fi

test "$(git -C "$SRC" rev-parse HEAD)" = "$H700_COMMIT"
cp -r "$ROOT/overlay/"* "$SRC/"
bash "$ROOT/tests/check.sh" "$SRC"

cmake -S "$SRC/mkw/src" -B "$BUILD" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$toolchain" \
  -DGC_SYSROOT="$SYSROOT" \
  -DGC_CLANG="$GC_CLANG" \
  -DGC_CLANGXX="$GC_CLANGXX" \
  -DGC_LLD="$GC_LLD" \
  -DGEKKO_DIR="$SRC/engine/gekko-recomp" \
  -DGC_STARLET_DIR="$SRC/engine/starlet"

cmake --build "$BUILD" --target mkw

for symbol in RgspVideo FastConcat FastCopy FastVec Coherent Bloom; do
    aarch64-linux-gnu-nm -D "$BUILD/mkw" | grep " T wrap_${symbol}$"
done
aarch64-linux-gnu-nm -D "$BUILD/mkw" | grep " T hle_OSNotifyLink$"
aarch64-linux-gnu-nm -D "$BUILD/mkw" | grep " T hle_OSNotifyUnlink$"

STAGE="$(mktemp -d "$WORK/pkg.XXXXXX")"
trap 'rm -rf "$STAGE"' EXIT
mkdir -p "$STAGE/mkw/baserom"
cp "$ROOT/rgsp/Mario Kart Wii.sh" "$STAGE/"
cp "$ROOT/rgsp/mkw/"{controls,launcher}.cfg "$STAGE/mkw/"
cp "$ROOT/packaging/mkw/"{LICENSE,THIRD_PARTY_NOTICES.md,mkw.cfg} "$STAGE/mkw/"
cp "$ROOT/packaging/mkw/baserom/put-disc-rvz-here.txt" "$STAGE/mkw/baserom/"
git -C "$ROOT" rev-parse HEAD > "$STAGE/mkw/build.txt"
aarch64-linux-gnu-strip --strip-unneeded -o "$STAGE/mkw/mkw" "$BUILD/mkw"
aarch64-linux-gnu-readelf -d "$STAGE/mkw/mkw" | grep NEEDED
# Check the binary being shipped, including all versioned libc and libm imports.
max_glibc=$(aarch64-linux-gnu-readelf -V "$STAGE/mkw/mkw" | grep -oE 'GLIBC_[0-9.]+' | sort -Vu | tail -1)
echo "Required libc: $max_glibc"
if [ "$(printf '%s\n' "$max_glibc" GLIBC_2.35 | sort -V | tail -1)" != GLIBC_2.35 ]; then
  echo "RG SP BaseOS supports glibc up to 2.35. Use the Ubuntu 22.04 cross toolchain." >&2
  exit 1
fi
chmod 0755 "$STAGE/Mario Kart Wii.sh" "$STAGE/mkw/mkw"

OUT="$DIST/mkw.zip"
rm -f "$OUT"
python3 - "$STAGE" "$OUT" <<'PY'
import os, sys, zipfile

pkg, out = sys.argv[1], sys.argv[2]
execs = {"Mario Kart Wii.sh", "mkw/mkw"}
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
    for root, dirs, files in os.walk(pkg):
        dirs[:] = sorted(d for d in dirs if d != "__pycache__")
        for f in sorted(files):
            if f.endswith(".pyc"):
                continue
            full = os.path.join(root, f)
            rel = os.path.relpath(full, pkg).replace(os.sep, "/")
            zi = zipfile.ZipInfo.from_file(full, rel)
            zi.external_attr = (0o100755 if rel in execs else 0o100644) << 16
            zi.create_system = 3
            with open(full, "rb") as fp:
                zf.writestr(zi, fp.read(), compress_type=zipfile.ZIP_DEFLATED, compresslevel=6)
with zipfile.ZipFile(out, "r") as zf:
    assert zf.testzip() is None
PY

echo "Built $OUT"
sha256sum "$OUT" "$STAGE/mkw/mkw"

# Same SDL ABI as the game, without the guest or GL context.
aarch64-linux-gnu-g++ -std=c++17 -O2 -mcpu=cortex-a53 -s "$ROOT/rgsp/mixer.cpp" \
  -I"$SYSROOT/usr/include/SDL2" -I"$SYSROOT/usr/include/aarch64-linux-gnu" \
  "$SYSROOT/usr/lib/aarch64-linux-gnu/libSDL2.so" -o "$DIST/rgsp-mixer"
