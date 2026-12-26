// Medina Centrale restaurant walk (docs/MedinaLife.md): terraces, diners and walkers on the real map over Terrain, Roads,
// Districts, Landmarks and Landscape, built through streetlife::buildStats as in the app. Portable C++26; lane: test (Linux).
#include "StreetLife.hpp"
#include "MedinaLife.hpp"
#include "Roads.hpp"
#include "World.hpp"
#include "Map.hpp"
#include <chrono>
#include <cstdio>
#include <map>
#include <set>
using namespace pearl;
namespace pearl { void buildSigns(Scene&, const MapData&) {} }   // owned by the Signs worker; no-op here only
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
struct Track { const char* name; Vec3 eye0, at0, eye1, at1; float fovDeg; int minItems; };
int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  Scene sc;
  buildTerrain(sc, map); buildRoads(sc, map); buildDistricts(sc, map); buildLandmarks(sc, map); buildLandscape(sc, map);
  std::vector<Instance> prior(sc.objects.begin(), sc.objects.end());
  std::vector<Mesh> priorMeshes(sc.meshes.begin(), sc.meshes.end());
  RoadFootprint fp(map);
  auto t0 = std::chrono::steady_clock::now();
  streetlife::Stats sl = streetlife::buildStats(sc, map);
  double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  for (auto& n : sl.notes) { std::printf("streetlife note: %s\n", n.c_str()); CHECK(n.rfind("medina:", 0) != 0, "medina note: %s", n.c_str()); }
  const auto& items = medina::items();
  const auto& discs = medina::discs();
  std::map<medina::Kind, int> count; for (auto& it : items) count[it.kind]++;
  using K = medina::Kind;
  std::printf("streetlife build %.0f ms; medina: %zu items, %d sets, %d diners, %d parasols, %d planters, %d potted trees, %d menus, %d heaters, %d waiters, %d host stands, %zu walkers, %zu standers\n",
              ms, items.size(), count[K::Set], count[K::Diner], count[K::Parasol], count[K::Planter], count[K::PotTree], count[K::Menu], count[K::Heater], count[K::Waiter], count[K::Host],
              medina::walkers().size(), medina::standers().size());
  CHECK(count[K::Set] >= 16 && count[K::Diner] >= 12 && count[K::Parasol] >= 2 && count[K::Planter] >= 3 && count[K::PotTree] >= 3 && count[K::Menu] >= 2 &&
        count[K::Heater] >= 2 && count[K::Waiter] >= 1 && medina::walkers().size() >= 6, "too little life on the restaurant walk");
  std::set<int> variants; for (auto& it : items) if (it.kind == K::Set) variants.insert(it.variant);
  CHECK(variants.size() >= 6, "only %zu table set designs in use", variants.size());
  std::set<int> dOutfits; for (auto& it : items) if (it.kind == K::Diner) dOutfits.insert(it.variant);
  CHECK(dOutfits.size() >= 4, "only %zu diner outfits", dOutfits.size());

  // stand-alone rebuild on the prior layers: stats, mesh validity, budgets, determinism
  Scene s2; s2.objects = prior; s2.meshes = priorMeshes;
  std::vector<medina::Item> a = items;
  medina::Stats st = medina::build(s2, map, fp);
  const auto& b = medina::items();
  bool same = a.size() == b.size(); for (size_t i = 0; same && i < a.size(); i++) same = a[i].p.x == b[i].p.x && a[i].p.z == b[i].p.z && a[i].kind == b[i].kind;
  CHECK(same, "rebuild differs");
  std::printf("medina: %zu meshes, %zu instances, %zu tris, %.2f MB unique, %zu placements rejected\n", st.meshes, st.instances, st.triangles, st.bytes / 1048576.0, st.rejected);
  for (auto& n : st.notes) CHECK(false, "note: %s", n.c_str());
  for (size_t i = priorMeshes.size(); i < s2.meshes.size(); i++) {
    std::string e = Geo::validate(s2.meshes[i]); CHECK(e.empty(), "medina mesh %zu: %s", i - priorMeshes.size(), e.c_str());
    for (auto& v : s2.meshes[i].v) if (v.mat == Leaves || v.mat == Sign || v.mat == Facade) { CHECK(false, "mesh %zu uses an atlas material", i); break; }
  }
  CHECK(st.bytes <= 6u * 1048576u, "unique geometry %.2f MB over 6 MiB", st.bytes / 1048576.0);
  CHECK(st.instances <= 700, "%zu instances over 700", st.instances);
  for (const Instance& o : s2.objects) if (&o >= &s2.objects[prior.size()]) CHECK(o.farD <= 600 && o.p.x > 80 && o.p.x < 125 && o.p.z > 190 && o.p.z < 262, "instance outside the walk or unbounded LOD");

  // footprints: dry, outside buildings, off the carriageway and the kerbside pavement, apart, clear of trunks and lamp posts
  std::vector<std::vector<Vec3>> bld;
  for (const Way& w : map.ways) { std::string k = w.get("pearl"); if (w.closed && (k == "building" || k == "buildingpart")) bld.push_back(w.pts); }
  size_t inB = 0, road = 0, paved = 0, trunk = 0;
  for (const auto& d : discs) {
    for (int k = 0; k <= 8; k++) {
      float an = 6.2832f * k / 8, r = k == 8 ? 0 : d.r; float x = d.x + r * std::cos(an), z = d.z + r * std::sin(an);
      bool in = false; for (auto& ring : bld) if (pointInRing(ring, x, z)) { in = true; break; }
      if (in) { inB++; break; }
      if (fp.onCarriageway(x, z, 0)) { road++; break; }
      if (fp.onPaved(x, z, 0)) { paved++; break; }
    }
    for (const Instance& in : prior) {
      if (std::fabs(in.p.x - d.x) > 3 || std::fabs(in.p.z - d.z) > 3 || in.nearD > 60) continue;
      Vec3 lo, hi; Geo::bounds(priorMeshes[in.mesh], lo, hi);
      if (hi.y * in.scale.y > 3.f && hi.x - lo.x < 30 && std::hypot(in.p.x - d.x, in.p.z - d.z) < d.r + 0.15f) trunk++;
    }
  }
  size_t overlap = 0;
  for (size_t i = 0; i < items.size(); i++) for (size_t j = i + 1; j < items.size(); j++) {
    const auto &p = items[i], &q = items[j];
    if (p.kind == K::Diner || q.kind == K::Diner || p.kind == K::Parasol || q.kind == K::Parasol) continue;   // diners sit in their chairs, poles in their tables
    if (std::hypot(p.p.x - q.p.x, p.p.z - q.p.z) < 0.25f) overlap++;
  }
  std::printf("footprints: %zu discs, %zu in buildings, %zu on carriageway, %zu on kerbside pavement, %zu on trunks or posts, %zu coincident items\n", discs.size(), inB, road, paved, trunk, overlap);
  CHECK(inB == 0 && road == 0 && paved == 0 && trunk == 0 && overlap == 0, "footprint conflicts");
  // the clear walk and the plaza footway keep 1.2 m each side of the centre line
  for (const auto& p : medina::paths()) for (size_t i = 1; i < p.pts.size(); i++) for (float t = 0; t <= 1; t += 0.02f) {
    Vec3 q = p.pts[i - 1] + (p.pts[i] - p.pts[i - 1]) * t;
    CHECK(!medina::blocked(q.x, q.z, 1.2f), "walk blocked at (%.1f, %.1f)", q.x, q.z);
  }
  // film tracks: nothing within 1.6 m of the eye path, no canopy within 4 m; terraces in shot
  const Track tracks[] = {{"townA", {86.1f, 1.67f, 210}, {95.5f, 2.62f, 230}, {87.4f, 1.71f, 222}, {95.3f, 2.5f, 238}, 37, 10},
                          {"townB", {85.3f, 1.9f, 209}, {95, 2.1f, 227}, {87.9f, 2.21f, 222}, {95.6f, 2.27f, 240}, 38, 10},
                          {"townC", {88.44f, 1.95f, 255}, {92, 3.14f, 230}, {87.8f, 1.65f, 246}, {90.48f, 3.46f, 220}, 37, 6}};
  for (const Track& tr : tracks) {
    size_t worstTri = 0; int minIn = 1 << 30;
    for (float u = 0; u <= 1.001f; u += 0.1f) {
      Vec3 eye = tr.eye0 + (tr.eye1 - tr.eye0) * u, tgt = tr.at0 + (tr.at1 - tr.at0) * u;
      for (auto& it : items) { float d = std::hypot(it.p.x - eye.x, it.p.z - eye.z);
        CHECK(d > it.r + (it.kind == K::Parasol ? 1.9f : 1.0f), "%s: %d item %.1f m from the eye", tr.name, int(it.kind), d); }
      Vec3 f = unit(tgt - eye), r = unit(cross(f, Vec3{0, 1, 0})), up = cross(r, f);
      float tv = std::tan(tr.fovDeg * 0.0087266f), th = tv * 16.f / 9.f;
      auto inView = [&](Vec3 p, float rad) { Vec3 d = p - eye; float z = dot(d, f); if (z < -rad) return false; return std::fabs(dot(d, r)) <= z * th + rad * 1.2f && std::fabs(dot(d, up)) <= z * tv + rad * 1.2f; };
      int n = 0; for (auto& it : items) if (it.kind == K::Set && inView(it.p + Vec3{0, 0.8f, 0}, 0.3f)) n++;
      size_t tri = 0;
      for (size_t i = prior.size(); i < s2.objects.size(); i++) {
        const Instance& o = s2.objects[i]; Vec3 lo, hi; Geo::bounds(s2.meshes[o.mesh], lo, hi); float rad = length(hi - lo) * 0.5f;
        float d = length(o.p - eye); if (d < o.nearD || d >= o.farD || !inView(o.p + (lo + hi) * 0.5f, rad)) continue;
        tri += s2.meshes[o.mesh].i.size() / 3;
      }
      worstTri = std::max(worstTri, tri); minIn = std::min(minIn, n);
    }
    std::printf("track %-6s at least %2d table sets in shot, at most %6zu medina triangles\n", tr.name, minIn, worstTri);
    CHECK(minIn >= tr.minItems, "%s: only %d table sets in shot", tr.name, minIn);
    CHECK(worstTri < 160000, "%s: %zu triangles", tr.name, worstTri);
  }
  // walkers: survive the sweep, stay on walkable ground and keep off the furniture for four minutes
  size_t seen = 0, close = 0, bad = 0; std::set<std::pair<int, int>> who;
  for (float t = 0; t < 240; t += 0.1f) {
    for (const auto& body : streetlife::people(t)) {
      if (body.pelvis.x < 85 || body.pelvis.x > 120 || body.pelvis.z < 195 || body.pelvis.z > 258) continue;
      seen++; who.insert({body.route, body.outfit});
      for (const auto& d : discs) if (std::hypot(d.x - body.pelvis.x, d.z - body.pelvis.z) < d.r + 0.2f) { close++; break; }
      if (fp.onCarriageway(body.pelvis.x, body.pelvis.z, 0)) bad++;
      for (auto& ring : bld) if (pointInRing(ring, body.pelvis.x, body.pelvis.z)) { bad++; break; }
    }
  }
  std::printf("walk: %zu body samples on the walk, %zu distinct walkers or standers, %zu within 0.2 m of furniture, %zu off walkable ground\n", seen, who.size(), close, bad);
  CHECK(who.size() >= 8, "only %zu people on the restaurant walk", who.size());
  CHECK(close == 0 && bad == 0, "walkers through furniture or buildings");
  if (fails) { std::printf("check-medina: %d failure(s)\n", fails); return 1; }
  std::printf("check-medina: ok\n");
  return 0;
}
