#!/bin/bash
# Real-Metal check of distant static night pane history (docs/Temporal.md).
# Builds the current shader, a baseline without the pane-history change and a
# scenePixel compute probe, then compares small synthetic scenes. No world.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
if [[ -z ${PLAN_XCODE_HELD:-} && -z ${PANEHISTORY_NO_GATE:-} ]]; then
    exec hostload run --pool xcode --size small --strict --wait 180 --label pearl-panehistory -- env PLAN_XCODE_HELD=1 bash "$0" "$@"
fi
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-panehistory.XXXXXX")
printf 'Pane history fixture output: %s\n' "$out"
mkdir -p "$out/current" "$out/base"
# Baseline: PANEHISTORY_BASE=<rev>, else the committed change reverse-applied to
# today's shader (later edits stay in both), else HEAD before the change lands.
commit=$(git -C "$root" log -1 --format=%H --grep='^Accumulate distant static night panes' -- src/Pearl.metal 2>/dev/null || true)
if [[ -n ${PANEHISTORY_BASE:-} ]]; then
    git -C "$root" show "$PANEHISTORY_BASE:src/Pearl.metal" > "$out/base/Pearl.metal"
elif [[ -n $commit ]]; then
    cp "$root/src/Pearl.metal" "$out/base/Pearl.metal"
    git -C "$root" diff "$commit^" "$commit" -- src/Pearl.metal | patch -s -R "$out/base/Pearl.metal"
else
    git -C "$root" show HEAD:src/Pearl.metal > "$out/base/Pearl.metal"
fi
cp "$root/src/Pearl.metal" "$out/current/Pearl.metal"
if cmp -s "$out/current/Pearl.metal" "$out/base/Pearl.metal"; then
    echo "note: baseline equals current shader; the check is expected to fail"
fi
for side in current base; do
    cat > "$out/$side/probe.metal" <<'METAL'
#include "Pearl.metal"
// Classification and clip position from the production scene vertex path.
kernel void paneClass(device const Vertex* vertices [[buffer(0)]],
                      device const ObjectData* objects [[buffer(1)]],
                      constant ViewData* views [[buffer(2)]],
                      device float4* results [[buffer(3)]], uint i [[thread_position_in_grid]]) {
    Pixel p=scenePixel(vertices[i],objects[i],views[i]);
    results[i]=float4(float(p.dynamicObject),p.position.x,p.position.y,float(p.room!=0));
}
METAL
    (cd "$out/$side" &&
     xcrun -sdk macosx metal -I"$root/src" -c Pearl.metal -o Pearl.air &&
     xcrun -sdk macosx metallib Pearl.air -o Pearl.metallib &&
     xcrun -sdk macosx metal -I"$root/src" -c probe.metal -o probe.air &&
     xcrun -sdk macosx metallib probe.air -o probe.metallib) &
done
wait
xcrun clang++ -std=c++20 -O2 -Wall -Wextra -fobjc-arc -I"$root/src" "$root/tests/native-panehistory.mm" "$root/src/Renderer.mm" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
    -o "$out/native-panehistory"
"$out/native-panehistory" "$out/current" "$out/base" "$out"
