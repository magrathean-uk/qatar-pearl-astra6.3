#!/bin/bash
# Date palm trunk relief (docs/DateTrunk.md). Lane: native-test (Mac).
# Compiles the full shader library, checks the call sites, then runs a GPU
# probe of src/DateTrunk.metal.h through Pearl.metal: tag decoding and the
# relief arithmetic against the same code compiled for the CPU. No app run.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-datetrunk.XXXXXX")
printf 'DateTrunk output: %s\n' "$out"
metal="$root/src/Pearl.metal"
grep -q 'm==Bark ? dateTrunk::plain(uv)' "$metal" || { echo "datetrunk: FAIL surfaceUV does not undo the tag"; exit 1; }
grep -q 'dateTrunk::surface(i.uv' "$metal" || { echo "datetrunk: FAIL material call missing"; exit 1; }
[[ $(grep -c 'surfaceUV(m,i.uv)' "$metal") -ge 3 ]] || { echo "datetrunk: FAIL bark texture sites bypass surfaceUV"; exit 1; }
echo "ok   call sites"
xcrun -sdk macosx metal -I"$root/src" -c "$metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
cat > "$out/probe.metal" <<'EOF'
#include "Pearl.metal"
struct Case { float4 q; };          // a, h, slot, footprint
struct Result { float4 r; float4 s; float4 uv; };
kernel void probe(device const Case* cases [[buffer(0)]], device Result* out [[buffer(1)]], uint i [[thread_position_in_grid]]) {
    Case c=cases[i];
    DateTrunkRelief r=dateTrunkRelief(c.q.x,c.q.y,uint(c.q.z),c.q.w,6.f);
    float2 uv=float2(PEARL_DATETRUNK_U+PEARL_DATETRUNK_STEP*c.q.z+2.f*c.q.x,c.q.y);
    float2 plain=dateTrunk::plain(uv);
    out[i]={float4(r.height,r.shade,r.sx,r.sy),float4(r.warm,r.rough,r.keep,float(dateTrunk::slot(uv))),
            float4(plain,dateTrunk::tagged(uv) ? 1.f : 0.f,
                   (dateTrunk::tagged(float2(2.f*c.q.x,c.q.y)) || dateTrunk::tagged(float2(1784.f,-1784.f)) ||
                    dateTrunk::tagged(float2(12.9f,c.q.y))) ? 1.f : 0.f)};
}
EOF
xcrun -sdk macosx metal -I"$root/src" -c "$out/probe.metal" -o "$out/probe.air"
xcrun -sdk macosx metallib "$out/probe.air" -o "$out/probe.metallib"
xcrun clang++ -std=c++26 -O2 -fobjc-arc -I"$root/src" "$root/tests/native-datetrunk.mm" \
  -framework Foundation -framework Metal -o "$out/native-datetrunk"
"$out/native-datetrunk" "$out/probe.metallib"
