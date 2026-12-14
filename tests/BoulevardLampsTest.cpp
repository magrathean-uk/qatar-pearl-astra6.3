// Pearl Boulevard west slip: six tall single swan-neck lamps left of the eastbound approach. See docs/BoulevardLamps.md.
// Lane: test (Linux), tests/check-boulevardlamps.sh.
#include "BoulevardLamps.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include "MotionRoad.hpp"
#include "NightLights.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include "World.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <tuple>
#include <vector>
using namespace pearl;
namespace bg = pearl::boulevardgarden;
namespace bl = pearl::boulevardlamps;

static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { ++failures; std::printf("FAIL %s:%d %s: ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static Vec3 world(const Instance& o, Vec3 v) {
  const float c = std::cos(o.yaw), s = std::sin(o.yaw), x = v.x * o.scale.x, y = v.y * o.scale.y, z = v.z * o.scale.z;
  return {o.p.x + x * c - z * s, o.p.y + y, o.p.z + x * s + z * c};
}
static bool hasMat(const Mesh& m, uint32_t mat) { for (const Vertex& v : m.v) if (v.mat == mat) return true; return false; }
static MapData mutate(const MapData& m, int64_t id, auto&& f) { MapData c = m; for (Way& w : c.ways) if (w.id == id) f(w); return c; }

struct Build { Scene scene; std::vector<LandscapeSolid> solids; LandscapeStats stats; };
static void build(const MapData& map, Build& b) { buildLandscape(b.scene, map); b.solids = landscapeSolids(); b.stats = landscapeStats(); }
using Key = std::tuple<uint32_t, long, long, long, long, long, long>;
static long q(float v) { return std::lround(v * 1000.f); }
static Key key(const Instance& o) { return {o.mesh, q(o.p.x), q(o.p.y), q(o.p.z), q(o.yaw), q(o.scale.x), q(o.nearD) * 1000 + q(o.farD)}; }
static size_t bytes(const Scene& s) { size_t n = 0; for (const Mesh& m : s.meshes) n += m.v.size() * sizeof(Vertex) + m.i.size() * 4; return n; }

// Distance from p to a road's carriageway edge (negative inside).
static float edge(const Way& w, float x, float z) {
  float best = 1e30f;
  for (size_t i = 1; i < w.pts.size(); ++i) {
    const Vec3 a = w.pts[i - 1], b = w.pts[i]; const float dx = b.x - a.x, dz = b.z - a.z, L2 = dx * dx + dz * dz;
    const float t = L2 > 0 ? std::clamp(((x - a.x) * dx + (z - a.z) * dz) / L2, 0.f, 1.f) : 0.f;
    best = std::min(best, std::hypot(x - a.x - dx * t, z - a.z - dz * t));
  }
  return best - roadHalfWidth(w);
}

// Lead's camera reconstruction (lampProf22): station and offset of each pole.
struct Fit { float s, d; };
static constexpr Fit kLead[] = {{66.3f, -2.9f}, {116.4f, -3.2f}, {162.1f, -3.1f}, {206.4f, -3.3f}, {252.1f, -3.55f}, {298.8f, -3.5f}};

int main(int argc, char** argv) {
  const MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  static_assert(bl::kCount == 6);

  // ---- registration: the real map matches; every damaged copy disables the lamps
  CHECK(bl::present(map), "real map must match");
  CHECK(!bl::present(MapData{}), "empty map");
  {
    MapData noSlip = map; std::erase_if(noSlip.ways, [](const Way& w) { return w.id == bg::kSlip; });
    CHECK(!bl::present(noSlip), "missing slip");
    MapData noBlvd = map; std::erase_if(noBlvd.ways, [](const Way& w) { return w.id == bg::kBoulevard; });
    CHECK(!bl::present(noBlvd), "missing boulevard");
    MapData dupSlip = map; for (const Way& w : map.ways) if (w.id == bg::kSlip) dupSlip.ways.push_back(w);
    CHECK(!bl::present(dupSlip), "duplicated slip");
    MapData dupBlvd = map; for (const Way& w : map.ways) if (w.id == bg::kBoulevard) dupBlvd.ways.push_back(w);
    CHECK(!bl::present(dupBlvd), "duplicated boulevard");
    CHECK(!bl::present(mutate(map, bg::kSlip, [](Way& w) { w.pts[4].z += .3f; })), "moved slip node");
    CHECK(!bl::present(mutate(map, bg::kSlip, [](Way& w) { w.pts.pop_back(); })), "cropped slip");
    CHECK(!bl::present(mutate(map, bg::kSlip, [](Way& w) { std::reverse(w.pts.begin(), w.pts.end()); })), "reversed slip");
    CHECK(!bl::present(mutate(map, bg::kBoulevard, [](Way& w) { w.pts[17].x -= .5f; })), "moved boulevard node");
    CHECK(!bl::present(mutate(map, bg::kBoulevard, [](Way& w) { w.tags["pearl:width"] = "10.2"; })), "widened boulevard");
    CHECK(!bl::present(mutate(map, bg::kSlip, [](Way& w) { w.tags["highway"] = "secondary"; })), "retagged slip");
    CHECK(!bl::present(mutate(map, bg::kSlip, [](Way& w) { w.tags["oneway"] = "no"; })), "two-way slip");
    CHECK(!bl::present(mutate(map, bg::kSlip, [](Way& w) { w.tags["bridge"] = "yes"; })), "slip on a bridge");
    CHECK(!bl::present(mutate(map, bg::kSlip, [](Way& w) { w.closed = true; })), "closed slip");
  }

  // ---- builds. G: the garden's control (slip maxspeed 60, a tag neither site's geometry reads) keeps the lamps and
  // drops the garden. D: G with the slip width written "3.40", which every layer parses as 3.4 but both registrations
  // reject, so D differs from G only by the lamps.
  const MapData G = mutate(map, bg::kSlip, [](Way& w) { w.tags["maxspeed"] = "60"; });
  const MapData D = mutate(G, bg::kSlip, [](Way& w) { w.tags["pearl:width"] = "3.40"; });
  CHECK(bl::present(G) && !bg::present(G), "garden control keeps the lamps only");
  CHECK(!bl::present(D) && !bg::present(D), "lamp control disables both");
  Build bD, bG, bA2, bA;
  build(D, bD); build(G, bG); build(map, bA2);
  { Scene s; buildLandscape(s, MapData{}); CHECK(landscapeSolids().empty(), "empty map places nothing"); }
  build(map, bA);   // last build: landscapeSolids() now reports the real map for the fixture check

  // Repeatability.
  CHECK(bA.scene.objects.size() == bA2.scene.objects.size() && bA.scene.meshes.size() == bA2.scene.meshes.size(), "repeat sizes");
  if (bA.scene.objects.size() == bA2.scene.objects.size())
    for (size_t i = 0; i < bA.scene.objects.size(); ++i)
      if (key(bA.scene.objects[i]) != key(bA2.scene.objects[i])) { CHECK(false, "repeat differs at %zu", i); break; }

  // ---- locality and budget: G minus D is exactly twelve lamp instances, six stems and six lamps, no mesh data
  CHECK(bG.scene.meshes.size() == bD.scene.meshes.size() && bytes(bG.scene) == bytes(bD.scene) &&
        bG.stats.meshBytes == bD.stats.meshBytes, "mesh data changed: %zu vs %zu meshes", bG.scene.meshes.size(), bD.scene.meshes.size());
  std::multiset<Key> kd, kg;
  for (const auto& o : bD.scene.objects) kd.insert(key(o));
  for (const auto& o : bG.scene.objects) kg.insert(key(o));
  std::vector<const Instance*> added; size_t removed = 0;
  for (const auto& o : bG.scene.objects) { auto it = kd.find(key(o)); if (it == kd.end()) added.push_back(&o); else kd.erase(it); }
  for (const auto& o : bD.scene.objects) { auto it = kg.find(key(o)); if (it == kg.end()) ++removed; else kg.erase(it); }
  CHECK(added.size() == 2 * bl::kCount && removed == 0, "added %zu removed %zu", added.size(), removed);
  CHECK(bG.stats.instances == bD.stats.instances + 2 * bl::kCount && bG.stats.lamps == bD.stats.lamps + bl::kCount &&
        bG.solids.size() == bD.solids.size() + bl::kCount, "stats: instances %zu/%zu lamps %zu/%zu solids %zu/%zu",
        bG.stats.instances, bD.stats.instances, bG.stats.lamps, bD.stats.lamps, bG.solids.size(), bD.solids.size());
  for (const Instance* o : added) {
    bool atFoot = false; for (const auto& p : bl::kPoles) atFoot |= std::hypot(o->p.x - bl::foot(p).x, o->p.z - bl::foot(p).z) < .01f;
    CHECK(atFoot, "added instance away from the poles at %.2f %.2f", o->p.x, o->p.z);
  }
  CHECK(bA.stats.instances <= 65000 && bA.stats.meshBytes < 35u * 1048576u, "layer budget %zu instances %zu bytes", bA.stats.instances, bA.stats.meshBytes);

  // ---- the real map: each pole, its shared kit meshes, height, neck, foot and clearances
  const Mesh kit0 = landscape::makeLantern(bl::kKind, 0), kit1 = landscape::makeLantern(bl::kKind, 1);
  const TerrainField field(map);
  Scene roads; buildRoads(roads, map);
  struct Tri { Vec3 a, b, c; uint32_t mat; };
  std::vector<Tri> tris;
  for (const auto& o : roads.objects) {
    const Mesh& m = roads.meshes[o.mesh];
    for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
      const Vec3 a = world(o, m.v[m.i[i]].p), b = world(o, m.v[m.i[i + 1]].p), c = world(o, m.v[m.i[i + 2]].p);
      if (std::min({a.x, b.x, c.x}) > -990 || std::max({a.x, b.x, c.x}) < -1240 || std::min({a.z, b.z, c.z}) > -200 || std::max({a.z, b.z, c.z}) < -370) continue;
      tris.push_back({a, b, c, m.v[m.i[i]].mat});
    }
  }
  auto top = [&](float x, float z, uint32_t& mat) {   // highest Roads surface over (x, z), -1e9 if none
    float best = -1e9f;
    for (const Tri& t : tris) {
      const float d = (t.b.x - t.a.x) * (t.c.z - t.a.z) - (t.c.x - t.a.x) * (t.b.z - t.a.z); if (std::fabs(d) < 1e-9f) continue;
      const float u = ((x - t.a.x) * (t.c.z - t.a.z) - (t.c.x - t.a.x) * (z - t.a.z)) / d, v = ((t.b.x - t.a.x) * (z - t.a.z) - (x - t.a.x) * (t.b.z - t.a.z)) / d;
      if (u < 0 || v < 0 || u + v > 1) continue;
      const float y = t.a.y + u * (t.b.y - t.a.y) + v * (t.c.y - t.a.y);
      if (y > best) { best = y; mat = t.mat; }
    }
    return best;
  };
  std::vector<const Way*> drivable;
  for (const Way& w : map.ways) if (!w.closed && w.get("pearl") == "road" && isDrivable(w)) {
    bool nearSite = false; for (Vec3 v : w.pts) if (v.x > -1300 && v.x < -900 && v.z > -420 && v.z < -150) nearSite = true;
    if (nearSite) drivable.push_back(&w);
  }
  auto carriage = [&](Vec3 p) { float best = 1e30f; for (const Way* w : drivable) best = std::min(best, edge(*w, p.x, p.z)); return best; };
  const auto lights = render::collectNightLights(bA.scene);
  const auto lightsD = render::collectNightLights(bD.scene);
  CHECK(lights.emitters.size() == lightsD.emitters.size() + bl::kCount, "night emitters %zu vs %zu", lights.emitters.size(), lightsD.emitters.size());
  Motion motion; motion.init(map); motion.setFixtures(worldFixtures(map));

  float lowRoad = 1e9f, parapet = 1e9f, foliage = 1e9f, stemGap = 1e9f, minTop = 1e9f, maxTop = 0, minReach = 1e9f, maxReach = 0;
  std::vector<Vec3> heads;
  for (size_t k = 0; k < bl::kCount; ++k) {
    const bl::Pole& p = bl::kPoles[k];
    const Vec3 f = bl::foot(p);
    const Instance *near = nullptr, *far = nullptr;
    for (const auto& o : bA.scene.objects) if (std::hypot(o.p.x - f.x, o.p.z - f.z) < .01f) {
      const Mesh& m = bA.scene.meshes[o.mesh];
      if (o.nearD == 0 && m.v.size() == kit0.v.size() && m.i == kit0.i) near = &o;
      else if (o.nearD > 0 && m.v.size() == kit1.v.size() && m.i == kit1.i) far = &o;
    }
    CHECK(near && far, "pole %zu: kit swan-neck bands missing", k);
    if (!near || !far) continue;
    CHECK(near->farD > far->nearD && far->farD >= 500 && std::fabs(near->scale.y - bl::kScale) < 1e-4f &&
          std::fabs(near->p.y - p.y) < 1e-4f, "pole %zu bands %.0f/%.0f..%.0f y %.3f", k, near->farD, far->nearD, far->farD, near->p.y);
    // Station and offset against the lead's fit; poles stay on the slip's left between the welcome garden and the merge.
    const bg::Frame at = bg::frame(f);
    CHECK(std::fabs(at.s - kLead[k].s) < 2.5f && std::fabs(at.d - kLead[k].d) < .75f && at.s > 55 && at.s < 300 &&
          f.x < bg::kBridgeX - 100, "pole %zu at s %.1f d %.2f", k, at.s, at.d);
    if (k) { const float gap = std::hypot(f.x - bl::foot(bl::kPoles[k - 1]).x, f.z - bl::foot(bl::kPoles[k - 1]).z);
             CHECK(gap > 40 && gap < 55, "spacing %.1f before pole %zu", gap, k); }
    // Height, neck and pendant: bows to the driver's right over the slip (its lane or its paved strip), head at night height.
    Vec3 lo{1e9, 1e9, 1e9}, hi{-1e9, -1e9, -1e9}; float hiY = -1e9f, loY = 1e9f;
    for (const Vertex& v : kit0.v) {
      const Vec3 w = world(*near, v.p);
      hiY = std::max(hiY, w.y); loY = std::min(loY, w.y);
      if (v.mat == Lamp) { lo = {std::min(lo.x, w.x), std::min(lo.y, w.y), std::min(lo.z, w.z)}; hi = {std::max(hi.x, w.x), std::max(hi.y, w.y), std::max(hi.z, w.z)}; }
      if (w.y - f.y < 4.5f) lowRoad = std::min(lowRoad, carriage(w));
    }
    const Vec3 head = (lo + hi) * .5f; heads.push_back(head);
    const bg::Frame hf = bg::frame(head);
    const float reach = hf.d - at.d;
    minTop = std::min(minTop, hiY - f.y); maxTop = std::max(maxTop, hiY - f.y);
    minReach = std::min(minReach, reach); maxReach = std::max(maxReach, reach);
    CHECK(hiY - f.y > 11.3f && hiY - f.y < 11.75f, "pole %zu height %.2f", k, hiY - f.y);
    CHECK(head.y - f.y > 9.4f && head.y - f.y < 10.2f && reach > 1.3f && reach < 1.9f && std::fabs(hf.s - at.s) < .15f &&
          hf.d > -bg::kSlipHalf - bg::kVerge,
          "pole %zu head %.2f m up, reach %.2f, ds %.2f, d %.2f", k, head.y - f.y, reach, hf.s - at.s, hf.d);
    bool lit = false;
    for (const auto& e : lights.emitters) lit |= std::hypot(e.centre.x - head.x, e.centre.z - head.z) < .3f && std::fabs(e.centre.y - head.y) < .3f;
    CHECK(lit, "pole %zu has no night emitter at its pendant", k);
    bool held = false;
    for (const Fixture& x : motion.fixtures()) held |= x.kind == FixtureKind::Lamp && std::hypot(x.p.x - f.x, x.p.z - f.z) < .02f && x.radius > .25f;
    CHECK(held, "pole %zu stem is not a Motion fixture", k);
    // Foot: paved poles on Roads' paver strip all round the plinth; bed poles on Terrain's divider inside the kerbs.
    for (int r = 0; r <= 8; ++r) {
      const float a = r * .7853982f, rad = r ? .30f : 0.f;
      const Vec3 g{f.x + rad * std::cos(a), 0, f.z + rad * std::sin(a)};
      uint32_t mat = 0; const float y = top(g.x, g.z, mat);
      if (!p.bed) {
        CHECK(mat == Pavers && std::fabs(y - p.y) < .012f && loY < y - .03f, "pole %zu paved foot %d: %.3f mat %u (plinth from %.3f)", k, r, y, mat, loY);
      } else {
        const bg::Frame gf = bg::frame(g.x, g.z);
        CHECK(y < -1e8f && field.kind(g.x, g.z) == Ground::Land && std::fabs(field.height(g.x, g.z) - p.y) < .02f &&
              gf.d < bg::bedInner() - bg::kKerbW && gf.d > bg::bedOuter(gf.s) + bg::kKerbW + bg::kHedgeW &&
              gf.s > bg::kBedFrom + 1 && gf.s < bg::bedTo() - 1, "pole %zu bed foot %d: d %.2f ground %.3f roads %.3f", k, r, gf.d, field.height(g.x, g.z), y);
      }
    }
    // Parapets: every Roads wall face.
    for (const RoadBarrier& b : roads.barriers) {
      const float dx = b.b.x - b.a.x, dz = b.b.z - b.a.z, L2 = dx * dx + dz * dz;
      const float t = L2 > 0 ? std::clamp(((f.x - b.a.x) * dx + (f.z - b.a.z) * dz) / L2, 0.f, 1.f) : 0.f;
      parapet = std::min(parapet, std::hypot(f.x - b.a.x - dx * t, f.z - b.a.z - dz * t));
    }
    // Trees and palms: no bark or foliage above the low planting within reach of the pole; other stems well clear.
    for (const auto& o : bA.scene.objects) {
      if (o.nearD != 0 || &o == near || std::hypot(o.p.x - f.x, o.p.z - f.z) > 16) continue;
      const Mesh& m = bA.scene.meshes[o.mesh];
      if (!hasMat(m, Bark) && !hasMat(m, Leaves)) continue;
      for (const Vertex& v : m.v) if (v.mat == Bark || v.mat == Leaves) {
        const Vec3 w = world(o, v.p);
        if (w.y > f.y + 1.f && w.y < f.y + 12.f) foliage = std::min(foliage, std::hypot(w.x - f.x, w.z - f.z));
      }
    }
    for (const auto& s : bA.solids) if (std::hypot(s.p.x - f.x, s.p.z - f.z) > .01f)
      stemGap = std::min(stemGap, std::hypot(s.p.x - f.x, s.p.z - f.z) - s.radius - bl::kFoot);
    // The 80/60 sign another site owns stands at s 211.9, d -5.4.
    const Vec3 sign = bg::point(211.9f, -5.4f);
    CHECK(std::hypot(sign.x - f.x, sign.z - f.z) > 3.f, "pole %zu crowds the 80/60 sign", k);
    std::printf("pole %zu: s %.1f d %.2f x %.2f z %.2f y %.3f yaw %.3f %s, top %.2f m, head %.2f m at d %.2f\n",
                k, at.s, at.d, f.x, f.z, f.y, near->yaw, p.bed ? "bed" : "paved", hiY - f.y, head.y - f.y, hf.d);
  }
  CHECK(lowRoad > .75f, "pole or plinth below 4.5 m within %.2f m of a lane edge", lowRoad);
  CHECK(parapet > 2.f, "pole within %.2f m of a road wall", parapet);
  CHECK(foliage > .6f, "foliage or bark within %.2f m of a pole", foliage);
  CHECK(stemGap > 1.f, "stem gap %.2f m", stemGap);

  std::printf("BoulevardLamps: %zu poles, top %.2f..%.2f m, reach %.2f..%.2f m. Below 4.5 m at least %.2f m from a lane edge; "
              "%.2f m from a road wall; foliage %.2f m; stem gap %.2f m. Instances +%zu (layer %zu), lamps %zu->%zu, mesh bytes +0 (layer %zu), "
              "night emitters %zu->%zu.\n", bl::kCount, minTop, maxTop, minReach, maxReach, lowRoad, parapet, foliage, stemGap,
              bG.stats.instances - bD.stats.instances, bA.stats.instances, bD.stats.lamps, bG.stats.lamps, bA.stats.meshBytes,
              lightsD.emitters.size(), lights.emitters.size());
  if (failures) { std::printf("%d failure(s)\n", failures); return 1; }
  std::printf("PASS\n");
  return 0;
}
