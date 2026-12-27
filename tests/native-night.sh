#!/bin/bash
# Small map-free scenes through the production Metal pipelines.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-night.XXXXXX")
printf 'Night fixture output: %s\n' "$out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
xcrun clang++ -std=c++26 -O2 -fobjc-arc -I"$root/src" "$root/tests/Night.mm" "$root/src/Renderer.mm" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
    -o "$out/native-night"
mkdir -p "$out/retail/textures" "$out/retail/sky"
ln -s ../Pearl.metallib "$out/retail/Pearl.metallib"
for tile in Facade Merchants Sign; do
    ln -s "$root/assets/textures/$tile.png" "$out/retail/textures/$tile.png"
done
ln -s "$root"/assets/sky/spec*.rgba16f "$root/assets/sky/diffuse.rgba16f" \
    "$root/assets/sky/twilight.rgb9e5" "$out/retail/sky/"
"$out/native-night" "$out"
