#!/bin/bash
# RG SP (2026), launched by spruceOS Ports. Keep its governor, audio and Mali setup.
set -eu
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
GAMEDIR="$SCRIPT_DIR/mkw"
cd "$GAMEDIR"
mkdir -p baserom saves cache
if [ -s log.txt ]; then mv -f log.txt log.prev.txt; fi
exec >log.txt 2>&1
echo "RG SP / H700 / RMCE01, $(date -u)"
if [ -f build.txt ]; then cat build.txt; fi

# Prefer the controller-aware fbdev SDL build, never replace the system driver.
mali=/mnt/SDCARD/App/PyUI/dll-mali
if [ -d "$mali" ]; then export LD_LIBRARY_PATH="$mali${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"; fi
export ANALOG_STICKS=0 SDL_JOYSTICK_DISABLE_UDEV=1 SDL_VIDEODRIVER=mali
# Keep two game updates per picture throughout normal play, including menus.
# Native math and the lighter race renderer work independently of the 60 trial.
unset RGSP_ADAPTIVE RGSP_TEST60 RGSP_AUTO60
export RGSP_PAIRED=1 RGSP_FAST=1
if [[ -f /tmp/rgsp-60-once ]]; then
  if grep -qx original /tmp/rgsp-60-once; then
    # The shelf sends "original" for the previous, steady 30 mode.
    unset RGSP_FAST
  elif grep -qx native60 /tmp/rgsp-60-once; then
    # Accept the old shelf marker, but never disable the slowdown guard.
    export RGSP_AUTO60=1
  fi
  rm -f /tmp/rgsp-60-once
  export MKW_SHOW_FPS=1
fi
if [[ -S /tmp/rgsp-connect/fx ]]; then export RGSP_MIXER=1; else unset RGSP_MIXER; fi
# The game and Starlet use positional SDL (A=south), regardless of the Ports menu setting.
export SDL_GAMECONTROLLERCONFIG="19000000010000000100000000010000,ANBERNIC-keys,a:b4,b:b3,x:b5,y:b6,leftshoulder:b7,rightshoulder:b8,lefttrigger:b12,righttrigger:b13,guide:b11,start:b10,back:b9,dpup:h0.1,dpdown:h0.4,dpleft:h0.8,dpright:h0.2,platform:Linux,"

shopt -s nullglob nocaseglob
images=()
for f in baserom/*.rvz baserom/*.wia; do
  [[ -f "$f" && -s "$f" && "${f##*/}" != ._* ]] && images+=("$f")
done
if (( ${#images[@]} != 1 )); then
  echo "Expected exactly one USA RMCE01 Zstandard RVZ/WIA in mkw/baserom. Found ${#images[@]}."
  exit 1
fi
# The disc header in an RVZ/WIA is uncompressed at 0x58.
disc="${images[0]}"
if [ "$(dd if="$disc" bs=1 skip=88 count=6 2>/dev/null)" != RMCE01 ]; then
  echo "Wrong disc or invalid RVZ/WIA. Requires Mario Kart Wii USA RMCE01."
  exit 1
fi

# Use the full path for the title. Keep saves and cache outside the system partition.
set -- "$GAMEDIR/$disc" "$GAMEDIR/saves" "$GAMEDIR/cache"
# Only the in-game remapper's explicit return command reopens the launcher.
while true; do
  status=0
  "$GAMEDIR/mkw" "$@" || status=$?
  if (( status != 42 )); then exit "$status"; fi
  set -- "$GAMEDIR/$disc" "$GAMEDIR/saves" "$GAMEDIR/cache" --launcher
done
