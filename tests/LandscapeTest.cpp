// Landscape layer checks: template validity and atlas UV rule, budgets, placement against the real map, Street 201 key 1.
// Build: c++ -std=c++20 -O2 -Isrc tests/LandscapeTest.cpp src/Landscape*.cpp src/Map.cpp ; run from the repo root (tests/check-landscape.sh).
#include "Geo.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "World.hpp"
#include <chrono>
#include <cstdio>
#include <unordered_map>
#include <string>
using namespace pearl;
using namespace pearl::landscape;
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

// Finite, indexed, unit normals; Leaves: whole triangle either solid (u in [0,1]) or atlas (u in [2,3], v in [0,1]).
static void meshOk(const char* name, const Mesh& m, bool wantAtlas, bool wantSolidLeaf = false) {
  CHECK(!m.v.empty() && m.i.size() % 3 == 0, "%s empty or ragged", name);
  size_t bad = 0, mixed = 0, atlasTris = 0, solidTris = 0, outOfRange = 0;
  for (const Vertex& q : m.v) if (!std::isfinite(q.p.x + q.p.y + q.p.z + q.n.x + q.n.y + q.n.z + q.u + q.v) || std::fabs(length(q.n) - 1) > 1e-3f) bad++;
  for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
    const Vertex& a = m.v[m.i[k]]; const Vertex& b = m.v[m.i[k + 1]]; const Vertex& c = m.v[m.i[k + 2]];
    if (m.i[k] >= m.v.size() || m.i[k + 1] >= m.v.size() || m.i[k + 2] >= m.v.size()) { bad++; continue; }
    if (a.mat == Leaves) {
      auto at = [](float u) { return u >= 2 && u <= 3; };
      auto so = [](float u) { return u >= 0 && u <= 1; };
      bool aA = at(a.u) && at(b.u) && at(c.u), sS = so(a.u) && so(b.u) && so(c.u);
      if (aA) { atlasTris++; for (const Vertex* q : {&a, &b, &c}) if (q->v < 0.004f || q->v > 0.996f || q->u < 2.004f || q->u > 2.996f) outOfRange++; }
      else if (sS) solidTris++; else mixed++;
    }
  }
  CHECK(bad == 0, "%s: %zu bad vertices/indices", name, bad);
  CHECK(mixed == 0, "%s: %zu Leaves triangles mix atlas and solid UVs", name, mixed);
  CHECK(outOfRange == 0, "%s: %zu atlas UVs outside the quadrant inset", name, outOfRange);
  if (wantAtlas) CHECK(atlasTris > 4, "%s: expected cutout sprays", name);
  if (wantSolidLeaf) CHECK(solidTris > 0, "%s: expected solid leaf body", name);
}

