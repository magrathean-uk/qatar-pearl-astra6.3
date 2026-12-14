#pragma once
// Drive 23, the last stretch of the Street 100 right park edge up to the
// Floresta roundabout sign (frames Q_9156..Q_9186). The station axis carries
// on from way 151530016 onto way 1293795419, and the lane follows the mapped
// park path 911504874 out behind the sign. Private to EastWalk.hpp; see
// docs/EastWalk.md. Every way here is fingerprinted: anything absent, changed
// or moved disables the end section and EastWalk keeps its old s 2302..2638.
#include "EastLawn.hpp"
#include <cmath>
#include <cstdint>
#include <string>

namespace pearl::walkend {
constexpr int64_t roadId=1293795419, pathId=911504874;
constexpr uint32_t roadShape=0x5df34dca, pathShape=0x50114981;

inline uint32_t shape(const Way& w) {
    uint32_t h=2166136261u;
    for (Vec3 p:w.pts) for (float u:{p.x,p.z}) h=(h^uint32_t(std::lround(u*100)))*16777619u;
    return h;
}

// Stations beyond 151530016 continue along 1293795419 from its shared node.
struct Axis {
    const eastlawn::Axis* base=nullptr;
    const Way* road=nullptr;   // 1293795419, null when the guard fails
    const Way* path=nullptr;   // 911504874, null when the guard fails
    float split=0;             // s at the shared node, about 2688.4
    std::string why;

    void load(const MapData& map,const eastlawn::Axis& axis) {
        base=&axis; road=path=nullptr;
        const Way* first=axis.ways[2];
        float len=0;
        for (size_t k=1;k<first->pts.size();++k) len+=length(first->pts[k]-first->pts[k-1]);
        split=2259.4f+len;
        const Way* r=nullptr; const Way* p=nullptr; int nr=0, np=0;
        for (auto& w:map.ways) {
            if (w.id==roadId && w.get("pearl")=="road") { r=&w; ++nr; }
            if (w.id==pathId && w.get("pearl")=="path") { p=&w; ++np; }
        }
        if (nr!=1 || !r || r->closed || r->pts.size()<2 || r->get("highway")!="secondary" || r->get("oneway")!="yes" ||
            r->get("lanes")!="2" || r->get("pearl:lanes")!="2" || r->get("pearl:lane_width")!="3.4" ||
            r->get("pearl:width")!="6.8" || r->get("surface")!="asphalt" || !r->get("layer").empty() ||
            !r->get("sidewalk").empty() || !r->get("width").empty() || isBridge(*r) || isTunnel(*r) ||
            shape(*r)!=roadShape || std::abs(split-2688.4f)>.3f) { why="way 1293795419 absent or changed"; return; }
        Vec3 a=first->pts.back(), b=r->pts.front();
        if (a.x!=b.x || a.z!=b.z || a.y!=0 || b.y!=0) { why="way 1293795419 no longer continues 151530016"; return; }
        road=r;
        if (np==1 && p && !p->closed && p->get("highway")=="footway" && p->get("pearl:width")=="2.0" &&
            shape(*p)==pathShape) path=p;
        else why="park path 911504874 absent or changed";
    }
    Vec3 at(float s) const {
        if (!road || s<split) return base->at(s);
        s-=split;
        const auto& p=road->pts;
        for (size_t k=1;k<p.size();++k) {
            Vec3 line=p[k]-p[k-1];
            float len=length(line);
            if (s<=len) return p[k-1]+line*(s/len);
            s-=len;
        }
        return p.back();
    }
    // Signed d where the row normal meets the park path centreline, or NAN.
    float pathAt(Vec3 c,Vec3 n) const {
        if (!path) return NAN;
        float best=NAN;
        for (size_t k=1;k<path->pts.size();++k) {
            Vec3 a=path->pts[k-1]-c, e=path->pts[k]-path->pts[k-1];
            float den=n.x*e.z-n.z*e.x;
            if (std::abs(den)<1e-6f) continue;
            float t=(a.x*e.z-a.z*e.x)/den, u=(a.x*n.z-a.z*n.x)/den;
            if (u<0 || u>1 || t<8 || t>25) continue;
            if (std::isnan(best) || t<best) best=t;
        }
        return best;
    }
};
} // namespace pearl::walkend
