#pragma once
// Street 110 and the Via Marsa Arabia throughabout. Private to Pearl.metal.
namespace marsaStone {
// MarsaGrade.hpp, in x,z. Subtract the origin from the eye before adding
// the interpolated displacement. Keep millimetres out of the half varyings.
constant float2 origin = float2(-929.09f,-29.49f);
constant float2 along = float2(.9490925f,.3149975f);
constant float2 across = float2(-along.y,along.x);
inline float2 survey(float2 v) { return float2(dot(v,along),dot(v,across)); }

inline float weight(uint m,float2 sd,float y,float2 uv,float3 tint) {
    if (m==Concrete) {
        // Only marsa::drainage lays its channels at +5 mm with UV=(s,d).
        return sd.x>=-210.01f && sd.x<=-55.99f && abs(sd.y)<8.1f &&
               abs(y-.005f)<.001f && all(abs(uv-sd)<.002f) ? 1.f : 0.f;
    }
    // marsa::relay is red even on the pale border. Generic road aggregate
    // is neutral to blue. Follow the original west blend and stop at the
    // common section where MarsaPaving.hpp takes over the threshold.
    if (abs(y)>.001f || sd.x < -228.f || sd.x>=-38.6f || tint.r<=tint.g) return 0;
    float avenue=smoothstep(-228.f,-219.f,sd.x)*(1-smoothstep(8.2f,10.f,abs(sd.y)));
    float ring=1-smoothstep(28.5f,30.f,length(sd-float2(-65.551f,-2.221f)));
    return max(avenue,ring)*smoothstep(.04f,.34f,(tint.r-tint.g)/max(tint.r,.01f));
}

// Integral of a rectangular strip over a pixel. Even when the two edges
// fall in one pixel their difference retains the correct fractional area.
inline float2 strip(float2 d,float halfWidth,float2 span) {
    return saturate((halfWidth-d)/span+.5f)-saturate((-halfWidth-d)/span+.5f);
}

inline void apply(Pixel i,constant ViewData& view,float4 coarse,float4 fine,
                  thread float3& base,thread float& cavity,thread float3& n,thread float& rough) {
    if ((i.mat!=Asphalt && i.mat!=Concrete) || i.dynamicObject || i.n.y<.995f) return;
    float2 rel=survey(i.p.xz);
    float2 sd=survey(view.eyeTime.xz-origin)+rel;
    float3 tint=float3(i.colour);
    float w=weight(i.mat,sd,view.eyeTime.y+i.p.y,i.uv,tint);

    // Different foreshortening along and across the carriageway. Take
    // derivatives before the alternating offset, never across a floor().
    const float2 pitch=float2(.20f,.10f);
    float2 span=max(fwidth(rel),float2(.0002f));
    if (w<=0) return;
    float2 cycles=span/pitch;
    float2 resolved=1-smoothstep(.23f,.74f,cycles);
    // The staggered ends also depend on the course being resolved when
    // looking across the street. Long joints survive a view along it.
    resolved.x*=resolved.y;
    float face=resolved.x;
    float grit=fine.g-.5f, pits=fine.a-.5f;
    // Displace the shared joint so both neighbours follow the same line.
    float2 drift=float2(.006f,.0035f)*(fine.ra-.5f)+float2(pits,grit)*.0014f;
    float2 q=(sd+drift)/pitch;
    q.x+=.5f*float(int(floor(q.y))&1);
    int2 block=int2(floor(q));
    float2 d=(fract(q+.5f)-.5f)*pitch;
    // The 510 mm cross channels cut the bond on both sides. Use one
    // slate mix across all three strips so the colour follows whole blocks.
    float cut=sd.x+(sd.x < -171.5f ? 199.f : 144.f);
    float edge=abs(cut)-.255f;
    bool channel=i.mat==Concrete;
    bool crossDrain=channel && edge<.0002f;
    bool overDrain=(sd.y>=1.08f && sd.y<=7.36f) || (sd.y>=-7.24f && sd.y<=-.96f);
    if (overDrain && abs(edge)<abs(d.x))
        d.x=edge*sign(cut);
    float2 batch=hashGrid(block,4096)-.5f;
    float2 tilt=hashGrid(block+int2(39,713),4096)-.5f;
    float depth=batch.y*face;

    // 3-5 mm sand joint. The two opposing shoulders cancel in the normal
    // when seen together but retain their area in albedo and roughness.
    float gap=.002f+.0006f*depth+.0004f*pits;
    float bevel=.0028f+.0021f*depth+.0023f*pits;
    float2 corner=saturate((.009f-abs(d.yx))/.007f)*resolved.yx;
    d=sign(d)*max(float2(0),abs(d)-corner*corner*(.0017f+.0014f*depth));
    float2 mortar=strip(d,gap,span)*resolved;
    float2 lipA=strip(d-gap-.5f*bevel,.5f*bevel,span)*resolved;
    float2 lipB=strip(d+gap+.5f*bevel,.5f*bevel,span)*resolved;
    float joint=mortar.x+mortar.y-mortar.x*mortar.y;
    float shoulder=min(1-joint,max(lipA.x+lipB.x,lipA.y+lipB.y));
    float2 slope=(lipB-lipA)*(.33f+.25f*depth+.19f*pits);

    // Worn tyre paths follow the kerb taper in Street110.hpp. Coarse
    // clusters carry the powder from face to face. Local pores and chips
    // come from the existing mip-filtered aggregate, without a new atlas.
    float bend=saturate((sd.x+143.f)/45.f);
    float lane=sd.y>0 ? 4.22f+.295f*bend : -4.10f+1.14f*bend;
    float track=1-smoothstep(.09f,.55f,abs(abs(sd.y-lane+.25f*(coarse.r-.5f))-.82f));
    track*=1-smoothstep(8.f,11.f,abs(sd.y));
    float powder=smoothstep(.53f,.74f,coarse.r+.47f*(coarse.a-.5f)+.17f*(fine.r-.5f));
    float wear=saturate(.57f*track+.39f*powder+.28f*depth+.14f*pits);
    float chalk=smoothstep(.38f,.98f,powder+.33f*depth+.44f*pits);
    float scuff=chalk*saturate(.68f+.66f*pits+.45f*grit+.38f*depth);
    float fleck=smoothstep(.67f,.95f,fine.a+.36f*grit+.12f*batch.x*face);

    // Retain part of the original per-vertex tint for shoulders and
    // wheel paths, attenuating the old broad triangle-sized header bands.
    float west=smoothstep(82.f,172.f,-sd.x);
    float3 fired=mix(float3(.50f,.166f,.086f),float3(.432f,.211f,.195f),west);
    float3 stone=mix(fired,tint,.25f);
    if (channel) stone=crossDrain ? float3(.069f,.071f,.064f) : tint*1.19f;
    stone*=1.f+.27f*batch.x*face+.12f*depth+.23f*pits+.19f*grit+
           .19f*(coarse.r-.5f)-.14f*track+.065f*powder;
    stone*=1.f+float3(-.042f,.093f,.19f)*tilt.y*face;
    stone+=float3(.078f,.065f,.051f)*fleck*(.33f+powder)*(channel ? .26f : 1.f);
    stone=mix(stone,stone*(.31f+.19f*depth+.15f*pits+.10f*wear)+
              float3(.116f,.094f,.073f)*chalk,joint);
    stone+=float3(.114f,.092f,.070f)*shoulder*(.22f+3.25f*scuff+.66f*wear+.30f*depth);

    slope+=tilt*float2(.029f,.044f)*face;
    float2 normal=along*slope.x+across*slope.y+float2(grit,pits)*(.067f-.033f*wear);
    float finish=max(.64f,(channel ? .87f : .749f)-.094f*wear+.092f*depth+.065f*pits);
    finish=mix(finish,(channel ? .61f : .425f)-.081f*wear-.047f*scuff,shoulder);
    finish=mix(finish,.89f,joint);
    base=mix(base*cavity,stone,w);
    cavity=1;
    n=safeUnit(mix(n,float3(normal.x,1,normal.y),w));
    rough=mix(rough,finish,w);
}

inline void rear(Pixel i,constant ViewData& view,thread float3& base,thread float3& n) {
    // No noise tile on the compact rear pass. Keep its block phase and LOD.
    float cavity=1, rough=1;
    apply(i,view,float4(.5f),float4(.5f),base,cavity,n,rough);
}

// Ordinary asphalt bottoms out at .641 roughness. On polished stone lips
// only, let the existing shadowed GGX lobe approach the Pavers response.
inline float glint(float3 world,float3 base,float rough) {
    float w=weight(Asphalt,survey(world.xz-origin),world.y,float2(0),base);
    return .55f*w*(1-smoothstep(.41f,.63f,rough));
}
} // namespace marsaStone
