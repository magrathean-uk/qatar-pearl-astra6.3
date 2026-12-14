// Compare the emitted, packed Landscape to the same island with a renamed
// pond. Keep the control independent of the private placement implementation.
#include "Landscape.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "NightLights.hpp"
#include "Terrain.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
using namespace pearl;
constexpr Vec3 centre{-1243.70f,0,-157.20f}, axis{.403f,0,.915f}, front{-.915f,0,.403f};
constexpr Vec3 tower{-1242.55f,0,-143.60f};
void check(bool ok, const char* why, Vec3 p = {}, float value = 0) {
  if (ok) return;
  std::fprintf(stderr,"FAIL %s at (%.3f, %.3f, %.3f) value %.4f\n",why,p.x,p.y,p.z,value);
  std::exit(1);
}
float gap(Vec3 a, Vec3 b) { return std::hypot(a.x-b.x,a.z-b.z); }
Vec3 local(Vec3 p) { return {dot(p-centre,axis),p.y,dot(p-centre,front)}; }
Vec3 world(const Instance& i, Vec3 p) {
  return i.p + render::rotation(i.yaw,i.pitch,i.roll)*Vec3{p.x*i.scale.x,p.y*i.scale.y,p.z*i.scale.z};
}
Way& way(MapData& map, int64_t id) {
  for (Way& w : map.ways) if (w.id == id) return w;
  std::abort();
}
float distance(Vec3 p, const Way& w) {
  float d = 1e8f;
  p.y = 0;
  for (size_t j = 1; j < w.pts.size()+w.closed; ++j) {
    Vec3 a = w.pts[j-1], b = w.pts[j%w.pts.size()]-a;
    d = std::min(d,gap(p,a+b*std::clamp(dot(p-a,b)/dot(b,b),0.f,1.f)));
  }
  return d;
}
struct Build {
  Scene scene;
  LandscapeStats st;
  std::vector<LandscapeSolid> solids;
  explicit Build(const MapData& m) {
    buildLandscape(scene,m);
    st = landscapeStats();
    solids = landscapeSolids();
  }
};

