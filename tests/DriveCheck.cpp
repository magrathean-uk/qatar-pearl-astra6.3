#include "Map.hpp"
#include "Motion.hpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <cmath>
#include <algorithm>
#include <vector>
#ifndef PEARL_PARKED_ON_ROAD_MAX
#define PEARL_PARKED_ON_ROAD_MAX 2  // one kerbside bay (lot 1035355871) sits 0.2 m past a 5.8 m service road, inside onRoad's 0.25 m slack
#endif

// Exercise the shipped files together: the Street 201 bridge and the Marina Drive gate, then every start hands free.
// The argument is the length of each start's drive in seconds. At the default 6 s a start only has to stand on a road
// and move off: hits and off-road time are printed, and no distance is checked. The distance limits need 60 s or more
// (key 6 needs 120 s), and the two long roundabout drives at the end need 75 s. The suite runs 6 s. Its minimum
// distances are in check-junctions.sh (key 1) and check-crossflow.sh (keys 2, 3 and 4).
// Every start is driven and reported even if an earlier one fails. The exit code is that of the first failure.
int main(int argc,char** argv) {
    using namespace pearl;
    int duration = argc>1 ? std::atoi(argv[1]) : 6;
    auto map=loadMap("assets/pearl.map");
    Motion m;
    m.init(map);
    std::ifstream starts("assets/spawns.txt");
    int n=0, failed=0;
    auto fail=[&](int code) { if (!failed) failed=code; };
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
        // Manual: a driver holds the northbound lane round the curved approach (way 256499053 bends 22 -> 26 -> 30 deg
        // over the deck), steering by pure pursuit on the public pose towards a hand-authored lane line 1.6 m right
        // of the surveyed centreline. A fixed bearing drifted over the centre line into the oncoming car.
        const float cl[][2]={{-369.2f,-815.0f},{-365.7f,-825.7f},{-361.0f,-837.2f},{-355.5f,-848.7f},{-350.7f,-858.6f},
                             {-346.9f,-866.6f},{-343.6f,-873.6f},{-327.2f,-901.6f},{-315.4f,-920.5f}};
        std::vector<std::pair<float,float>> lane;  // 0.5 m samples along the right lane
        for (int k=0;k+1<9;k++) {
            float dx=cl[k+1][0]-cl[k][0], dz=cl[k+1][1]-cl[k][1], L=std::hypot(dx,dz), rx=-dz/L, rz=dx/L;
            for (float t=0;t<L;t+=0.5f) lane.push_back({cl[k][0]+dx*t/L+1.6f*rx, cl[k][1]+dz*t/L+1.6f*rz});
        }
        Pose s=m.spawnNear({-358.f,0,-831.f},25.6f*rad);
        m.reset(s.p,s.yaw);
        size_t at=0; float worst=0;
        for (int i=0;i<8*120;i++) {
            auto p=m.player();
            float best=1e9f;  // nearest lane sample from here on, then look 6 m + 0.4 s ahead of it
            for (size_t k=at;k<lane.size() && k<at+40;k++) { float d=std::hypot(lane[k].first-p.p.x,lane[k].second-p.p.z); if(d<best){best=d;at=k;} }
            worst=std::max(worst,best);
            size_t tk=std::min(lane.size()-1, at+size_t((6.f+0.4f*p.speed)/0.5f));
            float want=std::atan2(lane[tk].first-p.p.x, -(lane[tk].second-p.p.z)), err=std::remainder(want-p.yaw,2*3.14159265f);
            Controls c; c.throttle=p.speed<8.f?0.4f:0.1f; c.turn=std::clamp(2.5f*err,-1.f,1.f); m.step(1.f/120.f,c);
        }
        auto p=m.player();
        std::printf("Bridge manual: z %.1f, %d hits, lane error max %.2f m\n",p.p.z,m.telemetry().hits,worst);
        if (p.p.z>-875.f || m.telemetry().hits || worst>1.2f) { std::printf("FAIL: manual drive did not clear the Street 201 bridge\n"); return 8; }
    }
    // Marina Drive lift gate 9476461845 (-280.66,-967.92) is closed. Hands free from the Qanat starts the car takes the
    // public hairpin onto Street 213 (1029062025, -286.24,-961.22 to -302.14,-965.29) and never passes the boom; it took
    // the enclave once the tight-bend penalty outweighed the bend. No traffic car crosses the boom line either.
    {
        const float gx=-280.66f, gz=-967.92f, tx=0.640f, tz=-0.768f;  // along Marina Drive into the enclave
        auto ahead=[&](float x,float z){ return std::hypot(x-gx,z-gz)<25.f ? (x-gx)*tx+(z-gz)*tz : -1e9f; };
        const float st[][3]={{-382.65f,-770.f,13.13f},{-386.3f,-755.f,13.31f},{-389.f,-744.f,11.5f}};
        int crossed=0;
        for (auto& s0:st) {
            m.reset({s0[0],0,s0[1]},s0[2]*rad);
            float past=-1e9f, tOn=-1; std::vector<std::pair<uint32_t,float>> side;
            for (int i=0;i<90*120 && (tOn<0 || i<tOn+5*120);i++) {
                m.step(1.f/120.f,m.autopilot()); auto p=m.player();
                past=std::max(past,ahead(p.p.x,p.p.z));
                if (tOn<0 && p.p.x<-296.f && p.p.x>-304.f && p.p.z>-968.f && p.p.z<-960.f) tOn=float(i);
                for (size_t k=0;k<m.traffic().size();k++) {
                    float a=ahead(m.traffic()[k].pose.p.x,m.traffic()[k].pose.p.z); if (a<-1e8f) continue;
                    uint32_t id=m.trafficIds()[k]; bool seen=false;
                    for (auto& [sid,sa]:side) if (sid==id) { seen=true; if ((sa<-0.3f && a>0.3f) || (sa>0.3f && a<-0.3f)) ++crossed; sa=a; }
                    if (!seen) side.push_back({id,a});
                }
            }
            std::printf("Marina gate from %.1f %.1f: Street 213 at %.1fs, furthest past boom %.1f m, %d hits\n",s0[0],s0[1],tOn/120.f,past,m.telemetry().hits);
            if (tOn<0 || past>-2.f || m.telemetry().hits) { std::printf("FAIL: autopilot went for the closed Marina Drive gate\n"); return 13; }
        }
        if (crossed) { std::printf("FAIL: %d traffic crossings of the closed Marina Drive gate\n",crossed); return 14; }
        // From Street 213 eastbound (key 6 at 90 s) the left turn onto Marina Drive leads only to the boom stub or a
        // 113 deg hairpin back: the car took it, could not hold the hairpin and stuck on the car queued at the boom.
        // The public way on is the right turn north up Marina Drive (way 1242).
        {
            Pose s=m.spawnNear({-306.f,0,-966.f},123.f*rad); m.reset(s.p,s.yaw);
            float near=-1e9f, north=-1e9f;
            for (int i=0;i<20*120;i++) { m.step(1.f/120.f,m.autopilot()); auto p=m.player(); near=std::max(near,ahead(p.p.x,p.p.z)); north=std::max(north,p.p.z); }
            std::printf("Street 213 east: furthest towards boom %.1f m, up way 1242 to z %.1f, %d hits\n",near,north,m.telemetry().hits);
            if (north<-930.f || near>-12.f || m.telemetry().hits) { std::printf("FAIL: autopilot from Street 213 turned towards the closed Marina Drive gate\n"); return 16; }
        }
        m.setTrafficDensity(0); Pose s=m.spawnNear({-292.f,0,-953.6f},37.f*rad); m.reset(s.p,s.yaw);
        float past=-1e9f;
        for (int i=0;i<8*120;i++) { auto p=m.player(); float want=std::atan2(gx+tx*10.f-p.p.x,-(gz+tz*10.f-p.p.z)), err=std::remainder(want-p.yaw,2*3.14159265f);
            Controls c; c.throttle=0.6f; c.turn=std::clamp(2.f*err,-1.f,1.f); m.step(1.f/120.f,c); past=std::max(past,ahead(m.player().p.x,m.player().p.z)); }
        std::printf("Marina gate manual: furthest past boom %.2f m, %d hits\n",past,m.telemetry().hits);
        m.setTrafficDensity(1);
        if (past>-1.f || !m.telemetry().hits) { std::printf("FAIL: manual car drove through the closed Marina Drive gate\n"); return 15; }
    }
    for (std::string s; std::getline(starts,s);) {
        if(s.empty() || s[0]=='#') continue;
        Vec3 v;
        float yaw;
        std::istringstream line(s);
        if (!(line>>v.x>>v.z>>yaw)) return 1;
        ++n;
        m.reset(v,yaw*rad);
        if (!m.onRoad(m.player().p)) { std::printf("FAIL: start %d is off road\n",n); fail(2); continue; }
        int off=0; bool finite=true;
        for (int i=0;i<duration*120;i++) {
            auto ctl=m.autopilot();
            m.step(1.f/120.f,ctl);
            auto p=m.player();
            if (!std::isfinite(p.yaw+p.speed+p.p.x+p.p.y+p.p.z)) { finite=false; break; }
            if (!m.onRoad(p.p)) ++off;
            if (duration>10 && n<=2 && (i+1)%600==0)
                std::printf("  %3ds   xz %7.1f %7.1f   yaw %6.1f  v %5.2f   y %.2f  hits %d\n",
                    (i+1)/120,p.p.x,p.p.z,p.yaw/rad,p.speed,p.p.y,m.telemetry().hits);
        }
        if (!finite) { std::printf("FAIL: key %d position is not finite\n",n%10); fail(3); continue; }
        auto& t=m.telemetry();
        std::printf("Key %d  %4.1fm %6.2fkm/h %d hits %.2fs off road %zu traffic\n",n%10,t.odometer,t.speedKph,t.hits,off/120.f,m.traffic().size());
        if (t.odometer<1.0f && duration>=5) { std::printf("FAIL: key %d did not move off\n",n%10); fail(4); }
        // Distance floors below were measured at 75 s; a 60 s run scales them by its own duration.
        const float sc = std::min(1.0f, duration/75.0f);
        // Qanat Quartier, hands free over the Street 201 bridge and through the junctions on the far side: it used to
        // take a public stub into a private compound and park at the end of driveway 772666896 (331.9 m).
        if (n==1 && duration>=60 && (t.odometer<400.0f*sc || t.hits)) { std::printf("FAIL: key 1 stalled or hit (%.1f m, %d hits)\n",t.odometer,t.hits); fail(9); }
        // Porto Arabia: the left lane of one-way way 1854 had no exit at the roundabout entry, so traffic parked at its
        // end across the right lane's connector and the queue behind (and the player) deadlocked at 250.9 m.
        if ((n==2 || n==3) && duration>=60 && (t.odometer<(n==3?400.0f:1000.0f)*sc || t.speedKph<=0.0f || t.hits)) {
            std::printf("FAIL: key %d deadlocked or hit (%.1f m, %.1f km/h, %d hits)\n",n,t.odometer,t.speedKph,t.hits); fail(10); }
        // Marsa Malaz: arrival round the Kempinski forecourt ring. Its exit 19143 bends 141 deg at a 1.7 m radius
        // (the Land Cruiser needs about 5.4 m): the car swung across oncoming lane 5430 and hit car 34 head-on at 33.7 s.
        // Corso Venezia, 300 s stress: from Street 213 it turned towards the closed gate at 95.1 s and stood there 205 s.
        if (n==6 && duration>=120 && (t.odometer<650.0f || t.hits)) {
            std::printf("FAIL: key 6 stalled or hit near the Marina Drive gate (%.1f m, %d hits)\n",t.odometer,t.hits); fail(17); }
        if (n==7 && duration>=60 && (t.odometer<450.0f*sc || t.hits)) {
            std::printf("FAIL: key 7 hit or stalled at the Marsa Malaz forecourt (%.1f m, %d hits)\n",t.odometer,t.hits); fail(12); }
        if (n==10 && duration>=60 && (t.odometer<450.0f*sc || t.hits)) { std::printf("FAIL: Al Safliya approach stalled or hit (%.1f m, %d hits)\n",t.odometer,t.hits); fail(20); }
    }
    // Roundabout gridlock, 300 s stress from key 4 (Marsa Malaz approach): the ring filled bumper to bumper and entry
    // cars waited with their noses in the circulating lane, so ring and entries locked; the car stood 72.9 s from
    // 227.1 s at 94.3,346.2. Entries are now metered to the ring's room and wait clear of it.
    if (duration>=75 && n==10) {
        std::ifstream sp("assets/spawns.txt"); float x=0,z=0,y=0; int row=0;
        for (std::string line; std::getline(sp,line);) { if (line.empty() || line[0]=='#') continue; if (++row==4) { std::istringstream(line)>>x>>z>>y; break; } }
        Motion k4; k4.init(map); k4.setTrafficDensity(1); k4.reset({x,0,z},y*rad);
        int held=0, longest=0;
        for (int i=0;i<240*120;i++) { k4.step(1.f/120.f,k4.autopilot()); held=std::abs(k4.player().speed)<.3f?held+1:0; longest=std::max(longest,held); }
        std::printf("Key 4 240 s: %.1f m, %d hits, longest standstill %.1f s\n",k4.telemetry().odometer,k4.telemetry().hits,longest/120.f);
        if (k4.telemetry().hits || longest>20*120) { std::printf("FAIL: key 4 gridlocked or hit at a roundabout\n"); fail(18); }
        // Box blocking, 300 s from key 7: at 84 s the five-link gyratory at -440,-566 (6974, 5964, 6976, 6975, 5965)
        // locked with car 113 waiting on 5965 for room, its tail across exit 17746; the car stood 215.7 s at 524.2 m.
        std::ifstream sp7("assets/spawns.txt"); row=0;
        for (std::string line; std::getline(sp7,line);) { if (line.empty() || line[0]=='#') continue; if (++row==7) { std::istringstream(line)>>x>>z>>y; break; } }
        Motion k7; k7.init(map); k7.setTrafficDensity(1); k7.reset({x,0,z},y*rad); held=longest=0;
        for (int i=0;i<300*120;i++) { k7.step(1.f/120.f,k7.autopilot()); held=std::abs(k7.player().speed)<.3f?held+1:0; longest=std::max(longest,held); }
        std::printf("Key 7 300 s: %.1f m, %d hits, longest standstill %.1f s\n",k7.telemetry().odometer,k7.telemetry().hits,longest/120.f);
        if (k7.telemetry().hits || longest>15*120 || k7.telemetry().odometer<1500.f) { std::printf("FAIL: key 7 locked in the gyratory box or hit\n"); fail(19); }
    }
    if (n!=10) { std::printf("FAIL: %d starts in assets/spawns.txt, expected 10\n",n); fail(5); }
    return failed;
}
