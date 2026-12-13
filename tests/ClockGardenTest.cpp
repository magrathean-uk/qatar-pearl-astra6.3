// The real island, the same map without the pond identity, and damaged surveys.
// Check the placed scene independently of the private tables in Landscape.cpp.
#include "Geo.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "Roads.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <set>

namespace {
using namespace pearl;
constexpr Vec3 clockAxis{-1317.5f, 0, -154.f};

void check(bool ok, const char* why, Vec3 p = {}, float value = 0) {
  if (ok) return;
  std::fprintf(stderr, "FAIL %s at (%.3f %.3f %.3f) value %.4f\n", why, p.x,p.y,p.z,value);
  std::exit(1);
}
Way& way(MapData& map, int64_t id) {
  auto it = std::find_if(map.ways.begin(), map.ways.end(), [=](const Way& w) { return w.id == id; });
  check(it != map.ways.end(), "missing survey feature");
  return *it;
}
Vec3 local(Vec3 p) {
  Vec3 q = p - clockAxis;
  return {dot(q,right(-.192f)), p.y, -dot(q,forward(-.192f))};
}
Vec3 world(const Instance& i, Vec3 v) {
  return i.p + right(i.yaw)*(v.x*i.scale.x) - forward(i.yaw)*(v.z*i.scale.z) + Vec3{0,v.y*i.scale.y,0};
}
float gap(Vec3 p, Vec3 a, Vec3 b) {
  a.y = b.y = p.y = 0;
  Vec3 d = b-a;
  return length(p-a-d*std::clamp(dot(p-a,d)/std::max(dot(d,d),1e-12f),0.f,1.f));
}
bool inside(const Way& w, Vec3 p) { return pointInRing(w.pts,p.x,p.z); }

// Whole-city thinning, skyline chunks, unrelated placements and fixtures
// must survive byte-for-byte and in their original order.
struct Delta {
  std::vector<Instance> items;
  std::vector<LandscapeSolid> stems;
  size_t hedges = 0, shrubs = 0;
};
Delta compare(MapData map, const Scene& scene) {
  auto st = landscapeStats();
  auto current = landscapeSolids();
  const Way& lawn = way(map,1036295233);
  way(map,446414603).id = -446414603;
  Scene plain;
  buildLandscape(plain,map);
  const auto before = landscapeStats();
  check(st.meshBytes == before.meshBytes && st.meshBytes < 35u * 1048576 && st.instances == scene.objects.size() &&
        st.instances < 64700, "landscape budget");
  check(scene.meshes.size() == plain.meshes.size() && st.chunkMeshes == before.chunkMeshes, "mesh count");
  for (size_t n = 0; n < scene.meshes.size(); ++n) {
    const auto& a = scene.meshes[n];
    const auto& b = plain.meshes[n];
    check(a.i == b.i && a.v.size() == b.v.size() &&
          (a.v.empty() || !std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex))),
          "mesh or skyline changed");
  }
  Delta delta;
  std::vector<Instance> kept;
  size_t arc = 0, tufts = 0;
  for (const auto& i : plain.objects) {
    if (inside(lawn,i.p) && local(i.p).z > -2) {
      if (i.p.y == .1f) ++arc;
      else { check(i.p.y < 0 && i.farD == 85, "unexpected foreground removal",i.p); ++tufts; }
    } else kept.push_back(i);
  }
  check(arc == 96 && tufts == 3, "control must contain the curved hedge and foreground tufts");
  size_t n = 0;
  for (const auto& i : scene.objects) {
    if (n < kept.size() && !std::memcmp(&i,&kept[n],sizeof i)) { ++n; continue; }
    check(inside(lawn,i.p), "unrelated placement",i.p);
    delta.items.push_back(i);
  }
  check(n == kept.size(), "lost or reordered placements");
  n = 0;
  const auto& old = landscapeSolids();
  for (const auto& s : current) {
    if (n < old.size() && !length(s.p-old[n].p) && s.radius == old[n].radius && s.kind == old[n].kind) ++n;
    else {
      check(inside(lawn,s.p) && s.kind == LandscapeSolidKind::PalmTrunk, "unrelated solid",s.p);
      delta.stems.push_back(s);
    }
  }
  check(n == old.size() && delta.stems.size() == 16, "fixture inventory");
  check(st.palms == before.palms+16 && st.tufts+tufts == before.tufts && st.trees == before.trees &&
        st.lamps == before.lamps && st.beds == before.beds && st.benches == before.benches &&
        st.rejected == before.rejected && st.key1Items == before.key1Items, "landscape statistics");
  delta.hedges = st.hedgeRuns + arc/2 - before.hedgeRuns;
  delta.shrubs = st.shrubs - before.shrubs;
  std::printf("Landscape %zu -> %zu instances, %zu mesh bytes unchanged. Replaced %zu hedge sections and %zu tufts.\n",
              before.instances, st.instances, st.meshBytes, arc/2, tufts);
  return delta;
}

