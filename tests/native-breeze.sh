#!/bin/bash
# Onshore foliage breeze on Metal (docs/Breeze.md). Lane: native-test (Mac). Compiles the full
# shader library, then runs the CPU/GPU probe of src/Breeze.metal.h; no app launch.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-breeze-test.XXXXXX")
printf 'Breeze fixture output: %s\n' "$out"
# The vertex functions the renderer really loads, so a rename there is followed here.
paths=$(sed -n 's/.*@"\(packed[A-Za-z]*Vertex\)".*/\1/p' "$root/src/Renderer.mm" | sort -u)
[[ $(wc -w <<< "$paths") -ge 5 ]] || { echo "breeze: FAIL vertex functions not found in Renderer.mm"; exit 1; }
# Main, sun, overhead and mirror bodies each displace the vertex once.
[[ $(grep -c 'breezed(positionOf(' "$root/src/Pearl.metal") == 4 ]] ||
    { echo "breeze: FAIL a vertex body lost its breezed() call"; exit 1; }
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
xcrun clang++ -std=c++20 -O2 -fobjc-arc -I"$root/src" "$root/tests/native-breeze.mm" \
  -framework Foundation -framework Metal -o "$out/native-breeze"
"$out/native-breeze" "$root" "$out/Pearl.metallib" $paths
