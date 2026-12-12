#ifndef PEARL_SHORE_METAL_H
#define PEARL_SHORE_METAL_H
// Coastal water guide (docs/Shore.md). Grid constants match src/Shore.hpp; the loader rejects any other file.
#include <metal_stdlib>
using namespace metal;
constant sampler pearlShoreSampler(coord::normalized, address::clamp_to_edge, filter::linear);
struct PearlShore { float shelf, shelter; };
// A 1x1 placeholder is bound when the file is missing or PEARL_SHORE=0: keep the previous sea colour.
inline bool pearlShoreValid(texture2d<float> field) { return field.get_width() > 1u; }
inline PearlShore pearlShore(texture2d<float> field, float2 xz) {
  const float2 origin = float2(-4220.0f, -3420.0f);
  const float2 extent = float2(3072.0f, 2240.0f) * 2.56f;
  float2 uv = (xz - origin) / extent;
  float2 a = field.sample(pearlShoreSampler, uv).rg;
  // Beyond the guide the edge texels fade to open Gulf within 800 m instead of streaking to the horizon.
  float fade = 1.0f - smoothstep(0.0f, 800.0f, length(max(max(-uv, uv - 1.0f), 0.0f) * extent));
  return {a.x * fade, a.y * fade};
}
// Linear albedo for open Gulf water. shelf: 0 open .. 1 sand showing; plume, grain: world noise in 0..1.
// Anchors sampled from the aerial references (view.tsv), held below their saturation: teal-cobalt offshore,
// teal over the mid shelf, turquoise over the shallows and a pale green-sand over the banks.
inline float3 pearlShoreColour(float shelf, float plume, float grain) {
  float bell = 4.0f * shelf * (1.0f - shelf);
  float s = saturate(shelf + (plume - 0.5f) * (0.10f + 0.26f * bell) + (grain - 0.5f) * 0.07f * bell);
  float3 c = mix(float3(0.0035f, 0.102f, 0.176f), float3(0.0060f, 0.162f, 0.182f), smoothstep(0.0f, 0.36f, s));
  c = mix(c, float3(0.020f, 0.240f, 0.205f), smoothstep(0.30f, 0.72f, s));
  c = mix(c, float3(0.110f, 0.292f, 0.232f), smoothstep(0.70f, 1.0f, s));
  // Soft milky sediment where the shallows meet the mid shelf.
  return mix(c, float3(0.046f, 0.205f, 0.190f), 0.22f * bell * smoothstep(0.55f, 0.85f, plume));
}
#endif
