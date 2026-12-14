#pragma once
// Street 201, Q_0869–Q_0878. Included after LagoonSpray.metal.h in develop.
// The geometry and closest-point solve also run against the road mesh on Linux.
#ifndef PEARL_LAWN_SPRAY
#define PEARL_LAWN_SPRAY 1
#endif

#if PEARL_LAWN_SPRAY
#ifdef __METAL_VERSION__
namespace lawnSpray {
using V = float3;
#define PEARL_LAWN_DATA constant
#else
#include "Pearl.hpp"
#include <algorithm>
namespace pearl::lawnSpray {
using V = Vec3;
using std::clamp;
using std::cos;
using std::max;
using std::min;
using std::sin;
using std::sqrt;
#define PEARL_LAWN_DATA inline constexpr
#endif

// Turf datum (not the reconstructed road plane), phase, mist radius and flow.
// Last two columns bound the local z extent including drift and diffuse tips.
struct Site { V turf; float phase, spread, flow, north, south; };
PEARL_LAWN_DATA Site sites[5] = {
    {{-381.200f,.132f,-765.280f}, .40f,.061f,1.00f,-1.14f, .95f}, // A, near island
    {{-377.240f,.134f,-780.120f},2.10f,.096f, .86f,-1.51f,1.25f}, // B
    {{-378.200f,.134f,-776.800f},4.60f,.110f,1.00f,-2.15f, .58f}, // C
    {{-376.840f,.135f,-774.480f},1.35f,.086f, .65f,-1.68f, .41f}, // D, inside return
    {{-375.120f,.129f,-775.960f},5.30f,.079f, .53f,-1.69f, .78f}  // E, falling bank
};
// Horizontal throw, absolute landing y, change in landing y per radian
// across the bank and flight time. The island in the foreground is flatter.
struct Jet { float dx, dz, level, slope, seconds; };
PEARL_LAWN_DATA Jet jets[5][4] = {
    {{1.61f,-.67f,.149f,.012f,.190f}, {1.95f,-.27f,.152f,0,.224f},
     {1.79f, .16f,.152f,0,.200f},     {1.50f, .46f,.151f,0,.182f}},
    {{1.80f,-.96f,.153f,0,.329f},     {2.42f,-.37f,.152f,0,.372f},
     {2.07f, .31f,.152f,0,.338f},     {1.74f, .72f,.152f,0,.290f}},
    {{1.23f,-1.64f,.143f,.025f,.390f},{1.82f,-1.28f,.151f,.023f,.416f},
     {2.27f,-.58f,.152f,0,.370f},     {1.81f, .04f,.152f,0,.309f}},
    {{1.24f,-1.18f,.150f,-.047f,.338f},{1.57f,-.89f,.130f,-.068f,.354f},
     {1.89f,-.54f,.110f,-.046f,.310f}, {1.51f,-.10f,.124f,-.023f,.278f}},
    {{1.21f,-1.19f,.082f,-.082f,.315f},{1.76f,-.80f,.046f,-.068f,.352f},
     {1.87f,-.17f,.032f,-.038f,.327f}, {1.59f, .27f,.043f,-.003f,.295f}}
};
PEARL_LAWN_DATA float tip = .038f;
#undef PEARL_LAWN_DATA

struct Sweep { float s, c, rate; };
inline Sweep sweep(float time, float phase) {
    float a = .71f*time+phase, b = 1.31f*time+2.4f*phase;
    float s = .052f*sin(a)+.019f*sin(b);
    return {s,sqrt(1.f-s*s),.052f*.71f*cos(a)+.019f*1.31f*cos(b)};
}

// For flight fraction u, displacement = u * (chord + (1-u) * bow).
// Landing direction is shared. Younger droplets have turned a fraction
// of a degree further with the head, to first order in angular velocity.
struct Arc { V chord, bow; };
inline Arc arc(Site site, Jet jet, Sweep w) {
    float x = w.c*jet.dx-w.s*jet.dz, z = w.s*jet.dx+w.c*jet.dz;
    float shift = jet.seconds*w.rate;
    float dy = jet.level+w.s*jet.slope-site.turf.y-tip;
    return {{x,dy,z},{-z*shift,4.905f*jet.seconds*jet.seconds,x*shift}};
}
inline V displacement(Arc path, float u) {
    return (path.chord+path.bow*(1.f-u))*u;
}
inline V across(V p, V d) { return p-d*dot(p,d); }

// Perpendicular to the projected bow the curve is linear. End-on that
// axis collapses. Solve along the bow instead, retaining both roots if
// the projected path turns back on itself within the flight.
struct Roots { float first, second, turn; };
inline Roots roots(V base, Arc projected, V d) {
    V axis = cross(d,projected.bow);
    float span = dot(projected.chord,axis);
    float k = dot(projected.bow,projected.bow);
    if (k<1.e-6f)
        return {-dot(base,projected.chord)/max(dot(projected.chord,projected.chord),1.e-6f),0,0};
    if (span*span>.36f*k*k) return {-dot(base,axis)/span,0,0};
    float turn = .5f+.5f*dot(projected.chord,projected.bow)/k;
    float delta = sqrt(max(0.f,turn*turn+dot(base,projected.bow)/k));
    if (turn<=0.f || turn>=1.f) return {turn<=0.f ? turn+delta : turn-delta,0,0};
    return {turn-delta,turn+delta,turn};
}

// Refine on the local tangent. Overlap the limbs slightly to feather
// their contributions when the ray grazes the projected turning point.
inline float closest(V base, Arc projected, Roots r, int part) {
    float lo = part ? max(0.f,r.turn-.08f) : 0.f;
    float hi = part || r.turn==0.f ? 1.f : min(1.f,r.turn+.08f);
    float u = clamp(part ? r.second : r.first,lo,hi);
    for (int k=0; k<2; ++k) {
        V tangent = projected.chord+projected.bow*(1.f-2.f*u);
        V miss = base+displacement(projected,u);
        u = clamp(u-dot(tangent,miss)/max(dot(tangent,tangent),1.e-6f),lo,hi);
    }
    return u;
}

// Bound the eye-relative ray segment in axial depth before normalising.
// inv is the finite signed reciprocal of rayAt, including for parallel rays.
inline bool intersects(V lo, V hi, V inv, float nearZ, float farZ) {
    V a{lo.x*inv.x,lo.y*inv.y,lo.z*inv.z}, b{hi.x*inv.x,hi.y*inv.y,hi.z*inv.z};
    float first = max(max(min(a.x,b.x),min(a.y,b.y)),max(min(a.z,b.z),nearZ));
    float last = min(min(max(a.x,b.x),max(a.y,b.y)),min(max(a.z,b.z),farZ));
    return first<last;
}
inline bool hitsFan(int i, V origin, V inv, float nearZ, float farZ) {
    // The car passes close to A. Its lower, shorter fan needs less headroom.
    V lo{-.12f,i==4 ? -.22f : -.09f,sites[i].north};
    V hi{i==0 ? 2.24f : 2.82f,i==0 ? .26f : .49f,sites[i].south};
    return intersects(origin+lo,origin+hi,inv,nearZ,farZ);
}
// Do not integrate any strand or veil whose centre is behind the solid hit.
inline float clearanceAt(float t, float nearT, float farT) {
    return min(t-nearT,farT-t);
}

#ifdef __METAL_VERSION__
// Return optical depths for the liquid core, diffuse spray and glints.
inline float3 fan(Site site, int i, float3 origin, float3 d, float nearT, float farT,
                  float angle, float time) {
    float3 sum = 0.f;
    float3 base = across(origin,d);
    Sweep w = sweep(time,site.phase);
    for (int j=0; j<4; ++j) {
        Jet jet = jets[i][j];
        Arc path = arc(site,jet,w);
        Arc projected = {across(path.chord,d),across(path.bow,d)};
        Roots r = roots(base,projected,d);
        for (int part=0; part<(r.turn>0.f ? 2 : 1); ++part) {
            float u = closest(base,projected,r,part);
            float blend = r.turn>0.f ? smoothstep(r.turn-.08f,r.turn+.08f,u) : 0.f;
            float weight = part ? blend : 1.f-blend;
            if (weight<=0.f || u>=1.f) continue;
            float t = dot(origin+displacement(path,u),d);
            float clearance = clearanceAt(t,nearT,farT);
            if (clearance<=0.f) continue;
            float3 miss = base+displacement(projected,u);
            float q = dot(miss,miss);
            float pixel = angle*t;
            float blur2 = .20f*pixel*pixel;
            float width = .0023f+.004f*u;
            float mist = .006f+site.spread*smoothstep(.025f,.73f,u);
            float radius2 = mist*mist+blur2;
            if (q>7.f*radius2) continue;

            // Longitudinal detail follows emission time. The other two
            // coordinates follow the jet, including its descending limb.
            float emitted = time-u*jet.seconds;
            float phase = site.phase+float(j)*2.39996f;
            float2 crossSection = float2(miss.y,dot(miss.xz,normalize(float2(-path.chord.z,path.chord.x))));
            float3 p = float3(crossSection,emitted);
            float flecks = lagoonSpray::fleck(p*float3(83,69,27)+phase);
            float grain = (flecks-.5f)*(1.f-smoothstep(.009f,.036f,pixel));
            float ripple = .5f+.5f*sin(43.f*emitted+phase+1.4f*flecks);
            float sigma = sqrt(width*width+blur2);
            float core = exp(-q/(sigma*sigma))*(width/sigma)*smoothstep(0.f,sigma,clearance);
            core *= weight*(1.f-smoothstep(.055f,.42f,u));
            sum.x += core*(.185f+.105f*ripple+.13f*grain);

            float radius = sqrt(radius2);
            float spray = exp(-q/radius2)*(mist/radius)*smoothstep(0.f,radius,clearance);
            spray *= weight*smoothstep(.012f,.24f,u)*(1.f-smoothstep(.52f,1.f,u));
            float wisps = lagoonSpray::fleck(p*float3(16,11,8)+phase);
            sum.y += spray*(.046f+.038f*(wisps-.5f)+.035f*grain);
            float sparkle = smoothstep(.14f,.43f,grain);
            sum.z += (core*.49f+spray*.12f)*sparkle*ripple;
        }
    }
    return sum*site.flow;
}

inline float3 apply(float3 scene, float2 uv, float raw, constant ViewData& v) {
    float3 eye = v.eyeTime.xyz;
    float3 centre = float3(-377.f,.22f,-773.f)-eye;
    if ((v.pad0&night::flag) || v.sun.y<=0.f || dot(centre,centre)>=66.f*66.f ||
        dot(centre,v.forward.xyz)<-11.f) return scene;
    float3 ray = rayAt(uv,v);
    float3 inv = copysign(1.f/max(abs(ray),float3(1.e-7f)),ray);
    float nearZ = v.forward.w, farZ = raw>0.f ? eyeDepth(raw,v) : 80.f;
    float3 extent = float3(4.5f,.44f,9.1f);
    if (!intersects(centre-extent,centre+extent,inv,nearZ,farZ)) return scene;

    float scale = length(ray);
    float3 d = ray/scale;
    float angle = 2.f*v.up.w*v.viewport.w/scale;
    float3 density = 0.f;
    for (int i=0; i<5; ++i) {
        Site site = sites[i];
        float3 origin = site.turf-eye+float3(0,tip,0);
        if (!hitsFan(i,origin,inv,nearZ,farZ)) continue;
        float fade = 1.f-smoothstep(37.f,56.f,length(origin));
        if (fade>0.f)
            density += fade*fan(site,i,origin,d,nearZ*scale,farZ*scale,angle,v.eyeTime.w);
    }
    if (density.x+density.y<1.e-5f) return scene;
    float3 sun = v.sun.xyz;
    float day = smoothstep(0.f,.16f,sun.y);
    float dust = pearlHazeDust(v.pad0,sun);
    float forward = saturate(dot(d,sun));
    float scatter = forward*forward*forward*forward;
    float3 beam = float3(1.f,.95f,.85f)*sqrt(sun.y)*pearlHazeSolar(dust);
    float3 sky = float3(.29f,.346f,.4f)*pearlHazeIndirect(dust);
    float3 veil = sky+beam*(.16f+.37f*scatter);
    float3 silver = sky+beam*(.46f+.54f*scatter);
    float3 opacity = day*(1.f-exp(-density));
    float3 result = mix(scene,veil,.82f*opacity.y);
    return mix(result,silver,.57f*opacity.x)+beam*.43f*opacity.z;
}
#endif
} // namespace lawnSpray
#endif // PEARL_LAWN_SPRAY
