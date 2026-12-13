#!/bin/bash
# Headless LC300 test. The reference uses the same renderer and resources
# with only the windscreen invocation omitted from the develop shader.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
if [[ -z ${PLAN_XCODE_HELD:-} ]]; then
    exec hostload run --pool xcode --size small --strict --wait 180 --label pearl-windscreen -- bash "$0"
fi
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-windscreen.XXXXXX")
printf 'Windscreen fixture output: %s\n' "$out"
mkdir "$out/base"
test "$(grep -Fc 'windscreen::apply(' "$root/src/Pearl.metal")" -eq 1
grep -Fv 'windscreen::apply(' "$root/src/Pearl.metal" > "$out/base/Pearl.metal"
for src in "$root/src" "$out/base"; do
    dir=$out
    if [[ "$src" == "$out/base" ]]; then dir=$src; fi
    xcrun -sdk macosx metal -I"$root/src" -c "$src/Pearl.metal" -o "$dir/Pearl.air"
    xcrun -sdk macosx metallib "$dir/Pearl.air" -o "$dir/Pearl.metallib"
done
xcrun clang++ -std=c++20 -O1 -fobjc-arc -I"$root/src" "$root/tests/native-windscreen.mm" \
    "$root/src/Renderer.mm" "$root/src/Vehicles.cpp" "$root/src/Motion.cpp" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
    -o "$out/native-windscreen"
MTL_DEBUG_LAYER=1 "$out/native-windscreen" "$out" 2>&1 | tee "$out/run.log"
