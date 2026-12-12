#ifndef PEARL_GROUNDLIGHT_METAL_H
#define PEARL_GROUNDLIGHT_METAL_H
#include <metal_stdlib>
using namespace metal;
struct PearlGroundLightUniforms {float2 origin,extent;float base,step,width,height;};
constant sampler pearlGroundLightSampler(coord::normalized,address::clamp_to_edge,filter::linear);
// Returns neutral 1 outside coverage, on walls, or away from the baked receiver height.
inline float pearlGroundVisibility(texture2d<float> field,constant PearlGroundLightUniforms& u,float3 worldPosition,float3 worldNormal){float2 uv=(worldPosition.xz-u.origin)/u.extent;if(any(uv<0.0f)||any(uv>=1.0f))return 1.0f;float2 a=field.sample(pearlGroundLightSampler,uv).rg;float code=a.g*255.0f;if(code<.5f)return 1.0f;float groundY=u.base+(code-1.0f)*u.step;float heightWeight=1.0f-smoothstep(.35f,1.1f,abs(worldPosition.y-groundY));float normalWeight=smoothstep(.35f,.8f,worldNormal.y);float validWeight=smoothstep(.5f,1.5f,code);return mix(1.0f,a.r,heightWeight*normalWeight*validWeight);}
// Apply only to the chosen indirect-light component, never direct sun or specular.
inline float pearlGroundIndirectFactor(texture2d<float>field,constant PearlGroundLightUniforms&u,float3 worldPosition,float3 worldNormal,float portion){return mix(1.0f,pearlGroundVisibility(field,u,worldPosition,worldNormal),clamp(portion,0.0f,1.0f));}
#endif
