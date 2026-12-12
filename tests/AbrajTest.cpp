// Portable integration check of the actual entrance graph, lanes and road signs.
#include "Map.hpp"
#include "Motion.hpp"
#include "Roads.hpp"
#include "Signs.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
using namespace pearl;

namespace {
constexpr float rad = 3.14159265f / 180;
int errors = 0;
void require(bool ok, const char* message) {
  if (!ok) { ++errors; std::printf("FAIL: %s\n",message); }
}
const Way& road(const MapData& map, int64_t id) {
  for (const Way& w : map.ways) if (w.id == id) return w;
  std::fprintf(stderr,"missing road %lld\n",(long long)id);
  std::exit(2);
}
Pose keyTwo() {
  std::ifstream file("assets/spawns.txt");
  Pose p;
  int n = 0;
  for (std::string line; std::getline(file,line);) {
    if (!(std::istringstream(line) >> p.p.x >> p.p.z >> p.yaw)) continue;
    if (++n == 2) { p.yaw *= rad; return p; }
  }
  std::exit(2);
}
bool intersects(Vec3 origin, Vec3 target, Vec3 a, Vec3 b, Vec3 c) {
  Vec3 d = target-origin, e = b-a, f = c-a, h = cross(d,f);
  float det = dot(e,h);
  if (std::abs(det) < 1e-6f) return false;
  float u = dot(origin-a,h)/det;
  if (u < 0 || u > 1) return false;
  Vec3 q = cross(origin-a,e);
  float v = dot(d,q)/det, t = dot(f,q)/det;
  return v >= 0 && u+v <= 1 && t > 0 && t < .9999f;
}
void signsVisible(const MapData& map, Pose spawn, const std::vector<signs::Placement>& plan) {
  Scene scene;
  buildRoads(scene,map);
  Vec3 eye = spawn.p - right(spawn.yaw)*.365f + Vec3{0,1.635f,0};
  std::vector<Vec3> panels;
  for (const auto& p : plan) {
    if (!p.key.starts_with("gantry_") || p.way != abraj::causeway) continue;
    Mesh m = signs::makeTemplate(p.key);
    for (int side : {-1,1}) {
      Vec3 sum{};
      int count = 0;
      for (const auto& v : m.v) if (v.mat == Sign && v.u >= 2 && side*v.p.x > 0) {
        sum += v.p;
        ++count;
      }
      if (!count) continue;
      Vec3 v = sum/float(count);
      panels.push_back(p.p + right(p.yaw)*v.x + Vec3{0,v.y,0} - forward(p.yaw)*v.z);
    }
  }
  require(panels.size() == 2, "key 2 must see both Pearl gantry panels");
  for (Vec3 target : panels) {
    Vec3 dir = unit(target-eye);
    require(dot(dir,forward(spawn.yaw)) > .90f, "gantry panel outside key 2 forward view");
    for (const Instance& o : scene.objects) {
      if (o.nearD > 0 || length(o.p-eye) > 180) continue;
      const Mesh& m = scene.meshes[o.mesh];
      for (size_t i = 0; i < m.i.size(); i += 3) {
        auto point = [&](size_t k) { return o.p+m.v[m.i[i+k]].p; };
        if (intersects(eye,target,point(0),point(1),point(2))) {
          require(false,"road or bridge occludes Pearl gantry");
          return;
        }
      }
    }
  }
}
void drive(Motion& m, const char* name, Pose start, float target, bool main) {
  m.reset(start.p, start.yaw);
  float low = 100, high = -100, step = 0, previous = m.player().p.y;
  Vec3 peakStep;
  int off = 0;
  for (int tick = 0; tick < 120*100 && m.player().p.x < target; ++tick) {
    m.step(1.f/120,m.autopilot());
    Vec3 p = m.player().p;
    low = std::min(low,p.y);
    high = std::max(high,p.y);
    if (step < std::abs(p.y-previous)) { step = std::abs(p.y-previous); peakStep = p; }
    previous = p.y;
    if (!m.onRoad(p)) ++off;
  }
  const auto& t = m.telemetry();
  std::printf("largest step at %.1f %.3f %.1f\n",peakStep.x,peakStep.y,peakStep.z);
  if (m.player().p.x < target && std::getenv("ABRAJ_DEBUG")) std::printf("speed %.2f\n%s",t.speedKph,m.debugState().c_str());
  std::printf("%s %.1f m to %.1f %.1f, heights %.2f..%.2f, max step %.4f, %d off-road ticks, %d hits\n",
              name,t.odometer,m.player().p.x,m.player().p.z,low,high,step,off,t.hits);
  require(m.player().p.x >= target && t.hits == 0 && off == 0, "drive did not clear the corridor on the road");
  require(high > 2.1f && high < 2.35f && step < .05f, "drive missed the crest, jumped or turned onto Gewan");
  require(main ? low < -6.f : low > -.05f, "main and surface routes crossed levels");
}
void driveRamp(Motion& m) {
  Pose ramp = m.spawnNear({-1945,1,-249.5f},112*rad);
  m.reset(ramp.p,ramp.yaw);
  float peak = 0;
  int off = 0;
  for (int tick = 0; tick < 120*60 && m.player().p.z > -302; ++tick) {
    m.step(1.f/120,m.autopilot());
    Vec3 p = m.player().p;
    peak = std::max(peak,p.y);
    if (!m.onRoad(p)) ++off;
  }
  std::printf("Gewan side ramp %.1f m to %.1f %.1f, deck peak %.2f, %d off-road ticks, %d hits\n",
              m.telemetry().odometer,m.player().p.x,m.player().p.z,peak,off,m.telemetry().hits);
  require(m.player().p.z <= -302 && peak > 8.8f && peak < 9.0f &&
          !m.telemetry().hits && !off,"Gewan side turn or bridge is blocked");
}
} // namespace

