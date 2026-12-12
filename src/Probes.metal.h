#ifndef PEARL_PROBES_METAL_H
#define PEARL_PROBES_METAL_H
#include <metal_stdlib>
using namespace metal;
struct PearlProbeSelection {uint4 ids;float4 weights;};
constant sampler pearlProbeSampler(coord::normalized,address::clamp_to_edge,filter::linear);
inline float4 pearlProbeTexel(texture2d<float> atlas,uint id,float2 uv){uint2 tile=uint2(id%32,id/32)*uint2(130,66);float2 p=float2(tile)+float2(1)+float2(fract(uv.x)*128.0f,clamp(uv.y,0.0f,1.0f)*64.0f);return atlas.sample(pearlProbeSampler,p/float2(atlas.get_width(),atlas.get_height()));}
// sky is the renderer's current sky/ground fallback in linear radiance.
// Probe colours are premultiplied by coverage and encode radiance / 4.
inline float3 pearlProbeRadiance(texture2d<float> atlas,PearlProbeSelection selection,float3 direction,float roughness,float3 sky,float3 bakeSun,float3 currentSun){float3 d=normalize(direction);float2 uv=float2(atan2(d.z,d.x)/(2.0f*M_PI_F)+.5f,acos(clamp(d.y,-1.0f,1.0f))/M_PI_F);float sunWeight=smoothstep(.96f,.995f,dot(normalize(bakeSun),normalize(currentSun)));float3 result=sky;for(uint i=0;i<4;i++){float w=selection.weights[i]*sunWeight;if(w<=0)continue;float4 p=pearlProbeTexel(atlas,selection.ids[i],uv);float spread=clamp(roughness,0.0f,1.0f);if(spread>.04f){float2 delta=float2(.04f,.035f)*spread;p=p*.4f+(pearlProbeTexel(atlas,selection.ids[i],uv+float2(delta.x,0))+pearlProbeTexel(atlas,selection.ids[i],uv-float2(delta.x,0))+pearlProbeTexel(atlas,selection.ids[i],uv+float2(0,delta.y))+pearlProbeTexel(atlas,selection.ids[i],uv-float2(0,delta.y)))*.15f;}result+=(p.rgb*4.0f-sky*p.a)*w;}return max(result,0.0f);}
#endif