// Seven trees, one date, one post and one tuft in the unmodified scene.
// This list also protects the lamp farther along Hayr and the median.
constexpr Vec3 old[] = {
  {-1242.219f,.1f,-142.629f}, {-1251.539f,.1f,-147.701f}, {-1258.760f,.1f,-157.173f},
  {-1255.549f,-.04f,-165.833f}, {-1239.203f,-.04f,-165.718f}, {-1241.236f,-.04f,-149.577f},
  {-1232.176f,-.04f,-143.896f}, {-1250.756f,-.04f,-166.634f}, {-1256.382f,.1f,-149.479f},
  {-1251.002f,-.04f,-150.447f}
};
int original(Vec3 p) {
  for (int j = 0; j < int(std::size(old)); ++j) if (length(p-old[j]) < .01f) return j;
  return -1;
}
void meshes(const Scene& before, const Scene& after) {
  check(before.meshes.size() == after.meshes.size(),"mesh count");
  size_t changed = 0;
  for (size_t j = 0; j < before.meshes.size(); ++j) {
    const Mesh& a = before.meshes[j];
    const Mesh& b = after.meshes[j];
    if (a.v.size() == b.v.size()) {
      check(a.i == b.i && (a.v.empty() || !std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex))),
            "changed shared mesh");
      continue;
    }
    // Far crowns are merged into spatial meshes. Walk the indexed triangles
    // in sequence. Only triangles around one of the eight old trees may go.
    auto it = std::find_if(before.objects.begin(),before.objects.end(),[j](const Instance& i){return i.mesh == j;});
    auto now = std::find_if(after.objects.begin(),after.objects.end(),[j](const Instance& i){return i.mesh == j;});
    check(it != before.objects.end() && now != after.objects.end() && !length(it->p-now->p) &&
          it->nearD == 640 && b.v.size() < a.v.size(),"unexpected mesh change");
    ++changed;
    size_t k = 0;
    for (size_t n = 0; n < a.i.size(); n += 3) {
      bool same = k < b.i.size();
      for (int t = 0; same && t < 3; ++t)
        same = !std::memcmp(&a.v.at(a.i[n+t]),&b.v.at(b.i[k+t]),sizeof(Vertex));
      if (same) { k += 3; continue; }
      for (int t = 0; t < 3; ++t) {
        Vec3 p = world(*it,a.v.at(a.i[n+t]).p);
        check(std::any_of(old,old+8,[&](Vec3 o){return gap(o,p)<7.f;}),"unrelated far crown",p);
      }
    }
    check(k == b.i.size(),"added or changed far geometry");
  }
  check(changed == 2,"expected changes in two skyline cells",{},float(changed));
}
struct Delta {
  std::vector<Instance> plants;
  std::vector<LandscapeSolid> stems;
};
Delta compare(const Build& before, const Build& after) {
  const auto& a = before.st;
  const auto& b = after.st;
  check(b.instances == after.scene.objects.size() && b.instances <= 65000 && b.instances == a.instances+33 &&
        b.meshBytes < 35u*1048576 && b.meshBytes < a.meshBytes && b.chunkMeshes == a.chunkMeshes,"budget");
  check(b.trees+7 == a.trees && b.palms == a.palms+5 && b.shrubs == a.shrubs+21 && b.tufts+1 == a.tufts &&
        b.lamps+1 == a.lamps && b.hedgeRuns == a.hedgeRuns && b.benches == a.benches && b.beds == a.beds &&
        b.key1Items == a.key1Items && b.rejected == a.rejected,"placement counts");
  meshes(before.scene,after.scene);
  Delta delta;
  std::array<int,10> removed{};
  std::vector<Instance> kept;
  for (const Instance& i : before.scene.objects) {
    int n = original(i.p);
    if (n >= 0) ++removed[n];
    else kept.push_back(i);
  }
  check(removed == std::array<int,10>{3,3,3,3,3,3,3,3,2,1},"control lacks expected conflicts");
  size_t k = 0;
  for (const Instance& i : after.scene.objects) {
    check(original(i.p)<0,"old placement left behind",i.p);
    if (k < kept.size() && !std::memcmp(&i,&kept[k],sizeof i)) ++k;
    else delta.plants.push_back(i);
  }
  check(k == kept.size() && delta.plants.size() == 60,"lost or reordered unrelated instances");
  auto solids = before.solids;
  check(std::erase_if(solids,[](const LandscapeSolid& s){return original(s.p)>=0;}) == 9,"control solids");
  k = 0;
  for (const auto& s : after.solids) {
    check(original(s.p)<0,"stale collision",s.p);
    if (k < solids.size() && !length(s.p-solids[k].p) && s.kind == solids[k].kind && s.radius == solids[k].radius) ++k;
    else delta.stems.push_back(s);
  }
  check(k == solids.size() && delta.stems.size() == 6,"unrelated or missing fixture");
  auto lights = render::collectNightLights(before.scene).emitters;
  auto now = render::collectNightLights(after.scene).emitters;
  check(std::erase_if(lights,[](const auto& e){return gap(render::xyz(e.centre),old[8]) < .4f;}) == 1 &&
        lights.size() == now.size() && !std::memcmp(lights.data(),now.data(),now.size()*sizeof(now[0])),
        "night emitters must lose only the approach lamp");
  std::printf("Landscape %zu -> %zu instances, %zu -> %zu bytes, %zu -> %zu solids, %zu -> %zu lights.\n",
              a.instances,b.instances,a.meshBytes,b.meshBytes,before.solids.size(),after.solids.size(),now.size()+1,now.size());
  return delta;
}

