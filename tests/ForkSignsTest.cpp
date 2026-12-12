// The five fittings, their actual road seats and the unobstructed driver sight lines.
#include "Geo.hpp"
#include "GewanSplitter.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "Roads.hpp"
#include "Signs.hpp"
#include <cstdio>
#include <cstdlib>

using namespace pearl;
using namespace pearl::signs;
namespace {
void require(bool ok, const char* message) {
  if (!ok) { std::fprintf(stderr,"FAIL Gewan signs: %s\n",message); std::exit(1); }
}
constexpr Vec3 up{0,1,0}, front{0,0,1};
struct Hit {
  float distance = 1e6f;
  uint32_t mat = Count;
  Color colour{};
  float u = 0;
};
// First visible triangle, including backs. Use the real solids as occluders.
Hit ray(const Mesh& m, Vec3 eye, Vec3 direction) {
  Hit hit;
  for (size_t i = 0; i < m.i.size(); i += 3) {
    const Vertex& a = m.v[m.i[i]];
    Vec3 u = m.v[m.i[i+1]].p-a.p, v = m.v[m.i[i+2]].p-a.p;
    Vec3 h = cross(direction,v), d = eye-a.p, q = cross(d,u);
    float det = dot(u,h);
    if (std::abs(det) < 1e-9f) continue;
    float b = dot(d,h)/det, c = dot(direction,q)/det, t = dot(v,q)/det;
    if (b >= 0 && c >= 0 && b+c <= 1 && t > 0 && t < hit.distance)
      hit = {t,a.mat,a.c,a.u};
  }
  return hit;
}
void faces() {
  Mesh island = makeTemplate("gewan_fork"), limit = makeTemplate("gewan_30");
  auto read = [](const Mesh& m, float x, float y) {
    Hit h = ray(m,{x,y,1},-front);
    require(h.mat == Sign,"opaque post, clamp or backing in front of artwork");
    return h.colour;
  };
  for (auto [mesh,y] : {std::pair{&island,2.38f}, {&limit,2.32f}}) {
    require(read(*mesh,0,y).x > .7f && read(*mesh,0,y).y < .12f,"red prohibition slash");
    require(read(*mesh,.12f,y+.04f).x < .1f && read(*mesh,-.13f,y-.014f).x < .1f,"truck box and cab");
    require(read(*mesh,.05f,y+.18f).y > .9f,"white roundel");
    require(ray(*mesh,{.14f,y,-1},front).mat == Metal,"blank metal reverse");
    require(ray(*mesh,{.12f,.022f,1},-front).mat == Paint,"flared iron foot");
  }
  for (float x : {-.29f,-.21f,-.07f,-.01f,.07f,.155f,.24f})
    require(read(island,x,1.643f).x < .1f,"missing NO TRUCK stroke");
  require(read(island,-.134f,1.643f).x > .9f,"space between words");
  require(read(island,-.235f,1.01f).z > .6f && read(island,-.235f,1.01f).x < .1f,"blue ground");
  for (Vec3 p : {Vec3{-.08f,1.21f,0},{.166f,1.115f,0},{-.081f,.815f,0}})
    require(read(island,p.x,p.y).x > .9f,"straight/right fork arrows");
  float u0,v0,u1,v1;
  require(panelUV("speed_30",u0,v0,u1,v1,0),"missing speed 30 tile");
  require(ray(limit,{.02f,1.53f,1},-front).u >= 2,"speed face missing or occluded");
  for (const auto& v : limit.v) if (v.mat == Sign && v.u >= 2) {
    require(v.u >= u0 && v.u <= u1 && v.v >= v0 && v.v <= v1,"wrong speed tile");
    require(v.p.x*(v.u-(u0+u1)*.5f) >= -1e-6f &&
            (v.p.y-1.53f)*(v.v-(v0+v1)*.5f) <= 1e-6f,"mirrored or inverted speed tile");
  }
  Mesh end = makeTemplate("gewan_end");
  for (float side : {-1.f,1.f}) {
    require(read(end,.25f*side,.545f).z > .9f && read(end,.25f*side,.675f).z < .1f,"white triangles on yellow");
    auto depth = [&](float y) { return ray(end,{side,y,-.8f},{-side,0,0}).distance; };
    // At mid-return the backing is 227 mm off axis. The pressed peaks
    // and valleys project a further 113 mm and 32 mm respectively.
    for (float y : {.415f,.591f,.767f}) require(std::abs(depth(y)-.660f) < .006f,"missing silver rib");
    for (float y : {.503f,.679f}) require(std::abs(depth(y)-.741f) < .006f,"missing pressed valley");
  }
  Mesh unit = makeTemplate("gewan_unit");
  auto pole = ray(unit,{.01f,1,1},-front), back = ray(unit,{.18f,2.4f,1},-front);
  require(pole.colour.x > .8f && pole.colour.z < .15f && ray(unit,{.05f,1,1},-front).mat == Count,
          "thin yellow stand");
  require(back.mat == Paint && std::abs(back.colour.x-back.colour.z) < .05f,"grey back");
}
float clearance(const Way& w, Vec3 p) {
  p.y = 0;
  float best = 1e6f;
  for (size_t i = 1; i < w.pts.size(); ++i) {
    Vec3 a = w.pts[i-1], d = w.pts[i]-a;
    best = std::min(best,length(p-a-d*std::clamp(dot(p-a,d)/dot(d,d),0.f,1.f)));
  }
  return best-roadHalfWidth(w);
}
bool forkFitting(const Placement& p) { return p.key.starts_with("gewan_"); }
void absent(const MapData& map) {
  auto plan = planSigns(map);
  require(std::none_of(plan.begin(),plan.end(),forkFitting),"survey fittings leaked onto a synthetic road");
}
} // namespace

