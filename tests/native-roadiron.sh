#!/bin/bash
# Cast iron road covers (docs/RoadIron.md). Lane: native-test (Mac).
# Compiles the full shader library, checks the four call sites, then runs a GPU
# probe of src/RoadIron.metal.h through Pearl.metal: tag decoding, the reserved
# roughness band through a real RGB10A2 store, and the pattern against the same
# arithmetic compiled for the CPU. No app run.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-roadiron.XXXXXX")
printf 'RoadIron output: %s\n' "$out"
metal="$root/src/Pearl.metal"
[[ $(grep -c 'roadIron::band(' "$metal") -ge 3 ]] || { echo "roadiron: FAIL band tests missing in Pearl.metal"; exit 1; }
grep -q 'roadIron::surface(' "$metal" || { echo "roadiron: FAIL material call missing"; exit 1; }
grep -q 'uint lm=iron ? uint(Asphalt) : m;' "$metal" || { echo "roadiron: FAIL night mapping missing"; exit 1; }
echo "ok   call sites"
xcrun -sdk macosx metal -I"$root/src" -c "$metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
cat > "$out/probe.metal" <<'EOF'
#include "Pearl.metal"
struct Case { float4 q; };          // x, y, class, footprint
struct Result { float4 pattern; uint4 tag; };
kernel void probe(device const Case* cases [[buffer(0)]], device Result* out [[buffer(1)]],
                  texture2d<float, access::read_write> store [[texture(0)]], uint i [[thread_position_in_grid]]) {
    Case c=cases[i];
    RoadIronPattern p=roadIronPattern(c.q.x,c.q.y,uint(c.q.z),c.q.w);
    float2 uv=float2(PEARL_ROADIRON_U+c.q.x,PEARL_ROADIRON_V-PEARL_ROADIRON_STEP*c.q.z+c.q.y);
    // Roughness through a real 10-bit store: iron 1, plain Metal .36, bronze .565, a near miss .99.
    float rough[4]={1.f,.36f,.565f,.99f};
    store.write(float4(0,0,rough[i&3u],1),uint2(i%4096u,0));
    out[i]={float4(p.height,p.tone,p.recess,p.raised),
            uint4(roadIron::classOf(uv),roadIron::classOf(float2(1784.f,-1784.f))+roadIron::classOf(float2(c.q.x*900.f,c.q.y*900.f)),
                  0u,0u)};
}
kernel void band(texture2d<float, access::read> store [[texture(0)]], device uint* out [[buffer(0)]], uint i [[thread_position_in_grid]]) {
    out[i]=roadIron::band(store.read(uint2(i%4096u,0)).z) ? 1u : 0u;
}
EOF
xcrun -sdk macosx metal -I"$root/src" -c "$out/probe.metal" -o "$out/probe.air"
xcrun -sdk macosx metallib "$out/probe.air" -o "$out/probe.metallib"
xcrun clang++ -std=c++20 -O2 -fobjc-arc -I"$root/src" "$root/tests/native-roadiron.mm" "$root/src/Renderer.mm" \
  -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics -o "$out/native-roadiron"
"$out/native-roadiron" "$out/probe.metallib" "$out"
