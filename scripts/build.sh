#!/usr/bin/env bash
# Reproducible cross-compile and PortMaster packaging script for mkw-portmaster.
# Host requirements: clang, lld, llvm, cmake, ninja-build, git, python3,
#                    gcc-aarch64-linux-gnu, g++-aarch64-linux-gnu,
#                    libsdl2-dev, libgles-dev, libegl-dev.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="${WORK:-$ROOT/work}"
DIST="${DIST:-$ROOT/dist}"
H700_COMMIT="17fbc35adef038b93b2e5f7c02e809c15cf0af4d"
SRC="$WORK/h700-ports"
SYSROOT="$SRC/build/sysroot"
BUILD="$SRC/build/mkw"

mkdir -p "$WORK" "$DIST"

if [ ! -d "$SRC/.git" ]; then
  git clone https://github.com/kirklandsig/h700-ports.git "$SRC"
  git -C "$SRC" checkout "$H700_COMMIT"
  git -C "$SRC" submodule update --init --recursive engine/starlet/third_party/zstd
else
  echo "Using existing checkout at $SRC"
fi

if git -C "$SRC" apply --check "$ROOT/patches/h700-ports.patch" 2>/dev/null; then
  git -C "$SRC" apply "$ROOT/patches/h700-ports.patch"
else
  echo "Patch already applied (or tree modified); verifying reverse check..."
  git -C "$SRC" apply --reverse --check "$ROOT/patches/h700-ports.patch"
fi

cp -r "$ROOT/overlay/"* "$SRC/"

if [ ! -d "$SYSROOT" ]; then
  (cd "$SRC" && bash engine/sysroot.sh "$SYSROOT")
fi

GC_CLANG="${GC_CLANG:-$(command -v clang)}"
GC_CLANGXX="${GC_CLANGXX:-$(command -v clang++)}"
GC_LLD="${GC_LLD:-$(command -v ld.lld)}"

cmake -S "$SRC/mkw/src" -B "$BUILD" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$SRC/mkw/cmake/aarch64-rk3566.cmake" \
  -DGC_SYSROOT="$SYSROOT" \
  -DGC_CLANG="$GC_CLANG" \
  -DGC_CLANGXX="$GC_CLANGXX" \
  -DGC_LLD="$GC_LLD" \
  -DGEKKO_DIR="$SRC/engine/gekko-recomp" \
  -DGC_STARLET_DIR="$SRC/engine/starlet"

cmake --build "$BUILD" --target mkw

aarch64-linux-gnu-nm -D "$BUILD/mkw" | grep -q " T hle_OSNotifyLink$"
aarch64-linux-gnu-nm -D "$BUILD/mkw" | grep -q " T hle_OSNotifyUnlink$"

STAGE="$WORK/pkg"
rm -rf "$STAGE"
cp -r "$ROOT/packaging" "$STAGE"
cp "$BUILD/mkw" "$STAGE/mkw/mkw"
chmod 0755 "$STAGE/Mario Kart Wii.sh" "$STAGE/mkw/mkw" "$STAGE/mkw/helpers/exit_combo.py"

OUT="$DIST/mkw.zip"
rm -f "$OUT"
python3 - "$STAGE" "$OUT" <<'PY'
import os, sys, zipfile

pkg, out = sys.argv[1], sys.argv[2]
execs = {"Mario Kart Wii.sh", "mkw/mkw", "mkw/helpers/exit_combo.py"}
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
sha256sum "$OUT" "$BUILD/mkw"
