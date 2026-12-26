#!/bin/bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-rearview-test.XXXXXX")
printf 'Rear-view fixture output: %s\n' "$out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
xcrun clang++ -std=c++26 -O2 -fobjc-arc -I"$root/src" "$root/tests/native-rearview.mm" "$root/src/Renderer.mm" "$root/src/Vehicles.cpp" "$root/src/Motion.cpp" -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics -o "$out/native-rearview"
"$out/native-rearview" "$out" "$out"
