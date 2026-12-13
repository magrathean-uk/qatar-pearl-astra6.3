#!/bin/bash
# Isolated Metal proof. Reuse an enclosing native-test xcode slot if present.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
if [[ -z ${PLAN_XCODE_HELD:-} ]]; then
    exec hostload run --pool xcode --size small --strict --wait 240 --label pearl-alhambrastone -- bash "$0"
fi
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-alhambrastone.XXXXXX")
echo "Alhambra proof $out"
mkdir "$out"/{control,stone,bare,textures}
ln -s "$root"/assets/textures/Asphalt{.jpg,_n.png} "$out/textures/"
# Remove only the three production hooks in the private comparison library.
grep -v 'alhambraStone::\|"AlhambraStone.metal.h"' "$root/src/Pearl.metal" > "$out/control/Pearl.metal"
for variant in control stone; do
    dir="$out/$variant"
    ln -s "$out/textures" "$root/assets/sky" "$dir/"
    source="$root/src/Pearl.metal"
    if [[ $variant == control ]]; then source="$dir/Pearl.metal"; fi
    xcrun -sdk macosx metal -I"$root/src" -c "$source" -o "$dir/Pearl.air"
    xcrun -sdk macosx metallib "$dir/Pearl.air" -o "$dir/Pearl.metallib"
done
ln -s "$out/stone/Pearl.metallib" "$out/bare/"
xcrun clang++ -std=c++20 -O1 -fobjc-arc -Wall -Wextra -I"$root/src" \
    "$root/tests/AlhambraStone.mm" "$root/src/Renderer.mm" -framework Foundation \
    -framework Metal -framework QuartzCore -framework CoreGraphics -framework ImageIO -o "$out/proof"
MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 MTL_DEBUG_LAYER_ERROR_MODE=assert \
    PEARL_MIRRORS=1 PEARL_TAA=1 "$out/proof" "$out" 2>&1 | tee "$out/run.log"
