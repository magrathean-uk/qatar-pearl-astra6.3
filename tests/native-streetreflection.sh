#!/bin/bash
# Street exposure in reflections (docs/StreetExposure.md). A chrome and a glass
# floor mirror the blue sky ahead, in an open field and in a closed street.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-streetreflection.XXXXXX")
printf 'Street reflection fixture output: %s\n' "$out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
xcrun clang++ -std=c++20 -O2 -fobjc-arc -I"$root/src" "$root/tests/native-streetreflection.mm" "$root/src/Renderer.mm" \
  -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics -o "$out/native-streetreflection"
for field in open closed; do
    mkdir -p "$out/$field/sky"
    ln -s "$out/Pearl.metallib" "$out/$field/"
    ln -s "$root"/assets/sky/spec*.rgba16f "$root/assets/sky/diffuse.rgba16f" "$out/$field/sky/"
done
PEARL_TAA=0 PEARL_OPTICS=0 "$out/native-streetreflection" "$out"
