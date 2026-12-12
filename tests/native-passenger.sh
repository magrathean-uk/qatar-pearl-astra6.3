#!/bin/bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-passenger.XXXXXX")
printf 'Passenger fixture output: %s\n' "$out"
mkdir "$out/src"
cp "$root/src/Pearl.metal" "$out/src/"
# Optional pre-integration patch. Apply only to the disposable shader copy.
if [[ $# -eq 1 ]]; then
    patch -s -f "$out/src/Pearl.metal" < "$1"
fi
xcrun -sdk macosx metal -I"$root/src" -c "$out/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
xcrun clang++ -std=c++20 -O1 -fobjc-arc -I"$root/src" "$root/tests/native-passenger.mm" \
    "$root/src/Renderer.mm" "$root/src/Vehicles.cpp" "$root/src/Motion.cpp" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
    -o "$out/native-passenger"
PEARL_TAA=0 PEARL_OPTICS=0 "$out/native-passenger" "$out"