// Check the actual raised grass triangles under the plants, independently
// of the garden area on the map. The painted kerb and cobble apron lie outside.
struct Lawn {
  struct Face { Vec3 a,b,c; };
  std::vector<Face> faces;
  explicit Lawn(const MapData& map) {
    Scene roads;
    buildRoads(roads,map);
    for (const auto& i : roads.objects) if (!i.nearD) {
      const Mesh& m = roads.meshes.at(i.mesh);
      for (size_t k = 0; k < m.i.size(); k+=3) {
        if (m.v[m.i[k]].mat != Grass) continue;
        auto pt = [&](size_t j) { return world(i,m.v[m.i[k+j]].p); };
        Vec3 a = pt(0), b = pt(1), c = pt(2);
        if (length(a-clockAxis) < 100 && std::abs(a.y-.2f) < .001f && std::abs(b.y-.2f) < .001f &&
            std::abs(c.y-.2f) < .001f && std::abs(cross(b-a,c-a).y) > .00001f) faces.push_back({a,b,c});
      }
    }
  }
  bool covers(Vec3 p) const {
    for (auto& [a,b,c] : faces) {
      float d = cross(b-a,c-a).y, u = cross(p-a,c-a).y/d, v = cross(b-a,p-a).y/d;
      if (u >= -.00001f && v >= -.00001f && u+v <= 1.00001f) return true;
    }
    return false;
  }
};

std::vector<Vec3> targets() {
  std::ifstream file("docs/ref/ClockBasin.csv");
  std::vector<Vec3> pts{clockAxis};
  std::string row;
  while (std::getline(file,row)) {
    Vec3 p;
    if (std::sscanf(row.c_str(),"n,%*f,%*f,%f,%f",&p.x,&p.z) == 2) pts.push_back(p);
  }
  check(pts.size() == 9, "clock and eight near jets");
  return pts;
}

struct Pocket {
  int palms = 0, shrubs = 0, bright = 0;
  std::vector<Instance> border;
  Vec3 centre{};
  void checkBorder() const {
    // Cast through the solid box bodies, excluding the loose leaf tips.
    for (int j = 0; j < 180; ++j) {
      Vec3 ray = right(j*.034906585f);
      bool hit = false;
      for (float t = 2; t < 9 && !hit; t += .08f) for (const auto& i : border) {
        Vec3 p = centre*.25f + ray*t - i.p;
        if (std::abs(dot(p,right(i.yaw))) < 1.05f*i.scale.x &&
            std::abs(dot(p,forward(i.yaw))) < .55f*i.scale.z) { hit = true; break; }
      }
      check(hit, "gap in clipped surround",centre*.25f,float(j));
    }
  }
};

