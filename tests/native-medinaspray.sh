#!/bin/bash
# Compile the production library, then exercise its shared vertex path on Metal.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
out=$(mktemp -d "${CLEAN_DEV_BUILDS:?}/pearl-medinaspray.XXXXXX")
echo "Medina spray fixture output $out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
cat > "$out/probe.metal" <<'EOF'
#include "Pearl.metal"
kernel void probe(device const Vertex* vertices [[buffer(0)]],
                  device const ObjectData* objects [[buffer(1)]],
                  constant ViewData* views [[buffer(2)]],
                  device float4* results [[buffer(3)]], uint i [[thread_position_in_grid]]) {
    Pixel o=scenePixel(i,i,vertices,objects,views[i]);
    Vertex v=vertices[i];
    float3 dp=o.p-positionOf(v.p,objects[i]);
    half3 base=half3(linearise(float3(v.c)));
    results[3*i]=float4(dp,float(o.mat==v.mat && all(o.uv==float2(v.u,v.v))));
    results[3*i+1]=float4(float3(o.colour)-float3(base),float(o.colour.g));
    results[3*i+2]=float4(o.n-safeUnit(float3(v.n)),length(o.n));
}
EOF
xcrun -sdk macosx metal -I"$root/src" -c "$out/probe.metal" -o "$out/probe.air"
xcrun -sdk macosx metallib "$out/probe.air" -o "$out/probe.metallib"
xcrun clang++ -std=c++20 -O1 -Wall -Wextra -Werror -fobjc-arc -I"$root/src" \
  "$root/tests/native-medinaspray.mm" -framework Foundation -framework Metal -o "$out/probe"
"$out/probe" "$out/probe.metallib"
