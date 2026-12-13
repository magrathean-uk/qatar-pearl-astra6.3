#pragma once
// Short brick entrance of drive 771916794, the Qanat park mouth on the
// right of Street 201 (Drive 01 Q_0870..Q_0879, docs/ParkApron.md).
// World-space shading of the level static asphalt inside the mouth only:
// a grey edge course, then dusty rose, terracotta and grey pavers in
// running bond. Station u,s and the kerb foot come from VergeWater.metal.h.
// The scalar core also runs in tests/ParkApronTest.cpp. Metres throughout.
#ifndef PEARL_PARK_APRON
#define PEARL_PARK_APRON 1
#endif

#ifdef __METAL_VERSION__
#define PARK_APRON_CONST constant
#else
#define PARK_APRON_CONST constexpr
#endif

namespace parkApron {
// u: metres east of the Street 201 centre line; the kerb line is 3.10,
// the edge dashes 2.62..2.77. Courses run across the mouth (along s).
PARK_APRON_CONST float kCourse0=3.62f, kBrick0=3.86f, kBrick1=10.90f, kCourse1=11.14f;
PARK_APRON_CONST float kLong=.20f, kShort=.10f, kJoint=.006f, kCourseBlock=.50f;

inline bool box(float x,float z) {
    return x>-381.3f && x<-371.5f && z>-775.9f && z<-766.2f;
}
inline bool eligible(uint m,float y,float up,bool moving) {
    return PEARL_PARK_APRON && !moving && m==Asphalt && up>.99f && abs(y)<.001f;
}
inline float clamp01(float x) { return min(1.f,max(0.f,x)); }
// Box-filtered coverage of [a,b] by a footprint w wide centred on x.
inline float band(float x,float a,float b,float w) {
    float h=.5f*max(w,1e-4f);
    return clamp01((min(x+h,b)-max(x-h,a))/(2.f*h));
}
inline float hash(int a,int b,uint k) {
    uint h=uint(a)*0x8da6b343u^uint(b)*0xd8163841u^k*0xcb1ab31fu;
    h^=h>>13; h*=0x5bd1e995u; h^=h>>15;
    return float(h&0xffffffu)*(1.f/16777216.f);
}

struct Ground { float brick,course; };
inline Ground layout(float u,float s,float fu) {
    if (u<kCourse0-.3f || u>kCourse1+.3f || abs(s+.089f*u)>3.35f) return {0,0};
    if (vergeWater::kerb(u,s)<-.05f) return {0,0};   // under the island stone
    return {band(u,kBrick0,kBrick1,fu),band(u,kCourse0,kBrick0,fu)+band(u,kBrick1,kCourse1,fu)};
}

// Albedo, roughness and a joint tilt (tu,ts) in station axes. fu,fs are the
// pixel footprint along u and s; detail fades to the exact means beyond it.
struct Paver { float r,g,b,rough,joint,tu,ts; };
inline float line(float f,float period,float w) {   // distance f in [0,1) periods
    float d=min(f,1.f-f)*period;
    float sharp=band(d,-.5f*kJoint,.5f*kJoint,w);
    return sharp+(kJoint/period-sharp)*smoothstep(.25f,.6f,w/period);
}
inline Paver paver(float u,float s,float fu,float fs,float dust,float speck) {
    float row=(u-kBrick0)/kShort, ri=floor(row), fy=row-ri;
    float a=s/kLong+.5f*ri, ci=floor(a), fx=a-ci;
    float ju=line(fy,kShort,fu), js=line(fx,kLong,fs);
    float joint=1.f-(1.f-ju)*(1.f-js);
    float h1=hash(int(ri),int(ci),1u), h2=hash(int(ri),int(ci),2u);
    float r=.30f,g=.195f,b=.17f;                                   // dusty rose
    if (h1<.12f) { r=.25f; g=.215f; b=.20f; }                      // grey
    else if (h1<.38f) { r=.33f; g=.19f; b=.145f; }                 // terracotta
    else if (h1>=.82f) { r=.35f; g=.255f; b=.225f; }               // pale rose
    float v=.9f+.2f*h2;
    float detail=1.f-smoothstep(.3f,.7f,max(fu/kShort,fs/kLong));
    // Exact palette mean, so far pavers settle without a shift in colour.
    r=.3108f+(r*v-.3108f)*detail; g=.2069f+(g*v-.2069f)*detail; b=.1770f+(b*v-.1770f)*detail;
    float worn=.28f*smoothstep(.3f,.8f,dust), grit=.93f+.14f*speck;
    r=(r+(.47f-r)*worn)*grit; g=(g+(.40f-g)*worn)*grit; b=(b+(.34f-b)*worn)*grit;
    float dark=.8f*joint;
    r+=(.11f-r)*dark; g+=(.095f-g)*dark; b+=(.085f-b)*dark;
    // Shallow chamfer into the joints, sloping towards the nearer one.
    float cu=(1.f-smoothstep(.5f*kJoint,.5f*kJoint+.008f,min(fy,1.f-fy)*kShort))*(1.f-smoothstep(.25f,.6f,fu/kShort));
    float cs=(1.f-smoothstep(.5f*kJoint,.5f*kJoint+.008f,min(fx,1.f-fx)*kLong))*(1.f-smoothstep(.25f,.6f,fs/kLong));
    return {r,g,b,.72f+.14f*joint,joint,(fy<.5f ? -.3f : .3f)*cu,(fx<.5f ? -.3f : .3f)*cs};
}
inline Paver course(float s,float fs,float speck) {
    float j=line(s/kCourseBlock-floor(s/kCourseBlock),kCourseBlock,fs);
    float v=(.92f+.16f*speck)*(1.f-.7f*j);
    return {.33f*v,.32f*v,.30f*v,.8f,j,0.f,0.f};
}
// Coverage-weighted blend of both, cover in [0,1].
struct Look { Paver p; float cover; };
inline Look look(float u,float s,float fu,float fs,float dust,float speck) {
    Ground g=layout(u,s,fu);
    float cover=g.brick+g.course;
    if (cover<=0.f) return {{0,0,0,0,0,0,0},0.f};
    Paver b=paver(u,s,fu,fs,dust,speck), c=course(s,fs,speck);
    float t=g.course/cover;
    return {{b.r+(c.r-b.r)*t,b.g+(c.g-b.g)*t,b.b+(c.b-b.b)*t,b.rough+(c.rough-b.rough)*t,
             b.joint+(c.joint-b.joint)*t,b.tu*(1.f-t),b.ts*(1.f-t)},min(1.f,cover)};
}
} // namespace parkApron
#undef PARK_APRON_CONST

