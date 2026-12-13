#!/bin/bash
# Mac only. Render isolated road samples with the production Metal pipelines.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
if [[ -z ${PLAN_XCODE_HELD:-} ]]; then
    exec hostload run --pool xcode --size small --strict --wait 240 --label pearl-marsastone -- bash "$0"
fi
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-marsastone.XXXXXX")
echo "Marsa stone output: $out"
mkdir "$out/before" "$out/after" "$out/textures"
ln -s "$root/assets/sky" "$out/sky"
ln -s "$root"/assets/textures/{Asphalt,Concrete,Pavers,Tile}{.jpg,_n.png} "$out/textures/"
# Remove only these hooks in the private control. All other materials, the
# sky, normal maps, day response, TAA and film remain common to the pair.
grep -v 'marsaStone::\|"MarsaStone.metal.h"' "$root/src/Pearl.metal" > "$out/before/Pearl.metal"
for variant in before after; do
    dir=$out/$variant
    source=$root/src/Pearl.metal
    if [[ $variant == before ]]; then source=$dir/Pearl.metal; fi
    ln -s ../sky ../textures "$dir/"
    xcrun -sdk macosx metal -I"$root/src" -c "$source" -o "$dir/Pearl.air"
    xcrun -sdk macosx metallib "$dir/Pearl.air" -o "$dir/Pearl.metallib"
done
xcrun clang++ -std=c++20 -O1 -fobjc-arc -I"$root/src" "$root/tests/native-marsastone.mm" \
    "$root/src/Renderer.mm" -framework Foundation -framework Metal -framework QuartzCore \
    -framework ImageIO -framework CoreGraphics -o "$out/native-marsastone"
PEARL_TAA=1 PEARL_OPTICS=1 "$out/native-marsastone" "$out"