void planting(MapData& map, const Scene& scene, const Delta& delta) {
  const Way& water = way(map,446414603);
  const Lawn grass(map);
  const RoadFootprint roads(map);
  auto aim = targets();
  std::vector<Vec3> eyes;
  for (int n : {3,4,5,6}) eyes.push_back(way(map,120453639).pts[n]);
  for (int n : {1,2}) eyes.push_back(way(map,1028125465).pts[n]);
  Pocket beds[4];
  size_t nearTris = 0, hedges = 0, shrubs = 0;
  float dry = 100, sight = 100, shortest = 100, tallest = 0;
  std::set<float> yaw, peaks;
  for (const auto& i : delta.items) {
    Vec3 p = local(i.p);
    bool north = p.z < -10;
    Pocket& bed = beds[2*north + (p.x > 0)];
    check(north ? std::abs(p.x) > 8 && std::abs(p.x) < 21 && p.z > -26 && p.z < -15 :
                  std::abs(p.x) > 22 && std::abs(p.x) < 35 && p.z > -6 && p.z < 7, "outside notches",p);
    check(grass.covers(i.p) && !inside(water,i.p) && !i.pitch && !i.roll, "dry grass seat",i.p);
    const Mesh& mesh = scene.meshes.at(i.mesh);
    Vec3 lo,hi;
    Geo::bounds(mesh,lo,hi);
    float top = i.p.y + hi.y*i.scale.y;
    bool palm = top > 6;
    check(i.p.y + lo.y*i.scale.y <= .20f && i.farD > i.nearD, "floating or empty band",i.p);
    bool feather = false, clipped = false;
    float leaf = 100;
    for (const auto& v : mesh.v) {
      Vec3 q = world(i,v.p);
      if (v.mat == Leaves) {
        leaf = std::min(leaf,q.y);
        feather |= v.u > 2 && v.u < 2.5f && v.v > 0 && v.v < .5f;
        clipped |= v.v == -65536;
      }
      check(!roads.onPaved(q.x,q.z) && !roads.inTrench(q.x,q.z), "plant above pavement or trench",q);
      if (palm && v.mat == Leaves && q.y > 3.6f) continue;
      check(grass.covers(q), "over the island apron",q);
      float edge = 100;
      Vec3 prev = water.pts.back();
      for (Vec3 next : water.pts) { edge = std::min(edge,gap(q,prev,next)); prev = next; }
      check(edge > .18f && !inside(water,q), "plant touching coping or water",q,edge);
      dry = std::min(dry,edge);
      if (i.nearD == 0) for (auto eye : eyes) for (auto target : aim)
        sight = std::min(sight,gap(q,eye,target));
    }
    // A long box face could span a coping corner even with both ends dry.
    for (size_t j = 0; j < mesh.i.size(); ++j) {
      const Vertex& v = mesh.v[mesh.i[j]];
      if (palm && v.mat == Leaves) continue;
      Vec3 a = world(i,v.p), b = world(i,mesh.v[mesh.i[j%3 == 2 ? j-2 : j+1]].p);
      Vec3 c = water.pts.back();
      for (Vec3 d : water.pts) {
        bool crosses = cross(b-a,c-a).y * cross(b-a,d-a).y < 0 && cross(d-c,a-c).y * cross(d-c,b-c).y < 0;
        check(!crosses, "edge crosses water",a);
        dry = std::min(dry,gap(d,a,b));
        c = d;
      }
    }
    check(dry > .18f, "edge clips a coping corner",i.p,dry);
    if (i.nearD) continue;
    nearTris += mesh.i.size()/3;
    if (palm) {
      check(feather && leaf > 3.65f && leaf < 6.6f && top > 9 && top < 11.25f, "date palm silhouette",i.p,top);
      shortest = std::min(shortest,top);
      tallest = std::max(tallest,top);
      yaw.insert(i.yaw);
      peaks.insert(top);
      bed.centre += i.p;
      ++bed.palms;
    } else if (top < 1.4f) {
      check(top > 1.f && clipped && i.tint.x < 1 && i.tint.y > i.tint.x, "short deep green edge",i.p,top);
      bed.border.push_back(i);
      ++hedges;
    } else {
      check(top > 1.6f && top < 4.3f && i.tint.y > 1 && i.tint.z < 1, "layered shrub",i.p,top);
      if (i.tint.x > 1.9f && i.tint.y > 1.6f && top > 2.9f) ++bed.bright;
      ++bed.shrubs;
      ++shrubs;
    }
  }
  for (const auto& s : delta.stems) {
    check(s.p.y == .20f && s.radius > .20f && s.radius < .33f, "palm contact",s.p,s.radius);
    for (const auto& t : delta.stems) if (&s != &t) check(length(t.p-s.p) > 3.f, "crowded trunks",s.p);
    int bands = 0;
    float end = 0;
    for (const auto& i : delta.items) if (!length(s.p-i.p)) {
      check(i.nearD <= end && i.farD > end && i.p.y == .2f, "palm handover",s.p);
      end = i.farD;
      ++bands;
    }
    check(bands == 3 && end >= 640, "missing palm or distant band",s.p);
  }
  for (const auto& bed : beds) {
    check(bed.palms == 4 && bed.bright >= 2 && bed.shrubs >= 10 && bed.border.size() >= 10, "bed planting");
    bed.checkBorder();
  }
  check(yaw.size() == 16 && peaks.size() == 16, "independent crowns");
  check(hedges == delta.hedges && shrubs == delta.shrubs, "plant counts");
  check(delta.items.size() == 48+2*(hedges+shrubs) && nearTris < 135000, "local detail budget");
  std::printf("Four groups of four dates %.2f..%.2f m, %zu shrubs, %zu borders, %zu near triangles.\n",
              shortest,tallest,shrubs,hedges,nearTris);
  std::printf("Minimum low planting distance to water %.3f m, sight lines %.3f m.\n",dry,sight);
  check(sight > .5f, "blocked clock or near jet",{},sight);
}