#ifdef __METAL_VERSION__
namespace parkApron {
inline void apply(Pixel i,constant ViewData& v,float3 p,float4 coarse,float4 fine,
                  thread float3& base,thread float3& n,thread float& rough) {
    float3 eye=v.eyeTime.xyz-float3(-376.5f,0,-771.f);
    if (!PEARL_PARK_APRON || dot(eye,eye)>150.f*150.f || !box(p.x,p.z) ||
        !eligible(i.mat,p.y,i.n.y,i.dynamicObject!=0u)) return;
    vergeWater::Station q=vergeWater::station(p.x,p.z);
    // Analytic anisotropic footprint on the level ground: no derivatives
    // inside this branch. 1.5x the VergeWater pixel span, stretched by 1/cos.
    float dist=length(i.p);
    float k=3.f*v.up.w*v.viewport.w*dist;
    float stretch=min(50.f,dist/max(abs(i.p.y),1e-3f));
    float2 h=i.p.xz/max(length(i.p.xz),1e-3f);
    float hu=dot(h,float2(.9738471f,.2272042f)), hs=dot(h,float2(.2272042f,-.9738471f));
    float fu=k*sqrt(stretch*stretch*hu*hu+hs*hs), fs=k*sqrt(stretch*stretch*hs*hs+hu*hu);
    Look l=look(q.u,q.s,fu,fs,coarse.r,fine.a);
    float cover=l.cover*(1.f-smoothstep(110.f,150.f,dist));
    if (cover<=0.f) return;
    base=mix(base,float3(l.p.r,l.p.g,l.p.b),cover);
    rough=mix(rough,l.p.rough,cover);
    float2 t=l.p.tu*float2(.9738471f,.2272042f)+l.p.ts*float2(.2272042f,-.9738471f);
    n=normalize(mix(n,normalize(float3(t.x,1.f,t.y)),cover));
}
} // namespace parkApron
#endif
