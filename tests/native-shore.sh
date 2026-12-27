#!/bin/bash
# Coastal water guide on Metal (docs/Shore.md). Lane: native-test (Mac). Compiles the full shader and renderer
# translation unit, then runs the standalone loader/sampling test; no app launch.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-shore-test.XXXXXX")
printf 'Shore fixture output: %s\n' "$out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
xcrun clang++ -std=c++26 -O1 -fobjc-arc -I"$root/src" -c "$root/src/Renderer.mm" -o "$out/Renderer.o"
xcrun clang++ -std=c++26 -O2 -fobjc-arc -I"$root/src" "$root/tests/native-shore.mm" \
  -framework Foundation -framework Metal -framework ImageIO -framework CoreGraphics -o "$out/native-shore"
"$out/native-shore" "$root" "$out"
