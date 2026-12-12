#!/bin/bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
if [[ -z ${PLAN_XCODE_HELD:-} ]]; then
    exec hostload run --pool xcode --size small --strict --wait 180 --label pearl-merchants -- bash "$0"
fi
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-merchants.XXXXXX")
printf 'Shop fixture output: %s\n' "$out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
xcrun clang++ -std=c++20 -O2 -fobjc-arc -I"$root/src" "$root/tests/native-merchants.mm" "$root/src/Renderer.mm" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
    -o "$out/native-merchants"
for pack in legacy retail chart; do
    mkdir -p "$out/$pack/textures"
    ln -s ../Pearl.metallib "$out/$pack/Pearl.metallib"
done
for pack in legacy retail; do
    ln -s "$root/assets/textures/Facade.png" "$out/$pack/textures/Facade.png"
done
ln -s "$root/assets/textures/Merchants.png" "$out/retail/textures/Merchants.png"
"$out/native-merchants" "$out"
