#include "Map.hpp"
#include "Motion.hpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <cmath>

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
    }
    return n==9 ? 0 : 5;
}
