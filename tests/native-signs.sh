#!/bin/bash
# Native-resolution sign atlas (docs/HighResSigns.md). Mac only: compiles the
# production Pearl.metal and Renderer.mm with a small synthetic scene.
# Outputs (images, binaries) stay in $CLEAN_DEV_BUILDS.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
if [[ -z ${PLAN_XCODE_HELD:-} ]]; then
    exec hostload run --pool xcode --size small --strict --wait 300 --label pearl-sign-check -- bash "$0"
fi
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-signs.XXXXXX")
printf 'Sign atlas output: %s\n' "$out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
xcrun clang++ -std=c++20 -O2 -fobjc-arc -I"$root/src" "$root/tests/native-signs.mm" "$root/src/Renderer.mm" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
    -o "$out/native-signs"
for pack in native legacy none chart chart-legacy; do
    mkdir -p "$out/$pack/textures"
    ln -s ../Pearl.metallib "$out/$pack/Pearl.metallib"
    ln -s "$root/assets/textures/Facade.png" "$out/$pack/textures/Facade.png"
    ln -s "$root/assets/textures/Stucco.jpg" "$out/$pack/textures/Stucco.jpg"
done
ln -s "$root/assets/textures/Sign.png" "$out/native/textures/Sign.png"
# legacy/textures/Sign.png: written by the test as the old 1024 px resample.
# Metal API validation catches unbound or stale texture slots.
MTL_DEBUG_LAYER=1 MTL_DEBUG_LAYER_ERROR_MODE=assert "$out/native-signs" "$out" "$root/assets/textures/Sign.png"
