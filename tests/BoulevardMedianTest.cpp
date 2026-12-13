// Drive 23 opposite25 and crossStreet25. Test the emitted layer independently
// of its private placement table, including the original slip controls.
#include "BoulevardGarden.hpp"
#include "Landscape.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include "VehiclesView.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <vector>

namespace {
using namespace pearl;
namespace bg = boulevardgarden;

void check(bool ok, const char* what, float s = 0, float value = 0) {
  if (ok) return;
  std::fprintf(stderr, "FAIL %s at s%.1f (%.3f)\n", what, s, value);
  std::exit(1);
}

Way& way(MapData& map, int64_t id) {
  auto it = std::find_if(map.ways.begin(), map.ways.end(), [=](const Way& w) { return w.id == id; });
  check(it != map.ways.end(), "missing way");
  return *it;
}

// Raw foliage peaks and 90th percentile Y, then approximate survey camera
// height at the viewing frame (interpolated between Boulevard22 poses).
struct Observation { float s, d, p90, eye; };
constexpr Observation survey[] = {
  {90.9f,-19.6f,5.4f,.54f}, {103.6f,-19.8f,3.4f,.48f},
  {126.8f,-21.f,4.9f,.32f}, {138.1f,-19.6f,4.9f,.16f}, {148.1f,-20.2f,4.9f,.05f},
  {170.8f,-20.6f,7.f,-.23f}, {182.5f,-20.2f,7.7f,-.34f}, {193.4f,-20.1f,6.4f,-.35f},
  {215.2f,-20.6f,8.1f,-.37f}, {227.6f,-19.2f,7.f,-.38f}, {238.5f,-21.f,7.6f,-.32f},
  {261.2f,-21.f,9.1f,.05f}, {273.8f,-20.4f,7.8f,.26f}, {285.6f,-20.8f,9.4f,.45f},
  {308.f,-20.5f,8.9f,.84f}, {319.8f,-20.2f,8.9f,.99f}, {330.5f,-19.8f,10.1f,1.12f},
  {352.4f,-19.5f,9.4f,1.38f}, {363.f,-19.f,9.f,1.51f}, {374.4f,-19.4f,9.1f,1.56f},
  {398.4f,-18.6f,9.3f,1.63f}, {408.5f,-17.1f,7.2f,1.57f}, {419.2f,-17.1f,10.9f,1.53f},
  {441.9f,-16.5f,10.3f,1.42f}, {448.2f,-16.2f,9.5f,1.39f},
  {455.8f,-16.f,9.8f,1.37f}, {464.2f,-16.4f,9.4f,1.34f}
};
constexpr size_t count = std::size(survey);
constexpr size_t firstFan = 23;
constexpr float eye = 1.645f;
float gap(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }

struct Layer {
  Scene scene;
  std::vector<render::Bounds> bounds;
  Layer(const MapData& map, void (*build)(Scene&, const MapData&)) {
    build(scene, map);
    for (const auto& m : scene.meshes) bounds.push_back(render::bounds(m));
  }
};

// Locate the site's insertions by comparison. A later site may append its
// own placements after these, so don't assume the palms are the last layer.
struct Row { size_t first, solid; };
Row compare(MapData map, const Scene& planted, const std::vector<LandscapeSolid>& solids,
            const std::vector<Fixture>& offered) {
  const auto st = landscapeStats();
  way(map, 151530857).tags["surface"] = "concrete";  // only the median registration reads this
  Scene plain;
  buildLandscape(plain, map);
  const auto& before = landscapeStats();
  check(st.instances == planted.objects.size() && st.instances < 64700 && st.meshBytes < 35u*1048576, "layer budget");
  check(st.meshBytes == before.meshBytes && st.meshes == before.meshes && st.chunkMeshes == before.chunkMeshes &&
        planted.meshes.size() == plain.meshes.size(), "mesh count or bytes");
  for (size_t i = 0; i < plain.meshes.size(); ++i) {
    const auto& a = plain.meshes[i];
    const auto& b = planted.meshes[i];
    check(a.i == b.i && a.v.size() == b.v.size() &&
          (a.v.empty() || !std::memcmp(a.v.data(), b.v.data(), a.v.size()*sizeof(Vertex))), "mesh or skyline changed");
  }
  check(st.palms == before.palms + count && st.trees == before.trees && st.lamps == before.lamps &&
        st.hedgeRuns == before.hedgeRuns, "unrelated planting, lamp or hedge changed");
  auto insertion = [](const auto& prior, const auto& current, size_t added, auto same) {
    check(current.size() == prior.size()+added, "unexpected change in placement count");
    const auto [a,b] = std::mismatch(prior.begin(), prior.end(), current.begin(), same);
    check(std::equal(a, prior.end(), b+added, same), "lost, moved or reordered another placement");
    return size_t(b-current.begin());
  };
  const auto first = insertion(plain.objects, planted.objects, 3*count, [](const Instance& a, const Instance& b) {
    return !std::memcmp(&a,&b,sizeof a);
  });
  const auto solid = insertion(landscapeSolids(), solids, count, [](const LandscapeSolid& a, const LandscapeSolid& b) {
    return a.kind == b.kind && a.radius == b.radius && !length(a.p-b.p);
  });
  const auto fixture = insertion(worldFixtures(map), offered, count, [](const Fixture& a, const Fixture& b) {
    return a.kind == b.kind && a.radius == b.radius && a.height == b.height && !length(a.p-b.p);
  });
  check(fixture == solid, "world fixture registration");
  std::printf("Landscape %zu -> %zu instances, %zu bytes, %zu new stems. Unchanged meshes and prior placements.\n",
              before.instances, st.instances, st.meshBytes, count);
  return {first,solid};
}

// Measure each spray before foreground occlusion, then check how much is
// visible with the roads, terrain and other planting in the depth buffer.
// Marks are the top sprays in the levelled 960 x 540 film frames.
struct Mark { int index, x = -1, y = -1; };
struct View { const char* frame; float x, z, yaw, pitch; std::vector<Mark> marks; };
void views(const Layer& land, const Layer& roads, const Layer& plants, size_t first) {
  const View views[] = {
    {"Q_7953",-1196.8707f,-223.1781f,62.66745f,9.26332f,{{2,177,290},{3,242,308},{4,273,308}}},
    {"Q_7995",-1113.2199f,-275.4701f,53.06939f,9.18951f,{{8,162,203},{9,235,254},{10,276,271}}},
    {"Q_8022",-1066.1240f,-309.7072f,51.85436f,11.12170f,{{12,150,236},{13,246,257}}},
    {"Q_8058",-999.3894f,-359.7544f,51.17304f,10.21412f,{{17,110,192},{18,224,250},{19,285,277}}},
    {"Q_8094",-933.3342f,-411.1974f,52.65959f,9.53042f,{{23,245,206},{24,298,249},{25,341,259},{26,367,279}}},
    // Two additional driver seats in the median-side lanes, looking along
    // the same group from each end. No film marks for these views.
    {"eastbound",-1073.43f,-323.77f,54.f,8.f,{{11},{12},{13}}},
    {"westbound",-1032.48f,-367.00f,-126.f,8.f,{{13},{12},{11}}}
  };
  const size_t end = first+3*count;
  constexpr float rad = 3.14159265f / 180.f;
  for (const auto& view : views) {
    Camera cam{{view.x, eye, view.z}, view.yaw*rad, view.pitch*rad, 0, 53.36035f*rad};
    vehview::Image image(960, 540);
    image.sky({});
    auto draw = [&](const Layer& layer, size_t begin, size_t end, bool row) {
      for (size_t i = begin; i < end; ++i) {
        const auto& o = layer.scene.objects[i];
        const auto b = render::place(o, layer.bounds[o.mesh]).world;
        const Vec3 v = b.centre - cam.p;
        const float d = length(v);
        if (d < o.nearD || d >= o.farD || d - b.radius > 115 || dot(v,forward(cam.yaw)) < -b.radius) continue;
        vehview::draw(image, layer.scene.meshes[o.mesh], o, cam, 16.f/9, row ? int((i-first)/3) : -2);
      }
    };
    draw(plants, first, end, true);
    std::array<int, count> coverage{};
    for (auto mark : view.marks) {
      int top = image.h, n = 0, sum = 0, area = 0;
      for (int y = 0; y < image.h; ++y) for (int x = 0; x < image.w; ++x) {
        int k = y*image.w + x;
        if (image.obj[k] != mark.index || image.mat[k] != Leaves) continue;
        ++area;
        top = std::min(y, top);
        if (y < top + 9) { sum += x; ++n; }
      }
      const int centre = sum/std::max(1,n);
      coverage[mark.index] = area;
      check(area > 200, "missing projected crown", survey[mark.index].s, area);
      if (mark.x < 0) continue;
      std::printf("%s s%.1f crown %d,%d offset %+d,%+d area %d\n", view.frame, survey[mark.index].s,
                  centre, top, centre-mark.x, top-mark.y, area);
      check(std::abs(centre-mark.x) < .04f*image.w && std::abs(top-mark.y) < .03f*image.h,
            "crown projection", survey[mark.index].s);
    }
    draw(land, 0, land.scene.objects.size(), false);
    draw(roads, 0, roads.scene.objects.size(), false);
    draw(plants, 0, first, false);
    draw(plants, end, plants.scene.objects.size(), false);
    if (const char* dir = std::getenv("PEARL_MEDIAN_VIEWS"))
      check(image.save(std::string(dir) + "/" + view.frame + ".ppm"), "saving view");
    std::array<int,count> visible{};
    for (size_t k = 0; k < image.obj.size(); ++k)
      if (image.obj[k] >= 0 && image.mat[k] == Leaves) ++visible[image.obj[k]];
    int exposed = 0;
    for (auto mark : view.marks) exposed += visible[mark.index] > coverage[mark.index]/4;
    std::printf("%s exposed %d/%zu\n",view.frame,exposed,view.marks.size());
    const int obscured = std::string(view.frame) == "Q_7995" || std::string(view.frame) == "Q_8022";
    check(exposed >= int(view.marks.size())-obscured, view.frame, 0, exposed);
  }
}

Vec3 world(const Instance& o, Vec3 p) {
  return o.p + render::rotation(o.yaw, o.pitch, o.roll)*Vec3{p.x*o.scale.x, p.y*o.scale.y, p.z*o.scale.z};
}

float lineGap(Vec3 p, Vec3 a, Vec3 b) {
  a.y = b.y = p.y = 0;
  const Vec3 d = b-a;
  return length(p-a-d*std::clamp(dot(p-a,d)/std::max(1.e-12f,dot(d,d)), 0.f, 1.f));
}

// The general onPaved probe reserves 3 m of footway everywhere. Find the
// real kerb and walk and the actual land top from the local detail triangles.
struct Surface { float top = -1e6f, edge = 1e6f; };
Surface sample(const Layer& layer, Vec3 p) {
  Surface out;
  for (const auto& o : layer.scene.objects) {
    if (o.nearD > 0) continue;
    auto b = render::place(o, layer.bounds[o.mesh]).world;
    if (gap(p,b.centre) > b.radius + 6) continue;
    const auto& m = layer.scene.meshes[o.mesh];
    for (size_t k = 0; k < m.i.size(); k += 3) {
      const Vec3 a = world(o, m.v[m.i[k]].p), v = world(o, m.v[m.i[k+1]].p), w = world(o, m.v[m.i[k+2]].p);
      if (std::min({a.x,v.x,w.x}) > p.x+6 || std::max({a.x,v.x,w.x}) < p.x-6 ||
          std::min({a.z,v.z,w.z}) > p.z+6 || std::max({a.z,v.z,w.z}) < p.z-6) continue;
      out.edge = std::min({out.edge, lineGap(p,a,v), lineGap(p,v,w), lineGap(p,w,a)});
      const Vec3 u = v-a, t = w-a, d = p-a;
      const float det = u.x*t.z - u.z*t.x;
      if (std::abs(det) < 1e-9f) continue;
      const float x = (d.x*t.z-d.z*t.x)/det, z = (d.z*u.x-d.x*u.z)/det;
      if (x < 0 || z < 0 || x+z > 1) continue;
      out.top = std::max(out.top, a.y + u.y*x + t.y*z);
      out.edge = 0;
    }
  }
  return out;
}

struct Section { Vec3 centre; float edge = 1e6f, offset = 0; };
Section section(const Way& w, Vec3 p) {
  Section out;
  float s = 0;
  for (size_t i = 1; i < w.pts.size(); ++i) {
    const Vec3 a = w.pts[i-1], d = w.pts[i]-a;
    const float l = length(d), t = std::clamp(dot(p-a,d)/l,0.f,l);
    const Vec3 q = a+d*(t/l);
    const float e = gap(p,q)-roadHalfWidth(w);
    if (e < out.edge)
      out = {{q.x, wayHeight(w,s+t,wayLength(w)), q.z}, e, dot(p-a,Vec3{-d.z,0,d.x})/l};
    s += l;
  }
  return out;
}

void planting(MapData& map, const Layer& land, const Layer& roads, const Scene& sc, Row row,
              const std::vector<LandscapeSolid>& solids, const std::vector<Fixture>& offered) {
  Motion motion;
  motion.init(map);
  motion.setFixtures(offered);
  const TerrainField field(map);
  const auto& east = way(map,151542337);
  const auto& west = way(map,162348035);
  const auto& approach = way(map,151530857);
  size_t stems = 0;
  for (const auto& o : solids) {
    if (o.kind != LandscapeSolidKind::Trunk && o.kind != LandscapeSolidKind::PalmTrunk) continue;
    const auto f = bg::frame(o.p);
    if (f.s < 85 || f.s > 470 || f.d > -12 || f.d < -27) continue;
    const auto a = section(east,o.p), b = section(f.s < 424 ? west : approach,o.p);
    stems += a.offset < 0 && b.offset < 0 && a.edge > 0 && b.edge > 0;
  }
  check(stems == count, "extra stem or filled gap in the median",0,stems);
  float pavement = 1e6f, road = 1e6f, low = 1e6f, walk = 1e6f, other = 1e6f, lamp = 1e6f, total = 0;
  std::set<float> yaws, widths;
  for (size_t i = 0; i < count; ++i) {
    const auto [s,d,p90,camera] = survey[i];
    const LandscapeSolid& stem = solids[row.solid+i];
    const Vec3 foot = stem.p;
    const auto at = bg::frame(foot);
    check(stem.kind == LandscapeSolidKind::PalmTrunk && stem.radius > .13f && stem.radius < .4f, "palm solid", s);
    check(std::abs(at.s-s) < .7f && std::abs(at.d-d) < 1.4f, "station or offset", s, at.d);
    const auto a = section(east,foot), b = section(s < 424 ? west : approach,foot);
    check(a.offset < 0 && b.offset < 0 && a.edge+b.edge < 10, "outside the centre strip", s);
    if (i < 4) check(a.centre.y < -.2f && b.centre.y < -.2f, "missing dip", s);
    for (auto q : {a.centre,b.centre})
      check(std::abs(sample(roads,q).top-q.y) < .13f, "road grade", s, q.y);
    const float ground = sample(land,foot).top;
    check(field.kind(foot.x,foot.z) == Ground::Land && std::abs(foot.y-field.height(foot.x,foot.z)) < .005f &&
          std::abs(ground-foot.y) < .005f, "ground contact", s, ground);
    pavement = std::min(pavement, sample(roads,foot).edge - stem.radius);
    road = std::min({road, a.edge-stem.radius, b.edge-stem.radius});
    check(std::count_if(motion.fixtures().begin(), motion.fixtures().end(), [&](const Fixture& f) {
      return f.kind == FixtureKind::Palm && !length(f.p-foot) && f.radius == stem.radius;
    }) == 1, "Motion must retain one palm contact", s);
    for (const Fixture& f : offered) {
      if (f.kind == FixtureKind::Palm && !length(f.p-foot)) continue;
      other = std::min(other, gap(f.p,foot)-stem.radius-f.radius);
      if (f.kind == FixtureKind::Lamp) lamp = std::min(lamp, gap(f.p,foot)-f.radius);
    }
    for (const auto& pole : {bg::point(387.6f,-17.6f), bg::point(431.4f,-15.9f), bg::point(475.1f,-16.f)})
      lamp = std::min(lamp, gap(pole,foot)-.3f);

    // Check every band against nearby graph edges, including the westbound
    // widening, and recover the near crown independently of its kit number.
    struct Edge { Vec3 a,b; float hw; };
    std::vector<Edge> edges;
    for (const Way& w : map.ways) if (w.get("pearl") == "road" && isDrivable(w))
      for (size_t j = 1; j < w.pts.size()+w.closed; ++j) {
        const auto p = w.pts[j-1], q = w.pts[j%w.pts.size()];
        if (lineGap(foot,p,q) < 17) edges.push_back({p,q,roadHalfWidth(w)});
      }
    const auto* bands = &sc.objects[row.first+3*i];
    const auto& near = bands[0];
    check(!near.nearD && near.farD > bands[1].nearD && bands[1].farD > bands[2].nearD &&
          bands[2].farD >= 680, "detail handover", s);
    yaws.insert(near.yaw);
    widths.insert(near.scale.x);
    Vec3 sum{};
    float top = 0, span = 0;
    int leaves = 0, cards = 0;
    for (int k = 0; k < 3; ++k) {
      const auto& o = bands[k];
      check(!length(o.p-foot) && o.yaw == near.yaw && !length(o.scale-near.scale), "band transform", s);
      float bottom = 1e6f, high = -1e6f;
      for (const Vertex& v : sc.meshes[o.mesh].v) {
        Vec3 p = world(o,v.p);
        if (v.mat == Bark) { bottom = std::min(bottom,p.y); high = std::max(high,p.y); }
        if (!k && v.mat == Leaves) {
          ++leaves;
          cards += v.u >= 2 && v.u <= 3;
          sum += p-foot;
          top = std::max(top,p.y);
          span = std::max(span,gap(p,foot));
        }
        if (p.y < 4.5f) for (const Edge& e : edges) {
          const float g = lineGap(p,e.a,e.b) - e.hw;
          low = std::min(low, g);
          if (p.y < 2.4f) walk = std::min(walk, g-1.74f);
        }
      }
      check(bottom < ground && high > ground+3, "unrooted trunk", s);
    }
    check(leaves > 0 && (cards == 0) == (i >= firstFan), "wrong species", s);
    const auto crown = bg::frame(foot+sum/float(leaves));
    const float drift = std::hypot(crown.s-s,crown.d-d);
    const float lift = top-(p90+eye-camera);
    std::printf("s%5.1f d%6.2f road %.2f/%.2f seat %.3f r%.2f top %.2f err %.2f lift %.2f\n",
                s,at.d,a.centre.y,b.centre.y,foot.y,span,top,drift,lift);
    total += drift;
    check(drift < 1.4f && lift > -.2f && lift < (i == 1 ? 1.25f : .85f), "crown registration", s, drift);
    check(i < firstFan ? span > 2.6f && span < 4.7f : span > 2.f && span < 3.2f, "crown width", s, span);
  }
  std::printf("Mean crown error %.2f. Minimum clearances road %.2f, paving %.2f, low foliage %.2f, walk %.2f, other solid %.2f, pole %.2f\n",
              total/count, road, pavement, low, walk, other, lamp);
  check(total/count < .6f && yaws.size() > 15 && widths.size() > 12, "fit or variety");
  check(road > 2.4f && pavement > .6f && low > .3f && walk > 0, "lane or pavement clearance");
  check(other > 1.5f && lamp > 5, "another fixture or lamp");
}

void controls(const MapData& map, const Scene& current, size_t start) {
  auto foot = [&](size_t k) { return current.objects[start+3*k].p; };
  auto test = [&](const char* name, auto change, int expected = 0) {
    MapData m = map;
    change(m);
    Scene layer;
    buildLandscape(layer, m);
    int hits = 0;
    for (const auto& o : layer.objects) if (!o.nearD)
      for (size_t i = 0; i < count; ++i) hits += length(o.p-foot(i)) < .01f;
    check(hits == expected, name, 0, float(hits));
  };
  test("missing approach", [](MapData& m) { way(m,151530857).id = -1; });
  test("moved slip", [](MapData& m) { way(m,bg::kSlip).pts[8].z += .1f; });
  test("duplicated eastbound", [](MapData& m) { m.ways.push_back(way(m,bg::kBoulevard)); });
  test("changed opposite grade", [](MapData& m) { way(m,162348035).pts[4].y = .1f; });
  test("two-way approach", [](MapData& m) { way(m,151530857).tags["oneway"] = "no"; });
  test("wider road", [](MapData& m) { way(m,162348035).tags["lanes"] = "3"; });
  test("garden control", [](MapData& m) { way(m,bg::kSlip).tags["maxspeed"] = "60"; }, count);
  test("lamp control", [](MapData& m) {
    auto& w = way(m,bg::kSlip);
    w.tags["maxspeed"] = "60";
    w.tags["pearl:width"] = "3.40";
  }, count);
  test("local obstructions", [&](MapData& m) {
    m.ways.push_back({-1,false,{foot(9),foot(9)+Vec3{1,0,0}},{{"pearl","path"},{"highway","footway"}}});
    m.ways.push_back({-2,false,{foot(14)},{{"pearl","point"},{"highway","crossing"}}});
    m.ways.push_back({-3,false,{foot(18)},{{"pearl","lamp"}}});
    landscapeAvoid({foot(24)});
  }, count-4);
  test("rebuild after obstructions", [](MapData&) {}, count);
}
}  // namespace

int main(int argc, char** argv) {
  auto map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  Layer land(map,buildTerrain), roads(map,buildRoads), plants(map,buildLandscape);
  const auto solids = landscapeSolids();
  const auto offered = worldFixtures(map);
  const auto row = compare(map,plants.scene,solids,offered);
  views(land,roads,plants,row.first);
  planting(map,land,roads,plants.scene,row,solids,offered);
  controls(map,plants.scene,row.first);
  std::puts("PASS BoulevardMedian");
}
