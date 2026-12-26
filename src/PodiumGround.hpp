#pragma once
// The road runs under the upper floors at these plots. The pedestrian
// galleries and the collision boundary share the same ground-level plan.
#include "MotionRoad.hpp"
#include <algorithm>

namespace pearl::podium {

using Ring=std::vector<Vec3>;

// Local office coordinates, with +z towards the street. Both Abraj
// buildings recess the lower shell to clear the service approaches.
constexpr float southJoint=15.f;
inline void officeReturns(Ring& ring,bool udc,float span) {
    if (udc) {
        ring[4].z+=2.65f;
        ring[3].z+=.74f;
        ring[7].z-=4.53f;
        ring.insert(ring.begin()+7,{span-southJoint,0,0});
    } else {
        ring[3].z+=3.64f;
        ring[4].z+=1.24f;
        ring[1].z=ring[2].z=-1.46f;
    }
}

inline Ring offices(const Way& w) {
    bool udc=w.id==489891797;
    if (w.pts.size()!=(udc?8:9)) return {};
    int first=udc?6:1;
    Vec3 a=w.pts[first],b=w.pts[first+1];
    Vec3 axis=unit(b-a),out=cross(axis,{0,1,0});
    float span=length(b-a);
    if (span<94 || span>101 || (udc?-axis.x:axis.x)<.96f) return {};
    Ring ring;
    for (auto p:w.pts) ring.push_back({dot(p-a,axis),p.y,dot(p-a,out)});
    officeReturns(ring,udc,span);
    // Retain the continuous street sill and allow for the rear lintels
    // and columns. Only the recessed service side gains driving space.
    if (!udc) {
        ring[1].z=ring[2].z=-.28f;
        ring[3].z-=.35f;
        ring[4].z-=.35f;
    }
    for (auto& p:ring) p=a+axis*p.x+out*p.z;
    return ring;
}

struct Survey {int64_t building,road; Vec3 a,b; size_t nodes;};
inline constexpr Survey sites[]{
    {548166264,1115777806,{-349.12f,0,493.48f},{-310.61f,0,547.19f},26},
    {548166265,1115777806,{-346.76f,0,560.68f},{-371.15f,0,503.38f},26},
    {548166266,1115152789,{-485.07f,0,554.32f},{-465.51f,0,612.37f},6},
    {548166250,1119540867,{-48.43f,0,14.27f},{-103.23f,0,15.39f},8},
    {496237255,489870256,{-1097.63f,0,-17.51f},{-1091.92f,0,-59.16f},3},
    {489871443,1053965972,{-1072.39f,0,-95.90f},{-1057.90f,0,-125.06f},2},
    {1053404362,155286887,{-708.82f,0,655.74f},{-702.80f,0,696.20f},4}
};

// Tower 15 already has a 1.76 m deep reveal. Seat just the four central
// entrances further into it, keeping the stone piers and galleries intact.
inline float entranceInset(int64_t id,Vec3 start,Vec3 end,int bay,int count) {
    if (id==548166255 && count==8 && bay>=2 && bay<6 &&
        length(start-Vec3{-412.41f,0,-433.07f})<.02f &&
        length(end-Vec3{-434.68f,0,-386.18f})<.02f) return 1.69f;
    return 1.11f;
}

struct Recess { Vec3 p,q,d; };
inline Recess shopPair(Vec3 b,Vec3 c) {
    return {b+(c-b)*.25f,b+(c-b)*.75f+unit(c-b)*.42f,cross({0,1,0},unit(c-b))*2.05f};
}

template<class Point>
bool loop(int64_t id,Vec3 a,Vec3 out,const Way& road,Point p,Ring& rear,Ring& island) {
    float reach=0;
    for (Vec3 q:road.pts) reach=std::max(reach,dot(a-q,out));
    if (reach<=0) return false;
    float deep=reach+motionTagNum(road,"pearl:width",6.5f)*.5f+1.99f;
    if (id==548166264) {
        rear={p(2.48f),p(3.69f,7.60f),p(10.86f,14.38f),p(17.96f,deep-.77f),
              p(44.93f,deep),p(51.78f,14.82f),p(55.52f,8.63f),p(55.52f)};
        island={p(46.43f),p(46.43f,3.15f),p(41.19f,6.48f),p(18.12f,5.85f),p(13.31f,3.24f),p(13.31f)};
    } else if (id==548166250) {
        rear={p(17.21f),p(17.83f,6.49f),p(24.13f,deep-.57f),p(34.71f,deep),
              p(39.78f,6.02f),p(40.51f)};
        island={p(32.97f),p(32.97f,2.75f),p(24.64f,2.75f),p(24.64f)};
    } else {
        rear={p(10.43f),p(15.26f,6.87f),p(21.27f,deep),p(36.79f,deep-1.46f),
              p(41.69f,6.38f),p(45.25f)};
        // The pinch leaves room only for an open arch, not a shop.
    }
    return true;
}

// Match the elevation and its surveyed road before changing the outline.
// Keep the solid end piers, jambs and shop islands inside the entrances.
inline Ring outline(const MapData& map,const Way& w,Ring& island) {
    if (!w.closed || w.get("pearl")!="building") return {};
    if (w.id==489891797 || w.id==539858477) return offices(w);
    if (w.pts.size()!=4) return {};
    constexpr Survey tower15{548166255,1525639801,{-412.41f,0,-433.07f},{-434.68f,0,-386.18f},7};
    constexpr Survey shop{874818609,1525687720,{-3282.50f,0,451.55f},{-3260.63f,0,468.19f},15};
    const Survey* site=nullptr;
    if (w.id==tower15.building) site=&tower15;
    if (w.id==shop.building) site=&shop;
    if (w.id==548166250 || w.id==548166264 || w.id==548166266)
        for (const auto& s:sites) if (s.building==w.id) site=&s;
    if (!site) return {};
    Ring r=w.pts;
    auto it=std::find_if(r.begin(),r.end(),[&](Vec3 a){return length(a-site->a)<.02f;});
    if (it==r.end()) return {};
    std::rotate(r.begin(),it,r.end());
    if (length(r[1]-site->b)>=.02f) return {};
    auto road=std::find_if(map.ways.begin(),map.ways.end(),[&](const Way& q){
        return q.id==site->road && q.get("pearl")=="road" && q.pts.size()==site->nodes;
    });
    if (road==map.ways.end()) return {};
    Vec3 a=r[0],b=r[1],along=unit(b-a),out=cross(along,{0,1,0});
    auto at=[&](float x,float d=0){return a+along*x-out*d;};
    Ring front;
    if (site==&tower15) {
        // MarinaTowers::arcade has a .73 pitch arch opening. The plinth
        // projects .06 m beyond the stone, the metal doors .272 m in
        // front of their mounting plane. Do not span the recess with wall.
        float step=(length(b-a)-2.8f)/8;
        float last=0;
        for (int j=0;j<8;j++) {
            float inset=entranceInset(w.id,a,b,j,8);
            float pier=inset-1.06f, door=inset-.272f, x=1.4f+j*step;
            if (last!=pier) {
                front.push_back(at(x,last));
                front.push_back(at(x,pier));
            }
            float l=x+step*.141f,h=x+step*.859f;
            front.insert(front.end(),{at(l,pier),at(l,door),at(h,door),at(h,pier)});
            last=pier;
        }
        front.push_back(at(1.4f+8*step,last));
        front.push_back(at(1.4f+8*step));
    } else if (site==&shop) {
        if (length(r[3]-Vec3{-3275.33f,0,442.25f})>.02f) return {};
        auto [p,q,d]=shopPair(a,b);
        front={p,p+d,q+d,q};
    } else if (!loop(w.id,a,out,*road,at,front,island)) return {};
    r.insert(r.begin()+1,front.begin(),front.end());
    return r;
}

} // namespace pearl::podium
