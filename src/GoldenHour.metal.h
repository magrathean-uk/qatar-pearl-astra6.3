#ifndef PEARL_GOLDEN_HOUR_METAL_H
#define PEARL_GOLDEN_HOUR_METAL_H
#include <metal_stdlib>
using namespace metal;
// Golden-hour sky layer (assets/sky/twilight.rgb9e5, see docs/GoldenHour.md).
// Upper hemisphere, 2048x512 RGBA16F with a box-filtered mip chain made on
// load. Row 0 is the zenith, the bottom edge the horizon. World is +x east,
// +y up, +z south. Source sun measured by tools/sky/twilight.cpp.
constant float3 pearlGoldenSourceSun = float3(0.27861369f, 0.13042696f, 0.95150578f);
constant sampler pearlGoldenSampler(coord::normalized, s_address::repeat, t_address::clamp_to_edge,
                                    filter::linear, mip_filter::linear);
// 1 below sun.y 0.17, 0 from 0.325 (matches pearl::golden::weight).
inline float pearlGoldenWeight(float sunY) { return 1.0f - smoothstep(0.17f, 0.325f, sunY); }
// Azimuth follows the frame sun; altitude is warped piecewise linearly so the
// photographed sun lands on the frame sun while horizon and zenith stay fixed.
inline float2 pearlGoldenUV(float3 worldDirection, float3 worldSun) {
  float3 d = normalize(worldDirection), s = normalize(worldSun);
  float lon = atan2(d.z, d.x) + atan2(pearlGoldenSourceSun.z, pearlGoldenSourceSun.x) - atan2(s.z, s.x);
  float alt = asin(clamp(d.y, 0.0f, 1.0f));
  float targetAlt = clamp(asin(clamp(s.y, -1.0f, 1.0f)), 0.01f, 1.5607f);
  float sourceAlt = asin(pearlGoldenSourceSun.y);
  alt = alt < targetAlt ? alt * sourceAlt / targetAlt
      : sourceAlt + (alt - targetAlt) * (M_PI_2_F - sourceAlt) / (M_PI_2_F - targetAlt);
  return float2(fract(lon / (2.0f * M_PI_F) + 0.5f), clamp(1.0f - alt / M_PI_2_F, 0.0f, 1.0f));
}
// Box mips at 2048 px stand in for the GGX prefiltered day pyramid (1024 px,
// level = roughness*10): level = roughness*11 keeps the same footprint.
inline float3 pearlGoldenSky(texture2d<float> golden, float3 worldDirection, float3 worldSun, float roughness) {
  return golden.sample(pearlGoldenSampler, pearlGoldenUV(worldDirection, worldSun),
                       level(clamp(roughness, 0.0f, 1.0f) * 11.0f)).rgb;
}
#endif
