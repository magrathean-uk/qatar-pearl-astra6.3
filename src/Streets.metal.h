#ifndef PEARL_STREETS_METAL_H
#define PEARL_STREETS_METAL_H
#include <metal_stdlib>
using namespace metal;
constant sampler pearlStreetsSampler(coord::normalized, address::clamp_to_edge, filter::linear);
struct PearlStreetLighting { float visibility; float3 bounce; };
// gradeY is local ground elevation in the same coordinates as worldPosition.y.
// Multiply bounce by incoming diffuse-sky radiance and surface albedo in the caller.
inline PearlStreetLighting pearlStreetLighting(texture2d<float> field, float3 worldPosition,
                                                float3 worldNormal, float gradeY) {
  const float2 origin = float2(-4200.0f, -3400.0f);
  const float2 extent = float2(6600.0f, 5706.25f);
  float2 uv = (worldPosition.xz - origin) / extent;
  if (any(uv < 0.0f) || any(uv >= 1.0f)) return {1.0f, float3(0.0f)};
  float4 a = field.sample(pearlStreetsSampler, uv);
  float ceiling = a.b * 510.0f;
  float altitude = max(0.0f, worldPosition.y - gradeY);
  float heightWeight = ceiling > 0.0f ? 1.0f - smoothstep(0.65f * ceiling, max(ceiling, 2.0f), altitude) : 0.0f;
  float normalWeight = smoothstep(0.0f, 0.5f, worldNormal.y);
  float weight = heightWeight * normalWeight;
  float contact = mix(0.92f, 1.0f, smoothstep(0.0f, 8.0f, a.a * 32.0f));
  return {mix(1.0f, a.r * contact, weight), float3(0.78f, 0.67f, 0.55f) * a.g * weight};
}
#endif
