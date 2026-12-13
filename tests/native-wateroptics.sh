#!/bin/bash
# Small headless Metal chart. No app, map loader or island build.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
if [[ -z ${PLAN_XCODE_HELD:-} ]]; then
    exec hostload run --pool xcode --size small --strict --wait 180 --label pearl-wateroptics -- bash "$0"
fi
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-wateroptics.XXXXXX")
printf 'Water fixture output: %s\n' "$out"
# Compile the actual entry points and a numerical probe in the same library.
cat > "$out/chart.metal" <<'METAL'
#include "Pearl.metal"
kernel void waterChart(texture2d<float> mirror [[texture(0)]], device float4* out [[buffer(0)]],
                       uint i [[thread_position_in_grid]]) {
    float t=float(i)/256.f;
    float3 n=normalize(float3(.017f*(2*t-1),1,.023f*sin(14.f*t)));
    float rough=mix(.047f,.154f,t);
    float3 packed=water::pack(encodeNormal(n),rough);
    float3 stored=round(packed*1023.f)/1023.f;
    float3 unpacked=water::unpack(stored);
    out[4*i]=float4(water::fresnel(t),distance(n,decodeNormal(unpacked.xy)),
                    distance(n,decodeNormal(stored.xy)),abs(rough-unpacked.z));
    // Across a sky/opaque edge, then a foreground/opaque depth discontinuity.
    water::Footprint sky=water::footprint(mirror,float2(.25f+.5f*t,.25f),10.f);
    water::Footprint bank=water::footprint(mirror,float2(.25f+.5f*t,.75f),10.f);
    out[4*i+1]=sky.hit;
    out[4*i+2]=float4(bank.hit.rg,bank.hit.a,bank.rejected);
    float2 coord=float2(t,1.f-t);
    float4 ratio=water::depths(mirror,.25f+.5f*coord,10.f);
    // The same four modes seen across, then along, a long pixel footprint.
    float4 k=float4(67,91,128,190);
    float2 across=water::band(float2(0),float2(.001f,0),float2(0,.1f),t,k,0,0,1);
    float2 along=water::band(float2(0),float2(.1f,0),float2(0,.001f),t,k,0,0,1);
    out[4*i+3]=float4(dot(ratio,water::weights(coord)),length(across),length(along),0);
}
METAL
xcrun -sdk macosx metal -I"$root/src" -c "$out/chart.metal" -o "$out/chart.air"
xcrun -sdk macosx metallib "$out/chart.air" -o "$out/Pearl.metallib"
xcrun clang++ -std=c++20 -O2 -fobjc-arc -I"$root/src" "$root/tests/native-wateroptics.mm" \
    "$root/src/Renderer.mm" -framework Foundation -framework Metal -framework QuartzCore \
    -framework ImageIO -framework CoreGraphics -o "$out/native-wateroptics"
mkdir "$out/sky"
ln -s "$root"/assets/sky/spec*.rgba16f "$root"/assets/sky/{diffuse.rgba16f,twilight.rgb9e5,streets.rgba8,shore.rg8} "$out/sky/"
if [[ -n ${PEARL_WATER_REFERENCE:-} ]]; then
    mkdir "$out/reference"
    ln -s "$(cd "$(dirname "$PEARL_WATER_REFERENCE")" && pwd)/$(basename "$PEARL_WATER_REFERENCE")" "$out/reference/Pearl.metallib"
    ln -s ../sky "$out/reference/sky"
fi
"$out/native-wateroptics" "$out"
