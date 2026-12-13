#pragma once
// Private to Pearl.metal. Distances are metres, phases are radians.
namespace water {

// Four travelling height modes. The surface slope of each is parallel to
// its wave vector. Project the pixel onto that vector, so a foreshortened
// cross-wave can survive after the down-range ripples have dropped out.
inline float2 band(float2 p, float2 dx, float2 dy, float time,
                   float4 kx, float4 kz, float4 phase, float4 steepness) {
    float4 k=sqrt(kx*kx+kz*kz);
    float4 omega=sqrt(k*(9.81f+.000073f*k*k));
    float4 angle=kx*p.x+kz*p.y-omega*time+phase;
    float4 span=max(abs(kx*dx.x+kz*dx.y),abs(kx*dy.x+kz*dy.y));
    float4 pass=1.f-smoothstep(.65f,3.10f,span);
    float4 slope=(steepness/k)*pass*cos(angle);
    return float2(dot(slope,kx),dot(slope,kz));
}

inline float3 normal(float2 relative, float4 eyeTime, texture2d<float> noise, float shelter) {
    // Same NE sea breeze as the trees. The wind changes the energy, never
    // the clock. Crossing a sheltered patch cannot reset a crest's phase.
    const float2 wind=float2(-.6603f,.7510f), across=float2(-wind.y,wind.x);
    float2x2 basis=transpose(float2x2(wind,across));
    float2 p=basis*(relative+eyeTime.xz);
    float2 dx=basis*dfdx(relative), dy=basis*dfdy(relative);
    float time=eyeTime.w;
    // Long gusts and short wave packets at different group velocities.
    // Only envelopes and slow refraction use the mip-filtered noise field.
    float2 gust=noise.sample(tiled,(p-float2(.72f,.04f)*time)*float2(.0093f,.0051f)).ra-.5f;
    float2 group=noise.sample(tiled,(p.yx-float2(-.022f,.18f)*time)*float2(.0317f,.0581f)).ra-.5f;
    float breeze=saturate(.53f+1.65f*gust.x+.82f*group.x);
    float chop=saturate(.42f+1.7f*group.y+1.15f*gust.y);
    float4 bend=gust.x*float4(3.1f,-2.7f,4.3f,1.7f)+gust.y*float4(-1.5f,2.7f,2.3f,-3.4f)
               +float4(.2f,3.1f,1.4f,5.2f);
    float4 curl=group.x*float4(3.4f,6.7f,-4.6f,-5.3f)+bend.wxyz;
    float2 low=band(p,dx,dy,time,float4(1.56f,2.75f,-1.32f,4.37f),
                    float4(.55f,-1.21f,3.91f,.73f),bend,float4(2.1f,2.4f,1.7f,1.9f));
    float2 mid=band(p,dx,dy,time,float4(6.91f,9.47f,4.26f,14.67f),
                    float4(-2.8f,3.2f,-10.21f,-.71f),curl,float4(2.3f,2.1f,1.8f,1.96f));
    curl+=group.y*float4(1.7f,-1.3f,2.1f,-2.6f);
    float2 shortWave=band(p,dx,dy,time,float4(19.8f,25.2f,36.8f,48.7f),
                    float4(6.4f,-13.6f,2.8f,21.1f),bend.yzwx+curl,float4(1.62f,1.71f,1.33f,1.19f));
    float2 capillary=band(p,dx,dy,time,float4(66.1f,91.3f,127.5f,187.1f),
                    float4(-12.3f,36.5f,-43.4f,13.4f),curl.zwxy-bend,float4(1.f,.78f,.65f,.39f));
    float2 slope=low*(.81f+.39f*breeze)+mid*(.57f+.91f*breeze)
        +(shortWave+capillary*(.31f+1.25f*chop))*(.25f+breeze+chop)*mix(1.25f,.58f,shelter);
    slope*=mix(.0044f,.00093f,shelter);
    float2 tilt=slope.x*wind+slope.y*across;
    return normalize(float3(tilt.x,1,tilt.y));
}

// RGB10A2 octahedral storage alone moves a reflected roof several pixels
// per code. Keep the usual coarse oct coordinates for AO and screen traces.
// Water only uses a small roughness range, leaving three refinement bits
// per coordinate for the two passes that know the material.
inline float3 pack(float2 oct, float rough) {
    uint2 fixed=uint2(round(oct*(1023.f*8.f)))+4u;
    uint level=uint(round(saturate((rough-.047f)/.107f)*15.f));
    uint bits=(level<<6)|((fixed.y&7u)<<3)|(fixed.x&7u);
    return float3(float2(fixed>>3),float(bits))/1023.f;
}
inline float3 unpack(float3 stored) {
    uint bits=uint(round(stored.z*1023.f));
    float2 fine=float2(bits&7u,(bits>>3)&7u)-4.f;
    return float3(stored.xy+fine/(1023.f*8.f),.047f+float(bits>>6)*(.107f/15.f));
}

// Unpolarised dielectric reflectance for air to water. The reflection
// coefficient applies equally to a sunlit wall and a night light.
inline float fresnel(float cosine) {
    constexpr float eta2=1.333f*1.333f;
    float c=saturate(cosine);
    float g=sqrt(eta2-1.f+c*c);
    float rs=(c-g)/(c+g), rp=(eta2*c-g)/(eta2*c+g);
    return .5f*(rs*rs+rp*rp);
}

inline float pixelSpan(float z, float3 ray, constant ViewData& v) {
    return 2.f*v.up.w*v.viewport.w*z/max(.018f,-ray.y);
}

inline float glint(float3 n, float3 v, float3 l, float nl, float nv, float rough, float span) {
    // Gaussian slope density (Beckmann) for unresolved ripples. As the
    // footprint grows, return the variance removed by the band filters.
    // The solar disc sets a minimum width even on a perfectly still patch.
    float3 h=safeUnit(v+l);
    float nh2=max(.001f,sq(saturate(dot(n,h))));
    float a2=sq(.0026f)+sq(sq(rough))*mix(.035f,.46f,smoothstep(.006f,.34f,span));
    float d=exp((nh2-1.f)/(a2*nh2))/(a2*nh2*nh2);
    float gv=nl*sqrt(nv*nv*(1.f-a2)+a2);
    float gl=nv*sqrt(nl*nl*(1.f-a2)+a2);
    float spec=fresnel(dot(v,h))*(.5f*d/max(.0001f,gv+gl));
    return spec/(1.f+spec/62.f);
}

// The fourth channel holds inverse eye depth, zero on clear. Separate
// coverage and depth *before* interpolating colours. A near foreground tap
// invalid for this ray must never be made plausible by a distant neighbour.
struct Footprint {
    float4 hit;
    float rejected;
};
inline float4 weights(float2 at) {
    float2 t=fract(at);
    return float4(1-t.x,t.x,1-t.x,t.x)*float4(1-t.y,1-t.y,t.y,t.y);
}
inline float4 depths(texture2d<float> mirror, float2 uv, float z) {
    // Gather starts at lower left. Use row-major order like weights().
    return z*mirror.gather(bilinear,uv,int2(0),component::w).wzxy;
}
inline Footprint footprint(texture2d<float> mirror, float2 uv, float z) {
    float4 ratio=depths(mirror,uv,z);
    if (all(ratio>0.f) && all(ratio<=1.001f))
        return {float4(mirror.sample(bilinear,uv).rgb,1),0};
    if (all(ratio==0.f)) return {float4(0),0};
    float2 extent=float2(mirror.get_width(),mirror.get_height());
    float2 at=clamp(uv*extent-.5f,float2(0),extent-1.f);
    uint2 lo=uint2(at), hi=min(lo+1u,uint2(extent)-1u);
    float4 a=mirror.read(lo), b=mirror.read(uint2(hi.x,lo.y));
    float4 c=mirror.read(uint2(lo.x,hi.y)), d=mirror.read(hi);
    float4 inv=float4(a.w,b.w,c.w,d.w);
    float4 w=weights(at);
    float4 block=smoothstep(1.001f,1.022f,z*inv);
    float4 valid=select(float4(0),w*(1.f-block),inv>0.f);
    float3 colour=a.xyz*valid.x+b.xyz*valid.y+c.xyz*valid.z+d.xyz*valid.w;
    return {float4(colour,dot(valid,float4(1))),dot(w,block)};
}

inline float2 project(float3 d, constant ViewData& v) {
    float2 q=float2(dot(d,v.right.xyz)/v.right.w,-dot(d,v.up.xyz)/v.up.w);
    return .5f+q*((.5f/1.12f)/max(.001f,dot(d,v.forward.xyz)));
}

inline float4 reflected(texture2d<float> mirror, float3 ray, float3 r, float z, float rough,
                        constant ViewData& v) {
    float2 flat=project(ray,v), tilted=project(r*float3(1,-1,1),v);
    // Inverse depth makes the displacement affine across the footprint,
    // including the infinite sky. Anchor the moving image at the waterline.
    float4 depth=depths(mirror,flat,z);
    float4 w=weights(flat*float2(mirror.get_width(),mirror.get_height())-.5f);
    float coverage=dot(w,select(float4(0),float4(1),depth>0.f));
    float distanceRatio=dot(w,min(depth,1.f));
    // At the clipped base of a quay one tap can be empty even though the
    // ray meets stone. Limit the correction to genuine near-contact depths.
    float solid=distanceRatio/max(.001f,coverage);
    float contact=smoothstep(.74f,.985f,solid)*smoothstep(.05f,.45f,coverage);
    float travel=1.f-mix(distanceRatio,solid,contact);
    float2 uv=mix(flat,tilted,travel);
    Footprint tap=footprint(mirror,uv,z);
    // As short waves disappear under the pixel, integrate their reflected
    // spread down the projected vertical. Leave contact and near detail sharp.
    float span=pixelSpan(z,ray,v);
    float spread=travel*smoothstep(.012f,.31f,span)*mix(.0038f,.010f,smoothstep(.05f,.14f,rough));
    float2 axis=float2(v.right.y/v.right.w,-v.up.y/v.up.w);
    // Space the shoulders at most 1.25 mirror texels apart, even at 4K.
    // A fixed angular cap would triple high-contrast lines at long range.
    float pixel=v.up.w*v.viewport.w;
    float2 delta=axis*min(spread,3.75f*pixel);
    float weight=.25f*smoothstep(.12f*pixel,.65f*pixel,spread);
    if (weight>0.f) {
        Footprint a=footprint(mirror,uv-delta,z), b=footprint(mirror,uv+delta,z);
        tap.hit+=weight*(a.hit+b.hit-2.f*tap.hit);
        tap.rejected+=weight*(a.rejected+b.rejected-2.f*tap.rejected);
    }
    if (tap.rejected>0.f || (contact>0 && tap.hit.w<1.f)) {
        float4 base=footprint(mirror,flat,z).hit;
        tap.hit+=tap.rejected*base;
        tap.hit+=contact*(1.f-tap.hit.w)*base/max(.01f,base.w);
    }
    float2 edge=min(uv,1.f-uv);
    return tap.hit*smoothstep(0.f,.035f,min(edge.x,edge.y));
}
} // namespace water
