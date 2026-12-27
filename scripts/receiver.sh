#!/usr/bin/env bash
# Build an optional SDL Connect endpoint. No login or network playback in CI.
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
mkdir -p work/receiver dist/receiver
cd work/receiver
curl -fsSL --proto '=https' --retry 3 -o src.tar.gz https://codeload.github.com/librespot-org/librespot/tar.gz/refs/tags/v0.8.0
echo '0e4922997e1c67d27b3f50dcc388ecb8a3c08eba23b764879071f6e9e8c07ec7  src.tar.gz' | sha256sum -c -
tar xzf src.tar.gz
cd librespot-0.8.0
patch -p1 < "$root/patches/receiver.patch"
if [[ ${1:-} == --check ]]; then exit 0; fi
[[ $(uname -m) == aarch64 ]]
export RUSTFLAGS="-C target-cpu=cortex-a53"
export CARGO_PROFILE_RELEASE_LTO=false CARGO_PROFILE_RELEASE_OPT_LEVEL=2
cargo build --locked --release --bin librespot --no-default-features --features rustls-tls-webpki-roots,with-libmdns,sdl-backend
strip -o "$root/dist/receiver/librespot" target/release/librespot
cp LICENSE "$root/dist/receiver/LICENSE.txt"
"$root/dist/receiver/librespot" --version
"$root/dist/receiver/librespot" --help 2>&1 | grep -e 'onevent' -e 'backend'
