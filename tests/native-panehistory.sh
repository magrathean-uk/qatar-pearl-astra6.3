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
# Baseline: the same source compiled with PEARL_PANE_HISTORY=0, the earlier
# unaccumulated panes. Self-contained: no git, works in a source-only archive.
grep -q '^#define PEARL_PANE_HISTORY 1' "$root/src/Pearl.metal" ||
    { echo "pane history FAILED: src/Pearl.metal lacks the PEARL_PANE_HISTORY baseline switch"; exit 1; }
cp "$root/src/Pearl.metal" "$out/current/Pearl.metal"
cp "$root/src/Pearl.metal" "$out/base/Pearl.metal"
pids=()
for side in current base; do
    flag=-UPEARL_PANE_HISTORY # the shipped default
    [[ $side == base ]] && flag=-DPEARL_PANE_HISTORY=0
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
     xcrun -sdk macosx metal "$flag" -I"$root/src" -c Pearl.metal -o Pearl.air &&
     xcrun -sdk macosx metallib Pearl.air -o Pearl.metallib &&
     xcrun -sdk macosx metal "$flag" -I"$root/src" -c probe.metal -o probe.air &&
     xcrun -sdk macosx metallib probe.air -o probe.metallib) &
    pids+=($!)
done
for pid in "${pids[@]}"; do wait "$pid"; done
xcrun clang++ -std=c++20 -O2 -Wall -Wextra -fobjc-arc -I"$root/src" "$root/tests/native-panehistory.mm" "$root/src/Renderer.mm" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
    -o "$out/native-panehistory"
"$out/native-panehistory" "$out/current" "$out/base" "$out"
