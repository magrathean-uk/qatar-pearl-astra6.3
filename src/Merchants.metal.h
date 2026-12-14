#pragma once

// The renderer packs the pair of room numbers and a dressing seed into the
// static instance tint's fourth component. Select once on the vertex side.
// Neither the cell nor its orientation depends on any interpolated value.
constant uint merchantSlot = Count;
uint shopRoom(Vertex v, float bank) {
    if (v.mat!=Facade || v.v<.5f || v.v>1.f || v.u<0.f || v.u>1.f || bank<2.f) return 0;
    uint pair=uint(bank)-2u;
    bool right=(pair&(1u<<16)) ? v.p.x>=0.f : v.u>=.5f;
    uint room=(pair>>(right ? 4u : 0u))&15u;
    uint seed=((pair>>8)^(right ? 0xadu : 0u))&255u;
    return 0x1000u | (seed<<4) | room;
}

// A 4x4 sheet reaches one texel per room at mip 8. Bound the bilinear
// footprint at both contributing mips, including subpixel windows. Implicit
// anisotropic taps can otherwise reach into the next display at a raking view.
float3 shopImage(texture2d_array<float> albedos, uint mask, uint room, float2 uv) {
    constexpr sampler interior(coord::normalized, address::clamp_to_edge,
                               filter::linear, mip_filter::linear);
    float2 dx=dfdx(uv), dy=dfdy(uv);
    float footprint=sqrt(max(dot(dx,dx),dot(dy,dy)));
    float margin=clamp(footprint,.016f,.5f);
    float2 cell=float2(room&3u,room>>2);
    float2 st=(cell+clamp(uv,margin,1.f-margin))*.25f;
    float lod=log2(clamp(footprint*256.f,1.f,256.f));
    uint slice=popcount(mask&((1u<<merchantSlot)-1u));
    return albedos.sample(interior,st,slice,level(lod)).rgb;
}

float3 shopAlbedo(texture2d_array<float> albedos, uint mask, uint key,
                  float2 uv, float3 ray, float3 normal) {
    uint room=key&15u, seed=key>>4;
    float2 pane=(uv-float2(uv.x>=.5f ? .5f : 0.f,.5f)-.006f)/.488f;
    // Project the eye ray a short distance behind the installed glazing.
    // Compress the slope at grazing angles. Beyond the opening the ray meets
    // a shaded return, not the neighbouring display or a stretched edge.
    float3 across=safeUnit(cross(float3(0,1,0),normal));
    float3 down=cross(across,normal);
    float depth=dot(ray,normal);
    float2 slope=float2(dot(ray,across),dot(ray,down)) *
                 rsqrt(max(depth*depth+.16f*dot(ray,ray),1.e-8f));
    float2 hit=pane+slope*float2(.069f,.057f);
    float2 edges=min(hit,1.f-hit);
    float edge=min(edges.x,edges.y);
    float2 photo=.5f+(hit-.5f)*(.94f-.025f*float(seed&3u));
    if (seed&4u) photo.x=1.f-photo.x;
    float3 display=shopImage(albedos,mask,room,photo);

    // Preserve small warm highlights in the source. Recesses, drawn blinds
    // and broad pale marble surfaces should still read darker than the street.
    float exposure=.22f+.035f*float((seed>>3)&7u);
    if (room==5u || room==14u) exposure*=.58f;
    float warm=smoothstep(.38f,.86f,display.r)*smoothstep(.06f,.36f,display.r-display.b);
    float shade=.60f+.40f*smoothstep(.0f,.095f,edge);
    float3 roomColour=display*(exposure+.28f*warm)*shade;
    return mix(float3(.012f,.009f,.007f),roomColour,smoothstep(-.015f,.015f,edge));
}
