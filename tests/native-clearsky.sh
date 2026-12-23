#!/bin/bash
# Clear-day cirrus wisps (docs/ClearSky.md). Lane: native-test (Mac). Compiles the
# full shader library, then a probe kernel on the real src/ClearSky.metal.h against
# the skyFit20 prototype, on the real golden layer. No app launch, one GPU probe.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-clearsky-test.XXXXXX")
printf 'Clear-sky fixture output: %s\n' "$out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
cat > "$out/probe.metal" <<'EOF'
#include "ClearSky.metal.h"
struct Case { float4 ray; float4 sun; float4 skyL; float4 knobs; }; // knobs: rough, clearDay
struct Result { float4 helper; float4 prototype; float4 info; };    // info: weight, layer
// skyFit20 as selected (operation for operation), golden flag assumed set.
float3 prototype(texture2d<float> golden, float3 skyL, float3 ray, float3 sun, float clearDay, float rough) {
  float alt = max(0.f, ray.y);
  float lobe = pow(saturate(clamp(dot(ray, sun), -1.f, 1.f)), 7.f);
  if (clearDay > 0 && rough < .38f && alt > .024f) {
    float az = atan2(ray.z, ray.x) + atan2(pearlGoldenSourceSun.z, pearlGoldenSourceSun.x) - atan2(sun.z, sun.x) + -0.906f;
    float a = asin(saturate(alt));
    float2 u = float2(fract(az * .15915494f + .5f), saturate(1.f - .63661977f * (a + 0.000f * sin(a * 2.f) * .50f)));
    float3 wisps = golden.sample(pearlGoldenSampler, u, level(0.40f + rough * 11.f)).rgb;
    float blue = wisps.r / max(.0001f, wisps.b);
    float layer = pow(smoothstep(.42f + .15f * lobe, 1.01f + .21f * lobe, blue), 1.400f);
    float3 lightSky = skyL * float3(0.439f, 0.564f, 0.521f) + layer * float3(0.548f, 0.792f, 0.795f) * 1.000f;
    skyL = mix(skyL, lightSky, clearDay * smoothstep(.026f, 0.227f, alt) * (1.f - smoothstep(.19f, .38f, rough)));
  }
  return skyL;
}
kernel void probe(device const Case* cases [[buffer(0)]], device Result* out [[buffer(1)]],
                  texture2d<float> golden [[texture(0)]], uint i [[thread_position_in_grid]]) {
  Case c = cases[i];
  float3 ray = c.ray.xyz, sun = c.sun.xyz, skyL = c.skyL.xyz;
  float rough = c.knobs.x, clearDay = c.knobs.y;
  float alt = max(0.f, ray.y);
  float lobe = pow(saturate(clamp(dot(ray, sun), -1.f, 1.f)), 7.f);
  // Same call shape as sceneSky in Pearl.metal.
  float w = pearlClearSkyWeight(clearDay, alt, rough);
  float3 helper = skyL;
  float layer = -1.f;
  if (w > 0) {
    helper = pearlClearSky(golden, skyL, ray, sun, alt, lobe, rough, w);
    float2 uv = pearlClearSkyUV(ray, sun, alt);
    layer = pearlClearSkyLayer(golden.sample(pearlGoldenSampler, uv, level(.4f + rough * 11.f)).rgb, uv.y, lobe);
  }
  out[i].helper = float4(helper, 0);
  out[i].prototype = float4(prototype(golden, skyL, ray, sun, clearDay, rough), 0);
  out[i].info = float4(w, layer, 0, 0);
}
EOF
xcrun -sdk macosx metal -I"$root/src" -c "$out/probe.metal" -o "$out/probe.air"
xcrun -sdk macosx metallib "$out/probe.air" -o "$out/probe.metallib"
xcrun clang++ -std=c++23 -O2 -fobjc-arc -I"$root/src" "$root/tests/native-clearsky.mm" \
  -framework Foundation -framework Metal -o "$out/native-clearsky"
"$out/native-clearsky" "$root/assets" "$out/probe.metallib"