int main() {
  faces();
  MapData map = loadMap("assets/pearl.map");
  auto way = [&](int64_t id) -> const Way& {
    for (const auto& w : map.ways) if (w.id == id) return w;
    std::exit(2);
  };
  const Way& street = way(abraj::safliya);
  const Way& ramp = way(kGewanEntry);
  absent({});
  absent({{ramp}});
  Way synthetic = ramp;
  synthetic.pts = {splitter::junction,splitter::at(30,12)};
  absent({{street,synthetic}});
  RoadFootprint footprint(map);
  Scene scene;
  auto plan = planSigns(map);
  buildSignsStats(scene,map);
  require(scene.objects.size() == plan.size(),"missing scene object");
  Geo world;
  {
    Scene roads;
    buildRoads(roads,map);
    for (const auto& o : roads.objects) if (o.nearD == 0 && length(o.p-splitter::origin) < 250)
      world.append(roads.meshes[o.mesh],o.p,o.yaw);
  }
  struct Seat { const char* key; Vec3 p; float y, width, height, radius; };
  Seat seats[] = {{"gewan_fork",splitter::blue,.454f,.75f,3.07f,.15f},
                  {"gewan_30",splitter::speed,.547f,.736f,3.07f,.15f},
                  {"gewan_unit",splitter::at(-6.5f,3.69f),.737f,.546f,2.78f,.14f},
                  {"gewan_end",splitter::land,1.072f,.76f,.906f,.36f},
                  {"gewan_end",splitter::sea,1.072f,.76f,.906f,.36f}};
  require(std::count_if(plan.begin(),plan.end(),forkFitting) == 5,"fork count");
  require(std::count_if(plan.begin(),plan.end(),[](const Placement& p){
    return length(p.p-splitter::blue) < 20;
  }) == 5,"duplicate furniture at the fork");
  uint32_t endMesh = UINT32_MAX;
  for (auto seat : seats) {
    seat.p.y = seat.y;
    auto it = std::find_if(plan.begin(),plan.end(),[&](const Placement& p){
      return p.key == seat.key && length(p.p-seat.p) < .002f;
    });
    require(it != plan.end() && it->way == kGewanEntry,"incorrect surveyed seat");
    const Instance& o = scene.objects[it-plan.begin()];
    require(length(o.p-seat.p) < .002f && dot(forward(o.yaw),splitter::tangent) > .99999f &&
            o.nearD == 0 && o.farD > 165,"approach facing or visibility band");
    const Mesh& m = scene.meshes.at(o.mesh);
    require(!m.i.empty() && Geo::validate(m).empty() && m.i.size()/3 < 1400,"invalid or oversized template");
    Vec3 lo,hi;
    Geo::bounds(m,lo,hi);
    require(lo.y <= 0 && lo.y > -.04f && std::abs(hi.y-seat.height) < .005f &&
            std::abs(hi.x-lo.x-seat.width) < .005f && hi.z-lo.z > .2f,"3D bounds");
    bool end = it->key == "gewan_end";
    if (end) {
      if (endMesh == UINT32_MAX) endMesh = o.mesh;
      require(o.mesh == endMesh && lo.z < -1.59f && hi.z < .08f,"wall returns or last fence upright");
      Hit cap = ray(world.m,o.p+splitter::tangent*.2f+up*1.5f,-up);
      require(cap.mat == Stucco && std::abs(1.5f-cap.distance-.932f) < .01f,"cream coping height");
    } else {
      Hit paving = ray(world.m,o.p+up*.1f,-up);
      require(paving.mat == Pavers && std::abs(.1f-paving.distance) < .012f,"floating foot");
    }
    auto obs = obstacles({*it});
    require(obs.size() == 1 && length(obs[0].p-o.p) < .001f && std::abs(obs[0].radius-seat.radius) < .001f &&
            std::abs(obs[0].height-seat.height) < .08f,"wrong collision footprint");
    float through = 100, branch = 100;
    for (const Vertex& v : m.v) {
      if (v.mat == Sign) require(v.n.z > .999f && ((v.u == .5f && v.v == .5f) ||
          (it->key == "gewan_30" && v.u >= 2)),"sign normal or UV");
      if (end) require(v.p.y < .83f-v.p.z*splitter::railGrade &&
                      (v.p.z > -.003f || std::abs(v.p.x) >= .153f),"terminal cuts through wall");
      Vec3 p = o.p+right(o.yaw)*v.p.x+up*v.p.y-forward(o.yaw)*v.p.z;
      through = std::min(through,clearance(street,p));
      branch = std::min(branch,clearance(ramp,p));
    }
    std::printf("%s %.2f %.2f base %.3f, %zu tris, through/ramp clearance %.3f/%.3f m\n",
                seat.key,o.p.x,o.p.z,o.p.y,m.i.size()/3,through,branch);
    require(through > .30f && branch > 1.0f && !footprint.onCarriageway(o.p.x,o.p.z,o.p.y),"lane intrusion");
    world.append(m,o.p,o.yaw);
  }
  // Fixed e3188, close approach near Q_12780 and fixed e3196 after the post.
  auto visible = [&](Vec3 eye, Vec3 target) {
    Hit h = ray(world.m,eye,unit(target-eye));
    require(h.mat == Sign && std::abs(h.distance-length(target-eye)) < .035f,"obscured approach face");
  };
  for (Vec3 eye : {Vec3{-2124.87f,1.10f,-314.63f},{-2009.77f,1.35f,-280.25f}}) {
    visible(eye,splitter::blue+up*1.464f-splitter::tangent*.097f);
    visible(eye,splitter::blue+up*2.834f-splitter::tangent*.115f);
    visible(eye,splitter::speed+up*2.077f-splitter::tangent*.097f);
    visible(eye,splitter::speed+up*2.867f-splitter::tangent*.111f);
  }
  // Part of the seaward plate is behind the promenade balusters. Test
  // visibility through the actual gaps, from the centre of the exit.
  Vec3 driver = splitter::at(-15,0)+up*1.98f;
  for (Vec3 p : {splitter::land,splitter::sea}) {
    int seen = 0;
    for (int i = -8; i <= 8; ++i) {
      Vec3 target = p+splitter::normal*(.04f*i)+up*1.617f-splitter::tangent*.055f;
      Hit h = ray(world.m,driver,unit(target-driver));
      if (h.mat == Sign && std::abs(h.distance-length(target-driver)) < .035f) ++seen;
    }
    std::printf("exit plate %.2f: %d/17 visible rays\n",p.x,seen);
    require(seen >= 6,"hidden exit plate");
  }
  Vec3 eye{-1991.9f,1.47f,-275.50f};
  require(dot(splitter::blue-eye,forward(103.36f*.017453293f)) < 0,"post still ahead at e3196");
  visible(eye,splitter::land+up*1.617f-splitter::tangent*.055f);
  std::puts("Gewan signs: ok");
}