// A bad footprint must cancel the entire change, including the deletion.
void negatives(MapData& source, Vec3 foot) {
  const Way& lawn = way(source,1036295233);
  auto reject = [&](const char* name, auto damage, bool expectArc = true) {
    MapData map = source;
    damage(map);
    Scene scene;
    buildLandscape(scene,map);
    int arc = 0;
    for (const auto& i : scene.objects) if (inside(lawn,i.p)) {
      check(i.p.y != .20f, name, i.p);
      if (i.p.y == .10f && !i.nearD && local(i.p).z > 10) ++arc;
    }
    for (const auto& s : landscapeSolids()) check(!inside(lawn,s.p) || s.p.y != .20f, name, s.p);
    if (expectArc) check(arc > 4, name, {}, float(arc));
  };
  reject("missing pond", [](MapData& m) { std::erase_if(m.ways, [](const Way& w){return w.id == 446414603;}); });
  reject("wrong water type", [](MapData& m) { way(m,446414603).tags["water"] = "lake"; });
  reject("displaced notch", [](MapData& m) { way(m,446414603).pts[18].x += .08f; });
  reject("short outline", [](MapData& m) { way(m,446414603).pts.pop_back(); });
  reject("missing lawn", [](MapData& m) { std::erase_if(m.ways, [](const Way& w){return w.id == 1036295233;}); }, false);
  reject("displaced lawn", [](MapData& m) { way(m,1036295233).pts[14].z += .10f; });
  reject("changed approach", [](MapData& m) { way(m,120453639).pts[5].z += .30f; });
  reject("widened exit", [](MapData& m) { way(m,1028125465).tags["pearl:width"] = "11"; });
  reject("moved underpass", [](MapData& m) { way(m,151542337).pts[12].z += .25f; });
  foot.y = 0;
  reject("new walk", [&](MapData& m) {
    m.ways.push_back({-1,false,{foot,foot+Vec3{2,0,1}},{{"pearl","path"},{"highway","footway"}}});
  });
  reject("new water", [&](MapData& m) {
    m.ways.push_back({-1,true,{foot,foot+Vec3{1,0,0},foot+Vec3{0,0,1}},{{"pearl","water"}}});
  });
  reject("parked car", [&](MapData&) { landscapeAvoid({foot}); });
  std::puts("Missing, displaced, reclassified and obstructed site controls passed.");
}
}

int main() {
  MapData map = loadMap("assets/pearl.map");
  Scene sc;
  buildLandscape(sc,map);
  Delta delta = compare(map,sc);
  planting(map,sc,delta);
  negatives(map,delta.stems.front().p);
}
