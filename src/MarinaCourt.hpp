#pragma once
// Shared by Terrain and future parked-car placement. Header only, no scene,
// road builder, map loader or motion linkage. See docs/MarinaCourt.md.
#include "Pearl.hpp"
#include <algorithm>
#include <cstddef>

namespace pearl::marinacourt {
struct Bay {
    Vec3 centre;             // world metres, y is the flat tyre contact plane
    float yaw, width, length; // nose towards the lawn, radians
};

namespace detail {
constexpr float level=.016f, pitch=2.75f, depth=5.50f;
struct Run {
    float x,z,dx; // centre of north divider, then dx per metre south
    int count,side;
    Vec3 along() const { return unit({dx,0,1}); }
    Vec3 nose() const { Vec3 a=along(); return Vec3{a.z,0,-a.x}*float(side); }
    Vec3 at(float s,float f=0) const { return Vec3{x,level,z}+along()*s+nose()*f; }
};
inline constexpr Run rows[]{
    {-106.78f,-1223.15f,-.012f,10, 1}, {-107.4f,-1185.90f,0,13, 1},
    { -84.60f,-1224.68f, .145f,11,-1}, { -80.64f,-1187.15f,-.050f,15,-1}
};

// The seam is fitted to the *built* walk, including the junction cuts.
// Reject a new extraction if any node or the cross-section inputs change.
struct Node { float x,z; };
inline constexpr Node loop[]{
    {-115.84f,-1141.23f},{-117.08f,-1148.77f},{-118.63f,-1165.96f},{-116.85f,-1197.63f},
    {-116.55f,-1225.15f},{-115.41f,-1230.73f},{-113.04f,-1236.13f},{-109.74f,-1239.13f},
    {-103.97f,-1242.61f},{-97.30f,-1244.51f},{-89.66f,-1244.51f},{-83.46f,-1241.35f},
    {-78.21f,-1235.01f},{-75.02f,-1226.16f},{-72.47f,-1213.39f},{-70.63f,-1194.25f},
    {-71.50f,-1168.30f},{-73.01f,-1143.40f},{-74.64f,-1137.15f},{-76.93f,-1132.72f},
    {-80.23f,-1129.64f},{-84.29f,-1127.28f},{-87.41f,-1127.04f},{-109.58f,-1132.83f}
};
inline constexpr Node circle[]{
    {-120.95f,-1131.42f},{-120.17f,-1130.58f},{-119.45f,-1129.8f},{-117.46f,-1128.78f},
    {-115.26f,-1128.5f},{-113.09f,-1128.98f},{-111.21f,-1130.17f},{-109.86f,-1131.93f},
    {-109.58f,-1132.83f},{-109.2f,-1134.04f},{-109.3f,-1136.25f},{-110.16f,-1138.29f},
    {-111.67f,-1139.92f},{-113.64f,-1140.94f},{-115.84f,-1141.23f},{-118.02f,-1140.74f},
    {-119.89f,-1139.54f},{-121.25f,-1137.79f},{-121.91f,-1135.68f},{-121.81f,-1133.46f}
};
inline constexpr Node spur[]{{-87.41f,-1127.04f},{-101.47f,-1086.8f}};
inline constexpr Node drive[]{{-144.96f,-1066.03f},{-124.87f,-1122.61f},{-123.23f,-1125.94f},{-120.17f,-1130.58f}};

template<std::size_t N>
inline bool matches(const Way& w,const Node (&plan)[N],bool ring=false,bool service=false) {
    if (w.pts.size()!=N || w.closed!=ring || w.get("pearl")!="road" || w.get("access")!="private" ||
        w.get("highway")!=(service?"service":"residential") || w.get("osm")!="way" ||
        w.get("pearl:width")!=(ring?"3.1":service?"5.8":"6.2") ||
        w.get("pearl:lane_width")!=(service?"2.9":"3.1") || w.get("pearl:lanes")!=(ring?"1":"2") ||
        (ring && w.get("oneway")!="yes") || w.tags.size()!=(ring?8u:7u)) return false;
    for (std::size_t i=0;i<N;++i)
        if (w.pts[i].x!=plan[i].x || w.pts[i].z!=plan[i].z || w.pts[i].y!=0) return false;
    return true;
}
} // namespace detail

inline bool registered(const MapData& map) {
    int loop=0,circle=0,spur=0,drive=0,land=0;
    for (const Way& w:map.ways) {
        switch (w.id) {
        case 1035752408: if (++loop!=1 || !detail::matches(w,detail::loop)) return false; continue;
        case 1320148234: if (++circle!=1 || !detail::matches(w,detail::circle,true)) return false; continue;
        case 1320148233: if (++spur!=1 || !detail::matches(w,detail::spur,false,true)) return false; continue;
        case 1320148235: if (++drive!=1 || !detail::matches(w,detail::drive)) return false; continue;
        }
        // No other features in this window. Include a 10 m buffer, crossing
        // segments with both ends remote and replacement polygons enclosing it.
        if (w.pts.empty()) continue;
        bool inside=false;
        Vec3 a=w.closed?w.pts.back():w.pts.front();
        for (Vec3 b:w.pts) {
            if (!std::isfinite(b.x+b.z+b.y)) return false;
            if (std::max(a.x,b.x)>=-124 && std::min(a.x,b.x)<=-65 &&
                std::max(a.z,b.z)>=-1250 && std::min(a.z,b.z)<=-1121) return false;
            if (w.closed && (a.z>-1184)!=(b.z>-1184) && a.x+(b.x-a.x)*(-1184-a.z)/(b.z-a.z)>-94)
                inside=!inside;
            a=b;
        }
        if (inside) {
            if (w.id==13 && w.get("pearl")=="land") ++land;
            else if (w.get("pearl")!="area" || w.get("place")!="island") return false;
        }
    }
    return loop && circle && spur && drive && land==1;
}

inline std::vector<Bay> bays(const MapData& map) {
    std::vector<Bay> result;
    if (registered(map)) for (const auto& row:detail::rows) {
        Vec3 n=row.nose();
        for (int i=0;i<row.count;++i)
            result.push_back({row.at((i+.5f)*detail::pitch),std::atan2(n.x,-n.z),detail::pitch,detail::depth});
    }
    return result;
}
} // namespace pearl::marinacourt
