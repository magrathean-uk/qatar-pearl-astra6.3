#!/bin/bash
# Driver-height readback of the built arrival meshes, without launching the app.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
if [[ -z ${PLAN_XCODE_HELD:-} ]]; then
    exec hostload run --pool xcode --size small --strict --wait 180 --label pearl-regisglow -- bash "$0"
fi
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-regisglow.XXXXXX")
printf 'St Regis fixture output: %s\n' "$out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
xcrun clang++ -std=c++20 -O1 -fobjc-arc -I"$root/src" "$root/tests/RegisGlow.mm" "$root/src/Renderer.mm" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
    -o "$out/native-regisglow"
mkdir "$out/textures"
for tile in Stone.jpg Stone_n.png Pavers.jpg Pavers_n.png Stucco.jpg Leaves.png Hedge.png; do
    ln -s "$root/assets/textures/$tile" "$out/textures/$tile"
done
MTL_DEBUG_LAYER=1 "$out/native-regisglow" "$out"
