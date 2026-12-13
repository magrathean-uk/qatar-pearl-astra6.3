// Clipped hedge and topiary leaf relief (docs/Hedge.md). Private to Pearl.metal:
// include after the samplers, Material enum, plane() and TileData.
//
// Selected solid Leaves (clipped hedge bodies, box and cone topiary, their flush
// leaves) keep u in [0,1] and carry v = -65536 on every vertex. Everything else,
// including atlas sprigs, flowers, palm blades and trees, keeps its own path.
// The tile sits in the private albedo slot after Merchants (Count+1). Without
// assets/textures/Hedge.png the selected foliage renders exactly as before.
#pragma once

constant uint pearlHedgeSlot = Count+1;
constant float pearlHedgeMetres = .68f;   // one tile; its leaves come out 3-5 cm long

inline bool pearlClippedLeaf(uint mat, float2 uv) {
    return mat==Leaves && uv.x>=0.f && uv.x<=1.f && uv.y<-65000.f && uv.y>-66000.f;
}
inline bool pearlHedgeTile(uint mask) { return (mask>>pearlHedgeSlot)&1u; }
inline uint pearlHedgeLayer(uint mask) { return popcount(mask&((1u<<pearlHedgeSlot)-1u)); }

// Mean-normalised colour. Mostly luminance, so the vertex tint keeps the warm
// olive hue; a share of the tile's own chroma separates yellower sunlit leaves
// from bluer shade. Stretched a little and clamped short of black or white.
inline float3 pearlHedgeRatio(float3 c, float3 mean) {
    const float3 w = float3(.3f,.57f,.13f);
    float3 m = max(mean,float3(.001f));
    float lum = dot(c,w)/max(dot(m,w),.001f);
    float3 r = mix(float3(lum),c/m,.36f);
    r = r*sqrt(max(r,float3(.04f)))*.82f+.18f*r;   // about r^1.4 below the mean, gentler above
    // Video 03 at 3212 s. Keep the variation within and between clipped
    // leaves but reduce the saturated green of the solid vertex colours.
    return float3(.988f,.56f,.65f) * clamp(1.f+(r-1.f)*1.59f,float3(.085f),float3(2.7f));
}

// World-locked projections: side faces run u along the face and v downwards,
// the clipped top a rotated plan. The leaves in the tile hang downwards.
// (x, y) world directions of increasing u and v, in projection-plane terms.
inline float2 pearlHedgePlane(uint axis, float3 p) {
    if (axis==0) return float2(p.z,-p.y);
    if (axis==1) return float2(.866f*p.x-.5f*p.z,.5f*p.x+.866f*p.z);
    return float2(p.x,-p.y);
}
inline float3 pearlHedgeWorld(uint axis, float2 d) {
    if (axis==0) return float3(0,-d.y,d.x);
    if (axis==1) return float3(.866f*d.x+.5f*d.y,0,-.5f*d.x+.866f*d.y);
    return float3(d.x,-d.y,0);
}
inline float2 pearlHedgeUV(uint axis, float3 p) {
    return pearlHedgePlane(axis,p)/pearlHedgeMetres+float2(.31f,.17f)*float(axis);
}
// The second layer: turned 41 degrees, 1.29 times the leaf size, so the two
// repeats never line up into columns or diagonal bands.
inline float2 pearlHedgeTurn(float2 q) { return float2(.755f*q.x-.656f*q.y,.656f*q.x+.755f*q.y); }

struct PearlHedgeTap { float4 c; float2 slope; };
// Colour and height, plus the height step across one texel of the selected
// mip in u and v. The step shrinks with the mip, so relief fades by itself.
inline PearlHedgeTap pearlHedgeTap(texture2d_array<float> albedos, float2 uv, uint layer, bool relief) {
    PearlHedgeTap t;
    t.c = albedos.sample(tiled,uv,layer);
    t.slope = 0;
    if (relief) t.slope = float2(albedos.sample(tiled,uv,layer,int2(1,0)).a,
                                 albedos.sample(tiled,uv,layer,int2(0,1)).a)-t.c.a;
    return t;
}

