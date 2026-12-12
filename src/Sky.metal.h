#ifndef PEARL_SKY_METAL_H
#define PEARL_SKY_METAL_H
#include <metal_stdlib>
using namespace metal;
// Source sun is inserted after the offline analysis. World is +x east, +y up, +z south.
constant float3 pearlSkySourceSun = float3(0.61082757f, 0.65433359f, 0.44579956f);
constant sampler pearlSkySampler(coord::normalized, s_address::repeat, t_address::clamp_to_edge, filter::linear, mip_filter::linear);
inline float2 pearlSkyUV(float3 worldDirection, float3 worldSun) {
  float3 d = normalize(worldDirection), s = normalize(worldSun);
  float sunLongitude = atan2(s.z, s.x);
  float sourceLongitude = atan2(pearlSkySourceSun.z, pearlSkySourceSun.x);
  float lon = atan2(d.z, d.x) + sourceLongitude - sunLongitude;
  float alt = asin(clamp(d.y, -1.0f, 1.0f));
  float targetAlt = clamp(asin(clamp(s.y, -1.0f, 1.0f)), 0.01f, 1.5607f);
  float sourceAlt = clamp(asin(pearlSkySourceSun.y), 0.01f, 1.5607f);
  // Piecewise linear latitude warp aligns sun altitudes, while fixing horizon and zenith.
  if (alt > 0.0f) alt = alt < targetAlt ? alt * sourceAlt / targetAlt
      : sourceAlt + (alt - targetAlt) * (M_PI_F * 0.5f - sourceAlt) / (M_PI_F * 0.5f - targetAlt);
  return float2(fract(lon / (2.0f * M_PI_F) + 0.5f), clamp(0.5f - alt / M_PI_F, 0.0f, 1.0f));
}
inline float3 pearlSkySpecular(texture2d<float> sky, float3 worldDirection, float3 worldSun, float roughness) {
  return sky.sample(pearlSkySampler, pearlSkyUV(worldDirection, worldSun), level(clamp(roughness, 0.0f, 1.0f) * 10.0f)).rgb;
}
inline float3 pearlSkyDiffuse(texture2d<float> diffuseSky, float3 worldNormal, float3 worldSun) {
  return diffuseSky.sample(pearlSkySampler, pearlSkyUV(worldNormal, worldSun)).rgb;
}
#endif