// Check the highest rendered surface underneath each root, including paving
// built by Roads that is absent from the terrain field.
struct Surface {
  struct Face { Vec3 a,b,c; uint32_t mat; };
  std::vector<Face> faces;
  explicit Surface(const MapData& map) {
    Scene ground;
    buildTerrain(ground,map);
    buildRoads(ground,map);
    for (const Instance& i : ground.objects) if (!i.nearD) {
      const Mesh& m = ground.meshes.at(i.mesh);
      for (size_t j = 0; j < m.i.size(); j += 3) {
        auto pt = [&](size_t k){ return world(i,m.v.at(m.i[j+k]).p); };
        Vec3 a = pt(0), b = pt(1), c = pt(2);
        if (std::max({a.x,b.x,c.x}) < -1246 || std::min({a.x,b.x,c.x}) > -1205 ||
            std::max({a.z,b.z,c.z}) < -172 || std::min({a.z,b.z,c.z}) > -137) continue;
        if (std::abs(cross(b-a,c-a).y) > 1e-7f) faces.push_back({a,b,c,m.v[m.i[j]].mat});
      }
    }
  }
  void checkSeat(Vec3 p) const {
    float top = -1e9f;
    uint32_t material = Count;
    for (auto& [a,b,c,mat] : faces) {
      float area = cross(b-a,c-a).y;
      float s = cross(p-a,c-a).y/area, t = cross(b-a,p-a).y/area;
      if (s < -.0001f || t < -.0001f || s+t > 1.0001f) continue;
      float h = a.y+(b.y-a.y)*s+(c.y-a.y)*t;
      if (h > top) { top = h; material = mat; }
    }
    check(material == Grass && std::abs(top+.055f) < .001f,"missing grass or overlaid pavement",p,top);
  }
};

void planting(MapData& map, const Scene& sc, const Delta& delta) {
  Surface surface(map);
  TerrainField field(map);
  const Way& pond = way(map,151543355);
  const Way& road = way(map,120453640);
  float margin = 1e9f, street = 1e9f, low = 1e9f, high = 0;
  std::vector<Vec3> balls;
  int palms = 0;
  for (const auto& s : delta.stems) {
    Fixture contact = fixtureOf(s);
    check(contact.kind == FixtureKind::Palm && !length(s.p-contact.p) && s.radius == contact.radius,
          "palm fixture",s.p);
    check(s.kind == LandscapeSolidKind::PalmTrunk && s.radius > .20f && s.radius < .25f &&
          s.p.y == field.height(s.p.x,s.p.z) && local(s.p).z < -5.8f,"bad palm contact",s.p,s.radius);
    for (const auto& t : delta.stems) if (&s != &t) check(gap(s.p,t.p) > 2.9f,"crowded stems",s.p);
    for (int n = 0; n < 8; ++n) surface.checkSeat(s.p+right(.785398f*n)*s.radius);
  }
  for (const Instance& i : delta.plants) {
    const auto& m = sc.meshes.at(i.mesh);
    auto stem = std::find_if(delta.stems.begin(),delta.stems.end(),[&](const auto& s){return !length(i.p-s.p);});
    bool palm = stem != delta.stems.end();
    float top = -100.f, bottom = 100.f, leaf = 100.f, bark = 0;
    bool clipped = false;
    for (const auto& v : m.v) {
      Vec3 p = world(i,v.p);
      check(v.mat == Leaves || v.mat == Bark,"non-plant geometry",p);
      if (v.mat == Leaves) {
        leaf = std::min(leaf,p.y);
        if (palm) check(v.u <= 1.f,"feather palm instead of fan",p);
        else if (v.v == -65536.f) clipped = true;
      } else if (std::abs(p.y+.055f) < .1f) bark = std::max(bark,gap(i.p,p));
      top = std::max(top,p.y);
      bottom = std::min(bottom,p.y);
      if (p.y < 3.2f && p.y >= -.055f) {
        margin = std::min(margin,distance(p,pond));
        street = std::min(street,distance(p,road)-roadHalfWidth(road));
        check(field.kind(p.x,p.z) == Ground::Grass,"low foliage off grass",p);
      }
    }
    check(bottom < -.15f && top > 0,"floating or buried",i.p,bottom);
    if (palm) {
      check(leaf > 4.7f && top > 9.4f && top < 11.6f && i.tint.y > i.tint.x,"fan profile",i.p,leaf);
      if (!i.nearD) {
        check(std::abs(stem->radius-bark) < .045f,"trunk width differs from fixture",i.p,bark);
        ++palms;
        low = std::min(low,top);
        high = std::max(high,top);
      }
    } else {
      check(clipped && leaf < -.055f && top > .75f && top < 1.36f && i.tint.y > i.tint.x &&
            local(i.p).x > 12 && i.p.x < -1209 && i.p.z < -140,"clipped bank profile",i.p,top);
      if (!i.nearD) {
        if (!balls.empty()) check(gap(balls.back(),i.p) < 1.76f,"gap in bank",i.p);
        balls.push_back(i.p);
      }
    }
    if (i.nearD) continue;
    surface.checkSeat(i.p);
    int bands = 0;
    float end = 0;
    for (const Instance& b : delta.plants) if (!length(b.p-i.p)) {
      check(b.nearD <= end && b.farD > end && b.yaw == i.yaw && !length(i.scale-b.scale),"LOD handover",i.p);
      end = b.farD;
      ++bands;
    }
    check(bands == (palm?3:2) && end >= (palm?680:280),"missing LOD",i.p);
  }
  check(palms == 6 && balls.size() == 21 && high-low > 1.5f,"plant inventory");
  check(margin > 2.5f && street > 3.f,"blocked path or road",{},std::min(margin,street));
  std::printf("Six fans %.2f..%.2f m, %zu clipped balls. Low geometry to lagoon %.3f m, to road %.3f m.\n",
              low,high,balls.size(),margin,street);
}

