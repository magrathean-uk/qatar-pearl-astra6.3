#pragma once
// Drive 23. The outdoor pool and slides behind the green fence in OSM park
// 1033522181, right of eastbound Pearl Boulevard. Survey maths only, private
// to the pool workers. Venue axes: u runs down the Boulevard, v into the park.
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <string_view>

namespace pearl::poolsite {
// +41.8 degrees in world x,z. (0,0) is the surveyed dark tank centre.
inline constexpr float cosA=.745476f, sinA=.6665325f, originX=1068.82f, originZ=-28.99f;
// World heights. Water also covers the shallow splash zone v<splashV with the
// tower pad. The deck edge returns to grass. Road centre near v=roadV.
inline constexpr float water=.045f, deck=.11f, grass=-.055f, splashV=8, roadV=-33;

inline Vec3 world(float u,float y,float v){return {originX+u*cosA-v*sinA,y,originZ+u*sinA+v*cosA};}
inline Vec3 local(Vec3 p){float x=p.x-originX,z=p.z-originZ;return {x*cosA+z*sinA,p.y,-x*sinA+z*cosA};}

// Ground outline, CCW in x,z, u in x and v in z, deck height, no closing repeat.
// The outer property fence sits on it except at the entrance and buildings.
inline constexpr Vec3 rim[]={{-39,.11f,-12},{52,.11f,-12},{52,.11f,19},{48,.11f,24},{47,.11f,34},
    {43,.11f,38.75f},{38,.11f,41},{28,.11f,41},{21,.11f,38},{15,.11f,34},{8,.11f,31},{2,.11f,30.5f},
    {-3,.11f,31},{-11,.11f,34},{-19,.11f,35},{-27,.11f,33},{-34,.11f,28},{-38,.11f,21},{-39,.11f,16}};

// Planar distance from (u,v) to segment ab of a local polyline.
inline float segment(float u,float v,Vec3 a,Vec3 b) {
    float du=b.x-a.x, dv=b.z-a.z;
    float t=std::clamp(((u-a.x)*du+(v-a.z)*dv)/(du*du+dv*dv+1e-12f),0.f,1.f);
    return std::hypot(u-a.x-t*du,v-a.z-t*dv);
}
// Signed metres to the rim, positive inside.
inline float clearance(float u,float v) {
    float d=1e9f;
    bool in=false;
    for (size_t i=0,j=std::size(rim)-1;i<std::size(rim);j=i++) {
        Vec3 a=rim[j], b=rim[i];
        d=std::min(d,segment(u,v,a,b));
        if ((a.z>v)!=(b.z>v) && u<a.x+(v-a.z)*(b.x-a.x)/(b.z-a.z)) in=!in;
    }
    return in?d:-d;
}
// Outer boundary, edge included to a tenth of a millimetre.
inline bool contains(float u,float v){return clearance(u,v)>=-1e-4f;}

// Map controls the survey was measured against: the park, the eastbound
// carriageway, the footways round the site and the neighbouring playground.
// Ordered centimetre x,z fingerprints catch a moved, added or reversed node.
struct Control { int64_t id; std::string_view kind; bool closed; uint32_t shape; };
inline constexpr Control controls[]{
    {1033522181,"area",true,0x50b405e9}, {151530016,"road",false,0xf1fd2b74},
    {769704857,"path",false,0x1f82f8ae}, {911504874,"path",false,0x50114981},
    {911474340,"path",false,0xdfebc2e5}, {1320136945,"path",false,0xfa363247},
    {911474338,"path",false,0x9e1ea600}, {1040286830,"area",true,0x72a831b0}};
inline uint32_t fingerprint(const Way& w) {
    uint32_t h=2166136261u;
    for (Vec3 p:w.pts) {
        if (p.y!=0) return 0;
        for (float c:{p.x,p.z}) h=(h^uint32_t(std::lround(c*100)))*16777619u;
    }
    return h;
}
// Fails closed: every control present once, unchanged, with its role tags.
inline bool valid(const MapData& map) {
    int seen[std::size(controls)]{};
    for (auto& w:map.ways) for (size_t i=0;i<std::size(controls);++i) {
        const Control& c=controls[i];
        if (w.id!=c.id || w.get("pearl")!=c.kind) continue;
        bool role=i==0?w.get("leisure")=="park":i==1?w.get("highway")=="secondary" && w.get("oneway")=="yes":true;
        if (seen[i]++ || !role || w.closed!=c.closed || fingerprint(w)!=c.shape) return false;
    }
    return std::all_of(std::begin(seen),std::end(seen),[](int n){return n==1;});
}
} // namespace pearl::poolsite
