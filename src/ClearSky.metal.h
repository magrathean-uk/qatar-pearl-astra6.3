#ifndef PEARL_CLEAR_SKY_METAL_H
#define PEARL_CLEAR_SKY_METAL_H
#include <metal_stdlib>
#include "GoldenHour.metal.h"
using namespace metal;
// Clear daytime cirrus wisps (docs/ClearSky.md, fit skyFit20 against the
// Qanat sun17 drive). The golden-hour panorama (CC0 Citrus Orchard, bound as
// the golden layer) is read only through its red/blue ratio: thin warm-lit
// wisps rise above the blue sky while the photographed sun, flare and
// lighting cancel out, so the procedural sun stays the only sun.
// Panorama longitude in turns: world azimuth minus frame-sun azimuth plus
// this offset, which is atan2(source sun z,x) - 0.906 rad (fitted yaw) + 0.5.
constant float pearlClearSkyLonOffset = 0.56047023f;
// Mean red/blue ratio of panorama rows 0-8 (zenith, base mip). Above about
// 82 degrees the ratio eases to it so the zenith has one value from every
// azimuth instead of a pinched top row.
constant float pearlClearSkyZenithRatio = 0.645f;
// Blend weight, zero below 1.5 degrees, for roughness from .38 or without a
// clear day. Each factor is continuous, so the cut-offs leave no seam.
inline float pearlClearSkyWeight(float clearDay, float alt, float rough) {
  return clearDay * smoothstep(0.026f, 0.227f, alt) * (1.0f - smoothstep(0.19f, 0.38f, rough));
}
// Panorama coordinates: equal-angle altitude (no golden-hour warp), longitude
// left to the sampler's repeat address mode, so the seam filters across.
inline float2 pearlClearSkyUV(float3 ray, float3 sun, float alt) {
  float lon = (atan2(ray.z, ray.x) - atan2(sun.z, sun.x)) * 0.15915494f + pearlClearSkyLonOffset;
  return float2(lon, 1.0f - 0.63661977f * asin(min(alt, 1.0f)));
}
// Wisp cover 0..1 from the filtered panorama colour. lobe = cos(sun)^7.
inline float pearlClearSkyLayer(float3 wisps, float v, float lobe) {
  float ratio = wisps.r / max(0.0001f, wisps.b);
  ratio = mix(pearlClearSkyZenithRatio, ratio, smoothstep(0.012f, 0.09f, v));
  return pow(smoothstep(0.42f + 0.15f * lobe, 1.01f + 0.21f * lobe, ratio), 1.4f);
}
// One explicit-LOD tap: no derivatives, so it is safe in divergent control
// flow and does not shimmer with camera motion. weight from pearlClearSkyWeight.
inline float3 pearlClearSky(texture2d<float> golden, float3 skyL, float3 ray, float3 sun,
                            float alt, float lobe, float rough, float weight) {
  float2 uv = pearlClearSkyUV(ray, sun, alt);
  float3 wisps = golden.sample(pearlGoldenSampler, uv, level(0.40f + rough * 11.0f)).rgb;
  float layer = pearlClearSkyLayer(wisps, uv.y, lobe);
  float3 wispSky = skyL * float3(0.439f, 0.564f, 0.521f) + layer * float3(0.548f, 0.792f, 0.795f);
  return mix(skyL, wispSky, weight);
}
#endif
