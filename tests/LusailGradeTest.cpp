// Probe indexed detail geometry, including downward soffits and vertical walls.
// The reference stations and identities come from the shipped map, independently
// of the builder's chains, trim distances and elevation controls.
#include "Map.hpp"
#include "Motion.hpp"
#include "Roads.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>

using namespace pearl;

namespace {
int failures = 0;
void check(bool ok, const char* reason, int64_t id) {
  if (!ok) {
    std::printf("FAIL %lld %s\n", (long long)id, reason);
    ++failures;
  }
}
const Way& road(const MapData& map, int64_t id) {
  for (auto& w : map.ways) if (w.id == id && w.get("pearl") == "road") return w;
  std::fprintf(stderr, "Missing road %lld\n", (long long)id);
  std::exit(2);
}

struct Facet {
  Vec3 a, u, v;
  uint32_t mat;
  // Both faces. Use a unit vertical ray for metres or one step for a fraction.
  float intersect(Vec3 p, Vec3 d) const {
    Vec3 h = cross(d,v), r = p-a;
    float det = dot(u,h);
    if (std::abs(det) < 1e-9f) return NAN;
    float b = dot(r,h)/det;
    if (b < -.00015f || b > 1.00015f) return NAN;
    Vec3 q = cross(r,u);
    float c = dot(d,q)/det;
    if (c < -.00015f || b+c > 1.00015f) return NAN;
    return dot(v,q)/det;
  }
};
struct Section {
  float asphalt = -100, clearance = INFINITY;
  uint32_t overhead = 0;
  bool hit = false;
};
struct Geometry {
  std::unordered_map<uint64_t,std::vector<Facet>> grid;
  static int cell(float x) { return int(std::floor(x/5)); }
  static uint64_t key(int x,int z) { return (uint64_t(uint32_t(x))<<32) | uint32_t(z); }
  explicit Geometry(const Scene& scene) {
    for (const auto& o : scene.objects) {
      if (o.nearD > 0 || o.p.x > -1900) continue;
      const auto& m = scene.meshes[o.mesh];
      for (size_t k = 0; k < m.i.size(); k += 3) {
        const auto& v = m.v[m.i[k]];
        Vec3 a = o.p+v.p, b = o.p+m.v[m.i[k+1]].p, c = o.p+m.v[m.i[k+2]].p;
        // Expand the bin by one sampling step for the longitudinal eye ray.
        for (int x = cell(std::min({a.x,b.x,c.x})-.26f); x <= cell(std::max({a.x,b.x,c.x})+.26f); ++x)
          for (int z = cell(std::min({a.z,b.z,c.z})-.26f); z <= cell(std::max({a.z,b.z,c.z})+.26f); ++z)
            grid[key(x,z)].push_back({a,b-a,c-a,v.mat});
      }
    }
  }
  Section sample(Vec3 p, Vec3 step = {}) const {
    Section r;
    auto it = grid.find(key(cell(p.x),cell(p.z)));
    if (it == grid.end()) return r;
    for (const auto& tri : it->second) {
      float y = tri.intersect(p,{0,1,0});
      if (tri.mat == Asphalt && std::abs(y) < std::abs(r.asphalt-p.y)) r.asphalt = p.y+y;
      if (y > .07f && y < r.clearance) { r.clearance = y; r.overhead = tri.mat; }
      float t = tri.intersect(p+Vec3{0,1.56f,0},step);
      if (t >= 0 && t <= 1) r.hit = true;
    }
    return r;
  }
};

// Check lanes and tyre tracks through both ends, including the portions
// where whole ribbons are replaced by one triangulated junction patch.
void survey(const Geometry& mesh, const Motion& motion, const Way& w, float begin = 0, float end = 1e4f) {
  int count = 0, gaps = 0, hits = 0;
  float L = wayLength(w), acc = 0, worst = 0, ground = 0, slope = 0, overhead = INFINITY;
  bool debug = std::getenv("LUSAIL_DEBUG");
  for (size_t i = 1; i < w.pts.size(); ++i) {
    Vec3 a = w.pts[i-1], d = w.pts[i]-a;
    float len = length(d);
    Vec3 rightward = {-d.z/len,0,d.x/len};
    int steps = int(std::ceil(len/.25f));
    for (int j = 0; j <= steps; ++j) {
      float s = acc+len*j/steps;
      if (s < begin || s > end) continue;
      Vec3 p = a+d*(float(j)/steps);
      p.y = wayHeight(w,s,L);
      Vec3 step{};
      if (j < steps) {
        step = d/float(steps);
        step.y = wayHeight(w,s+len/steps,L)-p.y;
        slope = std::max(slope,std::abs(step.y)*steps/len);
      }
      for (int lane = 0; lane < lanesPerDirection(w); ++lane) for (float tyre : {-.818f,0.f,.818f}) {
        Vec3 q = p+rightward*(laneOffset(w,lane)+tyre);
        auto r = mesh.sample(q,step);
        float h = motion.groundHeight(q,q.y);
        ++count;
        if (std::abs(r.asphalt-q.y) > .5f) ++gaps;
        else worst = std::max(worst,std::abs(r.asphalt-q.y));
        ground = std::max(ground,std::abs(h-q.y));
        hits += r.hit;
        overhead = std::min(overhead,r.clearance);
        if (debug && (std::abs(r.asphalt-q.y)>.061f || std::abs(h-q.y)>.061f || r.clearance<3.95f || r.hit))
          std::printf("sample %lld %.2f %d %.3f at %.2f %.2f way %.3f mesh %.3f ground %.3f clearance %.3f ray %d\n",
                      (long long)w.id,s,lane,tyre,q.x,q.z,q.y,r.asphalt,h,r.clearance,r.hit);
      }
    }
    acc += len;
  }
  std::printf("%lld %d probes, %d gaps, %d eye hits, mesh %.3f m, Motion %.3f m, slope %.2f%%",
              (long long)w.id,count,gaps,hits,worst,ground,slope*100);
  if (std::isfinite(overhead)) std::printf(", overhead %.3f m",overhead);
  std::printf("\n");
  check(count && !gaps && worst < .061f,"missing or displaced asphalt",w.id);
  check(ground < .061f && slope < .075f,"ground query or gradient",w.id);
  check(!hits && overhead > 3.95f,"obstruction",w.id);
}

void joins(const MapData& map) {
  struct Pair { int64_t from, to; };
  for (auto pair : {Pair{321137033,479805773}, {479805773,321101060},
                    {859080704,321115330}, {321115330,321115333}, {321115330,321130354},
                    {321115333,321137034}, {321130354,321115331}, {321137034,321130348},
                    {1029847476,321130348}, {321108240,321115328}, {321115328,321115329},
                    {321115329,1067999026}, {321130348,26137569}, {26137569,26137567},
                    {26137569,618291785}, {26137567,1033926120}, {618291785,1305713648},
                    {618291775,618291772}, {944199539,618291772}, {1275703895,26137568},
                    {26137568,321130353}, {1087019023,618291775}, {618291780,944199539},
                    {547965032,1030203800}, {1030203800,563391869}, {563391869,563391868},
                    {521236368,563391881}, {563391881,563391880}, {563391880,521236366},
                    {547965034,563391882}, {563391882,1275703896}, {1275703896,563391885},
                    {563391872,563391884}, {563391884,563391883}, {563391883,479801251}}) {
    const Way& a = road(map,pair.from);
    const Way& b = road(map,pair.to);
    float x = wayLength(a), y = wayLength(b);
    float left = wayHeight(a,x,x), right = wayHeight(b,0,y);
    float incoming = (left-wayHeight(a,x-.25f,x))*4, outgoing = (wayHeight(b,.25f,y)-right)*4;
    check(length(a.pts.back()-b.pts.front()) < .001f && std::abs(left-right) < .001f &&
          std::abs(incoming-outgoing) < .003f,"joint height or tangent",a.id);
  }
}

void crossing(const Geometry& mesh, const Motion& m, Vec3 point, float required, int64_t id,
              float lowerHint=-6, float upperHint=7) {
  // Two distinct drivable decks and a solid underside between them.
  float lo = m.groundHeight(point,lowerHint), hi = m.groundHeight(point,upperHint);
  point.y = lo;
  auto low = mesh.sample(point);
  point.y = hi;
  auto high = mesh.sample(point);
  std::printf("crossing %.1f %.1f low %.3f roof %.3f high %.3f clearance %.3f\n",
              point.x,point.z,low.asphalt,lo+low.clearance,high.asphalt,low.clearance);
  check(std::abs(low.asphalt-lo)<.04f && std::abs(high.asphalt-hi)<.04f &&
        low.overhead == Concrete && low.clearance >= required &&
        low.clearance < hi-lo-.25f,"missing deck or soffit clearance",id);
}

// A moving car has only the previous tick's height to choose a deck.
// Include the exported contact faces and keep other traffic out of the run.
void drive(Motion& m, const Geometry& mesh, const Way& w, int lane, Vec3 goal, float low, float high) {
  Vec3 d = unit(w.pts[1]-w.pts[0]);
  Vec3 start = w.pts.front()+d*5 + Vec3{-d.z,0,d.x}*laneOffset(w,lane);
  start.y = wayHeight(w,5,wayLength(w));
  m.reset(start,std::atan2(d.x,-d.z));
  auto distance = [&] {
    Vec3 q = m.player().p-goal;
    return std::hypot(q.x,q.z);
  };
  float bottom = start.y, top = start.y, step = 0, error = 0;
  int off = 0;
  for (int i = 0; i < 120*80 && distance() > 11; ++i) {
    auto before = m.player().p;
    m.step(1.f/120,m.autopilot());
    Vec3 p = m.player().p;
    bottom = std::min(bottom,p.y);
    top = std::max(top,p.y);
    step = std::max(step,std::abs(p.y-before.y));
    error = std::max(error,std::abs(p.y-mesh.sample(p).asphalt));
    if (!m.onRoad(p)) ++off;
  }
  auto p = m.player().p;
  std::printf("drive %lld lane %d %.1f m to %.1f %.1f, %.2f..%.2f m, step %.4f, error %.4f, %d off, %d hits\n",
              (long long)w.id,lane,m.telemetry().odometer,p.x,p.z,bottom,top,step,error,off,m.telemetry().hits);
  check(distance() <= 11 && !off && !m.telemetry().hits,"drive blocked",w.id);
  check(bottom <= low && top >= high && step < .03f && error < .061f,"drive missed grade or jumped",w.id);
}
} // namespace

