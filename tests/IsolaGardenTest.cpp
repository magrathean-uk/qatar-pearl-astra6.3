// Isola Dana gardens (src/IsolaGarden.hpp): budgets, templates, clearances against the real map, the Ras Saihan drive,
// the turning circle, bare plots, determinism and what the driver sees. Portable C++26; lane: test (Linux).
#include "IsolaGarden.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "World.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
using namespace pearl;
namespace ig = pearl::isolagarden;
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d: ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

struct Seg { float ax, az, bx, bz, half; int64_t way; };
static float segD(float x, float z, const Seg& s) {
  float dx = s.bx - s.ax, dz = s.bz - s.az, l2 = dx * dx + dz * dz; float t = l2 > 0 ? std::clamp(((x - s.ax) * dx + (z - s.az) * dz) / l2, 0.f, 1.f) : 0.f;
  return std::hypot(x - (s.ax + dx * t), z - (s.az + dz * t));
}
int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  std::vector<Seg> roads; std::vector<const Way*> blds, beaches, pools, lands, waters;
  for (const Way& w : map.ways) {
    std::string k = w.get("pearl");
    if (k == "road" && !isTunnel(w)) for (size_t i = 0; i + 1 < w.pts.size(); i++) roads.push_back({w.pts[i].x, w.pts[i].z, w.pts[i + 1].x, w.pts[i + 1].z, roadHalfWidth(w), w.id});
    else if (k == "building" && w.closed) blds.push_back(&w);
    else if (k == "beach" && w.closed) beaches.push_back(&w);
    else if (k == "land" && w.closed) lands.push_back(&w);
    else if (k == "water" && w.closed) (w.get("leisure") == "swimming_pool" ? pools : waters).push_back(&w);
  }
  auto inAny = [](const std::vector<const Way*>& v, float x, float z) { for (auto* w : v) if (pointInRing(w->pts, x, z)) return true; return false; };
  auto ringD = [](const std::vector<const Way*>& v, float x, float z) {
    float b = 1e9f; for (auto* w : v) for (size_t i = 0, j = w->pts.size() - 1; i < w->pts.size(); j = i++) b = std::min(b, segD(x, z, {w->pts[j].x, w->pts[j].z, w->pts[i].x, w->pts[i].z, 0, 0})); return b; };
  auto roadEdge = [&](float x, float z, bool mainOnly, int64_t* way = nullptr) {
    float b = 1e9f; for (const Seg& s : roads) { if (mainOnly && s.way != ig::kMainRoad && s.way != ig::kBridge) continue; if (std::fabs(s.ax - x) > 80 && std::fabs(s.bx - x) > 80) continue; float d = segD(x, z, s) - s.half; if (d < b) { b = d; if (way) *way = s.way; } } return b; };
  auto onLand = [&](float x, float z) { int n = 0; for (auto* w : lands) if (pointInRing(w->pts, x, z)) n++; return n % 2 == 1; };

  // ---------------- templates
  for (Mesh m : {ig::detail::tidy(ig::detail::makePier()), ig::detail::tidy(ig::detail::makeWall(3.6f)), ig::detail::tidy(ig::detail::makePost()), ig::detail::tidy(ig::detail::makeSail()), ig::detail::tidy(ig::detail::makeSlip())}) {
    std::string e = Geo::validate(m); CHECK(e.empty(), "template invalid: %s", e.c_str());
    for (const Vertex& v : m.v) CHECK(v.mat != Leaves && v.mat != Sign, "template uses an atlas material");
  }
  { Vec3 lo, hi; Mesh m = ig::detail::makePier(); Geo::bounds(m, lo, hi); CHECK(hi.y > 2.9f && hi.y < 3.2f && hi.x - lo.x < 1.2f, "pier %.2f tall %.2f wide", hi.y, hi.x - lo.x); }
  { Vec3 lo, hi; Mesh m = ig::detail::makeSlip(); Geo::bounds(m, lo, hi); CHECK(hi.x - lo.x < 20.f && hi.z - lo.z < 7.5f && hi.y < 0.4f, "slip stays a private slip: %.1f x %.1f m, top %.2f", hi.x - lo.x, hi.z - lo.z, hi.y);
    size_t landSide = 0; for (const Vertex& v : m.v) if (v.p.x < ig::detail::kSlipBack && v.p.y > -0.075f && !(v.p.z > 2.9f)) landSide++; CHECK(landSide == 0, "slip apron rises above the shore surface at %zu vertices", landSide); }

  // ---------------- build
  Scene sc; auto t0 = std::chrono::steady_clock::now(); buildLandscape(sc, map); double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  const LandscapeStats& ls = landscapeStats(); const ig::Stats st = ig::stats();
  std::printf("landscape: %.1fs instances %zu bytes %.2f MB tris %zu\n", sec, ls.instances, ls.meshBytes / 1048576.0, ls.triangles);
  std::printf("isola: instances %zu meshes %zu bytes %.2f MB tris %zu | lawn %.0f m2, trees %zu palms %zu shrubs %zu beds %zu hedges %zu piers %zu walls %zu sails %zu slips %zu gates %zu dropped %zu solids %zu\n",
              st.instances, st.meshes, st.bytes / 1048576.0, st.triangles, st.lawnArea, st.trees, st.palms, st.shrubs, st.beds, st.hedges, st.piers, st.walls, st.sails, st.slips, st.gates, st.dropped, st.solids.size());
  CHECK(ls.instances <= 65000, "landscape instances %zu over 65000", ls.instances);
  CHECK(ls.meshBytes < 35u * 1048576u, "landscape mesh data %.2f MB over 35", ls.meshBytes / 1048576.0);
  CHECK(st.instances <= ig::kInstanceBudget, "isola instances %zu over %zu", st.instances, ig::kInstanceBudget);
  CHECK(st.bytes <= ig::kByteBudget, "isola bytes %.2f MB over its share", st.bytes / 1048576.0);
  // West Garden is emitted afterwards. Inspect exactly the contiguous range
  // reported by Isola, and catch misplaced references outside it.
  bool valid = st.firstInstance <= sc.objects.size() && st.instances > 0 &&
               st.instances <= sc.objects.size()-st.firstInstance &&
               st.firstMesh <= sc.meshes.size() && st.meshes > 0 &&
               st.meshes <= sc.meshes.size()-st.firstMesh;
  CHECK(valid,"Isola range is outside the landscape");
  if (!valid) return 1;
  const size_t meshEnd = st.firstMesh+st.meshes, objectEnd = st.firstInstance+st.instances;
  for (size_t i=0;i<sc.objects.size();++i) {
    auto mesh=sc.objects[i].mesh;
    if (mesh>=st.firstMesh && mesh<meshEnd)
      CHECK(i>=st.firstInstance && i<objectEnd, "Isola mesh %u used by outside object %zu", unsigned(mesh), i);
  }
  CHECK(st.trees >= 40 && st.palms >= 60 && st.shrubs + st.beds >= 120 && st.hedges >= 60, "planting too thin");
  CHECK(st.slips == 2, "slips %zu (one per large home)", st.slips);
  CHECK(st.gates >= 4 && st.piers >= 7, "gates %zu piers %zu", st.gates, st.piers);
  CHECK(st.sails >= 3, "sails %zu", st.sails);
  CHECK(st.lawnArea > 15000.f && st.lawnArea < 60000.f, "lawn area %.0f", st.lawnArea);
  for (size_t i = st.firstMesh; i < meshEnd; i++) { std::string e = Geo::validate(sc.meshes[i]); CHECK(e.empty(), "mesh %zu invalid: %s", i, e.c_str()); }
  size_t badBand = 0, west = 0; for (size_t i = st.firstInstance; i < objectEnd; i++) { const Instance& o = sc.objects[i]; if (!(o.farD > o.nearD) || o.mesh >= meshEnd) badBand++; if (o.p.x < ig::kX0) west++; }
  CHECK(badBand == 0 && west == 0, "%zu bad bands, %zu instances west of x = 2300", badBand, west);
  { size_t org = 0;   // the landscape placement invariant: every full-detail origin on land, outside buildings and any water ring
    for (size_t i = st.firstInstance; i < objectEnd; i++) { const Instance& o = sc.objects[i]; if (o.nearD != 0) continue; if (!isLand(map, o.p.x, o.p.z) || inAny(blds, o.p.x, o.p.z) || inAny(pools, o.p.x, o.p.z) || inAny(waters, o.p.x, o.p.z)) org++; }
    CHECK(org == 0, "%zu full-detail isola origins off land, in a building or in water", org); }

  // ---------------- determinism, and the older layer is untouched (same output before the isola tail)
  { Scene b; buildLandscape(b, map); bool same = b.objects.size() == sc.objects.size();
    for (size_t i = 0; same && i < b.objects.size(); i++) { const Instance &x = b.objects[i], &y = sc.objects[i]; same = x.mesh == y.mesh && x.p.x == y.p.x && x.p.z == y.p.z && x.yaw == y.yaw; }
    CHECK(same, "landscape build is not deterministic"); }

  // ---------------- lawns: on land, off beaches, buildings, pools, water and carriageways
  size_t lv = 0, lBad[6] = {0, 0, 0, 0, 0, 0}; float minRoad = 1e9f, minBeach = 1e9f, minBld = 1e9f;
  for (const auto& vs : st.lawnWorld) for (Vec3 v : vs) {
    lv++;
    if (!onLand(v.x, v.z) || ringD(lands, v.x, v.z) < 2.4f) lBad[0]++;
    float bd = inAny(beaches, v.x, v.z) ? -1.f : ringD(beaches, v.x, v.z); minBeach = std::min(minBeach, bd); if (bd < 1.0f) lBad[1]++;
    float bl = inAny(blds, v.x, v.z) ? -1.f : ringD(blds, v.x, v.z); minBld = std::min(minBld, bl); if (bl < 2.0f) lBad[2]++;
    if (inAny(pools, v.x, v.z) || ringD(pools, v.x, v.z) < 1.5f) lBad[3]++;
    float rd = roadEdge(v.x, v.z, false); minRoad = std::min(minRoad, rd); if (rd < 1.5f) lBad[4]++;
    if (roadEdge(v.x, v.z, true) < ig::kMainClear - 0.6f) lBad[5]++;
  }
  std::printf("lawn vertices %zu: off land/rim %zu, beach %zu, building %zu, pool %zu, carriageway %zu, Ras Saihan %zu; min to road edge %.2f, beach %.2f, building %.2f\n", lv, lBad[0], lBad[1], lBad[2], lBad[3], lBad[4], lBad[5], minRoad, minBeach, minBld);
  for (size_t k = 0; k < 6; k++) CHECK(lBad[k] == 0, "lawn class %zu: %zu vertices", k, lBad[k]);

  // ---------------- solids and planting: no spills into lanes, drives, junctions; nothing on the Ras Saihan drive or the turning circle
  const float tcx = 3266.99f, tcz = -416.84f;
  size_t sBad[5] = {0, 0, 0, 0, 0}; float worstLane = 1e9f, worstMain = 1e9f;
  for (const LandscapeSolid& s : st.solids) {
    int64_t way = 0; float rd = roadEdge(s.p.x, s.p.z, false, &way) - s.radius; worstLane = std::min(worstLane, rd);
    if (rd < 0.5f) sBad[0]++;
    float md = roadEdge(s.p.x, s.p.z, true) - s.radius; worstMain = std::min(worstMain, md); if (md < ig::kMainClear - 1.f) sBad[1]++;
    if (!onLand(s.p.x, s.p.z) || inAny(waters, s.p.x, s.p.z)) sBad[2]++;
    if (inAny(blds, s.p.x, s.p.z) || inAny(pools, s.p.x, s.p.z) || inAny(beaches, s.p.x, s.p.z)) sBad[3]++;
    if (std::hypot(s.p.x - tcx, s.p.z - tcz) < 60.f) sBad[4]++;
  }
  std::printf("solids %zu: in lane/drive %zu, near Ras Saihan %zu, off land %zu, in building/pool/beach %zu, at turning circle %zu; worst lane gap %.2f m, worst Ras Saihan gap %.2f m\n",
              st.solids.size(), sBad[0], sBad[1], sBad[2], sBad[3], sBad[4], worstLane, worstMain);
  for (size_t k = 0; k < 5; k++) CHECK(sBad[k] == 0, "solid class %zu: %zu", k, sBad[k]);
  // Later landscape passes also append solids. Find Isola's actual block, then check both neighbours.
  { const auto& all = landscapeSolids();
    const auto first = std::search(all.begin(), all.end(), st.solids.begin(), st.solids.end(),
      [](const LandscapeSolid& a, const LandscapeSolid& b) {
        return a.p.x == b.p.x && a.p.z == b.p.z && a.kind == b.kind && a.radius == b.radius;
      });
    CHECK(!st.solids.empty() && first != all.end(), "missing or incomplete Isola solid block");
    if (first != all.end()) {
      const auto last = first + st.solids.size();
      size_t clash = 0;
      for (auto i = first; i != last; ++i) for (auto j = all.begin(); j != all.end(); ++j) {
        if (j >= first && j < last) continue;
        if (std::hypot(i->p.x - j->p.x, i->p.z - j->p.z) < i->radius + j->radius + 0.3f) ++clash;
      }
      std::printf("Isola solids %zu, earlier %zu, later %zu, clashes %zu\n", st.solids.size(), size_t(first - all.begin()), size_t(all.end() - last), clash);
      CHECK(clash == 0, "%zu Isola solids touch other layers", clash);
    }
  }
  size_t iBad[4] = {0, 0, 0, 0};   // every placed item: inside its plot, on land, off buildings and pools, low items off carriageways
  for (const ig::Item& it : st.items) {
    if (it.kind == ig::Kind::Lawn || it.kind == ig::Kind::Far) continue;
    const ig::Plot& pl = ig::kPlots[it.plot];
    if (std::hypot(it.p.x - pl.cx, it.p.z - pl.cz) > pl.r + 1.f) iBad[0]++;
    if (it.kind != ig::Kind::Slip && !onLand(it.p.x, it.p.z)) iBad[1]++;
    if (inAny(blds, it.p.x, it.p.z) || inAny(pools, it.p.x, it.p.z)) iBad[2]++;
    if (it.kind != ig::Kind::Slip && roadEdge(it.p.x, it.p.z, false) < 0.9f) iBad[3]++;
  }
  std::printf("items %zu: outside plot %zu, off land %zu, in building/pool %zu, on carriageway %zu\n", st.items.size(), iBad[0], iBad[1], iBad[2], iBad[3]);
  for (size_t k = 0; k < 4; k++) CHECK(iBad[k] == 0, "item class %zu: %zu", k, iBad[k]);
  // slips: root on the shore, the ramp and jetty run out over water
  for (const ig::Item& it : st.items) if (it.kind == ig::Kind::Slip) {
    float c = std::cos(it.yaw), s = std::sin(it.yaw); size_t wet = 0, n = 0;
    for (float x = 2.f + ig::detail::kSlipBack; x <= 14.f + ig::detail::kSlipBack; x += 1.f) for (float z : {0.f, 3.9f}) { n++; float wx = it.p.x + x * c - z * s, wz = it.p.z + x * s + z * c; if (!onLand(wx, wz)) wet++; }
    std::printf("slip at (%.1f, %.1f) yaw %.0f deg: %zu/%zu deck samples over water, shore gap %.2f m\n", it.p.x, it.p.z, it.yaw * 57.2958f, wet, n, ringD(lands, it.p.x, it.p.z));
    CHECK(wet == n, "slip runs over land"); CHECK(onLand(it.p.x, it.p.z) && std::fabs(ringD(lands, it.p.x, it.p.z) - ig::detail::kSlipBack) < 0.3f, "slip root off the shore");
  }
  // bare plots stay bare: nothing within the islets that have no delivered footprint
  { size_t bare = 0; for (const ig::Item& it : st.items) { bool ok = false; for (const ig::Plot& pl : ig::kPlots) if (std::hypot(it.p.x - pl.cx, it.p.z - pl.cz) <= pl.r + 1.f) ok = true; if (!ok) bare++; }
    CHECK(bare == 0, "%zu items outside the four occupied plots", bare); }
  // Ras Saihan corridor and the dogleg: no item at all within 12 m of the carriageway edge
  { size_t near = 0; for (const ig::Item& it : st.items) if (it.kind != ig::Kind::Lawn && it.kind != ig::Kind::Far && roadEdge(it.p.x, it.p.z, true) < ig::kMainClear - 0.5f) near++;
    CHECK(near == 0, "%zu items crowd Ras Saihan", near);
    size_t dog = 0; for (const ig::Item& it : st.items) if (std::hypot(it.p.x - 2650.26f, it.p.z - 968.44f) < 20.f) dog++; CHECK(dog == 0, "%zu items by the dogleg", dog); }

  // ---------------- driver views: from Ras Saihan at the eye height, count isola instances in a 60 deg cone within 320 m
  struct Cam { const char* name; float x, z; float tx, tz; };
  const Cam cams[] = {{"west arm junction", 2625.f, 985.f, 2480.f, 880.f}, {"middle arm junction", 2835.f, 675.f, 2694.f, 575.f},
                      {"pavilions arm junction", 3005.f, 262.f, 3240.f, 225.f}, {"north arm junction", 3072.f, -82.f, 2945.f, -118.f},
                      {"west gate", 2575.f, 935.f, 2480.f, 880.f}};
  for (const Cam& c : cams) {
    float yaw = std::atan2(c.tx - c.x, -(c.tz - c.z)); size_t seen = 0, near = 0;
    for (size_t i = st.firstInstance; i < objectEnd; i++) {
      const Instance& o = sc.objects[i]; float dx = o.p.x - c.x, dz = o.p.z - c.z, d = std::hypot(dx, dz);
      if (d < 1 || d > 320) continue;
      float a = std::atan2(dx, -dz) - yaw; while (a > 3.14159f) a -= 6.28318f; while (a < -3.14159f) a += 6.28318f;
      if (std::fabs(a) < 0.52f && d >= o.nearD && d < o.farD) { seen++; if (d < 120) near++; }
    }
    std::printf("view %-24s eye (%.0f, 1.6, %.0f) yaw %4.0f deg: %zu isola instances drawn, %zu within 120 m\n", c.name, c.x, c.z, yaw * 57.2958f, seen, near);
    CHECK(seen > 20, "view %s sees almost nothing", c.name);
  }
  for (const Vec3& g : st.gateAt) std::printf("gate at (%.1f, %.1f)\n", g.x, g.z);
  if (argc > 2) {   // optional plan images for review against the georeferenced aerials: <prefix>-<plot>.ppm, 0.5 m per pixel, north up
    for (int pi = 0; pi < 4; pi++) {
      const ig::Plot& pl = ig::kPlots[pi]; ig::detail::Site s = ig::detail::site(map, pl); const float mpp = 0.5f; const int W = int(2 * (pl.r + 20) / mpp);
      std::vector<unsigned char> img(size_t(W) * W * 3);
      auto px = [&](int x, int y, int r, int g, int b) { if (x < 0 || y < 0 || x >= W || y >= W) return; unsigned char* q = &img[(size_t(y) * W + x) * 3]; q[0] = r; q[1] = g; q[2] = b; };
      for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) {
        ig::detail::P2 p{pl.cx - pl.r - 20 + x * mpp, pl.cz - pl.r - 20 + y * mpp};
        int r = 30, g = 90, b = 100;
        if (s.landClear(p) > 0) { r = 222; g = 205; b = 170; }
        if (ig::detail::Site::outside(s.beach, p) < 0) { r = 238; g = 222; b = 185; }
        if (ig::detail::Site::outside(s.pool, p) < 0) { r = 80; g = 180; b = 210; }
        if (s.lawn(p) >= 0) { r = 95; g = 140; b = 60; }
        if (ig::detail::Site::outside(s.bld, p) < 0) { r = 245; g = 245; b = 240; }
        if (s.roadClear(p) < 0) { r = 70; g = 70; b = 72; }
        px(x, y, r, g, b);
      }
      for (const ig::Item& it : st.items) {
        if (it.plot != pi || it.kind == ig::Kind::Lawn || it.kind == ig::Kind::Far) continue;
        int cx = int((it.p.x - (pl.cx - pl.r - 20)) / mpp), cy = int((it.p.z - (pl.cz - pl.r - 20)) / mpp);
        int rad = 1, r = 0, g = 0, b = 0;
        switch (it.kind) { case ig::Kind::Tree: rad = 5; r = 20; g = 70; b = 25; break; case ig::Kind::Palm: rad = 4; r = 120; g = 160; b = 40; break; case ig::Kind::Hedge: rad = 1; r = 30; g = 90; b = 30; break;
          case ig::Kind::Shrub: rad = 2; r = 200; g = 60; b = 140; break; case ig::Kind::Bed: rad = 2; r = 240; g = 200; b = 60; break; case ig::Kind::Sail: rad = 8; r = 255; g = 255; b = 255; break;
          case ig::Kind::Slip: rad = 4; r = 160; g = 110; b = 70; break; default: rad = 2; r = 180; g = 40; b = 30; }
        for (int dy = -rad; dy <= rad; dy++) for (int dx = -rad; dx <= rad; dx++) if (dx * dx + dy * dy <= rad * rad) px(cx + dx, cy + dy, r, g, b);
      }
      std::string fn = std::string(argv[2]) + "-" + pl.key + ".ppm"; FILE* f = std::fopen(fn.c_str(), "wb");
      if (f) { std::fprintf(f, "P6 %d %d 255\n", W, W); std::fwrite(img.data(), 1, img.size(), f); std::fclose(f); }
    }
  }
  std::printf("%d checks, %d failures\n", checks, fails);
  return fails ? 1 : 0;
}