struct PearlHedgeSurface { float3 albedo; float3 n; float rough; };

// p absolute world position, n the shading normal facing the eye, eye the
// distance in metres. Up to two projections, three samples each, inside 55 m;
// one sample per projection beyond, where the relief has faded out.
PearlHedgeSurface pearlHedge(texture2d_array<float> albedos, texture2d<float> noise, uint mask,
                             float3 mean, float3 tint, float3 p, float3 n, float eye) {
    uint layer = pearlHedgeLayer(mask);
    float3 a = abs(n);
    float3 w = a*a*a; w *= w;
    w /= max(w.x+w.y+w.z,1e-6f);
    float relief = 3.1f*(1.f-smoothstep(18.f,55.f,eye));
    float3 colour = 0, slope = 0;
    float height = 0, weight = 0;
    // Height-led choice between the two layers by a slow world field: the
    // upper leaves win, so the blend keeps the contrast of a single tile.
    float field = noise.sample(tiled,plane(p,n)*float2(.31f,.43f)+float2(.13f,.29f)).g;
    for (uint axis=0; axis<3; ++axis) {
        float wa = w[axis];
        if (wa<.04f) continue;
        float2 q = pearlHedgePlane(axis,p);
        PearlHedgeTap a = pearlHedgeTap(albedos,q/pearlHedgeMetres+float2(.31f,.17f)*float(axis),layer,relief>0.f);
        PearlHedgeTap b = pearlHedgeTap(albedos,pearlHedgeTurn(q)/(1.29f*pearlHedgeMetres)+float2(.61f,.43f),layer,relief>0.f);
        float pick = smoothstep(-.12f,.12f,(b.c.a-a.c.a)*.6f+(field-.5f)*2.2f);
        float4 c = mix(a.c,b.c,pick);
        // Back to the projection plane: the turned layer's texel axes rotate back.
        float2 sb = b.slope.x*float2(.755f,-.656f)+b.slope.y*float2(.656f,.755f);
        float2 slope2 = mix(a.slope,sb/1.29f,pick);
        colour += c.rgb*wa; height += c.a*wa; weight += wa;
        slope += pearlHedgeWorld(axis,slope2)*wa;
    }
    colour /= max(weight,1e-6f); height /= max(weight,1e-6f); slope /= max(weight,1e-6f);
    PearlHedgeSurface s;
    float3 ratio = pearlHedgeRatio(colour,mean);
    // Clumps of the clipped mass, 20-40 cm across, at the same world lock.
    float clump = noise.sample(tiled,plane(p,n)*float2(1.63f,2.21f)+float2(.37f,.71f)).r-.5f;
    // The gaps between leaves hold their own shade; mip-averaged height keeps
    // the far tone, so the near tile and the plain distant body agree.
    float gap = mix(.74f,1.1f,height);
    s.albedo = tint*ratio*gap*(1.f+.3f*clump);
    float3 tangent = slope-n*dot(n,slope);
    s.n = safeUnit(n-tangent*relief);
    // Leaf faces are slightly glossy, the gaps rough; never a single waxy sheet.
    s.rough = .70f+.2f*(1.f-height);
    return s;
}

// Rear-view and other forward passes: colour only, the dominant projection.
float3 pearlHedgeAlbedo(texture2d_array<float> albedos, uint mask, float3 mean, float3 p, float3 n) {
    float3 a = abs(n);
    uint axis = a.y>=max(a.x,a.z) ? 1u : (a.x>a.z ? 0u : 2u);
    float4 c = albedos.sample(tiled,pearlHedgeUV(axis,p),pearlHedgeLayer(mask));   // first layer only
    return pearlHedgeRatio(c.rgb,mean)*mix(.74f,1.1f,c.a);
}
