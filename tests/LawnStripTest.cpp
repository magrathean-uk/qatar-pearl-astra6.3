// Street 201 park verge (docs/Street201Verge.md): turf to the pale kerb at kerb-top level on the park side, one narrow
// dusty cross path at the beacon, the single pale mapped walk (771916787), no artificial rose walk, apartment-side
// footway kept, ground under the surveyed fixtures (docs/VergeSurvey.md), smooth and with no coplanar duplicates.
#include "Terrain.hpp"
#include "Roads.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "ParkGrade.hpp"
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <unordered_map>
#include <vector>
using namespace pearl;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

struct Hit { float y = 0; uint32_t mat = Count; Color c{}; uint32_t tri = 0; };
struct TriIndex {
  struct T { Vec3 a, b, c; uint32_t mat; Color col; };
  std::vector<T> t; std::unordered_map<int64_t, std::vector<int>> g; float cell = 10;
  static int64_t key(int x, int z) { return (int64_t(x) << 32) ^ uint32_t(z); }
  void add(const Mesh& m, Vec3 off) {
    for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
      const Vertex &a = m.v[m.i[i]], &b = m.v[m.i[i + 1]], &c = m.v[m.i[i + 2]];
      Vec3 A = a.p + off, B = b.p + off, C = c.p + off;
      float x0 = std::min({A.x, B.x, C.x}), x1 = std::max({A.x, B.x, C.x}), z0 = std::min({A.z, B.z, C.z}), z1 = std::max({A.z, B.z, C.z});
      if (x1 < -460 || x0 > -300 || z1 < -880 || z0 > -620 || x1 - x0 > 200 || z1 - z0 > 200) continue;
      int id = int(t.size()); t.push_back({A, B, C, a.mat, a.c});
      for (int x = int(std::floor(x0 / cell)); x <= int(std::floor(x1 / cell)); x++)
        for (int z = int(std::floor(z0 / cell)); z <= int(std::floor(z1 / cell)); z++) g[key(x, z)].push_back(id);
    }
  }
  std::vector<Hit> at(float x, float z) const {
    std::vector<Hit> out; auto it = g.find(key(int(std::floor(x / cell)), int(std::floor(z / cell)))); if (it == g.end()) return out;
    for (int id : it->second) {
      const T& q = t[id];
      float d = (q.b.z - q.c.z) * (q.a.x - q.c.x) + (q.c.x - q.b.x) * (q.a.z - q.c.z); if (std::fabs(d) < 1e-9f) continue;
      float l1 = ((q.b.z - q.c.z) * (x - q.c.x) + (q.c.x - q.b.x) * (z - q.c.z)) / d, l2 = ((q.c.z - q.a.z) * (x - q.c.x) + (q.a.x - q.c.x) * (z - q.c.z)) / d, l3 = 1 - l1 - l2;
      if (l1 < -1e-5f || l2 < -1e-5f || l3 < -1e-5f) continue;
      out.push_back({q.a.y * l1 + q.b.y * l2 + q.c.y * l3, q.mat, q.col, uint32_t(id)});
    }
    return out;
  }
  // top surface below a probe ceiling (skips lamp heads, canopies and kerb faces above the ground)
  bool top(float x, float z, float ceil, Hit& h) const {
    bool any = false; for (const Hit& q : at(x, z)) if (q.y < ceil && (!any || q.y > h.y)) { h = q; any = true; }
    return any;
  }
};

