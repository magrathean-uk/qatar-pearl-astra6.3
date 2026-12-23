#!/bin/bash
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out="$CLEAN_DEV_BUILDS/pearl-capture-native"
mkdir -p "$out"
xcrun clang++ -std=c++23 -O2 -fobjc-arc -I"$root/src" "$root/src/App.mm" "$root/src/Motion.cpp" "$root/tests/check-capture-native.mm" -framework Cocoa -framework Metal -framework MetalKit -framework QuartzCore -framework ImageIO -framework CoreGraphics -framework AVFoundation -framework CoreVideo -framework CoreMedia -framework GameController -o "$out/Pearl-capture-check"
cat > "$out/shots.txt" <<MANIFEST
$out/a.png --pose 0 0 0 --demo --time 2 --vfov 40
$out/b.png --pose 0 0 0 --demo --time 2 --vfov 40
$out/c.png --eye 1 2 3 45 -10 --look 5 2 --vfov 70
$out/d.png --pose 0 0 0 --demo --time 2 --vfov 40
MANIFEST
"$out/Pearl-capture-check" --size 128 72 --shots "$out/shots.txt" > "$out/shots.log" 2>&1
grep -q '^Roadside fixtures 1$' "$out/shots.log"
cmp "$out/a.png" "$out/b.png"
cmp "$out/a.png" "$out/d.png"
if cmp -s "$out/a.png" "$out/c.png"; then exit 1; fi
[ "$(grep -c '^telemetry hits=' "$out/shots.log")" -eq 4 ]
[ "$(grep -c '^mock temporal draw 3$' "$out/shots.log")" -eq 4 ]
[ "$(grep -c '^mock temporal draw ' "$out/shots.log")" -eq 12 ]
[ "$(grep -c 'vfov_deg=40.000' "$out/shots.log")" -eq 3 ]
grep -q 'yaw_deg=50.000 pitch_deg=-8.000 vfov_deg=70.000' "$out/shots.log"
"$out/Pearl-capture-check" --size 128 72 --shot "$out/solo.png" --eye 1 2 3 45 -10 --vfov 70 > "$out/solo.log" 2>&1
grep -q 'vfov_deg=70.000' "$out/solo.log"
[ "$(grep -c '^mock temporal draw ' "$out/solo.log")" -eq 3 ]
"$out/Pearl-capture-check" --size 128 72 --benchmark 3 --tour > "$out/benchmark.log" 2>&1
grep -q '^cpu_submit p50=' "$out/benchmark.log"
grep -q '^gpu p50=' "$out/benchmark.log"
printf '%s\n' 'Native capture integration passed'
video="$out/video-$$.mp4"
audio="$out/audio-$$.wav"
"$out/Pearl-capture-check" --size 128 72 --video "$video" --audio "$audio" --seconds 1 --fps 10 --tour > "$out/video.log" 2>&1
[ -s "$video" ]
# First encoded frame is temporally resolved without advancing the game clock.
[ "$(grep -c '^mock temporal draw ' "$out/video.log")" -eq 12 ]
if command -v ffprobe >/dev/null; then
  ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames,color_space,color_transfer,color_primaries -of default=nw=1 "$video" > "$out/video-properties.txt"
  grep -qx 'nb_frames=10' "$out/video-properties.txt"
  for property in color_space color_transfer color_primaries; do
    grep -qx "$property=bt709" "$out/video-properties.txt"
  done
else
  printf '%s\n' 'SKIPPED video frame count and colour checks: ffprobe is not installed'
fi
[ "$(stat -f %z "$audio")" -eq 192044 ]
printf '%s\n' 'Native video and audio capture passed'
printf '%s\n' "$out/invalid.png --vfov 101" > "$out/bad-shots.txt"
if "$out/Pearl-capture-check" --shots "$out/bad-shots.txt" > "$out/bad.log" 2>&1; then
  exit 1
else
  status=$?
  [ "$status" -eq 2 ]
fi
grep -q 'invalid manifest line 1' "$out/bad.log"
[ ! -e "$out/invalid.png" ]
printf '%s\n' 'Invalid manifest rejected before rendering'
