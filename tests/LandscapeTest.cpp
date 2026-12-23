// Landscape layer checks: template validity and atlas UV rule, budgets, placement against the real map, Street 201 key 1.
// Build: c++ -std=c++23 -O2 -Isrc tests/LandscapeTest.cpp src/Landscape*.cpp src/{Map,Motion}.cpp ; run from the repo root (tests/check-landscape.sh).
#include "FashtPalms.hpp"
#include "Geo.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include "MotionRoad.hpp"
#include "World.hpp"
#include "AbrajLandscape.hpp"
#include "GatewayPoles.hpp"
#include <chrono>
#include <cstdio>
#include <unordered_map>
#include <string>
using namespace pearl;
using namespace pearl::landscape;
static int fails = 0, checks = 0;
// Smallest gap between a parked car body and a planted trunk, pole or bench on the shipped map, metres.
constexpr float kParkedClearance = 0.f;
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
    bool fan = s.height >= 10.5f || (s.height >= 7.f && s.seed % 3 == 1);   // fan palms carry solid blade segments, date palms cutout fronds (tests/CanopyTest.cpp)
    meshOk("palm0", a, !fan, true); meshOk("palm1", b, !fan, true); meshOk("palm2", c, !fan, true);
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
  for (int k = 3; k <= 4; k++) {   // tall swan-neck boulevard lamps: single arm to -x, double both ways, banner brackets on +x
    Mesh a = makeLantern(k, 0), b = makeLantern(k, 1); meshOk("swan0", a, false); meshOk("swan1", b, false);
    Vec3 lo, hi; Geo::bounds(a, lo, hi);
    CHECK(hi.y > 8.6f && hi.y < 10.5f && lo.y < 0.01f, "swan lamp %d height %.2f", k, hi.y);
    CHECK(lo.x < -1.1f && (k == 3 ? hi.x < 0.9f : hi.x > 1.1f), "swan lamp %d arm span %.2f..%.2f", k, lo.x, hi.x);
    CHECK(hi.z - lo.z < 0.6f, "swan lamp %d stays in its plane (%.2f)", k, hi.z - lo.z);
    CHECK(b.i.size() * 2 < a.i.size(), "swan lamp %d LOD1 must be lighter", k);
  }
  {   // Abraj entrance templates: cone topiary, flower ribbon, dressed double swan-neck (banner + Qatar flag on +x)
    for (int l = 0; l < 2; l++) {
      Mesh c = makeConeTopiary(3.3f, 0.72f, 32, l), r = makeFlowerRibbon(l, 61, l), d = makeDressedLamp(l), h = makeBoxHedge(2.0f, 1.0f, 1.1f, 940, l);
      meshOk("cone", c, true, true); meshOk("boxHedge", h, true, true);
      { Vec3 lo, hi; Geo::bounds(h, lo, hi); CHECK(hi.y > 0.98f && hi.y < 1.06f && hi.z - lo.z < 1.25f && hi.x - lo.x < 2.2f, "box hedge stays clipped: %.2f tall %.2f wide %.2f long", hi.y, hi.z - lo.z, hi.x - lo.x);
        std::string e = Geo::validate(h); CHECK(e.empty(), "box hedge validate: %s", e.c_str()); } meshOk("ribbon", r, false, true); meshOk("dressedLamp", d, false);
      Vec3 lo, hi; Geo::bounds(c, lo, hi);
      CHECK(hi.y > 3.1f && hi.y < 3.5f && hi.x - lo.x < 1.9f && lo.y < 0, "cone topiary %.2f tall, %.2f wide", hi.y, hi.x - lo.x);
      Geo::bounds(r, lo, hi);
      CHECK(hi.x - lo.x < 2.1f && hi.z - lo.z < 0.5f && hi.y < 0.3f, "flower ribbon stays a thin low strip (%.2f x %.2f x %.2f)", hi.x - lo.x, hi.z - lo.z, hi.y);
      Geo::bounds(d, lo, hi);
      CHECK(hi.y > 8.6f && hi.y < 10.5f && hi.z - lo.z < 0.6f, "dressed lamp height %.2f depth %.2f", hi.y, hi.z - lo.z);
      size_t sign = 0, cloth = 0, signBadUV = 0, maroon = 0, white = 0;
      float signLo = 99, signHi = 0, clothLo = 99;
      for (const Vertex& v : d.v) {
        if (v.mat == Sign) { sign++; signLo = std::min(signLo, v.p.y); signHi = std::max(signHi, v.p.y); if (v.u < 0 || v.u > 1 || v.v < 0 || v.v > 1 || v.p.x < 0.04f) signBadUV++; }
        if (v.mat == Cloth) { cloth++; clothLo = std::min(clothLo, v.p.y); if (v.c.x > 0.9f && v.c.z > 0.9f) white++; else if (v.c.x > 0.45f && v.c.y < 0.15f) maroon++; }
      }
      CHECK(sign > 3 && signBadUV == 0 && signLo > 2.2f && signHi < 4.7f, "banner: %zu Sign verts, %zu outside plain UVs or the +x side, %.2f..%.2f m", sign, signBadUV, signLo, signHi);
      CHECK(cloth > 10 && white > 3 && maroon > 3 && clothLo > signHi, "Qatar flag above the banner (%zu verts, %zu white, %zu maroon, %.2f > %.2f)", cloth, white, maroon, clothLo, signHi);
      if (l == 0) {
        size_t th = h.i.size() / 3, tc = c.i.size() / 3, tr = r.i.size() / 3, td = d.i.size() / 3, tl = makeLantern(4, 0).i.size() / 3;
        std::printf("abraj templates LOD0: box hedge %zu tris, cone %zu tris, ribbon %zu, dressed lamp %zu (+%zu over the plain double swan-neck)\n", th, tc, tr, td, td - tl);
        CHECK(th < 700 && tc < 1800 && tr < 900 && td - tl < 400, "abraj template budget: hedge %zu cone %zu ribbon %zu dressing %zu", th, tc, tr, td - tl);
      }
    }
  }
  {   // Abraj wave 13 templates on the bed: same footprints, warm green body with fine solid leaf grain, no near-black leaves
    for (int l = 0; l < 2; l++) {
      Mesh h = makeAbrajHedge(2.0f, 1.0f, 1.1f, 940, l), ih = makeAbrajHedge(2.0f, 0.75f, 0.9f, 950, l), c = makeAbrajCone(abrajscape::coneHiH, abrajscape::coneHiR, 32, l), r = makeAbrajRibbon(l, 61, l);
      meshOk("abrajHedge", h, l == 0, true); meshOk("abrajIslandHedge", ih, l == 0, true); meshOk("abrajCone", c, l == 0, true); meshOk("abrajRibbon", r, false, true);
      for (const Mesh* m : {&h, &ih, &c, &r}) { std::string e = Geo::validate(*m); CHECK(e.empty(), "abraj template validate: %s", e.c_str()); }
      Vec3 lo, hi; Geo::bounds(h, lo, hi);
      CHECK(hi.y > 0.98f && hi.y < 1.06f && hi.z - lo.z < 1.25f && hi.x - lo.x < 2.2f && hi.x - lo.x > 1.8f, "abraj hedge stays clipped: %.2f tall %.2f wide %.2f long", hi.y, hi.z - lo.z, hi.x - lo.x);
      Geo::bounds(c, lo, hi);
      CHECK(hi.y > 3.0f && hi.y < 3.3f && hi.x - lo.x < 1.7f && lo.y < 0, "abraj cone %.2f tall %.2f wide", hi.y, hi.x - lo.x);
      Geo::bounds(r, lo, hi);
      CHECK(hi.x - lo.x < 2.1f && hi.z - lo.z < 0.5f && hi.y < 0.2f, "abraj ribbon stays a thin low strip (%.2f x %.2f x %.2f)", hi.x - lo.x, hi.z - lo.z, hi.y);
      for (const Mesh* m : {&h, &c}) {   // solid leaf albedo: warm mid green, nothing near black (the old cuboids read black)
        size_t n = 0, dark = 0; double g = 0;
        for (const Vertex& q : m->v) if (q.mat == Leaves && q.u <= 1.f) { n++; g += q.c.y; if (q.c.y < 0.12f) dark++; CHECK(q.c.x > q.c.z, "abraj leaf albedo must stay warm"); }
        CHECK(n > 0 && g / double(n) > 0.24 && g / double(n) < 0.45 && dark * 20 < n, "abraj clipped green: mean G %.3f, %zu of %zu near black", n ? g / double(n) : 0., dark, n);
      }
      size_t blooms[4] = {0, 0, 0, 0};   // red, white, pink/magenta, green ground cover
      for (const Vertex& q : r.v) if (q.mat == Leaves) { if (q.c.x > 0.85f && q.c.y > 0.85f) blooms[1]++; else if (q.c.x > 0.6f && q.c.y < 0.12f) blooms[0]++; else if (q.c.x > 0.6f || (q.c.x > 0.5f && q.c.z > 0.3f)) blooms[2]++; else if (q.c.y > q.c.x) blooms[3]++; }
      CHECK((blooms[0] + blooms[2]) > 10 && blooms[1] > 10 && blooms[3] > 20, "abraj ribbon: %zu red, %zu white, %zu pink, %zu ground-cover verts", blooms[0], blooms[1], blooms[2], blooms[3]);
      if (l == 0) {
        size_t th = h.i.size() / 3, tc = c.i.size() / 3, tr = r.i.size() / 3;
        std::printf("abraj wave 13 templates LOD0: hedge %zu tris, cone %zu, ribbon %zu\n", th, tc, tr);
        CHECK(th < 900 && tc < 1400 && tr < 900, "abraj wave 13 template budget: hedge %zu cone %zu ribbon %zu", th, tc, tr);
      }
    }
  }
  {   // pruned park tree: foliage tiers at different heights, low fork, tapering trunk
    TreeSpec s; s.trunkH = 1.4f; s.trunkR = 0.12f; s.crownR = 2.3f; s.crownH = 3.0f; s.cards = 250; s.cardSize = 1.2f; s.tiers = 3; s.seed = 77;
    Mesh m = makeTree(s, 0); meshOk("tieredTree", m, true, true);
    size_t low = 0, high = 0;
    for (const Vertex& v : m.v) if (v.mat == Leaves && v.u >= 2) { if (v.p.y < s.trunkH + 0.9f) low++; if (v.p.y > s.trunkH + 2.4f) high++; }
    // mean trunk radius about each band's own centre (the trunk leans), from the first bark ring set only
    auto ringR = [&](float y0, float y1) {
      Vec3 c{}; size_t n = 0; for (const Vertex& v : m.v) if (v.mat == Bark && v.p.y > y0 && v.p.y < y1 && std::hypot(v.p.x, v.p.z) < 0.6f) { c += v.p; n++; }
      if (!n) return 0.f;
      c = c / float(n); float r = 0;
      for (const Vertex& v : m.v) if (v.mat == Bark && v.p.y > y0 && v.p.y < y1 && std::hypot(v.p.x, v.p.z) < 0.6f) r += std::hypot(v.p.x - c.x, v.p.z - c.z);
      return r / float(n);
    };
    float rLow = ringR(0.35f, 0.65f), rFork = ringR(0.85f, 1.1f);
    CHECK(low > 60 && high > 60, "tiered crown needs low and high foliage (%zu low, %zu high)", low, high);
    CHECK(rLow > 0 && rFork > 0 && rFork < 0.92f * rLow, "trunk must taper towards the fork (%.3f -> %.3f)", rLow, rFork);
  }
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
    // the Floresta fountain dates, collars and topiary stand on stone drums and plinths inside pool 1035280668
    const bool fixture = fashtpalms::stats().registered && fashtpalms::onFixture(i.p);
    for (const Way* b : waters) if (!(fixture && b->id == 1035280668) && pointInRing(b->pts, x, z)) { inWater++; break; }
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
  // --- measured corridors: key 2 gateway, Street 201 park and crest, the private gate, Corso Venezia
  {
    auto gw = [](float x, float z) { return x > -2260 && x < -1620 && z > -440 && z < -110; };
    std::vector<const Way*> bedWays;
    for (const Way& w : map.ways) if (w.get("pearl") == "road" && (abraj::onBed(w.id) || w.id == abraj::slipStart)) bedWays.push_back(&w);
    auto onBedStrip = [&](float x, float z) {   // the raised Abraj bed planted by placeAbraj (median, centre island, verges)
      if (x < abrajscape::x0 || x > abrajscape::x1) return false;
      for (const Way* w : bedWays) for (size_t i = 0; i + 1 < w->pts.size(); i++) {
        float ax = w->pts[i].x, az = w->pts[i].z, dx = w->pts[i + 1].x - ax, dz = w->pts[i + 1].z - az, t = std::clamp(((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz), 0.f, 1.f);
        if (std::hypot(x - ax - dx * t, z - az - dz * t) < roadHalfWidth(*w) + 6.5f) return true;
      }
      return false;
    };
    auto segD = [](float x, float z, float ax, float az, float bx, float bz) { float dx = bx - ax, dz = bz - az, t = std::clamp(((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz), 0.f, 1.f); return std::hypot(x - ax - dx * t, z - az - dz * t); };
    const float cams[3][2] = {{-2050, -309}, {-1992.8f, -272.5f}, {-2140, -330}}, tws[2][2] = {{-1686, -302}, {-1701, -149}};
    std::vector<const Way*> gewan, crest, corso, s201;
    for (const Way& w : map.ways) {
      if (w.get("pearl") != "road") continue;
      if (w.id == kGewanDeck || isGewanRamp(w)) gewan.push_back(&w);
      if (isQanatCrest(w)) crest.push_back(&w);
      if (w.id == 256498978 || w.id == 475918706 || w.id == 256498994) corso.push_back(&w);
      if (w.id == 256499053) s201.push_back(&w);
    }
    auto wayD = [&](const std::vector<const Way*>& ws, float x, float z, float* cx = nullptr) {
      float b = 1e9f;
      for (const Way* w : ws) for (size_t i = 0; i + 1 < w->pts.size(); i++) { float d = segD(x, z, w->pts[i].x, w->pts[i].z, w->pts[i + 1].x, w->pts[i + 1].z); if (d < b) { b = d; if (cx) { float dx = w->pts[i + 1].x - w->pts[i].x, dz = w->pts[i + 1].z - w->pts[i].z, t = std::clamp(((x - w->pts[i].x) * dx + (z - w->pts[i].z) * dz) / (dx * dx + dz * dz), 0.f, 1.f); *cx = w->pts[i].x + dx * t; } } }
      return b;
    };
    size_t gwTrunks = 0, gwPalmsFar = 0, gwPalmsSight = 0, gwPalms = 0, gwTallLamps = 0, gwTallHedge = 0, gewanTall = 0, tallLamps = 0;
    size_t gateReserved = 0, gateTrunks = 0, hydrant = 0, k1VergeTrees = 0, k1ParkTrees = 0, k1PalmsNear = 0, crestLow = 0, crestWall = 0, corsoTrees = 0, corsoLamps = 0;
    for (const LandscapeSolid& s : landscapeSolids()) {
      bool tall = s.kind == LandscapeSolidKind::Trunk || s.kind == LandscapeSolidKind::PalmTrunk;
      if (gw(s.p.x, s.p.z) && s.kind == LandscapeSolidKind::Trunk) gwTrunks++;
      if (gw(s.p.x, s.p.z) && s.kind == LandscapeSolidKind::PalmTrunk && !onBedStrip(s.p.x, s.p.z)) {
        gwPalms++;
        if (std::min(std::hypot(s.p.x - tws[0][0], s.p.z - tws[0][1]), std::hypot(s.p.x - tws[1][0], s.p.z - tws[1][1])) > 75) gwPalmsFar++;
        for (auto& c : cams) for (auto& t : tws) if (segD(s.p.x, s.p.z, c[0], c[1], t[0], t[1]) < 9.5f) { gwPalmsSight++; goto nextSolid; }
      }
      nextSolid:
      if (tall && wayD(gewan, s.p.x, s.p.z) < 15) gewanTall++;
      { float G[2] = {-280.66f, -967.92f}, d[2] = {0.607f, -0.795f}, r[2] = {0.795f, 0.607f};
        float sx = (s.p.x - G[0]) * d[0] + (s.p.z - G[1]) * d[1], lx = (s.p.x - G[0]) * r[0] + (s.p.z - G[1]) * r[1];
        if (sx > -16 && sx < 3 && lx > 2 && lx < 13) gateReserved++;
        if (tall && std::hypot(s.p.x - G[0], s.p.z - G[1]) < 45) gateTrunks++; }
      if (std::hypot(s.p.x + 377.8f, s.p.z + 810.7f) < 2.5f) hydrant++;
      if (s.p.z < -775 && s.p.z > -850) {   // Street 201 key 1 park: lat measured off the mapped centreline (east = right of northbound)
        float cx = 0, dd = wayD(s201, s.p.x, s.p.z, &cx), lat = s.p.x > cx ? dd : -dd;
        // docs/VergeSurvey.md: four fan palm stems 5.2-6.9 m off the axis on the verge, no small trees between them; shade trees beyond the walk
        if (s.kind == LandscapeSolidKind::Trunk && lat > 3.3f && lat < 9.f && s.p.z < -779 && s.p.z > -826) k1VergeTrees++;
        if (s.kind == LandscapeSolidKind::Trunk && lat > 9.5f && lat < 27.f) k1ParkTrees++;
        if (s.kind == LandscapeSolidKind::PalmTrunk && lat > 0 && lat < 12.f) k1PalmsNear++;
      }
      if (s.kind == LandscapeSolidKind::Lamp && s.p.z < -800 && s.p.z > -915) {
        float cx = 0, dd = wayD(crest, s.p.x, s.p.z, &cx), h = qanatCrest(s.p.z);
        if (dd < 5.5f && h > 0.3f && s.p.y < h - 0.05f) crestLow++;
        // the measured west lanterns stand on the pavement between kerb (3.34 m) and parapet face (5.74 m): CanalLamps.md
        if (dd < 5.5f && h > 0.3f && s.p.x < cx - 0.5f && !(dd > 3.34f + s.radius && dd < 5.74f - s.radius)) crestWall++;
      }
      if (wayD(corso, s.p.x, s.p.z) < 8.5f) { if (s.kind == LandscapeSolidKind::Trunk) corsoTrees++; if (s.kind == LandscapeSolidKind::Lamp) corsoLamps++; }
    }
    for (const Instance& i : scene.objects) {
      if (i.nearD != 0) continue;
      const Mesh& m = scene.meshes[i.mesh]; Vec3 lo, hi; Geo::bounds(m, lo, hi);
      bool tallLamp = hi.y > 8.6f && hi.y < 10.5f && hi.z - lo.z < 0.6f;
      tallLamps += tallLamp;
      if (!gw(i.p.x, i.p.z)) continue;
      gwTallLamps += tallLamp;
      float h = hi.y * i.scale.y; bool hedge = hi.x - lo.x > 1.8f && hi.x - lo.x < 3.2f && hi.z - lo.z < 1.6f && h < 2.6f;
      if (hedge && h > (onBedStrip(i.p.x, i.p.z) ? 1.12f : 0.95f)) gwTallHedge++;   // the Abraj median box hedge is waist-high
    }
    std::printf("gateway: trunks %zu, palms %zu (far from towers %zu, in sightlines %zu), swan-necks %zu, tall hedges %zu; tall plants by Gewan deck %zu; swan-necks island-wide %zu\n", gwTrunks, gwPalms, gwPalmsFar, gwPalmsSight, gwTallLamps, gwTallHedge, gewanTall, tallLamps);
    std::printf("Street 201: small trees on the verge %zu, park trees beyond the walk %zu, palm stems within 12 m %zu, crest lamps below grade %zu, on west wall %zu, hydrant %zu; gate reserve %zu, trees framing gate %zu; Corso Venezia trees %zu lamps %zu\n", k1VergeTrees, k1ParkTrees, k1PalmsNear, crestLow, crestWall, hydrant, gateReserved, gateTrunks, corsoTrees, corsoLamps);
    CHECK(gwTrunks == 0, "gateway approach must have no screen trees (%zu)", gwTrunks);
    CHECK(gwPalmsFar == 0 && gwPalmsSight == 0, "gateway palms only in groups by the towers and off the sightlines (%zu far, %zu in view)", gwPalmsFar, gwPalmsSight);
    CHECK(gwTallLamps >= 10, "gateway needs swan-neck lamps (%zu)", gwTallLamps);
    CHECK(gwTallHedge == 0, "gateway hedging stays low (%zu tall)", gwTallHedge);
    CHECK(gewanTall == 0, "%zu tall plants under the Gewan arches and cables", gewanTall);
    CHECK(tallLamps >= 250, "boulevards need their own swan-neck lamps (%zu)", tallLamps);
    CHECK(k1VergeTrees == 0, "Street 201 verge carries the measured palm stems, not a row of small trees (%zu)", k1VergeTrees);
    CHECK(k1ParkTrees >= 8, "Street 201 park needs shade trees beyond the walk and on the far border (%zu)", k1ParkTrees);
    CHECK(k1PalmsNear == 4, "Street 201 verge has the four measured fan palm stems within 12 m (%zu)", k1PalmsNear);
    CHECK(crestLow == 0 && crestWall == 0, "crest lamps: %zu below the graded pavement, %zu on the west parapet", crestLow, crestWall);
    CHECK(hydrant == 0, "%zu solids on the guarded hydrant", hydrant);
    CHECK(gateReserved == 0, "%zu solids in the guardhouse reserve beside gate 9476461845", gateReserved);
    CHECK(gateTrunks >= 12, "the gate needs framing trees (%zu)", gateTrunks);
    CHECK(corsoTrees >= 8 && corsoLamps >= 4, "Corso Venezia needs street trees and lanterns (%zu trees, %zu lamps)", corsoTrees, corsoLamps);
  }
  // --- Abraj entrance (video 03): continuous hedge, ribbon, rhythm, dressing after the span, ground contact on the bed, kerb clearance
  {
    const AbrajLandscapeStats& ab = abrajLandscapeStats();
    std::vector<const Way*> bedWays;
    for (const Way& w : map.ways) if (w.get("pearl") == "road" && (abraj::onBed(w.id) || w.id == abraj::slipStart)) bedWays.push_back(&w);
    auto onBedStrip = [&](float x, float z) {   // the raised Abraj bed planted by placeAbraj (median, centre island, verges)
      if (x < abrajscape::x0 || x > abrajscape::x1) return false;
      for (const Way* w : bedWays) for (size_t i = 0; i + 1 < w->pts.size(); i++) {
        float ax = w->pts[i].x, az = w->pts[i].z, dx = w->pts[i + 1].x - ax, dz = w->pts[i + 1].z - az, t = std::clamp(((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz), 0.f, 1.f);
        if (std::hypot(x - ax - dx * t, z - az - dz * t) < roadHalfWidth(*w) + 6.5f) return true;
      }
      return false;
    };
    const Way *slip = nullptr, *street = nullptr, *saf = nullptr;
    std::vector<const Way*> gewanW;
    for (const Way& w : map.ways) { if (w.get("pearl") != "road") continue; if (w.id == abraj::slip) slip = &w; if (w.id == abraj::street100) street = &w; if (w.id == abraj::safliya) saf = &w; if (w.id == kGewanDeck || isGewanRamp(w)) gewanW.push_back(&w); }
    CHECK(slip && street && saf, "Abraj ways missing from the map");
    size_t lawnTrees = 0, lawnPalms = 0;
    for (const LandscapeSolid& s : landscapeSolids()) if (s.p.x > -1620 && s.p.x < -1480 && s.p.z > -275 && s.p.z < -140) { lawnTrees += s.kind == LandscapeSolidKind::Trunk; lawnPalms += s.kind == LandscapeSolidKind::PalmTrunk; }
    std::printf("Street 100 lawns past the towers: %zu round trees, %zu palms\n", lawnTrees, lawnPalms);
    CHECK(lawnTrees == 0 && lawnPalms >= 4, "lawns past the towers carry date palms (%zu trees, %zu palms)", lawnTrees, lawnPalms);
    std::printf("abraj: hedge segments %zu (%.0f m), ribbon %zu, cones %zu, median palms %zu, median lamps %zu (dressed %zu), island lamps %zu palms %zu hedges %zu, verge lamps %zu\n",
                ab.hedges, ab.hedgeRun, ab.ribbons, ab.cones, ab.palms, ab.lamps, ab.dressed, ab.islandLamps, ab.islandPalms, ab.islandHedges, ab.vergeLamps);
    CHECK(ab.hedges >= 180 && ab.hedgeRun >= 340, "median hedge must run continuously (%zu segments)", ab.hedges);
    CHECK(ab.ribbons >= 150, "flower ribbon %zu", ab.ribbons);
    // No median palms: the earlier two-per-bay rule (inferred from e3196) put trunks in the e3200 / e3204 foreground and in the
    // sightline ahead, where the film shows hedge and cones only. Placement against the nine stations: tests/BoulevardTest.cpp.
    CHECK(ab.cones >= 25 && ab.palms == 0 && ab.lamps >= 11, "median rhythm: %zu cones %zu palms %zu lamps", ab.cones, ab.palms, ab.lamps);
    CHECK(ab.dressed >= 4 && ab.islandLamps >= 10 && ab.vergeLamps == 0, "lamps: %zu dressed, %zu island, %zu on the seaward kerb", ab.dressed, ab.islandLamps, ab.vergeLamps);
    if (slip && street && saf) {
      size_t below = 0, above = 0, onKerb = 0, dressedEarly = 0, inZone = 0, hedgeGaps = 0, lampsUnderDeck = 0, sinkWorst = 0;
      std::vector<float> hedgeX;
      auto isDressed = [&](const Mesh& m) { for (const Vertex& v : m.v) if (v.mat == Cloth) return true; return false; };
      std::unordered_map<uint32_t, int> kindOf;   // 1 dressed lamp, 2 other
      for (const Instance& i : scene.objects) {
        if (i.nearD != 0 || !onBedStrip(i.p.x, i.p.z)) continue;
        inZone++;
        auto it = kindOf.find(i.mesh); if (it == kindOf.end()) it = kindOf.emplace(i.mesh, isDressed(scene.meshes[i.mesh]) ? 1 : 2).first;
        Vec3 lo, hi; Geo::bounds(scene.meshes[i.mesh], lo, hi);
        bool lamp = hi.y > 8.6f && hi.y < 10.5f && hi.z - lo.z < 0.6f;
        bool measured = false;   // the measured gateway poles (GatewayPoles.hpp) carry their own flags before the span
        for (size_t k = 0; k < gatewaypoles::count; k++) if (std::hypot(i.p.x - gatewaypoles::stats().base[k].x, i.p.z - gatewaypoles::stats().base[k].z) < 0.05f) measured = true;
        if (it->second == 1 && i.p.x < abrajscape::dressedFrom && !measured) dressedEarly++;
        float x = std::clamp(i.p.x, -2040.f, -1599.f);
        Vec3 e0 = abraj::medianEdge(*slip, *street, x, 0), e1 = abraj::medianEdge(*slip, *street, x, 1);
        float nx = e1.x - e0.x, nz = e1.z - e0.z, nl = std::hypot(nx, nz), d = ((i.p.x - e0.x) * nx + (i.p.z - e0.z) * nz) / nl;
        float along = ((i.p.x - e0.x) * nz - (i.p.z - e0.z) * nx) / nl;
        bool median = i.p.x > -2040 && i.p.x < -1599 && d > -6.f && d < 5.f && std::fabs(along) < 3.f;
        if (median && d < 0.5f) onKerb++;   // nothing on the Al Safliya / Street 100 carriageway, kerb or its 0.38 m strip
        if (median && d >= 0.5f) {
          float g = abraj::bed(i.p.x);
          if (i.p.y < g + 0.06f) below++;          // kerb rise 0.115..0.135 minus at most 0.05 sink
          if (i.p.y > g + 0.16f) above++;
          sinkWorst = std::max(sinkWorst, size_t(std::max(0.f, (g + 0.115f - i.p.y) * 1000)));
          if (hi.x - lo.x > 1.8f && hi.x - lo.x < 2.2f && hi.y > 0.9f && hi.y < 1.1f) hedgeX.push_back(i.p.x);
        }
        if (lamp) for (const Way* w : gewanW) for (size_t k = 0; k + 1 < w->pts.size(); k++) {
          float ax = w->pts[k].x, az = w->pts[k].z, dx = w->pts[k + 1].x - ax, dz = w->pts[k + 1].z - az, t = std::clamp(((i.p.x - ax) * dx + (i.p.z - az) * dz) / (dx * dx + dz * dz), 0.f, 1.f);
          if (std::hypot(i.p.x - ax - dx * t, i.p.z - az - dz * t) < 8.5f) { lampsUnderDeck++; goto doneDeck; }
        }
        doneDeck:;
      }
      std::sort(hedgeX.begin(), hedgeX.end());
      for (size_t k = 1; k < hedgeX.size(); k++) if (hedgeX[k] - hedgeX[k - 1] > 2.6f && hedgeX[k - 1] > -2025 && hedgeX[k] < -1605) hedgeGaps++;
      std::printf("abraj ground: %zu full-detail items on the bed, %zu below the kerb rise, %zu floating, worst sink %zu mm, %zu on the kerb side, %zu dressed before the span, %zu lamps under the Gewan deck, %zu hedge gaps\n",
                  inZone, below, above, sinkWorst, onKerb, dressedEarly, lampsUnderDeck, hedgeGaps);
      CHECK(below == 0 && above == 0, "median ground contact: %zu sunk, %zu floating", below, above);
      CHECK(onKerb == 0, "%zu Abraj items on the street side of the median kerb", onKerb);
      CHECK(dressedEarly == 0, "%zu banners or flags before the Gewan span", dressedEarly);
      CHECK(lampsUnderDeck == 0, "%zu lamp heads under the Gewan deck", lampsUnderDeck);
      CHECK(hedgeGaps == 0, "%zu gaps in the median hedge", hedgeGaps);
      CHECK(inZone < 2600, "Abraj full-detail instance cost %zu", inZone);
    }
  }
  // --- parked cars: the app builds the landscape before Motion parks its cars, so measure what the shipped map leaves
  //     between every trunk, pole and bench and the nearest car body
  {
    Motion motion; motion.init(map);
    float least = 1e9f; Vec3 at{};
    for (const TrafficCar& car : motion.parked()) {
      const CarDims size = carDims(car.style); const Vec3 r = right(car.pose.yaw), f = forward(car.pose.yaw);
      for (const LandscapeSolid& q : landscapeSolids()) {
        const Vec3 d = q.p - car.pose.p;
        if (std::fabs(d.x) > 12 || std::fabs(d.z) > 12) continue;
        const float x = std::max(0.f, std::fabs(dot(d, r)) - size.width * .5f), z = std::max(0.f, std::fabs(dot(d, f)) - size.length * .5f);
        const float gap = std::hypot(x, z) - q.radius;
        if (gap < least) { least = gap; at = q.p; }
      }
    }
    std::printf("parked cars: %zu, nearest trunk, pole or bench %.3f m from a body, at %.2f, %.2f\n", motion.parked().size(), least, at.x, at.z);
    CHECK(motion.parked().size() > 100, "only %zu parked cars", motion.parked().size());
    CHECK(least >= kParkedClearance, "a trunk, pole or bench stands %.3f m from a parked car at %.2f, %.2f (floor %.3f)", least, at.x, at.z, kParkedClearance);
  }
  // --- determinism
  { Scene s2; buildLandscape(s2, map); CHECK(s2.objects.size() == scene.objects.size() && s2.meshes.size() == scene.meshes.size(), "second build differs");
    bool same = true; for (size_t i = 0; i < scene.objects.size() && same; i += 97) same = scene.objects[i].p.x == s2.objects[i].p.x && scene.objects[i].yaw == s2.objects[i].yaw;
    CHECK(same, "landscape not deterministic"); }
  std::printf("%d checks, %d failures\n", checks, fails);
  return fails ? 1 : 0;
}
