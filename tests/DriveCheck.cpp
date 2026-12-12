#include "Map.hpp"
#include "Motion.hpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <cmath>
#ifndef PEARL_PARKED_ON_ROAD_MAX
#define PEARL_PARKED_ON_ROAD_MAX 2  // one kerbside bay (lot 1035355871) sits 0.2 m past a 5.8 m service road, inside onRoad's 0.25 m slack
#endif

// Exercise the shipped files together. Pass 60 for an extended diagnostic.
int main(int argc,char** argv) {
    using namespace pearl;
    int duration = argc>1 ? std::atoi(argv[1]) : 6;
    auto map=loadMap("assets/pearl.map");
    Motion m;
    m.init(map);
    std::ifstream starts("assets/spawns.txt");
    int n=0;
    constexpr float rad=3.14159265358979323846f/180.f;
    std::printf("Street segments %zu, parked cars %zu\n",m.roadSegmentCount(),m.parked().size());
    int visible=0;
    for (auto& c:m.parked()) if(c.pose.p.x>-400 && c.pose.p.x<-370 && c.pose.p.z>-839 && c.pose.p.z<-768) ++visible;
    std::printf("Street 201 parking area %d cars\n",visible);
    if (visible<5) { std::printf("FAIL: mapped bays 1034551142 hold %d parked cars\n",visible); return 6; }
    // No parked car may stand on a carriageway or across a car-park aisle (impact critic rank 1: 163 centres on road before).
    int onRoadParked=0;
    for (auto& c:m.parked()) if(m.onRoad(c.pose.p)) { if(onRoadParked++<4) std::printf("  parked on road at %.1f %.1f\n",c.pose.p.x,c.pose.p.z); }
    std::printf("Parked centres on road %d\n",onRoadParked);
    if (onRoadParked>PEARL_PARKED_ON_ROAD_MAX) { std::printf("FAIL: %d parked cars on a carriageway\n",onRoadParked); return 11; }
    // Street 201 bridge, way 256498981 (-361,-837 to -343.6,-873.6) over the Qanat canal (docs/Direction.md, 01_0290).
    // Autopilot from the Qanat Quartier start under default traffic, then a manual straight run along the deck.
    {
        m.reset({-382.65f,0,-770.0f},13.13f*rad);
        float minZ=1e9f;
        for (int i=0;i<40*120 && minZ>-880.f;i++) { m.step(1.f/120.f,m.autopilot()); minZ=std::min(minZ,m.player().p.z); }
        std::printf("Bridge autopilot: reached z %.1f, %d hits, %zu traffic\n",minZ,m.telemetry().hits,m.traffic().size());
        if (minZ>-880.f || m.telemetry().hits) { std::printf("FAIL: autopilot did not clear the Street 201 bridge\n"); return 7; }
        Pose s=m.spawnNear({-358.f,0,-831.f},25.6f*rad);
        m.reset(s.p,s.yaw);
        for (int i=0;i<8*120;i++) { Controls c; c.throttle=m.player().speed<8.f?0.4f:0.1f; m.step(1.f/120.f,c); }
        auto p=m.player();
        std::printf("Bridge manual: z %.1f, %d hits\n",p.p.z,m.telemetry().hits);
        if (p.p.z>-875.f || m.telemetry().hits) { std::printf("FAIL: manual drive did not clear the Street 201 bridge\n"); return 8; }
    }
    for (std::string s; std::getline(starts,s);) {
        if(s.empty() || s[0]=='#') continue;
        Vec3 v;
        float yaw;
        std::istringstream line(s);
        if (!(line>>v.x>>v.z>>yaw)) return 1;
        ++n;
        m.reset(v,yaw*rad);
        if (!m.onRoad(m.player().p)) { std::printf("Start %d off road\n",n);return 2; }
        int off=0;
        for (int i=0;i<duration*120;i++) {
            auto ctl=m.autopilot();
            m.step(1.f/120.f,ctl);
            auto p=m.player();
            if (!std::isfinite(p.yaw+p.speed+p.p.x+p.p.y+p.p.z)) return 3;
            if (!m.onRoad(p.p)) ++off;
            if (duration>10 && n<=2 && (i+1)%600==0)
                std::printf("  %3ds   xz %7.1f %7.1f   yaw %6.1f  v %5.2f   y %.2f  hits %d\n",
                    (i+1)/120,p.p.x,p.p.z,p.yaw/rad,p.speed,p.p.y,m.telemetry().hits);
        }
        auto& t=m.telemetry();
        std::printf("Key %d  %4.1fm %6.2fkm/h %d hits %.2fs off road %zu traffic\n",n,t.odometer,t.speedKph,t.hits,off/120.f,m.traffic().size());
        if (t.odometer<1.0f && duration>=5) return 4;
        // Distance floors below were measured at 75 s; a 60 s run scales them by its own duration.
        const float sc = std::min(1.0f, duration/75.0f);
        // Qanat Quartier, hands free over the Street 201 bridge and through the junctions on the far side: it used to
        // take a public stub into a private compound and park at the end of driveway 772666896 (331.9 m).
        if (n==1 && duration>=60 && (t.odometer<400.0f*sc || t.hits)) { std::printf("FAIL: key 1 stalled or hit (%.1f m, %d hits)\n",t.odometer,t.hits); return 9; }
        // Porto Arabia: the left lane of one-way way 1854 had no exit at the roundabout entry, so traffic parked at its
        // end across the right lane's connector and the queue behind (and the player) deadlocked at 250.9 m.
        if ((n==2 || n==3) && duration>=60 && (t.odometer<(n==3?400.0f:1000.0f)*sc || t.speedKph<=0.0f || t.hits)) {
            std::printf("FAIL: key %d deadlocked or hit (%.1f m, %.1f km/h, %d hits)\n",n,t.odometer,t.speedKph,t.hits); return 10; }
        // Marsa Malaz: arrival round the Kempinski forecourt ring. Its exit 19143 bends 141 deg at a 1.7 m radius
        // (the Land Cruiser needs about 5.4 m): the car swung across oncoming lane 5430 and hit car 34 head-on at 33.7 s.
        if (n==7 && duration>=60 && (t.odometer<450.0f*sc || t.hits)) {
            std::printf("FAIL: key 7 hit or stalled at the Marsa Malaz forecourt (%.1f m, %d hits)\n",t.odometer,t.hits); return 12; }
    }
    return n==9 ? 0 : 5;
}