// A two-sided, finite segment test against actual triangles. Treat alpha
// cards as opaque for this conservative driver's-eye check.
bool hit(Vec3 eye, Vec3 end, Vec3 a, Vec3 b, Vec3 c) {
  Vec3 d = end-eye, e = b-a, f = c-a, h = cross(d,f), s = eye-a;
  float det = dot(e,h);
  if (std::abs(det) < 1e-7f) return false;
  float u = dot(s,h)/det;
  if (u < 0 || u > 1) return false;
  Vec3 q = cross(s,e);
  float v = dot(d,q)/det, t = dot(f,q)/det;
  return v >= 0 && u+v <= 1 && t > 0 && t < 1;
}
int blocked(const Scene& sc, const Way& lawn, bool reserve) {
  // f1, f2, f3, f4, f6 and the two Film 21 camera registrations.
  constexpr Vec3 eyes[] = {
    {-1264,1.70f,-149}, {-1253,1.72f,-141}, {-1246,1.70f,-137}, {-1268.6f,1.78f,-158},
    {-1273,1.85f,-139}, {-1257.6727f,2.9974f,-126.3892f}, {-1254.5046f,2.9723f,-125.1029f}
  };
  struct Ray { Vec3 eye, end; bool occluded = false; };
  std::vector<Ray> rays;
  for (Vec3 eye : eyes) for (int x = -6; x <= 6; ++x) for (float y : {1.f,3.6f,4.4f})
    rays.push_back({eye,centre+axis*float(x)+front*(y==1.f?2.f:-3.5f)+Vec3{0,y,0}});
  for (const auto& i : sc.objects) {
    if (gap(i.p,centre)>28) continue;
    const auto& m = sc.meshes.at(i.mesh);
    std::vector<Vec3> points;
    for (const auto& v : m.v) {
      Vec3 p = world(i,v.p), q = local(p);
      if (reserve) {
        check(std::abs(q.x)>10.1f || q.z < -5 || q.z > 17,"pavilion or front lawn intrusion",p);
        check(gap(p,tower)>2.55f,"tower intrusion",p);
      }
      points.push_back(p);
    }
    if (i.nearD || !pointInRing(lawn.pts,i.p.x,i.p.z)) continue;
    for (size_t j = 0; j < m.i.size(); j += 3) {
      Vec3 a = points[m.i[j]], b = points[m.i[j+1]], c = points[m.i[j+2]];
      if (std::min({a.y,b.y,c.y}) > 4.4f || std::max({a.y,b.y,c.y}) < 1.f) continue;
      for (Ray& r : rays) if (!r.occluded && hit(r.eye,r.end,a,b,c)) r.occluded = true;
    }
  }
  return int(std::count_if(rays.begin(),rays.end(),[](const Ray& r){return r.occluded;}));
}

