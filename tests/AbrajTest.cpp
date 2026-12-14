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
void signsVisible(const Scene& scene, Pose spawn, const std::vector<signs::Placement>& plan) {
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
// Probe the surface actually drawn under the car, independently of Motion's
// previous-height hint. Keep the lower road out of the test above the span.
struct RampSurface {
  struct Face { Vec3 a,u,v; float inv; };
  std::vector<Face> faces;
  explicit RampSurface(const Scene& scene) {
    for (const auto& o : scene.objects) {
      if (o.nearD > 0) continue;
      const Mesh& mesh = scene.meshes[o.mesh];
      for (size_t i = 0; i < mesh.i.size(); i+=3) {
        const auto& first = mesh.v[mesh.i[i]];
        if (first.mat != Asphalt) continue;
        Vec3 a = first.p+o.p;
        if (a.x < -2070 || a.x > -1700 || a.z < -340 || a.z > -160) continue;
        Vec3 u = mesh.v[mesh.i[i+1]].p-first.p, v = mesh.v[mesh.i[i+2]].p-first.p;
        float det = u.x*v.z-u.z*v.x;
        if (std::abs(det) > .00001f) faces.push_back({a,u,v,1.f/det});
      }
    }
  }
  float height(Vec3 p) const {
    float y = -1000;
    for (const auto& f : faces) {
      Vec3 q = p-f.a;
      float b = (q.x*f.v.z-q.z*f.v.x)*f.inv, c = (f.u.x*q.z-f.u.z*q.x)*f.inv;
      if (b < -.0001f || c < -.0001f || b+c > 1.0001f) continue;
      float h = f.a.y + f.u.y*b + f.v.y*c;
      if (std::abs(h-p.y) < .5f) y = std::max(y,h);
    }
    return y;
  }
};
void driveRamp(Motion& m, const MapData& map, const Scene& scene) {
  const Way& street = road(map,abraj::safliya);
  const Way& ramp = road(map,kGewanEntry);
  auto target = [&](float east) {
    Vec3 p = abraj::lineAt(street,east,laneOffset(street,1));
    if (east > ramp.pts.front().x) p.z = std::max(p.z,abraj::lineAt(ramp,east,0).z);
    return p;
  };
  // Take the optional exit with steering and throttle from the right lane.
  // Straight-ahead autopilot deliberately stays on Al Safliya at the fork.
  m.reset(target(-2055),106*rad);  // start in the right lane before the realigned fork
  RampSurface surface(scene);
  float peak = 0, jump = 0, mouth = 0, meshStep = 0, error = 0, lag = 0;
  float previous = surface.height(m.player().p);
  Vec3 at;
  int off = 0;
  for (int tick = 0; tick < 120*60 && m.player().p.z > -302; ++tick) {
    Pose car = m.player();
    Controls c;
    if (car.p.x < -1945) {
      Vec3 d = target(car.p.x+5.f) - (car.p-forward(car.yaw)*1.45f);
      float angle = std::atan2(5.7f*dot(d,right(car.yaw)),d.x*d.x+d.z*d.z);
      c.turn = std::clamp(angle*2.f*(1+car.speed*car.speed/49.f),-1.f,1.f);
      c.throttle = std::clamp(.05f + .35f*(6.f-car.speed),0.f,.65f);
    } else c = m.autopilot();
    m.step(1.f/120,c);
    Vec3 p = m.player().p;
    peak = std::max(peak,p.y);
    float dy = std::abs(p.y-car.p.y);
    if (dy > jump) { at = p; jump = dy; }
    if (p.x < -1965) mouth = std::max(mouth,dy);
    float h = surface.height(p);
    meshStep = std::max(meshStep,std::abs(h-previous));
    error = std::max(error,std::abs(h-m.groundHeight(p,h)));
    lag = std::max(lag,std::abs(h-p.y));
    previous = h;
    if (!m.onRoad(p)) ++off;
  }
  std::printf("Gewan side turn %.1f m to %.1f %.1f, deck peak %.2f, max step %.4f, %d off-road ticks, %d hits\n",
              m.telemetry().odometer,m.player().p.x,m.player().p.z,peak,jump,off,m.telemetry().hits);
  std::printf("  fork step %.4f, mesh step %.4f, mesh-hinted ground error %.4f, player lag %.4f, largest step at %.2f %.2f\n",
              mouth,meshStep,error,lag,at.x,at.z);
  require(mouth < .05f && meshStep < .05f && error < .05f,"Gewan road surface discontinuity");
  // Ground selection must follow the climb: no snap after lagging the asphalt (was 0.266 m step, 0.261 m lag).
  require(jump < .03f && lag < .03f,"Gewan player lagged the rising asphalt and jumped");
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
  Scene scene;
  buildRoads(scene,map);
  signsVisible(scene,start,plan);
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
  driveRamp(motion,map,scene);
  std::printf("Abraj integration: %d failures\n",errors);
  return errors ? 1 : 0;
}
