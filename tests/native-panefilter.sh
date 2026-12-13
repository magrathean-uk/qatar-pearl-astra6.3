#!/bin/bash
# Exercise the production night window function with real fragment derivatives.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
if [[ -z ${PLAN_XCODE_HELD:-} ]]; then
    exec hostload run --pool xcode --size small --strict --wait 180 --label pearl-panefilter -- bash "$0"
fi
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-panefilter.XXXXXX")
printf 'Pane fixture output: %s\n' "$out"
cat > "$out/chart.metal" <<'METAL'
#include "Pearl.metal"
struct Probe { float2 centre, width; uint key, material, shop, pad; };
vertex float4 paneVertex(uint i [[vertex_id]]) {
    return float4(i==1 ? 3.f : -1.f, i==2 ? 3.f : -1.f, 0, 1);
}
fragment float4 paneChart(float4 position [[position]], device const Probe* probes [[buffer(0)]]) {
    // One entry per aligned 2x2 quad. Read the top left sample, leave the
    // other lanes active for dfdx/dfdy just as on a metre-mapped strip.
    uint2 p=uint2(position.xy);
    Probe q=probes[(p.y>>1)*256+(p.x>>1)];
    float2 uv=q.centre+float2(p&1u)*q.width;
    if (q.material==Glass) uv*=float2(3.92f,3.48f);
    float3 colour=float3(.04f,.08f,.075f);
    bool lit=night::window(q.key,q.material,uv,q.shop,colour);
    return float4(colour,lit ? 1.f : 0.f);
}
METAL
xcrun -sdk macosx metal -I"$root/src" -c "$out/chart.metal" -o "$out/chart.air"
xcrun -sdk macosx metallib "$out/chart.air" -o "$out/chart.metallib"
xcrun clang++ -std=c++20 -O1 -fobjc-arc -I"$root/src" "$root/tests/native-panefilter.mm" \
    -framework Foundation -framework Metal -o "$out/native-panefilter"
MTL_DEBUG_LAYER=1 "$out/native-panefilter" "$out/chart.metallib"