int main() {
  auto map = loadMap("assets/pearl.map");
  Scene scene;
  auto stats = buildRoadsStats(scene,map);
  std::printf("Roads %zu bytes\n",stats.bytes);
  check(stats.bytes < 98u*1048576u,"road budget",0);
  Geometry mesh(scene);
  Motion motion;
  motion.init(map);
  joins(map);
  RoadFootprint footprint(map);
  for (Vec3 p : {Vec3{-2772,0,-812}, {-2734,0,-863}}) {
    auto section = mesh.sample(p);
    check(std::abs(section.asphalt-2.1f) < .01f && section.overhead == Concrete &&
          std::abs(section.clearance-1.15f) < .01f &&
          footprint.onPaved(p.x,p.z) && footprint.onCarriageway(p.x,p.z,2.1f),"canal fork slab",26137569);
  }
  for (Vec3 p : {Vec3{-2948,9.5f,-1366}, {-2944.95f,9.5f,-1381.81f}})
    check(footprint.onPaved(p.x,p.z) && footprint.onCarriageway(p.x,p.z,p.y),"flyover footprint",321101060);
  for (int64_t id : {321137033,479805773,321101060,1029847476,321137034,321115333,321130354,
                     321115330,859080704,26137569,26137567,618291785,26137568,
                     618291775,944199539,618291772,1305713648,1033926120,1030203800,563391869,563391868,
                     563391872,563391884,563391883,547965034,563391882,1275703896,521236368,563391881,
                     563391880,563391879,615999330,615999331,615999332,521236370,1296558108,1296558109})
    survey(mesh,motion,road(map,id));
  // Stop on level pavement before the next independent lane merge.
  survey(mesh,motion,road(map,321137032),0,150);
  survey(mesh,motion,road(map,547965032),140);
  survey(mesh,motion,road(map,321115331),0,240);
  survey(mesh,motion,road(map,321108240),480);
  survey(mesh,motion,road(map,321115328));
  survey(mesh,motion,road(map,321115329));
  survey(mesh,motion,road(map,1067999026),0,130);
  survey(mesh,motion,road(map,321130348),0,180);
  survey(mesh,motion,road(map,489406607),145,210);
  survey(mesh,motion,road(map,228146431),100,205);
  survey(mesh,motion,road(map,618291767),0,110);
  crossing(mesh,motion,{-2944.95f,0,-1381.81f},5.5f,1029847476);
  crossing(mesh,motion,{-2950,0,-1361.33f},5.5f,321137034);
  crossing(mesh,motion,{-3039.34f,0,-1243.72f},5.5f,321108240);
  crossing(mesh,motion,{-2923.67f,0,-1310.12f},5.f,321115330);
  crossing(mesh,motion,{-2917.10f,0,-1290.f},4.4f,321115328);
  crossing(mesh,motion,{-2872.83f,0,-1306.35f},4.2f,489406607);
  crossing(mesh,motion,{-2382.68f,0,-378.01f},4.f,563391869);
  crossing(mesh,motion,{-2588.28f,0,-188.92f},5.f,563391869);
  // The deep through lanes pass below the Pearl exit tunnel, which in
  // turn passes below the surface link and the two halves of Lusail Street.
  crossing(mesh,motion,{-2630.42f,0,-304.24f},4.f,563391882,-12,-5.5f);
  crossing(mesh,motion,{-2647.96f,0,-266.91f},4.f,563391884,-12,-5.5f);
  crossing(mesh,motion,{-2651.56f,0,-425.80f},4.f,563391882,-10,0);
  crossing(mesh,motion,{-2675.91f,0,-442.44f},4.f,563391884);
  crossing(mesh,motion,{-2363.93f,0,-414.97f},4.f,563391881);
  crossing(mesh,motion,{-2613.11f,0,-334.25f},4.f,563391881);
  motion.setTrafficDensity(0);
  check(!scene.barriers.empty() && motion.setRoadBarriers(scene.barriers) == scene.barriers.size(),"wall export",0);
  drive(motion,mesh,road(map,321137033),0,road(map,321101060).pts.back(),.01f,9.4f);
  // Enter at speed from all four lanes. Starting in the loop misses a
  // front-corner strike just past the end of the divider.
  for (int i=0; i<4; ++i) drive(motion,mesh,road(map,859080704),i,{-2910,0,-1260},-5.9f,2.8f);
  drive(motion,mesh,road(map,321130354),0,{-3170,0,-1210},-5.9f,-.01f);
  drive(motion,mesh,road(map,321115328),1,road(map,321115329).pts.back(),-4.8f,-.1f);
  drive(motion,mesh,road(map,1029847476),1,{-2873,0,-1153},.01f,2.8f);
  drive(motion,mesh,road(map,321115333),1,{-2873,0,-1153},-5.9f,2.8f);
  for (int i=0; i<5; ++i) drive(motion,mesh,road(map,26137569),i,{-2742,0,-705},.05f,2.f);
  drive(motion,mesh,road(map,618291785),3,road(map,1305713648).pts.back(),.01f,2.f);
  drive(motion,mesh,road(map,26137567),0,road(map,1033926120).pts.back(),.01f,2.f);
  drive(motion,mesh,road(map,26137568),2,road(map,26137568).pts.back(),.05f,2.f);
  drive(motion,mesh,road(map,944199539),0,road(map,618291772).pts.back(),.1f,2.f);
  drive(motion,mesh,road(map,618291775),1,road(map,618291772).pts.back(),.1f,2.f);
  drive(motion,mesh,road(map,1030203800),1,{-2218,0,-359},-5.9f,-.01f);
  drive(motion,mesh,road(map,547965032),1,{-2218,0,-359},-5.9f,-.01f);
  for(int lane=0;lane<4;++lane) {
    drive(motion,mesh,road(map,547965034),lane,{-2696,0,-629},-11.9f,-.01f);
    drive(motion,mesh,road(map,563391872),lane,{-2676,0,99},-11.9f,-.01f);
    if(lane<3) drive(motion,mesh,road(map,521236368),lane,{-2670,0,-142},-5.5f,-.01f);
  }
  std::printf("Lusail grade: %d failures\n",failures);
  return failures != 0;
}
