#!/bin/bash
# Standalone Mac fixture. No app, map, city or generated geometry cache.
set -euo pipefail
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
if [[ -z ${PLAN_XCODE_HELD:-} ]]; then
    exec hostload run --pool xcode --size small --strict --wait 240 --label pearl-leaflight -- bash "$0"
fi
root=$(cd "$(dirname "$0")/.." && pwd)
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-leaflight.XXXXXX")
echo "LeafLight output: $out"
for version in before after; do
    dir="$out/$version"
    mkdir -p "$dir/textures" "$dir/sky" "$dir-bare"
    flags=(-I"$root/src")
    if [[ $version == before ]]; then flags+=(-DPEARL_LEAFLIGHT=0); fi
    xcrun -sdk macosx metal "${flags[@]}" -c "$root/src/Pearl.metal" -o "$dir/Pearl.air"
    xcrun -sdk macosx metallib "$dir/Pearl.air" -o "$dir/Pearl.metallib"
    ln -s "$root"/assets/textures/{Grass.jpg,Leaves.png,Hedge.png,Facade.png,Merchants.png,Sign.png} "$dir/textures/"
    ln -s "$root"/assets/sky/{spec*,diffuse}.rgba16f "$dir/sky/"
    ln -s "$dir/Pearl.metallib" "$dir-bare/"
done
# The fixture uses the renderer's private tile loader for a raw coverage
# check, so Renderer.mm is already compiled in this translation unit.
xcrun clang++ -std=c++20 -O1 -fobjc-arc -I"$root/src" "$root/tests/native-leaflight.mm" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO \
    -framework CoreGraphics -o "$out/native-leaflight"
PEARL_TAA=1 PEARL_OPTICS=0 PEARL_SHORE=0 "$out/native-leaflight" "$out"
