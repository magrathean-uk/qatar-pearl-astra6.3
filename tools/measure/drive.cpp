// Reproduce a road journey without a window or renderer. Units in seconds, metres and degrees.
#include "Motion.hpp"
#ifdef PEARL_WORLD_MEASURE
#include "World.hpp"
#include "WorldObstacles.hpp"
#endif
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

int main(int argc, char** argv) {
  using namespace pearl;
  if (argc < 3) {
    std::fprintf(stderr,"usage: drive start-key seconds [traffic density] [seed]\n");
    return 2;
  }
  std::ifstream starts("assets/spawns.txt");
  int key=std::atoi(argv[1]), seconds=std::atoi(argv[2]), row=0;
  if (!starts || key<0 || key>9 || seconds<1 || seconds>3600) return 2;
  const int startRow=key ? key : 10;
  float yaw=0;
  Vec3 x{};
  for(std::string line;std::getline(starts,line);) {
    if (line.empty() || line.front()=='#') continue;
    if (++row==startRow && !(std::istringstream(line)>>x.x>>x.z>>yaw)) return 2;
    if (row==startRow) break;
  }
  if(row!=startRow) return 2;
  constexpr float deg=3.14159265358979323846f/180.f;
  auto map=loadMap("assets/pearl.map");
  Motion m;
  if(argc>4) m.setSeed(uint32_t(std::strtoul(argv[4],nullptr,10)));
  m.init(map);
#ifdef PEARL_WORLD_MEASURE
  // Register the same wall and fixture geometry as the interactive engine.
  {
    Scene scene;
    buildRoads(scene,map);
    buildLandmarks(scene,map);
    buildLandscape(scene,map);
    std::printf("wall faces %zu\n",m.setRoadBarriers(scene.barriers));
  }
  const size_t count=applyWorldFixtures(m,map);
  if (!count || m.fixtureStats().invalid) return 4;
  std::printf("fixtures %zu\n",count);
#endif
  if(argc>3) m.setTrafficDensity(std::atof(argv[3]));
  m.reset(x,yaw*deg);
  int off=0, held=0, longest=0, endHold=0, priorHits=0;
  float start=0;
  bool outside=false;
  for (int i=1;i<=120*seconds;i++) {
    auto control=m.autopilot();
    m.step(1.f/120,control);
    const auto& t=m.telemetry();
    auto p=m.player();
    if(!std::isfinite(p.p.x+p.p.y+p.p.z+p.yaw+t.odometer)) return 3;
    const bool road=m.onRoad(p.p);
    if (!road) ++off;
    if (road==outside) {
      std::printf("shoulder %d %.3f %s %.2f %.2f %.2f %.2f %.2f\n",
                  key,i/120.f,road?"return":"leave",p.p.x,p.p.y,p.p.z,p.yaw/deg,t.speedKph);
    }
    outside=!road;
    held=std::abs(p.speed)<.3f?held+1:0;
    if (held>longest) {longest=held;endHold=i;}
    if ((i%120)==0 || t.hits!=priorHits || held==120*8) {
      std::printf("track %d %.3f %.2f %.2f %.2f %.2f %.2f %.2f %d %.1f %.2f %.2f %.2f %.1f %zu\n",
        key,i/120.f,p.p.x,p.p.y,p.p.z,p.yaw/deg,t.speedKph,t.odometer,
        t.hits,t.impact,control.throttle,control.brake,control.turn,held/120.f,m.traffic().size());
    }
    if ((i%3600)==0) {
      std::printf("leg %d %d %.1f\n",key,i/120,t.odometer-start);
      start=t.odometer;
    }
    if ((t.hits!=priorHits && t.hits<3) || held==120*8) {
      std::printf("event %d %.3f %.2f %.2f %.2f %.2f %.2f hits=%d held=%.1f\n",
                  key,i/120.f,p.p.x,p.p.y,p.p.z,p.yaw/deg,t.speedKph,t.hits,held/120.f);
      auto info=m.debugState();
      std::fputs(info.c_str(),stdout);
    }
    priorHits=t.hits;
  }
  const auto& t=m.telemetry();
#ifdef PEARL_WORLD_MEASURE
  std::printf("fixture-contacts %llu\n",(unsigned long long)m.fixtureStats().contacts);
#endif
  std::printf("result %d %ds %.1fm %.1fkmh %d-hits %.3fs-off-road %.1fs-slow ending@%.1fs\n",
             key,seconds,t.odometer,t.speedKph,t.hits,off/120.f,longest/120.f,endHold/120.f);
  return 0;
}
