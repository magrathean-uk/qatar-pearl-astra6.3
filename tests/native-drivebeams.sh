#!/bin/bash
# Map-free fixture. Compile only the production Metal and Objective-C++ paths.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-drivebeams.XXXXXX")
printf 'Driving light fixture output: %s\n' "$out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
xcrun clang++ -std=c++26 -O1 -fobjc-arc -I"$root/src" "$root/tests/DriveBeams.mm" "$root/src/Renderer.mm" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
    -o "$out/native-drivebeams"
MTL_DEBUG_LAYER=1 "$out/native-drivebeams" "$out"