int main() {
  MapData map = loadMap("assets/pearl.map");
  Motion motion;
  motion.init(map);
  RoadFootprint footprint(map);
  auto plan = signs::planSigns(map);
  Pose start = keyTwo();
  signsVisible(map,start,plan);
  std::vector<Fixture> fixtures;
  for (const auto& o : signs::obstacles(plan)) {
    if (o.p.x < -2380 || o.p.x > -1250 || o.p.z < -420 || o.p.z > -110 || o.key.starts_with("gate_")) continue;
    fixtures.push_back({o.p,o.radius,o.height,FixtureKind::Post});
    require(!footprint.onCarriageway(o.p.x,o.p.z,o.p.y),"entrance sign on the carriageway");
  }
  std::printf("Fixtures %zu\n",fixtures.size());
  require(fixtures.size() >= 6 && motion.setFixtures(fixtures) == fixtures.size(),"sign fixtures obstruct a lane");
  struct Section { int64_t id; int lanes; float width; };
  for (Section q : {Section{abraj::causeway,3,11.1f}, {abraj::split,2,7.7f}, {abraj::inbound,2,7.7f},
                    {abraj::eastTrench,2,7.7f}, {abraj::slip,1,4.f}, {abraj::safliya,2,8.f},
                    {abraj::street100,3,10.8f}, {abraj::approach,3,10.8f}, {kGewanEntry,1,3.3f}}) {
    const Way& w = road(map,q.id);
    require(isOneway(w) && lanesPerDirection(w) == q.lanes,"lane count or direction");
    require(std::fabs(roadWidth(w)-q.width) < .01f,"carriageway width");
    for (int j = 0; j < q.lanes; ++j)
      require(std::abs(laneOffset(w,j)) + 1.1f < roadHalfWidth(w),"vehicle outside running lane");
  }
  const Way& street = road(map,abraj::street100);
  require(std::abs(laneOffset(street,0)+3.3f)<.01f && std::abs(laneOffset(street,1))<.01f &&
          std::abs(laneOffset(street,2)-3.3f)<.01f, "through lanes or auxiliary drifted");
  for (auto id : {abraj::inbound,abraj::eastTrench,abraj::outbound,abraj::westTrench,
                  abraj::safliya,abraj::slip,abraj::street100,int64_t(617706986)}) {
    const Way& w = road(map,id);
    float L = wayLength(w);
    for (float s = 1; s < L; s += 1) {
      float x = abraj::eastAt(w,s);
      if (x < -2090 || x > -1550) continue;
      float y = wayHeight(w,s,L);
      require(std::abs(y-wayHeight(w,s-1,L)) < .019f,"steep step in measured approach");
    }
  }
  for (const Way& a : map.ways) {
    if (!abraj::onBed(a.id) && !abraj::onForecourt(a.id)) continue;
    float sa = 0;
    for (size_t i = 0; i < a.pts.size(); ++i) {
      if (i) sa += length(a.pts[i]-a.pts[i-1]);
      for (const Way& b : map.ways) {
        if (a.id == b.id || !isDrivable(b)) continue;
        float sb = 0;
        for (size_t j = 0; j < b.pts.size(); ++j) {
          if (j) sb += length(b.pts[j]-b.pts[j-1]);
          if (length(a.pts[i]-b.pts[j]) < .001f)
            require(std::abs(wayHeight(a,sa,wayLength(a))-wayHeight(b,sb,wayLength(b))) < .003f,"step at shared node");
        }
      }
    }
  }
  drive(motion,"key 2",start,-1250,true);
  Pose side = motion.spawnNear({-2110,0,-310},106*rad);
  drive(motion,"Al Safliya",side,-1400,false);
  driveRamp(motion);
  std::printf("Abraj integration: %d failures\n",errors);
  return errors ? 1 : 0;
}
