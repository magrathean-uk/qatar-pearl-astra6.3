#pragma once
// Daylight thermoplastic on RoadMark. See docs/MarkWear.md.
#ifndef PEARL_MARK_WEAR
#define PEARL_MARK_WEAR 1
#endif

namespace markWear {
inline bool enabled(bool dark, bool moving) {
    return PEARL_MARK_WEAR && !dark && !moving;
}

// Linear pigment before shading. Exclude ochre, yellow and the warmer
// inlaid parking dividers. A high white point suggests fresher paint.
inline float pigment(float up, float low, float high) {
    if (up<.9f) return 0.f;
    return smoothstep(.55f,.72f,low)*(1.f-smoothstep(.08f,.14f,high-low))
         * (1.f-.48f*smoothstep(.86f,.97f,low));
}

// Squared length of grad(U) in the road plane. U spans 0..1 on ribbons
// but is in world metres on flat decals. Cancel perspective before using
// it to identify an edge, including on oblique and draped triangles.
inline float gradient2(float xx, float xz, float yx, float yz, float ux, float uy) {
    float det=xx*yz-xz*yx;
    float a=ux*yz-uy*xz, b=uy*xx-ux*yx;
    return (a*a+b*b)/max(det*det,1.e-20f);
}

// Fraction of linear reflectance lost to chalking and exposed aggregate.
// Inputs are filtered channels of the material tile, fw in metres per pixel.
inline float loss(float weight, float grad2, float u, float du, float fw,
                  float stain, float patch, float chip, float grit,
                  float mottle, float pores, float grain) {
    float ribbon=smoothstep(9.f,25.f,grad2);
    float narrow=smoothstep(48.f,65.f,grad2); // 150 mm boundaries to 120 mm lane lines
    float age=weight*mix(.57f,mix(.39f,1.f,narrow),ribbon);
    age*=1.f+.95f*(stain-.5f)*(1.f-smoothstep(.8f,2.4f,fw))
            +.94f*(patch-.5f)*(1.f-smoothstep(.14f,.48f,fw));

    // A ragged margin, never a continuous border. Both margins together
    // average .18 across the ribbon once U can no longer resolve them.
    float edge=1.f-smoothstep(0.f,.18f,min(u,1.f-u));
    edge=ribbon*mix(edge,.18f,smoothstep(.055f,.32f,du));
    float pits=1.f-smoothstep(.009f,.038f,fw);
    float chips=1.f-smoothstep(.023f,.096f,fw);
    float detail=.5f-chip+.56f*(.5f-mottle)
                +pits*(.65f*(.5f-pores)+.27f*(.5f-grit));
    float broken=smoothstep(-.04f,.20f,detail+.17f*edge);
    // Mipping the field alone would erase thresholded chips. Converge
    // to their area fraction instead, retaining the slower colour drift.
    float exposed=mix(.31f+.37f*edge,broken,chips);
    float dust=(.5f-grain)*(1.f-smoothstep(.003f,.015f,fw));
    return clamp(age*(.19f+.67f*exposed+.19f*dust),0.f,.88f);
}

#ifdef __METAL_VERSION__
inline void apply(Pixel i, constant ViewData& view, texture2d<float> noise,
                  float2 rotated, float4 coarse, float4 fine,
                  thread float3& base, thread float& rough) {
    if (!enabled((view.pad0&night::flag)!=0u,i.dynamicObject!=0u)) return;
    float2 dx=dfdx(i.p.xz), dy=dfdy(i.p.xz);
    float ux=dfdx(i.uv.x), uy=dfdy(i.uv.x);
    float fw=max(length(dx),length(dy));
    // The existing asphalt fields flank this extra band (90 mm chips,
    // 11 mm grit). Take the mipmapped read before any varying branch.
    float4 scuff=noise.sample(tiled,rotated*.174f);
    float weight=pigment(i.n.y,min(base.r,min(base.g,base.b)),max(base.r,max(base.g,base.b)));
    if (weight<=0.f) return;
    float g=gradient2(dx.x,dx.y,dy.x,dy.y,ux,uy);
    float wear=loss(weight,g,i.uv.x,abs(ux)+abs(uy),fw,coarse.r,scuff.r,scuff.a,
                    scuff.g,fine.r,fine.a,fine.g);
    base*=1.f-wear;
    rough+=.13f*wear;
}
#endif
} // namespace markWear
