#!/bin/bash
# Compile the production Metal library and dispatch lagoonSpray::apply on the GPU
# (docs/LagoonSpray.md). Also registers the real map's terrain. Mac only.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-lagoonspray.XXXXXX")
echo "Lagoon spray fixture output $out"
cat > "$out/probe.metal" <<'EOF'
#include "Pearl.metal"
kernel void probe(device const float4* in [[buffer(0)]], constant ViewData* views [[buffer(1)]],
                  device float4* results [[buffer(2)]], uint i [[thread_position_in_grid]]) {
    float4 s=in[2*i], e=in[2*i+1];
    results[i]=float4(lagoonSpray::apply(s.rgb,e.yz,s.w,uint(e.x),views[i]),0);
}
EOF
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metal -I"$root/src" -c "$out/probe.metal" -o "$out/probe.air"
xcrun -sdk macosx metallib "$out/probe.air" -o "$out/probe.metallib"
xcrun clang++ -std=c++23 -O1 -Wall -Wextra -Werror -fobjc-arc -I"$root/src" \
  "$root/tests/native-lagoonspray.mm" "$root/src/Terrain.cpp" "$root/src/Roads.cpp" "$root/src/Map.cpp" \
  -framework Foundation -framework Metal -o "$out/probe"
"$out/probe" "$out/probe.metallib" "$root/assets/pearl.map"
