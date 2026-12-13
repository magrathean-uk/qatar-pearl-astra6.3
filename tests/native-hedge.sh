#!/bin/bash
# Clipped hedge leaf material (docs/Hedge.md). Mac only; production renderer.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
if [[ -z ${PLAN_XCODE_HELD:-} ]]; then
    exec hostload run --pool xcode --size small --strict --wait 180 --label pearl-hedge -- bash "$0"
fi
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-hedge.XXXXXX")
printf 'Hedge output: %s\n' "$out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
xcrun clang++ -std=c++20 -O2 -fobjc-arc -I"$root/src" "$root/tests/native-hedge.mm" "$root/src/Renderer.mm" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
    -o "$out/native-hedge"
for pack in plain hedge; do
    mkdir -p "$out/$pack/textures"
    ln -s ../Pearl.metallib "$out/$pack/Pearl.metallib"
    ln -s "$root/assets/textures/Concrete.jpg" "$out/$pack/textures/Concrete.jpg"
done
ln -s "$root/assets/textures/Hedge.png" "$out/hedge/textures/Hedge.png"
"$out/native-hedge" "$out"