void negatives(const MapData& source, const Delta& delta) {
  Vec3 root = delta.stems.front().p;
  root.y = 0;
  auto reject = [&](const char* name, auto damage) {
    MapData map = source;
    damage(map);
    // Clipping the lawn or moving the road also changes generic planting.
    // Compare with generic placement on the same damaged map.
    Build actual(map);
    for (Way& w : map.ways) if (w.id == 151543355) w.id = -151543355;
    Build control(map);
    const auto& a = actual.scene.objects;
    const auto& b = control.scene.objects;
    check(a.size() == b.size() && !std::memcmp(a.data(),b.data(),a.size()*sizeof(Instance)) &&
          actual.st.meshBytes == control.st.meshBytes,name);
    check(std::equal(actual.solids.begin(),actual.solids.end(),control.solids.begin(),control.solids.end(),
                     [](const auto& x,const auto& y){
                       return x.kind == y.kind && !length(x.p-y.p) && x.radius == y.radius;
                     }),name);
  };
  reject("wrong water type",[](MapData& m){way(m,151543355).tags["water"]="lake";});
  reject("moved lagoon",[](MapData& m){way(m,151543355).pts[2].x+=.05f;});
  reject("short garden",[](MapData& m){way(m,1036003536).pts.pop_back();});
  reject("duplicate pond",[](MapData& m){m.ways.push_back(way(m,151543355));});
  reject("moved street",[](MapData& m){way(m,120453640).pts[3].z+=.15f;});
  reject("missing opposite lane",[](MapData& m){way(m,120453641).id=-120453641;});
  reject("wider approach",[](MapData& m){way(m,1028125465).tags["pearl:width"]="11";});
  reject("reclassified arc",[](MapData& m){way(m,1028125465).tags.erase("junction");});
  reject("new path",[&](MapData& m){
    m.ways.push_back({-1,false,{root,root+axis},{{"pearl","path"},{"highway","footway"}}});
  });
  reject("wet root",[&](MapData& m){
    m.ways.push_back({-1,true,{root,root+axis,root+front},{{"pearl","water"}}});
  });
  landscapeAvoid({root});
  Build parked(source);
  for (const auto& i : parked.scene.objects) check(gap(root,i.p) > 2.f,"parked car placement",i.p);
  for (const auto& s : parked.solids) check(gap(root,s.p)>2.f,"parked car contact",s.p);
  std::puts("Survey, obstruction and parked-car controls passed.");
}
}  // namespace

int main() {
  MapData map = loadMap("assets/pearl.map");
  Build current(map);
  way(map,151543355).id = -151543355;
  Build before(map);
  way(map,-151543355).id = 151543355;
  Delta delta = compare(before,current);
  planting(map,current.scene,delta);
  const Way& lawn = way(map,1036003536);
  int a = blocked(before.scene,lawn,false), b = blocked(current.scene,lawn,true);
  std::printf("Obstructed sight lines through the verge %d -> %d of 273.\n",a,b);
  check(a > 0 && !b,"driver sight lines");
  negatives(map,delta);
}
