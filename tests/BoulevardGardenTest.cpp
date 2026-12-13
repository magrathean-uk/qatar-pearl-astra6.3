// Pearl Boulevard west slip: raised divider bed and the right-hand lawn. See docs/BoulevardGarden.md.
// Lane: test (Linux), tests/check-boulevardgarden.sh.
#include "BoulevardGarden.hpp"
#include "Landscape.hpp"
#include "Terrain.hpp"
#include "World.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>
using namespace pearl;
namespace bg = pearl::boulevardgarden;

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

using Key = std::tuple<uint32_t, long, long, long, long, long, long, long>;
static long q(float v) { return std::lround(v * 1000.f); }
static Key key(const Instance& o, uint32_t mesh) { return {mesh, q(o.p.x), q(o.p.y), q(o.p.z), q(o.yaw), q(o.scale.x), q(o.scale.y), q(o.nearD) * 1000 + q(o.farD)}; }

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

int main(int argc, char** argv) {
  const MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");

  // ---- registration: the real map matches; every damaged copy disables the site
  CHECK(bg::present(map), "real map must match");
  CHECK(!bg::present(MapData{}), "empty map");
  {
    MapData noSlip = map; std::erase_if(noSlip.ways, [](const Way& w) { return w.id == bg::kSlip; });
    CHECK(!bg::present(noSlip), "missing slip");
    MapData dup = map; for (const Way& w : map.ways) if (w.id == bg::kBoulevard) dup.ways.push_back(w);
    CHECK(!bg::present(dup), "duplicated boulevard");
    CHECK(!bg::present(mutate(map, bg::kSlip, [](Way& w) { w.pts[10].x += .3f; })), "moved slip node");
    CHECK(!bg::present(mutate(map, bg::kSlip, [](Way& w) { w.pts.pop_back(); })), "cropped slip");
    CHECK(!bg::present(mutate(map, bg::kBoulevard, [](Way& w) { w.tags["pearl:width"] = "10.2"; })), "widened boulevard");
    CHECK(!bg::present(mutate(map, bg::kBoulevard, [](Way& w) { w.pts[21].z -= .5f; })), "moved boulevard node");
    CHECK(!bg::present(mutate(map, bg::kLawn, [](Way& w) { w.closed = false; })), "opened lawn ring");
    CHECK(!bg::present(mutate(map, bg::kLawn, [](Way& w) { w.tags.erase("leisure"); })), "retagged lawn");
    CHECK(!bg::present(mutate(map, bg::kSlip, [](Way& w) { w.tags["oneway"] = "no"; })), "two-way slip");
  }
  // ---- frame sanity: the slip centreline maps to d = 0, the lawn lies to the right, the boulevard to the left
  {
    const Vec3 p = bg::point(200.f, 0.f); const bg::Frame f = bg::frame(p);
    CHECK(std::fabs(f.s - 200.f) < .01f && std::fabs(f.d) < .01f, "frame round trip %.3f %.3f", f.s, f.d);
    const Vec3 r = bg::point(200.f, 8.f);
    CHECK(bg::inLawn(r.x, r.z) && !bg::inLawn(bg::point(200.f, -8.f).x, bg::point(200.f, -8.f).z), "lawn on the right");
    CHECK(bg::bedTo() > 300.f && bg::bedTo() < 310.f, "taper station %.2f", bg::bedTo());
    for (float s = bg::kBedFrom; s <= bg::bedTo(); s += 5.f) {
      const float w = bg::bedInner() - bg::bedOuter(s);
      CHECK(w > 3.8f && w < 5.6f, "bed width %.2f at s %.1f", w, s);
    }
  }

  // ---- builds: real twice, a control that differs only in a tag Landscape never reads, and an empty map
  MapData control = mutate(map, bg::kSlip, [](Way& w) { w.tags["maxspeed"] = "60"; });
  CHECK(!bg::present(control), "control must disable the site");
  Build A, A2, C;
  build(map, A); build(map, A2); build(control, C);
  { Scene s; buildLandscape(s, MapData{}); CHECK(landscapeSolids().empty(), "empty map places nothing"); }

  // Repeatability: identical scenes, mesh for mesh and instance for instance.
  CHECK(A.scene.meshes.size() == A2.scene.meshes.size() && A.scene.objects.size() == A2.scene.objects.size(), "repeat sizes");
  if (A.scene.objects.size() == A2.scene.objects.size())
    for (size_t i = 0; i < A.scene.objects.size(); ++i)
      if (key(A.scene.objects[i], A.scene.objects[i].mesh) != key(A2.scene.objects[i], A2.scene.objects[i].mesh)) { CHECK(false, "repeat differs at %zu", i); break; }

  // Two private templates, appended last; every shared mesh id is unchanged.
  const size_t base = C.scene.meshes.size();
  CHECK(A.scene.meshes.size() == base + 2, "mesh count %zu vs %zu", A.scene.meshes.size(), base);
  // Only the far skyline chunks over the site can change, where palms and trees were added or removed.
  std::set<uint32_t> chunkIds;
  for (const auto& o : A.scene.objects) if (o.nearD >= 640) chunkIds.insert(o.mesh);
  size_t changed = 0;
  for (size_t i = 0; i < std::min(base, A.scene.meshes.size()); ++i)
    if (A.scene.meshes[i].v.size() != C.scene.meshes[i].v.size() || A.scene.meshes[i].i != C.scene.meshes[i].i) {
      ++changed;
      CHECK(chunkIds.count(uint32_t(i)), "shared mesh %zu changed", i);
    }
  CHECK(changed <= 8, "skyline chunks changed: %zu", changed);

  // ---- locality: removals are generic placements in the two zones; additions stay inside the site
  auto chunk = [](const Instance& o) { return o.nearD >= 640; };
  std::multiset<Key> ka, kc;
  for (const auto& o : A.scene.objects) if (!chunk(o)) ka.insert(key(o, o.mesh));
  for (const auto& o : C.scene.objects) if (!chunk(o)) kc.insert(key(o, o.mesh));
  std::vector<const Instance*> added;
  size_t removed = 0, removedTall = 0;
  for (const auto& o : C.scene.objects) {
    if (chunk(o) || ka.count(key(o, o.mesh))) continue;
    ++removed;
    CHECK(bg::replaced(o.p), "removed outside the zones at %.2f %.2f %.2f", o.p.x, o.p.y, o.p.z);
    const Mesh& m = C.scene.meshes[o.mesh];
    CHECK(!hasMat(m, Lamp), "removed a lamp at %.1f %.1f", o.p.x, o.p.z);
    if (o.nearD == 0 && hasMat(m, Bark)) ++removedTall;
  }
  for (const auto& o : A.scene.objects) if (!chunk(o) && !kc.count(key(o, o.mesh))) added.push_back(&o);

  const TerrainField field(map);
  std::vector<const Way*> roads;
  for (const Way& w : map.ways) if (!w.closed && w.get("pearl") == "road" && isDrivable(w)) {
    bool nearSite = false;
    for (Vec3 v : w.pts) if (v.x > -1300 && v.x < -840 && v.z > -480 && v.z < -140) nearSite = true;
    if (nearSite) roads.push_back(&w);
  }
  auto carriage = [&](Vec3 p) { float best = 1e30f; for (const Way* w : roads) best = std::min(best, edge(*w, p.x, p.z)); return best; };

  size_t bodies = 0, caps = 0, palms = 0, trees = 0, lowPieces = 0, ribbons = 0, hedges = 0;
  float lowEdge = 1e9f, canopyEdge = 1e9f, maxX = -1e9f;
  for (const Instance* o : added) {
    const Mesh& m = A.scene.meshes[o->mesh];
    const bg::Frame f = bg::frame(o->p);
    CHECK(f.s >= bg::kLawnFrom - 1 && f.s < bg::slipLength() && f.d > -12.f && f.d < 17.5f, "added outside the site %.1f %.1f", o->p.x, o->p.z);
    if (o->nearD > 0) continue;   // later bands repeat the same foot
    const bool bed = o->mesh >= base, tall = hasMat(m, Bark);
    if (bed) { o->mesh == base ? ++bodies : ++caps; }
    else if (!tall) { ++lowPieces; if (o->scale.z > 1.4f && o->scale.z < 1.5f) ++ribbons; }
    for (const Vertex& v : m.v) {
      const Vec3 w = world(*o, v.p);
      maxX = std::max(maxX, w.x);
      const bg::Frame g = bg::frame(w);
      CHECK(!(g.d < -bg::kSlipHalf && g.s > bg::bedTo() + .5f), "divider geometry in the taper at %.2f %.2f", w.x, w.z);
      if (!tall || w.y < bg::kLowCanopy) {
        const float e = carriage(w);
        if (tall) canopyEdge = std::min(canopyEdge, e); else lowEdge = std::min(lowEdge, e);
      }
    }
    if (bed) {   // seated on Terrain's divider, off Roads' paved strip on both sides
      CHECK(std::fabs(o->p.y - bg::kBase) < 1e-4f && field.kind(o->p.x, o->p.z) == Ground::Land &&
            std::fabs(field.height(o->p.x, o->p.z) - bg::kBase) < .02f, "bed seat at %.1f %.1f: %.3f", o->p.x, o->p.z, field.height(o->p.x, o->p.z));
    }
  }
  // Hedge count: the clipped hedge leaves carry V = -65536 per CONTRACT.md.
  for (const Instance* o : added) if (o->nearD == 0) {
    const Mesh& m = A.scene.meshes[o->mesh];
    if (o->mesh < base && !hasMat(m, Bark) && std::any_of(m.v.begin(), m.v.end(), [](const Vertex& v) { return v.mat == Leaves && v.v == -65536.f; })) ++hedges;
  }
  CHECK(maxX < bg::kBridgeX, "geometry at or past the bridge: %.2f", maxX);
  CHECK(lowEdge > 1.0f, "low planting or kerb within %.2f m of a lane edge", lowEdge);
  CHECK(canopyEdge > .3f, "trunk or low crown within %.2f m of a lane edge", canopyEdge);
  CHECK(bodies >= 20 && caps == 2, "bed pieces %zu caps %zu", bodies, caps);
  CHECK(hedges >= 60 && lowPieces >= 140, "hedges %zu low %zu", hedges, lowPieces);

  // ---- trunks: new stems clear every other solid, lamps keep their feet, palms stand on the lawn turf
  std::set<std::pair<long, long>> before;
  for (const auto& s : C.solids) before.insert({q(s.p.x), q(s.p.z)});
  size_t newStems = 0; float stemGap = 1e9f, stemRoad = 1e9f;
  for (const auto& s : A.solids) {
    if (before.count({q(s.p.x), q(s.p.z)})) continue;
    ++newStems;
    s.kind == LandscapeSolidKind::PalmTrunk ? ++palms : ++trees;
    for (const auto& t : A.solids) if (&s != &t) stemGap = std::min(stemGap, std::hypot(s.p.x - t.p.x, s.p.z - t.p.z) - s.radius - t.radius);
    stemRoad = std::min(stemRoad, carriage(s.p));
    if (s.kind == LandscapeSolidKind::PalmTrunk) {
      const bg::Frame f = bg::frame(s.p);
      CHECK(field.kind(s.p.x, s.p.z) == Ground::Grass && std::fabs(field.height(s.p.x, s.p.z) - s.p.y) < .01f, "palm seat %.1f %.1f", s.p.x, s.p.z);
      CHECK(!((f.s > 300 && f.s < 345) || (f.s > 362 && f.s < 418)), "palm in the tower gap at s %.1f", f.s);
    }
  }
  size_t lamps0 = 0, lampsA = 0;
  for (const auto& s : C.solids) if (s.kind == LandscapeSolidKind::Lamp) ++lamps0;
  for (const auto& s : A.solids) if (s.kind == LandscapeSolidKind::Lamp) ++lampsA;
  CHECK(lamps0 == lampsA, "lamp count %zu vs %zu", lampsA, lamps0);
  CHECK(palms >= 18 && trees >= 4, "palms %zu trees %zu", palms, trees);
  CHECK(newStems >= 22 && stemGap > 1.f && stemRoad > 2.5f, "stems %zu gap %.2f road %.2f", newStems, stemGap, stemRoad);

  // ---- budget: two small private meshes, the rest shared; total additional mesh data well under 600 KiB
  const long extra = long(A.stats.meshBytes) - long(C.stats.meshBytes);
  size_t privateBytes = 0;
  for (size_t i = base; i < A.scene.meshes.size(); ++i) privateBytes += A.scene.meshes[i].v.size() * sizeof(Vertex) + A.scene.meshes[i].i.size() * 4;
  CHECK(extra < 600 * 1024 && privateBytes < 64 * 1024, "mesh bytes +%ld (private %zu)", extra, privateBytes);
  const long instances = long(A.scene.objects.size()) - long(C.scene.objects.size());
  CHECK(instances > 0 && instances < 420, "instances +%ld", instances);
  // The layer-wide ceilings in LandscapeTest.cpp still hold with the site in place.
  CHECK(A.stats.instances <= 65000 && A.stats.meshBytes < 35u * 1048576u, "layer budget %zu instances %zu bytes", A.stats.instances, A.stats.meshBytes);

  // ---- load: the same site builds identically after an unrelated map and after the control
  { Build B; build(control, B); Build D; build(map, D);
    CHECK(D.scene.objects.size() == A.scene.objects.size() && D.stats.meshBytes == A.stats.meshBytes, "rebuild after control differs"); }

  std::printf("BoulevardGarden: %zu bed pieces, %zu caps, %zu palms, %zu trees, %zu hedge pieces, %zu low pieces (%zu ribbons). "
              "Removed %zu generic instances (%zu LOD0 stems). New stems %zu, stem gap %.2f m, to lane %.2f m. Low edge %.2f m, "
              "canopy edge %.2f m, east limit x %.2f. Mesh +%ld bytes (private %zu, layer %zu), instances +%ld (layer %zu), trees %zu->%zu palms %zu->%zu.\n",
              bodies, caps, palms, trees, hedges, lowPieces, ribbons, removed, removedTall, newStems, stemGap, stemRoad, lowEdge,
              canopyEdge, maxX, extra, privateBytes, A.stats.meshBytes, instances, A.stats.instances, C.stats.trees, A.stats.trees, C.stats.palms, A.stats.palms);
  if (failures) { std::printf("%d failure(s)\n", failures); return 1; }
  std::printf("PASS\n");
  return 0;
}