int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  Scene s; s.meshes.push_back({});
  TerrainStats ts = buildTerrainStats(s, map);
  size_t r0 = s.meshes.size();
  RoadsStats rs = buildRoadsStats(s, map);
  (void)ts;
  bool noted = false;
  for (auto& n : rs.notes) if (n.rfind("street 201 verge", 0) == 0) { std::printf("note: %s\n", n.c_str()); noted = true; }
  CHECK(noted, "Roads did not lay the Street 201 verge");
  CHECK(rs.bytes < 98u * 1048576u, "roads %.1f MB over the 98 MB cap", rs.bytes / 1048576.0);
  (void)r0;
  std::vector<int> uses(s.meshes.size(), 0); for (auto& o : s.objects) uses[o.mesh]++;
  TriIndex ti;
  for (auto& o : s.objects) {
    if (o.nearD > 0 || uses[o.mesh] != 1 || std::fabs(o.yaw) > 1e-6f || std::fabs(o.scale.x - 1) > 1e-6f) continue;
    ti.add(s.meshes[o.mesh], o.p);
  }
  RoadFootprint fp(map);
  const Way *road = nullptr, *walk = nullptr; std::vector<const Way*> drives;
  for (const Way& w : map.ways) {
    if (w.id == verge201::kRoad) road = &w;
    if (w.id == verge201::kWalk) walk = &w;
    if (w.get("pearl") == "road" && w.get("highway") == "service") drives.push_back(&w);
  }
  if (!road || !walk) { std::printf("FAIL: Street 201 or the walk missing from the map\n"); return 1; }
  verge201::Park park = verge201::load(map);
  auto nearDrive = [&](float x, float z, float m) {
    for (const Way* w : drives) for (size_t i = 1; i < w->pts.size(); i++) if (verge201::segDist(x, z, w->pts[i - 1], w->pts[i]) < roadHalfWidth(*w) + m) return true;
    return false;
  };
  const float L = wayLength(*road), hw = roadHalfWidth(*road);
  // samples along the road with grade and right normal (northbound: way runs north, right = east = park)
  struct S { Vec3 p, r; float grade; };
  std::vector<S> along; float acc = 0;
  for (size_t i = 1; i < road->pts.size(); i++) {
    Vec3 a = road->pts[i - 1], b = road->pts[i]; float l = std::hypot(b.x - a.x, b.z - a.z); Vec3 d{(b.x - a.x) / l, 0, (b.z - a.z) / l};
    for (float t = 0; t < l; t += 0.5f) { Vec3 p = a + (b - a) * (t / l); along.push_back({p, {-d.z, 0, d.x}, wayHeight(*road, acc + t, L)}); }
    acc += l;
  }
  // which side is the park: the garden lies on one side of the whole way
  int sideIn = 0; for (auto& q : along) { Vec3 x = q.p + q.r * 8.f; sideIn += verge201::inside(park.ring, x.x, x.z) ? 1 : -1; }
  const float ps = sideIn > 0 ? 1.f : -1.f;
  std::printf("park on the %s of the way direction\n", ps > 0 ? "right" : "left");

  // A. turf from the kerb to the old footway line, kerb-top level
  int vN = 0, vGrass = 0, vLevel = 0, vDup = 0; float prevY = 0; bool havePrev = false; int jumps = 0;
  for (auto& q : along) {
    if (q.p.z < verge201::kNorthZ + 1 || q.p.z > -652) { havePrev = false; continue; }
    bool skip = false;
    for (float lat : {3.6f, 4.5f, 5.5f}) {
      Vec3 x = q.p + q.r * (lat * ps); bool beside = false; float off = verge201::crossOffset(park, x.x, x.z, &beside);
      if (nearDrive(x.x, x.z, 4.0f) || verge201::walkDist(park, x.x, x.z) < verge201::kWalkHalf + 0.6f || (beside && std::fabs(off) < 1.0f) || !verge201::inside(park.ring, (q.p + q.r * (8.f * ps)).x, (q.p + q.r * (8.f * ps)).z)) { skip = true; continue; }
      Hit h; if (!ti.top(x.x, x.z, q.grade + 0.5f, h)) { vN++; continue; }
      vN++; if (h.mat == Grass) vGrass++;
      float dy = h.y - q.grade; if (dy > 0.10f && dy < 0.20f) vLevel++; else if (std::getenv("LAWN_DEBUG")) std::printf("  level %.2f,%.2f lat %.1f dy %.3f\n", x.x, x.z, lat, dy);
      { std::vector<Hit> hs = ti.at(x.x + 0.0137f, x.z + 0.0071f);  // two surfaces at one point within 4 mm: z-fight
        bool dup = false;
        for (size_t u = 0; u < hs.size() && !dup; u++) for (size_t v = u + 1; v < hs.size(); v++)
          if (std::fabs(hs[u].y - hs[v].y) < 0.004f && hs[u].y > q.grade - 0.3f && hs[u].y < q.grade + 0.5f &&
              (hs[u].mat != hs[v].mat || length(hs[u].c - hs[v].c) > 0.01f || std::fabs(hs[u].y - hs[v].y) > 0.0005f)) {  // only a seam that can shade differently
            if (std::getenv("LAWN_DEBUG")) { std::printf("  dup %.2f,%.2f lat %.1f y %.3f/%.3f mat %u/%u\n", x.x, x.z, lat, hs[u].y, hs[v].y, hs[u].mat, hs[v].mat);
              for (uint32_t id : {hs[u].tri, hs[v].tri}) { auto& t = ti.t[id]; std::printf("    tri (%.2f,%.2f,%.3f) (%.2f,%.2f,%.3f) (%.2f,%.2f,%.3f)\n", t.a.x, t.a.z, t.a.y, t.b.x, t.b.z, t.b.y, t.c.x, t.c.z, t.c.y); } }
            dup = true; break; }
        vDup += dup; }
      if (lat == 4.5f) { if (havePrev && std::fabs(h.y - prevY) > 0.06f) jumps++; prevY = h.y; havePrev = true; }
    }
    if (skip) havePrev = false;
  }
  std::printf("park verge: %d samples, grass %d, level with kerb top %d, coplanar duplicates %d, steps %d\n", vN, vGrass, vLevel, vDup, jumps);
  CHECK(vN > 300, "too few park verge samples %d", vN);
  CHECK(vGrass * 100 >= vN * 98, "park verge not turf: %d of %d", vGrass, vN);
  CHECK(vLevel * 100 >= vN * 98, "park verge not level with the kerb top: %d of %d", vLevel, vN);
  CHECK(vDup == 0, "%d coplanar duplicate surfaces on the park verge", vDup);
  CHECK(jumps == 0, "%d steps along the park verge", jumps);

  // B. the cross path at the beacon: dusty pale band from the kerb across the turf, meeting the walk
  int cN = 0, cDust = 0, cGap = 0;
  {
    Vec3 a = park.crossA, b = park.crossB; float l = std::hypot(b.x - a.x, b.z - a.z);
    for (float t = hw + 0.4f; t < l - 1.2f; t += 0.25f) {
      Vec3 x = a + (b - a) * (t / l); Hit h; cN++;
      if (!ti.top(x.x, x.z, 0.6f, h)) { cGap++; continue; }
      bool pale = h.c.x > 0.7f && h.c.y > 0.65f && std::fabs(h.c.x - h.c.z) < 0.25f;
      if (pale && (h.mat == Sand || h.mat == Pavers)) cDust++;
    }
    // band width: off the centreline by 1.2 m it is turf again
    for (float sd : {-1.2f, 1.2f}) {
      Vec3 d{(b.x - a.x) / l, 0, (b.z - a.z) / l}, r{-d.z, 0, d.x}; Vec3 x = a + d * (hw + 1.5f) + r * sd; Hit h;
      CHECK(ti.top(x.x, x.z, 0.6f, h) && h.mat == Grass, "turf missing beside the cross path at %.1f,%.1f", x.x, x.z);
    }
  }
  std::printf("cross path: %d samples, dusty pale %d, gaps %d\n", cN, cDust, cGap);
  CHECK(cN > 10 && cDust == cN, "cross path at the beacon broken: %d of %d dusty, %d gaps", cDust, cN, cGap);

  // C. apartment side keeps its footway
  int aN = 0, aPave = 0;
  for (auto& q : along) {
    if (q.p.z < -800 || q.p.z > -652) continue;
    Vec3 x = q.p + q.r * (-4.5f * ps);
    if (nearDrive(x.x, x.z, 4.0f)) continue;
    bool nearCross = false; for (const Way& w : map.ways) if (w.get("footway") == "crossing") for (auto& p : w.pts) if (std::hypot(p.x - x.x, p.z - x.z) < 4) nearCross = true;
    if (nearCross) continue;
    Hit h; if (!ti.top(x.x, x.z, q.grade + 0.5f, h)) continue; aN++; if (h.mat == Pavers) aPave++;
  }
  std::printf("apartment side: %d samples, footway %d\n", aN, aPave);
  CHECK(aN > 100 && aPave * 100 >= aN * 95, "apartment-side footway lost: %d of %d", aPave, aN);

  // D. the artificial rose walk around 14 m off the axis is gone (only the mapped walk remains)
  int roseN = 0;
  for (auto& q : along) {
    if (q.p.z < -830 || q.p.z > -742) continue;
    for (float lat = 13.0f; lat <= 15.5f; lat += 0.5f) {
      Vec3 x = q.p + q.r * (lat * ps); if (verge201::walkDist(park, x.x, x.z) < 1.5f || nearDrive(x.x, x.z, 1.0f)) continue;
      Hit h; if (ti.top(x.x, x.z, 0.3f, h) && h.mat == Pavers && h.c.x - h.c.z > 0.2f) roseN++;
    }
  }
  std::printf("rose walk samples left: %d\n", roseN);
  CHECK(roseN == 0, "artificial rose walk still drawn (%d samples)", roseN);

  // E. one continuous pale walk on way 771916787, never buried under the verge bank
  int wN = 0, wPale = 0, wBuried = 0;
  const verge201::Grade grade(map);
  for (size_t i = 1; i < walk->pts.size(); i++) {
    Vec3 a = walk->pts[i - 1], b = walk->pts[i]; float l = std::hypot(b.x - a.x, b.z - a.z);
    for (float t = 0; t < l; t += 0.5f) {
      Vec3 x = a + (b - a) * (t / l); if (fp.onPaved(x.x, x.z, 0.5f) || nearDrive(x.x, x.z, 1.5f)) continue;
      Hit h; if (!ti.top(x.x, x.z, 3.f, h)) continue; wN++;
      // An elevated top face must be the pale walk itself and follow the
      // grade. Keep the old ceiling on the rest of the route.
      if (grade.ok && grade.s(x)>=grade.start && grade.s(x)<=grade.s(grade.landing)) {
        if (h.mat!=Pavers || h.c.x<=.7f || std::abs(h.y-grade.walkPoint(x).y)>.035f) { wBuried++; continue; }
      } else if (h.y > 0.02f) { wBuried++; continue; }
      if (h.mat == Pavers && h.c.x > 0.7f && std::fabs(h.c.x - h.c.z) < 0.25f) wPale++;
    }
  }
  std::printf("mapped walk: %d samples, pale %d, buried %d\n", wN, wPale, wBuried);
  CHECK(wN > 200 && wBuried == 0 && wPale * 100 >= wN * 97, "mapped walk not one pale path: %d pale, %d buried of %d", wPale, wBuried, wN);

  // F. ground under the surveyed fixtures (VergeSurvey.md): turf or path, near the fitted foot height
  struct F { const char* name; float x, z, y, tol; };
  const F fx[] = {{"nearest fan palm", -372.98f, -785.25f, 0.15f, 0.3f}, {"fan palm behind beacon", -369.51f, -798.03f, 0.39f, 0.3f},
                  {"palm with pale base", -366.77f, -807.22f, 0.65f, 0.3f}, {"far trunk", -361.98f, -820.27f, 1.08f, 0.5f},
                  {"street lantern", -372.66f, -794.43f, 0.13f, 0.2f}, {"crossing beacon", -374.26f, -789.39f, 0.11f, 0.2f},
                  {"sapling", -375.11f, -776.63f, -0.08f, 0.3f}, {"path lantern", -364.57f, -794.50f, -0.08f, 0.2f}, {"black bin", -359.87f, -818.40f, 1.08f, 1.2f}};
  for (const F& f : fx) {
    Hit h; bool ok = ti.top(f.x, f.z, f.y + 1.5f, h);
    std::printf("  %-24s ground %+.2f (fitted %+.2f) mat %u\n", f.name, ok ? h.y : -99.f, f.y, ok ? h.mat : 99u);
    CHECK(ok && (h.mat == Grass || h.mat == Sand || h.mat == Pavers) && std::fabs(h.y - f.y) <= f.tol, "%s: ground %.2f vs fitted %.2f", f.name, ok ? h.y : -99.f, f.y);
  }
  std::printf(fails ? "lawnstrip: %d FAILED\n" : "lawnstrip: all checks passed\n", fails);
  return fails ? 1 : 0;
}
