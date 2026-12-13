#pragma once
// The ground outline is shared by Districts and Motion. The map and the
// original west bearing of the Nobili link keep their surveyed coordinates.
#include "MotionRoad.hpp"
#include <span>

namespace pearl::teatrofront {
inline constexpr Vec3 footprint[]{
    {-699.66f,0,-622.64f},{-697.61f,0,-596.39f},{-647.28f,0,-599.85f},
    {-648.71f,0,-641.56f},{-666.92f,0,-641.35f},{-666.72f,0,-624.88f}};
inline constexpr Vec3 street[]{{-637.15f,0,-590.89f},{-638.59f,0,-656.51f}};
inline constexpr Vec3 walk[]{
    {-641.73f,0,-657.48f},{-640.84f,0,-595.93f},{-644.35f,0,-594.16f},
    {-644.22f,0,-590.64f},{-643.33f,0,-583.1f}};

inline bool matches(const Way& w,std::span<const Vec3> points) {
    if (w.pts.size()!=points.size()) return false;
    for (size_t i=0;i<points.size();++i)
        if (!(length(w.pts[i]-points[i])<.001f)) return false;
    return true;
}

inline const Way* fit(const MapData& map) {
    const Way *plot=nullptr,*road=nullptr,*path=nullptr;
    for (const Way& w:map.ways) {
        const Way** slot;
        switch (w.id) {
            case 912649427: slot=&plot; break;
            case 256498987: slot=&road; break;
            case 1035349233: slot=&path; break;
            default: continue;
        }
        if (*slot) return nullptr;
        *slot=&w;
    }
    if (!plot || !road || !path || !plot->closed || !matches(*plot,footprint) ||
        plot->get("pearl")!="building" || plot->get("building")!="apartments" ||
        plot->get("name")!="Teatro Palazzo 4" || plot->get("building:levels")!="5" ||
        plot->get("pearl:height")!="18.0" || plot->get("pearl:min_height")!="0.0" ||
        !plot->get("shop").empty() || !plot->get("amenity").empty()) return nullptr;
    auto level=[](const Way& w) {
        return !w.closed && !isBridge(w) && !isTunnel(w) && !wayHasExplicitHeight(w);
    };
    if (!matches(*road,street) || !level(*road) || road->get("pearl")!="road" ||
        road->get("highway")!="residential" || road->get("name:en")!="Corso Venezia" ||
        road->get("surface")!="asphalt" || road->get("lanes")!="2" || road->get("pearl:lanes")!="2" ||
        road->get("pearl:lane_width")!="3.1" || road->get("pearl:width")!="6.2" ||
        !road->get("sidewalk").empty() || !road->get("width").empty() ||
        !road->get("oneway").empty() || !isDrivable(*road) || isRoundabout(*road) ||
        std::abs(roadHalfWidth(*road)-3.1f)>.001f) return nullptr;
    if (!matches(*path,walk) || !level(*path) || path->get("pearl")!="path" ||
        path->get("highway")!="footway" || path->get("pearl:width")!="2.0" ||
        !path->get("width").empty()) return nullptr;
    return plot;
}

// Insert these three corners between vertices 2 and 3. Both returns are
// square to the original long wall. The garage thresholds remain solid.
struct Wing {
    Vec3 south, north{-644.55f,0,-634.45f}, heel;
    explicit Wing(const Way& plot) {
        Vec3 a=plot.pts[2],along=unit(plot.pts[3]-a);
        heel=a+along*dot(north-a,along);
        south=a+(north-heel);
    }
};
} // namespace pearl::teatrofront
