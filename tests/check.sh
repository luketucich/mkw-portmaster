#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
engine="${1:-$PWD/work/h700-ports}/engine"
ui=overlay/engine/gekko-recomp/frontend/src
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -I"$ui" -I"$engine/starlet/include" \
    tests/pad.cpp "$ui"/{controls_cfg,launcher_cfg}.cpp "$engine/starlet/src/host/pad.cpp" -o "$tmp/pad"
"$tmp/pad" "$tmp/launcher.cfg"
c++ -std=c++17 -Wall -Wextra -Werror -I"$ui" -Ioverlay/engine/starlet/include -I"$engine/starlet/include" tests/mix.cpp -o "$tmp/mix"
(cd "$tmp" && ./mix)
c++ -std=c++17 -Wall -Wextra -Werror -Ioverlay/engine/gekko-recomp/runtime/include tests/pacing.cpp -o "$tmp/pacing"
"$tmp/pacing"
c++ -std=c++17 -Wall -Wextra -Werror -I"$ui" tests/timing.cpp -o "$tmp/timing"
"$tmp/timing"
jpeg_flags=()
if [[ "$(uname -s)" == Darwin ]]; then
    jpeg_root="$(brew --prefix jpeg-turbo)"
    jpeg_flags=("-I$jpeg_root/include" "-L$jpeg_root/lib")
fi
c++ -std=c++17 -Wall -Wextra -Werror -DRGSP_JPEG_TEST -I"$ui" \
    -isystem "$engine/gekko-recomp/runtime/include" -isystem "$engine/starlet/include" \
    "${jpeg_flags[@]}" tests/video.cpp -ljpeg -ldl -o "$tmp/video"
"$tmp/video"
cp -R rgsp "$tmp/RG SP"
cd "$tmp/RG SP"
mkdir -p mkw/baserom
# Keep test launches and the one-shot request inside the fixture.
sed 's|/tmp/rgsp-60-once|./trial|g' "Mario Kart Wii.sh" > local.sh
mv local.sh "Mario Kart Wii.sh"
unset MKW_DRAW_RATE MKW_SHOW_FPS
cat >mkw/mkw <<'MOCK'
#!/bin/bash
set -eu
[[ "$ANALOG_STICKS" == 0 && "$SDL_GAMECONTROLLERCONFIG" == *"ANBERNIC-keys,a:b4,b:b3"* ]]
[[ "$1" == "$PWD/baserom/USA Kart.RVZ" && "$2" == "$PWD/saves" && "$3" == "$PWD/cache" ]]
[[ -d "$2" && -d "$3" ]]
if [[ -f sixty ]]; then
    [[ "$RGSP_AUTO60" == 1 && "$RGSP_TEST60" == 1 && "$MKW_SHOW_FPS" == 1 && ! -e trial ]]
    mv sixty tested
    exit 0
fi
[[ -z "${RGSP_TEST60-}" ]]
if [[ -f compare ]]; then
    [[ "$RGSP_PAIRED" == 1 && -z "${RGSP_AUTO60-}" && -z "${RGSP_ADAPTIVE-}" && "$MKW_SHOW_FPS" == 1 && ! -e trial ]]
    touch original
    exit 0
fi
if [[ -f reopened ]]; then
    [[ "$RGSP_PAIRED" == 1 && "$RGSP_AUTO60" == 1 && -z "${RGSP_ADAPTIVE-}" && -z "${MKW_DRAW_RATE-}" && -z "${MKW_SHOW_FPS-}" ]]
    touch normal
    exit 0
fi
[[ "$RGSP_PAIRED" == 1 && "$RGSP_AUTO60" == 1 && -z "${RGSP_ADAPTIVE-}" && -z "${MKW_DRAW_RATE-}" && "$MKW_SHOW_FPS" == 1 && ! -e trial ]]
if [[ ! -f launched ]]; then
    touch launched
    exit 42
fi
[[ "$4" == --launcher ]]
touch reopened
MOCK
chmod +x mkw/mkw
! bash "Mario Kart Wii.sh" || exit 1
grep -q 'Found 0' mkw/log.txt
printf '%088dRMCP01' 0 >'mkw/baserom/USA Kart.RVZ'
! bash "Mario Kart Wii.sh" || exit 1
grep -q 'RMCE01' mkw/log.txt
printf '%088dRMCE01' 0 >'mkw/baserom/USA Kart.RVZ'
echo test >mkw/baserom/other.wia
! bash "Mario Kart Wii.sh" || exit 1
grep -q 'Found 2' mkw/log.txt
mv mkw/baserom/other.wia mkw/baserom/._other.wia
touch mkw/trial
bash "Mario Kart Wii.sh"
test -f mkw/reopened
bash "Mario Kart Wii.sh"
test -f mkw/normal
touch mkw/sixty
echo native60 >mkw/trial
bash "Mario Kart Wii.sh"
test -f mkw/tested
RGSP_TEST60=1 bash "Mario Kart Wii.sh"
touch mkw/compare
echo original >mkw/trial
bash "Mario Kart Wii.sh"
test -f mkw/original
echo "Launcher paths, missing/ambiguous image and region checks OK"
