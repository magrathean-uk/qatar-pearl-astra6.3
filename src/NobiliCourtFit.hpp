#pragma once
// West edge of the southern Nobili wing. Districts and Motion must switch
// together, including when only a fragment of the map has been loaded.
#include "TeatroSite.hpp"
#include <array>

namespace pearl::nobilicourt {
inline const Way* fit(const MapData& map) {
    static constexpr Vec3 court[]{
        {-631.69f,0,-621.94f},{-631.35f,0,-596.76f},{-602.71f,0,-594.90f},
        {-603.11f,0,-598.21f},{-560.78f,0,-596.70f},{-560.84f,0,-593.40f},
        {-534.56f,0,-591.66f},{-534.52f,0,-594.14f},{-532.35f,0,-594.20f},
        {-527.95f,0,-596.85f},{-529.66f,0,-619.34f}};
    static constexpr Vec3 wing[]{
        {-631.69f,0,-621.94f},{-529.66f,0,-619.34f},{-523.09f,0,-619.55f},
        {-522.28f,0,-654.25f},{-526.44f,0,-654.35f},{-526.92f,0,-667.14f},
        {-542.65f,0,-667.53f},{-542.97f,0,-654.55f},{-542.38f,0,-654.53f},
        {-542.76f,0,-640.07f},{-611.48f,0,-641.85f},{-611.09f,0,-656.62f},
        {-612.27f,0,-656.65f},{-612.12f,0,-670.76f},{-625.14f,0,-670.59f},
        {-625.49f,0,-657.41f},{-627.70f,0,-657.46f}};
    static constexpr Vec3 pavement[]{
        {-625.85f,0,-594.22f},{-627.87f,0,-594.98f},{-631.18f,0,-595.71f},
        {-631.92f,0,-597.64f},{-632.25f,0,-612.78f},{-631.98f,0,-620.76f},
        {-633.64f,0,-647.06f},{-635.87f,0,-649.62f},{-635.93f,0,-652.12f}};
    const Way *plot=nullptr,*blue=nullptr,*road=nullptr,*walk=nullptr;
    for (const auto& w:map.ways) {
        const Way** slot;
        switch (w.id) {
            case 772099140: slot=&plot; break;
            case 772373819: slot=&blue; break;
            case 256498987: slot=&road; break;
            case 772099165: slot=&walk; break;
            default: continue;
        }
        if (*slot) return nullptr;
        *slot=&w;
    }
    auto exact=[](const Way* w,std::span<const Vec3> pts) {
        return w && std::equal(w->pts.begin(),w->pts.end(),pts.begin(),pts.end(),
            [](Vec3 a,Vec3 b){return a.x==b.x && a.y==b.y && a.z==b.z;});
    };
    auto palazzo=[&](const Way* w,std::span<const Vec3> pts) {
        return exact(w,pts) && w->closed && w->get("pearl")=="building" &&
            w->get("building")=="apartments" && w->get("name")=="Nobili Palazzo 1" &&
            w->get("building:levels")=="5" && w->get("pearl:height")=="18.0" &&
            w->get("pearl:min_height")=="0.0" && w->get("shop").empty() && w->get("amenity").empty();
    };
    auto level=[&](const Way* w,std::span<const Vec3> pts) {
        return exact(w,pts) && !w->closed && !isBridge(*w) && !isTunnel(*w) &&
            !wayHasExplicitHeight(*w) && w->get("width").empty();
    };
    if (!palazzo(plot,court) || !palazzo(blue,wing) || !level(walk,pavement) ||
        walk->get("pearl")!="path" || walk->get("highway")!="footway" || walk->get("pearl:width")!="2.0" ||
        !level(road,teatrofront::street) || road->get("pearl")!="road" ||
        road->get("name:en")!="Corso Venezia" || road->get("highway")!="residential" ||
        road->get("surface")!="asphalt" || road->get("lanes")!="2" || road->get("pearl:lanes")!="2" ||
        road->get("pearl:lane_width")!="3.1" || road->get("pearl:width")!="6.2" ||
        !road->get("oneway").empty() || !road->get("sidewalk").empty() ||
        !isDrivable(*road) || isRoundabout(*road) || std::abs(roadHalfWidth(*road)-3.1f)>.001f) return nullptr;
    return plot;
}

// Stations run south from the recessed wall's intersection with the
// original party line. Positive projection is out towards Corso Venezia.
struct Plan {
    static constexpr float setback=2.55f, booth=1.95f, start=10.52f, end=15.46f;
    static constexpr float bin=4.f, binHalf=.32f, binGap=.20f, binDepth=binGap+.76f;
    Vec3 along,out,north,south,returnJoint;

    explicit Plan(const Way& w) {
        const auto& p=w.pts;
        along=unit(p[1]-p[0]);
        out=cross(along,{0,1,0});
        auto inset=[&](Vec3 a,Vec3 b){return a+(b-a)*(setback/dot(out,a-b));};
        north=inset(p[0],p.back());
        south=inset(p[1],p[2]);
        // Keep the metre-scale edge samples on the unchanged return, where a
        // lane passes the far corner. Start on the first old cut past the new
        // setback. Otherwise the road clearance fit shifts at the far end too.
        const Vec3 side=p[2]-p[1];
        const float count=std::ceil(length(side));
        const float first=std::ceil(count*length(south-p[1])/length(side));
        returnJoint=p[1]+side*(first/count);
    }
    Vec3 at(float station,float projection=0) const {return north+along*station+out*projection;}

    // Replace corners 0 and 1. The first wing already supplies the exposed
    // stretch of common wall. Include the bin's lid, clear of the door.
    std::array<Vec3,11> outline() const {
        return {north,at(bin-binHalf),at(bin-binHalf,binDepth),at(bin+binHalf,binDepth),at(bin+binHalf),
                at(start),at(start,booth),at(end,booth),at(end),south,returnJoint};
    }
};
} // namespace pearl::nobilicourt
