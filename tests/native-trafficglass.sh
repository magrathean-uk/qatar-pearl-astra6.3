#!/bin/bash
# Headless Metal fixture for docs/TrafficGlass.md. Mac only, no app launch.
# Builds the current shader and a baseline without the traffic hooks, renders traffic styles parked and moving,
# and proves the LC300 frames are bit-identical between the two shaders.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-trafficglass.XXXXXX")
printf 'Traffic glass fixture output: %s\n' "$out"
mkdir -p "$out/new" "$out/base" "$out/frames" "$out/lc-new" "$out/lc-base"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/new/Pearl.air"
xcrun -sdk macosx metallib "$out/new/Pearl.air" -o "$out/new/Pearl.metallib"
# Baseline: the same shader with the four traffic lines removed.
grep -v 'traffic::\|"TrafficGlass.metal.h"' "$root/src/Pearl.metal" > "$out/base/Pearl.metal"
test "$(grep -c 'traffic::\|"TrafficGlass.metal.h"' "$root/src/Pearl.metal")" -eq 4
xcrun -sdk macosx metal -I"$root/src" -c "$out/base/Pearl.metal" -o "$out/base/Pearl.air"
xcrun -sdk macosx metallib "$out/base/Pearl.air" -o "$out/base/Pearl.metallib"
xcrun clang++ -std=c++23 -O1 -fobjc-arc -I"$root/src" "$root/tests/native-trafficglass.mm" \
    "$root/src/Renderer.mm" "$root/src/Vehicles.cpp" "$root/src/Motion.cpp" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
    -o "$out/native-trafficglass"
export PEARL_TAA=0 PEARL_OPTICS=0
"$out/native-trafficglass" "$out/new" "$out/lc-new" lc
"$out/native-trafficglass" "$out/base" "$out/lc-base" lc
for f in "$out"/lc-new/*.raw; do
    cmp -s "$f" "$out/lc-base/$(basename "$f")" || { echo "LC300 frame changed: $(basename "$f")"; exit 1; }
done
echo "LC300 frames identical with and without traffic glass"
"$out/native-trafficglass" "$out/new" "$out/frames"
