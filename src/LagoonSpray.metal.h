#pragma once
// Three aerating plumes in Porto Arabia lagoon 151543355 (docs/LagoonSpray.md).
// The shared block is plain preprocessor data for LagoonSpray.hpp and Metal.
// The Metal part integrates analytic Gaussian mist along each develop ray,
// clipped by that pixel's own depth, and adds foam and expanding rings where
// the visible surface is the lagoon water at the foot. No buffers or passes.
#define LAGOON_SPRAY_FLAG (1u<<11)
#define LAGOON_SPRAY_LEVEL (-.32f)
#define LAGOON_SPRAY_X0 (-1209.882f)
#define LAGOON_SPRAY_Z0 (-167.7f)
#define LAGOON_SPRAY_X1 (-1195.491f)
#define LAGOON_SPRAY_Z1 (-181.375f)
#define LAGOON_SPRAY_X2 (-1179.628f)
#define LAGOON_SPRAY_Z2 (-195.591f)
#define LAGOON_SPRAY_H0 (6.4f)
#define LAGOON_SPRAY_H1 (7.3f)
#define LAGOON_SPRAY_H2 (6.8f)
#define LAGOON_SPRAY_FADE_START (220.f)
#define LAGOON_SPRAY_FADE_END (300.f)

#ifdef __METAL_VERSION__
namespace lagoonSpray {
constant uint flag = LAGOON_SPRAY_FLAG;
constant float level = LAGOON_SPRAY_LEVEL;
constant float2 sites[3] = {float2(LAGOON_SPRAY_X0,LAGOON_SPRAY_Z0),
                            float2(LAGOON_SPRAY_X1,LAGOON_SPRAY_Z1),
                            float2(LAGOON_SPRAY_X2,LAGOON_SPRAY_Z2)};
constant float crests[3] = {LAGOON_SPRAY_H0,LAGOON_SPRAY_H1,LAGOON_SPRAY_H2};
constant float gravity = 9.81f;
constant int puffs = 14;       // mist parcels per plume alive at any time
constant float life = 2.6f;    // seconds from nozzle to settling on the water
constant float reach = 6.4f;   // bounding cylinder radius about each nozzle

// Abramowitz and Stegun 7.1.27, |error| < 5e-4, rational only.
inline float erfA(float x) {
    float a = abs(x);
    float p = 1.f+a*(.278393f+a*(.230389f+a*(.000972f+a*.078108f)));
    p *= p; p *= p;
    return copysign(1.f-1.f/p,x);
}
// Integral of exp(-|t d - c|^2/s^2) dt over [t0,t1], |d| = 1, eye at origin.
inline float gaussLine(float3 c, float3 d, float s, float t0, float t1) {
    float tc = dot(c,d);
    float m2 = max(dot(c,c)-tc*tc,0.f);
    float k = 1.f/s;
    float q = m2*k*k;
    if (q>9.f || t1<=t0) return 0;
    return .8862269f*s*exp(-q)*(erfA((t1-tc)*k)-erfA((t0-tc)*k));
}
inline uint mix32(uint x) {
    x ^= x>>16; x *= 0x7feb352du; x ^= x>>15; x *= 0x846ca68bu; x ^= x>>16;
    return x;
}
inline float unit01(uint h) { return float(h>>8)*(1.f/16777216.f); }

struct Mist { float depth; float column; };

// Optical depth of one plume along the ray [0,t1]. b is the nozzle relative
// to the eye. The caller has already accepted the bounding cylinder.
inline Mist plume(int i, float3 b, float3 d, float t1, float time) {
    float H = crests[i];
    float v0 = sqrt(2.f*gravity*H);
    Mist out = {0.f,0.f};
    // Tight jet column: Gaussian in horizontal distance from the vertical
    // axis, integrated in closed form along the ray, tapered with height.
    float2 dh = d.xz;
    float hh = max(dot(dh,dh),.0025f);
    float th = dot(b.xz,dh)/hh;
    float2 miss = b.xz-dh*th;
    float h = d.y*th-b.y;                  // height above the nozzle at closest approach
    if (h>-.2f && h<H && th>0.f) {
        float hc = max(h,0.f);
        float s = .17f+.05f*hc;
        float q = dot(miss,miss)/(s*s);
        if (q<9.f) {
            float rate = sqrt(hh);
            float k = rate/s;
            float span = .8862269f*s/rate*exp(-q)*(erfA((t1-th)*k)-erfA(-th*k));
            float up = (v0-sqrt(max(v0*v0-2.f*gravity*hc,.0f)))/gravity;  // flight time to here
            float pulse = .78f+.22f*cos(6.2831853f*(1.7f*(time-up))+1.9f*float(i));
            float taper = (1.f-smoothstep(.45f*H,H,hc))*smoothstep(-.2f,.15f,h);
            float c = 1.5f*span*taper*pulse;
            out.depth += c;
            out.column += c;
        }
    }
    // Mist parcels: ballistic rise, drag-limited fall, widening as they go.
    for (int k=0; k<puffs; ++k) {
        float phase = time/life+float(k)/float(puffs)+.37f*float(i);
        float cycle = floor(phase);
        float a = (phase-cycle)*life;
        uint seed = mix32(uint(k)*747796405u ^ uint(int(cycle)+4096)*2891336453u ^ uint(i+1)*1181783497u);
        float q1 = unit01(seed), q2 = unit01(mix32(seed+1u)), q3 = unit01(mix32(seed+2u)), q4 = unit01(mix32(seed+3u));
        float vz = v0*(.80f+.20f*q1);
        float apex = vz/gravity;
        float y;
        if (a<apex) y = a*(vz-.5f*gravity*a);
        else {
            float fall = a-apex, vt = 3.1f;
            y = vz*vz/(2.f*gravity)-vt*fall+vt*vt/gravity*(1.f-exp(-gravity*fall/vt));
        }
        float2 dir = float2(q3-.5f,q4-.5f);
        dir *= rsqrt(max(dot(dir,dir),1.e-4f));
        float u = .25f+1.0f*q2;
        float2 x = dir*u*a*(1.f+.25f*a)+float2(.18f,.07f)*a*a;   // gentle shared drift
        float s = .24f+.52f*a;
        float w = smoothstep(0.f,.14f,a)*(1.f-smoothstep(.62f*life,life,a))*smoothstep(-.1f,.7f,y);
        w *= pow(.30f/s,1.15f);
        if (w<.004f) continue;
        float3 c = b+float3(x.x,max(y,0.f),x.y);
        out.depth += .72f*w*gaussLine(c,d,s,0.f,t1);
    }
    // Low foam skirt at the foot, flattened 3:1 and breathing slowly.
    {
        float3 c = b+float3(0,.32f,0);
        float3 squash = float3(1,3,1);
        float3 dd = d*squash;
        float l = length(dd);
        float breathe = .75f+.25f*cos(6.2831853f*.9f*time+2.3f*float(i));
        out.depth += .55f*breathe*gaussLine(c*squash,dd/l,1.55f,0.f,t1*l)/l;
    }
    return out;
}

// scene: developed linear radiance at this pixel; raw: reversed depth (0 sky);
// material: gMaterial of the visible surface, or Count for sky.
inline float3 apply(float3 scene, float2 uv, float raw, uint material, constant ViewData& v) {
    if (!(v.pad0&flag)) return scene;
    float3 eye = v.eyeTime.xyz;
    if (!all(isfinite(eye))) return scene;
    float2 centre = float2(LAGOON_SPRAY_X1,LAGOON_SPRAY_Z1)-eye.xz;
    float far = length(centre);
    if (far>=LAGOON_SPRAY_FADE_END+28.f) return scene;
    float3 ray = rayAt(uv,v);
    float scale = length(ray);
    float3 d = ray/scale;
    float t1 = raw>0 ? eyeDepth(raw,v)*scale : 1.e5f;
    float time = v.eyeTime.w;
    float tau = 0.f, faded = 0.f, column = 0.f, foam = 0.f;
    float3 hit = d*t1;                     // visible surface relative to the eye
    for (int i=0; i<3; ++i) {
        float3 b = float3(sites[i].x-eye.x,level-eye.y,sites[i].y-eye.z);
        float fade = 1.f-smoothstep(LAGOON_SPRAY_FADE_START,LAGOON_SPRAY_FADE_END,length(b.xz));
        if (fade<=0.f) continue;
        // Surface foam and expanding rings, only on the lagoon water itself.
        if (raw>0 && material==Water && abs(hit.y-b.y)<.2f) {
            float rho = length(hit.xz-b.xz);
            if (rho<9.f) {
                float rings = 0;
                for (int j=0; j<3; ++j) {
                    float r = fract(time/1.7f+float(j)/3.f+.29f*float(i))*9.f;
                    float e = (rho-r)/(.16f+.05f*r);
                    rings += exp(-e*e)*(1.f-r/9.f)*(1.f-r/9.f)*smoothstep(.3f,1.4f,r);
                }
                float churn = .62f+.38f*cos(7.f*rho-4.3f*time+1.3f*float(i));
                foam += fade*(.30f*rings+.55f*(1.f-smoothstep(.7f,3.1f,rho))*churn);
            }
        }
        // Bounding cylinder: reject before any per-parcel work.
        float2 dh = d.xz;
        float a2 = dot(dh,dh);
        float bh = dot(b.xz,dh);
        float disc = bh*bh-a2*(dot(b.xz,b.xz)-reach*reach);
        if (disc<=0.f || a2<1.e-6f) continue;
        float root = sqrt(disc);
        float ta = (bh-root)/a2, tb = (bh+root)/a2;
        float ylo = b.y-.3f, yhi = b.y+crests[i]+1.6f;
        if (abs(d.y)>1.e-5f) {
            float ya = ylo/d.y, yb = yhi/d.y;
            ta = max(ta,min(ya,yb)); tb = min(tb,max(ya,yb));
        } else if (ylo>0.f || yhi<0.f) continue;
        if (tb<=max(ta,0.f) || ta>=t1) continue;
        Mist m = plume(i,b,d,t1,time);
        tau += m.depth;
        faded += fade*m.depth;
        column += fade*m.column;
    }
    if (tau<=1.e-5f && foam<=0.f) return scene;
    bool dark = (v.pad0&(1u<<10))!=0;
    float3 sun = v.sun.xyz;
    float mu = dot(d,sun);
    // Henyey-Greenstein forward lobe plus a broad term: the mist glows
    // against the light, stays pearly side-on and greyer with the sun behind.
    float g = .62f;
    float hg = (1.f-g*g)/pow(max(1.f+g*g-2.f*g*mu,1.e-3f),1.5f)*.0796f;
    float3 light;
    if (dark) light = float3(.085f,.094f,.11f)+float3(.05f,.045f,.04f)*saturate(column);
    else {
        float day = smoothstep(-.04f,.18f,sun.y);
        float3 sky = mix(float3(.30f,.31f,.34f),float3(.78f,.84f,.92f),day);
        light = sky+float3(1.08f,1.0f,.90f)*(.55f+2.6f*hg)*day*sqrt(saturate(sun.y+.05f));
    }
    // Distance fades coverage, not optical depth, so a dense core still thins out.
    float alpha = min(1.f-exp(-tau),.74f)*(tau>0.f ? faded/tau : 0.f);
    float3 out = mix(scene,light*1.04f,alpha);
    out += light*min(foam,.9f)*.42f*(1.f-alpha);
    return out;
}
} // namespace lagoonSpray
#endif
