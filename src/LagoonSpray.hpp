#pragma once
// CPU side of the Porto Arabia lagoon plumes (docs/LagoonSpray.md). Portable
// C++20: scene registration at upload and the per-frame view gate that sets
// ViewData.pad0 bit 11. The shader lives in LagoonSpray.metal.h.
#include "Pearl.hpp"
#include "LagoonSpray.metal.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace pearl::lagoonSpray {

constexpr uint32_t flag = LAGOON_SPRAY_FLAG;
constexpr float level = LAGOON_SPRAY_LEVEL;
constexpr std::array<std::array<float,2>,3> sites{{{LAGOON_SPRAY_X0,LAGOON_SPRAY_Z0},
                                                  {LAGOON_SPRAY_X1,LAGOON_SPRAY_Z1},
                                                  {LAGOON_SPRAY_X2,LAGOON_SPRAY_Z2}}};
constexpr std::array<float,3> crests{LAGOON_SPRAY_H0,LAGOON_SPRAY_H1,LAGOON_SPRAY_H2};
// Dry shore on three sides of lagoon 151543355, 5 m past its traced edge.
constexpr std::array<std::array<float,2>,3> shore{{{-1174.49f,-181.38f},{-1210.34f,-196.22f},{-1195.49f,-146.38f}}};
constexpr float ringRadius = 4.f;  // open water required around each nozzle

// Every query point: the three nozzles, eight ring points about each, then the shore.
inline std::vector<std::array<float,2>> probes() {
    std::vector<std::array<float,2>> out;
    for (auto s:sites) {
        out.push_back(s);
        for (int k=0;k<8;++k) {
            float a=float(k)*.78539816f;
            out.push_back({s[0]+ringRadius*std::cos(a),s[1]+ringRadius*std::sin(a)});
        }
    }
    for (auto s:shore) out.push_back(s);
    return out;
}

// True only for a scene whose own static Water triangles at the lagoon level
// (world y -0.32 +- 0.03 at all three corners, through the object transform)
// cover all three nozzles and an open ring about each, while the dry shore
// beside them carries no such water. Objects with pitch or roll, or tilted
// water, never count. Synthetic or unrelated scenes therefore stay off.
inline bool registered(const Scene& scene) {
    const auto pts=probes();
    const size_t wet=3*9;
    std::vector<uint8_t> hit(pts.size(),0);
    std::vector<int8_t> hasWater(scene.meshes.size(),-1);
    float lo[2]={1e30f,1e30f},hi[2]={-1e30f,-1e30f};
    for (auto p:pts) for (int a=0;a<2;++a) { lo[a]=std::min(lo[a],p[a]); hi[a]=std::max(hi[a],p[a]); }
    for (const Instance& o:scene.objects) {
        if (o.mesh>=scene.meshes.size() || o.pitch!=0.f || o.roll!=0.f) continue;
        if (!(std::abs(o.scale.x)>1e-6f && std::abs(o.scale.z)>1e-6f)) continue;
        const Mesh& m=scene.meshes[o.mesh];
        int8_t& known=hasWater[o.mesh];
        if (known<0) {
            known=0;
            for (const Vertex& v:m.v) if (v.mat==Water) { known=1; break; }
        }
        if (!known) continue;
        const float c=std::cos(o.yaw),s=std::sin(o.yaw);
        auto world=[&](const Vertex& v) {
            float x=v.p.x*o.scale.x,z=v.p.z*o.scale.z;
            return Vec3{o.p.x+x*c-z*s,o.p.y+v.p.y*o.scale.y,o.p.z+x*s+z*c};
        };
        for (size_t t=0;t+2<m.i.size();t+=3) {
            const uint32_t i0=m.i[t],i1=m.i[t+1],i2=m.i[t+2];
            if (i0>=m.v.size() || i1>=m.v.size() || i2>=m.v.size()) continue;
            if (m.v[i0].mat!=Water || m.v[i1].mat!=Water || m.v[i2].mat!=Water) continue;
            const Vec3 a=world(m.v[i0]),b=world(m.v[i1]),d=world(m.v[i2]);
            if (std::abs(a.y-level)>.03f || std::abs(b.y-level)>.03f || std::abs(d.y-level)>.03f) continue;
            if (std::max({a.x,b.x,d.x})<lo[0] || std::min({a.x,b.x,d.x})>hi[0] ||
                std::max({a.z,b.z,d.z})<lo[1] || std::min({a.z,b.z,d.z})>hi[1]) continue;
            const float area=(b.x-a.x)*(d.z-a.z)-(d.x-a.x)*(b.z-a.z);
            if (std::abs(area)<1e-6f) continue;
            for (size_t k=0;k<pts.size();++k) {
                const float px=pts[k][0],pz=pts[k][1];
                const float w0=((b.x-px)*(d.z-pz)-(d.x-px)*(b.z-pz))/area;
                const float w1=((d.x-px)*(a.z-pz)-(a.x-px)*(d.z-pz))/area;
                const float w2=1.f-w0-w1;
                if (w0>=-1e-5f && w1>=-1e-5f && w2>=-1e-5f) hit[k]=1;
            }
        }
    }
    for (size_t k=0;k<pts.size();++k) if (bool(hit[k])!=(k<wet)) return false;
    return true;
}

// Per-frame gate. Eye and orthonormal camera axes in world metres; tx, ty
// are the horizontal and vertical half-angle tangents. Off for non-finite
// views, beyond the fade distance and when the plume group is off screen.
inline bool inView(Vec3 eye, Vec3 rightAxis, Vec3 upAxis, Vec3 front, float tx, float ty) {
    for (float f:{eye.x,eye.y,eye.z,front.x,front.y,front.z,rightAxis.x,upAxis.y,tx,ty})
        if (!std::isfinite(f)) return false;
    const Vec3 centre{LAGOON_SPRAY_X1,level+3.8f,LAGOON_SPRAY_Z1};
    const float radius=29.f;   // all three plumes, bounding cylinders included
    const Vec3 d=centre-eye;
    if (std::hypot(d.x,d.z)>=LAGOON_SPRAY_FADE_END+radius) return false;
    const float z=dot(d,front);
    if (z<-radius) return false;
    const float xr=std::sqrt(1+tx*tx),yr=std::sqrt(1+ty*ty);
    if (std::abs(dot(d,rightAxis))>z*tx+radius*xr) return false;
    if (std::abs(dot(d,upAxis))>z*ty+radius*yr) return false;
    return true;
}

} // namespace pearl::lagoonSpray