int main(int argc, char** argv) {
  using clk = std::chrono::steady_clock;
  // --- templates
  size_t uniqueBytes = 0;
  auto bytes = [](const Mesh& m) { return m.v.size() * sizeof(Vertex) + m.i.size() * 4; };
  for (int v : {0, 4, 7, 9}) {
    TreeSpec s; s.seed = 40 + uint64_t(v); s.leaf = v == 7 ? Leaf::Sidra : Leaf::Ficus; s.cards = 470;
    size_t tris[3];
    for (int l = 0; l < 3; l++) { Mesh m = makeTree(s, l); meshOk("tree", m, true, true); tris[l] = m.i.size() / 3; uniqueBytes += bytes(m); }
    CHECK(tris[0] > 3500 && tris[0] < 9000, "tree LOD0 tris %zu", tris[0]);
    CHECK(tris[1] < tris[0] / 2 && tris[2] < tris[1], "tree LODs %zu %zu %zu must step down", tris[0], tris[1], tris[2]);
  }
  for (int v : {0, 2, 3}) {
    PalmSpec s; s.height = 5.f + 3.f * v; s.seed = 3 * uint64_t(v);
    Mesh a = makePalm(s, 0), b = makePalm(s, 1), c = makePalm(s, 2);
    meshOk("palm0", a, true, true); meshOk("palm1", b, true, true); meshOk("palm2", c, true, true);
    Vec3 lo, hi; Geo::bounds(a, lo, hi);
    CHECK(hi.y > s.height - 0.5f && hi.y < s.height + 5.f && lo.y < 0, "palm bounds y %.2f..%.2f", lo.y, hi.y);
    CHECK(a.i.size() / 3 < 6500 && b.i.size() < a.i.size() && c.i.size() < b.i.size(), "palm LOD triangles");
  }
  for (int l = 0; l < 3; l++) meshOk("hedge", makeHedge(2, 1.1f, 0.7f, 5, l), l < 2, true);
  for (int k = 0; k < 4; k++) for (int l = 0; l < 2; l++) meshOk("shrub", makeShrub(k, 3, l), true, true);
  for (int k = 0; k < 4; k++) meshOk("bed", makeBed(k, 2, 0), true, true);
  for (int k = 0; k < 3; k++) meshOk("tuft", makeTuft(k, 2), false, true);
  for (int k = 0; k < 3; k++) for (int l = 0; l < 2; l++) {
    Mesh m = makeLantern(k, l); meshOk("lantern", m, false);
    Vec3 lo, hi; Geo::bounds(m, lo, hi);
    CHECK(hi.y > 3.2f && hi.y < 7.2f && lo.y < 0.01f, "lantern %d lod %d height %.2f", k, l, hi.y);
    if (k == 2) CHECK(hi.x > 1.0f && lo.x < -1.0f, "twin arms must span both sides: %.2f..%.2f", lo.x, hi.x);
    if (k < 2) CHECK(std::fabs(hi.x) < 0.4f && std::fabs(lo.x) < 0.4f, "single lantern is slender");
  }
  for (int k = 0; k < 2; k++) { Mesh m = makeBench(k); meshOk("bench", m, false); Vec3 lo, hi; Geo::bounds(m, lo, hi); CHECK(hi.x - lo.x > 1.5f && hi.x - lo.x < 2.1f, "bench length %.2f", hi.x - lo.x); }
  { std::string e = Geo::validate(makeLantern(0, 0)); CHECK(e.empty(), "lantern validate: %s", e.c_str()); }
  { Mesh m; appendFarTree(m, {1, 0, 2}, 4.f, 4.f, 3.f, 0.5f, {0.8f, 0.9f, 0.7f}, Leaf::Ficus); appendFarTree(m, {9, 0, -3}, 3.f, 3.f, 2.f, 1.5f, {0.8f, 0.9f, 0.7f}, Leaf::Sidra); meshOk("farTree", m, true, true); CHECK(m.i.size() / 3 < 160, "far crowns must stay tiny (%zu tris for two)", m.i.size() / 3); }
  { Mesh m; appendFarPalm(m, {1, 0, 2}, 8.f, 0.5f, {1, 1, 1}); meshOk("farPalm", m, true, false); CHECK(m.i.size() / 3 < 80, "far palm tris %zu", m.i.size() / 3); }
  { Mesh a = makeTree(TreeSpec{}, 0), b = makeTree(TreeSpec{}, 0); CHECK(a.v.size() == b.v.size() && a.v[100].p.x == b.v[100].p.x, "deterministic trees"); }
  { TreeSpec s1, s2; s2.seed = 99; Mesh a = makeTree(s1, 0), b = makeTree(s2, 0); CHECK(a.v.size() != b.v.size() || a.v[300].p.x != b.v[300].p.x, "seeds must differ"); }

  // --- real map
  std::string path = argc > 1 ? argv[1] : "assets/pearl.map";
  MapData map = loadMap(path);
  auto t0 = clk::now();
  Scene scene; size_t m0 = scene.meshes.size();
  buildLandscape(scene, map);
  double sec = std::chrono::duration<double>(clk::now() - t0).count();
  const LandscapeStats& st = landscapeStats();
  std::printf("landscape: %.1fs meshes %zu instances %zu verts %zu tris %zu bytes %.1f MB | trees %zu palms %zu hedge segs %zu shrubs %zu beds %zu tufts %zu lamps %zu benches %zu chunks %zu key1 %zu rejected %zu\n",
              sec, st.meshes, st.instances, st.vertices, st.triangles, st.meshBytes / 1048576.0, st.trees, st.palms, st.hedgeRuns, st.shrubs, st.beds, st.tufts, st.lamps, st.benches, st.chunkMeshes, st.key1Items, st.rejected);
  CHECK(st.instances > 5000 && st.instances <= 65000, "instances %zu outside budget", st.instances);
  CHECK(st.meshBytes < 35u * 1048576u, "unique mesh data %.1f MB over 35 MB", st.meshBytes / 1048576.0);
  CHECK(st.trees > 500 && st.palms > 300 && st.lamps > 500 && st.hedgeRuns > 100 && st.benches > 5, "too few placements");
  CHECK(sec < 60.0, "build took %.1fs", sec);
  (void)uniqueBytes;
  size_t farBad = 0;
  for (const Instance& i : scene.objects) {
    CHECK(i.mesh >= m0 && i.mesh < scene.meshes.size(), "instance mesh %u out of range", i.mesh);
    if (!(i.farD > i.nearD)) farBad++;
    if (!std::isfinite(i.p.x + i.p.y + i.p.z + i.yaw)) farBad++;
  }
  CHECK(farBad == 0, "%zu instances with bad distance band or transform", farBad);
  // all instances' LOD bands must reach the horizon for trees: the farthest band ends beyond 3 km
  float maxFar = 0; for (const Instance& i : scene.objects) maxFar = std::max(maxFar, i.farD);
  CHECK(maxFar >= 3000, "distant LOD must reach the horizon, got %.0f", maxFar);

  // placement invariants against the real roads, buildings, parking and water (every full-detail instance origin)
  struct RSeg { Vec3 a, b; float half; bool bridge; };
  std::vector<RSeg> rsegs; std::vector<const Way*> blds, waters, parks;
  for (const Way& w : map.ways) {
    std::string k = w.get("pearl");
    if (k == "road" && isDrivable(w) && !isTunnel(w)) for (size_t i = 0; i + 1 < w.pts.size(); i++) rsegs.push_back({w.pts[i], w.pts[i + 1], roadHalfWidth(w), isBridge(w)});
    else if (k == "building" && w.closed && tagFloat(w, "pearl:min_height", 0) <= 2.5f) blds.push_back(&w);
    else if (k == "water" && w.closed) waters.push_back(&w);
    else if (k == "area" && w.closed && w.get("amenity") == "parking") parks.push_back(&w);
  }
  std::unordered_map<int64_t, std::vector<int>> rgrid; const float rcs = 48;
  auto rkey = [&](int ix, int iz) { return (int64_t(ix) + 10000) * 100003 + iz; };
  for (size_t i = 0; i < rsegs.size(); i++) {
    float m = rsegs[i].half + 1;
    for (int ix = int(std::floor((std::min(rsegs[i].a.x, rsegs[i].b.x) - m) / rcs)); ix <= int(std::floor((std::max(rsegs[i].a.x, rsegs[i].b.x) + m) / rcs)); ix++)
      for (int iz = int(std::floor((std::min(rsegs[i].a.z, rsegs[i].b.z) - m) / rcs)); iz <= int(std::floor((std::max(rsegs[i].a.z, rsegs[i].b.z) + m) / rcs)); iz++) rgrid[rkey(ix, iz)].push_back(int(i));
  }
  auto onCarriageway = [&](float x, float z, float margin) {
    auto it = rgrid.find(rkey(int(std::floor(x / rcs)), int(std::floor(z / rcs)))); if (it == rgrid.end()) return false;
    for (int i : it->second) {
      const RSeg& s = rsegs[size_t(i)]; float dx = s.b.x - s.a.x, dz = s.b.z - s.a.z, l2 = dx * dx + dz * dz;
      float t = l2 > 0 ? std::clamp(((x - s.a.x) * dx + (z - s.a.z) * dz) / l2, 0.f, 1.f) : 0.f;
      if (std::hypot(x - (s.a.x + dx * t), z - (s.a.z + dz * t)) < s.half - margin) return true;
    }
    return false;
  };
  std::vector<Vec3> cross;
  for (const Way& w : map.ways) { if (w.get("pearl") == "point" && w.get("highway") == "crossing" && !w.pts.empty()) cross.push_back(w.pts[0]); if (w.get("pearl") == "path" && w.get("footway") == "crossing") for (Vec3 p : w.pts) cross.push_back(p); }
  size_t nearCrossing = 0;
  size_t onRoad = 0, inBuilding = 0, inWater = 0, offLand = 0, inParking = 0, n = 0, inPortal = 0;
  for (const Instance& i : scene.objects) {
    if (i.nearD != 0) continue;
    n++;
    float x = i.p.x, z = i.p.z;
    if (onCarriageway(x, z, 0.05f)) onRoad++;
    for (Vec3 c : cross) if (std::hypot(x - c.x, z - c.z) < 2.5f) { nearCrossing++; break; }
    for (const Way* b : blds) if (pointInRing(b->pts, x, z)) { inBuilding++; break; }
    for (const Way* b : waters) if (pointInRing(b->pts, x, z)) { inWater++; break; }
    for (const Way* b : parks) if (pointInRing(b->pts, x, z)) { inParking++; break; }
    if (!isLand(map, x, z)) offLand++;
  }
  for (const LandscapeSolid& s : landscapeSolids()) {   // tall plants stay out of the gateway-tower portal capsule
    if (s.kind != LandscapeSolidKind::Trunk && s.kind != LandscapeSolidKind::PalmTrunk) continue;
    float ax = -1686, az = -302, bx = -1701, bz = -149, dx = bx - ax, dz = bz - az;
    float t = std::clamp(((s.p.x - ax) * dx + (s.p.z - az) * dz) / (dx * dx + dz * dz), 0.f, 1.f);
    if (std::hypot(s.p.x - (ax + dx * t), s.p.z - (az + dz * t)) < 40.f) inPortal++;
  }
  std::printf("full-detail instances %zu: on carriageway %zu, in building %zu, in parking %zu, in water %zu, off land %zu; trunks in portal capsule %zu, within 2.5 m of a crossing %zu\n", n, onRoad, inBuilding, inParking, inWater, offLand, inPortal, nearCrossing);
  CHECK(n > 10000, "instances %zu", n);
  CHECK(onRoad * 400 <= n, "%zu of %zu instances stand on a carriageway", onRoad, n);
  CHECK(inBuilding * 500 <= n, "%zu inside buildings", inBuilding);
  CHECK(inParking * 400 <= n, "%zu inside parking areas", inParking);
  CHECK(inWater == 0, "%zu in water", inWater);
  CHECK(offLand * 500 <= n, "%zu off land", offLand);
  CHECK(nearCrossing * 100 <= n, "%zu of %zu plants and poles within 2.5 m of a pedestrian crossing", nearCrossing, n);
  CHECK(inPortal == 0, "%zu trunks inside the portal sightline", inPortal);

  // --- key 1, Street 201 northbound from the spawn
  {
    const float cx = -382.65f, cz = -770.0f;
    size_t lampsL = 0, lampsR = 0, palmsR = 0, treesR = 0, treesLeftBlocking = 0, hedgesL = 0;
    Vec3 dir = unit(Vec3{-0.07f, 0, -1});   // northbound, roughly along the carriageway there
    Vec3 rt{-dir.z, 0, dir.x};
    for (const Instance& i : scene.objects) {
      Vec3 d = i.p - Vec3{cx, 0, cz}; float s = dot(d, dir), lat = dot(d, rt);
      if (s < 0 || s > 70 || std::fabs(lat) > 40) continue;
      const Mesh& m = scene.meshes[i.mesh]; (void)m;
    }
    for (const Instance& i : scene.objects) {
      if (i.nearD != 0) continue;
      Vec3 d = i.p - Vec3{cx, 0, cz}; float s = dot(d, dir), lat = dot(d, rt);
      if (s < 0 || s > 85 || std::fabs(lat) > 40) continue;
      const Mesh& m = scene.meshes[i.mesh]; Vec3 lo, hi; Geo::bounds(m, lo, hi);
      float h = hi.y * i.scale.y;
      bool lamp = h > 3.0f && h < 5.3f && (hi.x - lo.x) < 0.8f;
      bool palm = h > 4.8f && h < 14.5f && (hi.x - lo.x) > 3.0f && (hi.x - lo.x) < 11 && m.v.size() < 12000 && hi.y > 0 && lo.y < -0.2f && m.v.size() > 1500 && h > 5.f && (hi.z - lo.z) < 11 && false;
      (void)palm;
      if (lamp) { (lat > 0 ? lampsR : lampsL)++; }
      else if (h > 4.f && h < 15.f && (hi.x - lo.x) < 14) { if (lat > 3.5f) { treesR++; } else if (lat < -3.5f && s > 4) treesLeftBlocking++; }
      else if (h > 0.5f && h < 1.7f && (hi.x - lo.x) > 1.8f && (hi.x - lo.x) < 3.2f && lat < -3.5f) hedgesL++;
    }
    (void)palmsR;
    std::printf("key1 s 0..85: lamps left %zu right %zu, tall plants right %zu, tall plants left of road %zu, hedge segments left %zu\n", lampsL, lampsR, treesR, treesLeftBlocking, hedgesL);
    CHECK(lampsR >= 3 && lampsL >= 2, "key 1 needs lanterns on both verges (L %zu R %zu)", lampsL, lampsR);
    CHECK(treesR >= 8, "key 1 needs the row of palms and park trees on the right (%zu)", treesR);
    CHECK(treesLeftBlocking == 0, "key 1 left of the carriageway must keep the palazzo sightline clear (%zu)", treesLeftBlocking);
    CHECK(hedgesL >= 6, "key 1 needs clipped hedges on the left (%zu)", hedgesL);
  }
  // --- parked cars: items keep clear of supplied car centres
  {
    std::vector<Vec3> cars; for (const LandscapeSolid& s : landscapeSolids()) if (s.kind == LandscapeSolidKind::Lamp) cars.push_back(s.p + Vec3{1.0f, 0, 0.5f});
    cars.resize(std::min<size_t>(cars.size(), 400));
    Scene s3; landscapeAvoid(cars); buildLandscape(s3, map);
    size_t hits = 0; for (const LandscapeSolid& q : landscapeSolids()) for (Vec3 c : cars) if (std::hypot(q.p.x - c.x, q.p.z - c.z) < 1.9f) { hits++; break; }
    CHECK(hits == 0, "%zu solids within 1.9 m of supplied car centres", hits);
    Scene s4; buildLandscape(s4, map);   // the avoid list is consumed by one build
    CHECK(s4.objects.size() == scene.objects.size(), "avoid list must not leak into the next build");
  }
  // --- determinism
  { Scene s2; buildLandscape(s2, map); CHECK(s2.objects.size() == scene.objects.size() && s2.meshes.size() == scene.meshes.size(), "second build differs"); 
    bool same = true; for (size_t i = 0; i < scene.objects.size() && same; i += 97) same = scene.objects[i].p.x == s2.objects[i].p.x && scene.objects[i].yaw == s2.objects[i].yaw;
    CHECK(same, "landscape not deterministic"); }
  std::printf("%d checks, %d failures\n", checks, fails);
  return fails ? 1 : 0;
}
