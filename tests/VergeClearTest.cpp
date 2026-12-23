// Lane clearance of the Landscape layer on the real map (docs/VergeClear.md). Portable C++23; lane: test (Linux).
// Builds only the Landscape layer, then checks it against every mapped carriageway, the open tunnel approaches and
// the raised St Regis deck: footprints of trunks, poles and benches, and the actual LOD0 trunk, palm and pole
// triangles below the low canopy height, transformed exactly as the renderer places them.
#include "Landscape.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "RegisDrive.hpp"
#include "VergeClear.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>
#include <vector>
using namespace pearl;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("FAIL: " __VA_ARGS__); std::printf("\n"); ++fails; } } while (0)

struct Lane { float ax, az, bx, bz, half; int64_t way; bool tunnel; float ay = 0, by = 0; bool minor = false; };
struct Index {
  std::vector<Lane> segs; std::unordered_map<int64_t, std::vector<int>> grid; float cs = 24;
  int64_t key(int i, int j) const { return (int64_t(i) + 100000) * 400009 + (int64_t(j) + 100000); }
  void build() {
    for (size_t k = 0; k < segs.size(); k++) {
      const Lane& s = segs[k]; float m = s.half + 1;
      for (int i = int(std::floor((std::min(s.ax, s.bx) - m) / cs)); i <= int(std::floor((std::max(s.ax, s.bx) + m) / cs)); i++)
        for (int j = int(std::floor((std::min(s.az, s.bz) - m) / cs)); j <= int(std::floor((std::max(s.az, s.bz) + m) / cs)); j++) grid[key(i, j)].push_back(int(k));
    }
  }
  // signed clearance from the nearest carriageway edge (negative inside), and that way. With a base height, decks
  // passing well overhead (bridges, the Gewan deck) and minor aisles are ignored: only lanes at the object's level count.
  float clear(float x, float z, int64_t* way = nullptr, const float* base = nullptr) const {
    float best = 1e9f;
    auto it = grid.find(key(int(std::floor(x / cs)), int(std::floor(z / cs))));
    if (it == grid.end()) return best;
    for (int k : it->second) {
      const Lane& s = segs[size_t(k)];
      float dx = s.bx - s.ax, dz = s.bz - s.az, l2 = dx * dx + dz * dz;
      float t = l2 > 1e-9f ? std::clamp(((x - s.ax) * dx + (z - s.az) * dz) / l2, 0.f, 1.f) : 0.f;
      if (base && (s.minor || s.ay + (s.by - s.ay) * t - *base > vergeclear::kLowCanopy + 0.5f)) continue;
      float d = std::hypot(x - s.ax - dx * t, z - s.az - dz * t) - s.half;
      if (d < best) { best = d; if (way) *way = s.way; }
    }
    return best;
  }
};

int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  CHECK(!map.ways.empty(), "map did not load");
  Scene sc; buildLandscape(sc, map);
  const LandscapeStats& st = landscapeStats(); const vergeclear::Stats& vc = vergeclear::stats();
  std::printf("landscape: trees %zu palms %zu lamps %zu shrubs %zu hedges %zu beds %zu tufts %zu benches %zu instances %zu\n",
              st.trees, st.palms, st.lamps, st.shrubs, st.hedgeRuns, st.beds, st.tufts, st.benches, st.instances);
  std::printf("vergeclear: tunnel pieces %zu, own-way refusals %zu, regis deck refusals %zu, regis rings %zu, regis lamp stations %zu, canopy turned %zu swapped %zu trimmed %zu refused %zu\n",
              vc.tunnelSegs, vc.ownWay, vc.regisDeck, vc.regisRing, vc.regisLamps, vc.turned, vc.swapped, vc.trimmed, vc.canopy);

  // Every carriageway at its nominal paved half width, no margin. Tunnels only where open to the sky.
  Index idx; size_t lusailOpen = 0;
  for (const Way& w : map.ways) {
    if (w.get("pearl") != "road" || !isDrivable(w) || w.pts.size() < 2) continue;
    bool tn = isTunnel(w); float half = roadHalfWidth(w);
    size_t n = w.pts.size(), segs = n - 1 + (w.closed && n > 2 ? 1 : 0); float L = 0;
    for (size_t i = 0; i < segs; i++) L += std::hypot(w.pts[(i + 1) % n].x - w.pts[i].x, w.pts[(i + 1) % n].z - w.pts[i].z);
    float s0 = 0;
    for (size_t i = 0; i < segs; i++) {
      Vec3 a = w.pts[i], b = w.pts[(i + 1) % n]; float l = std::hypot(b.x - a.x, b.z - a.z);
      int m = tn ? std::max(1, int(std::ceil(l / 2.f))) : 1;
      for (int j = 0; j < m; j++) {
        float t0 = float(j) / float(m), t1 = float(j + 1) / float(m);
        float y0 = wayHeight(w, s0 + l * t0, L), y1 = wayHeight(w, s0 + l * t1, L);
        if (tn && std::max(y0, y1) <= vergeclear::kCoverY) continue;
        bool minor = w.get("service") == "parking_aisle" || w.get("service") == "driveway" || w.get("access") == "private";
        idx.segs.push_back({a.x + (b.x - a.x) * t0, a.z + (b.z - a.z) * t0, a.x + (b.x - a.x) * t1, a.z + (b.z - a.z) * t1, half, w.id, tn, y0, y1, minor});
        if (w.id == 563391869) ++lusailOpen;
      }
      s0 += l;
    }
  }
  idx.build();
  CHECK(lusailOpen > 20, "Lusail Street tunnel 563391869 must expose its open approaches (%zu pieces)", lusailOpen);
  CHECK(vc.tunnelSegs > 0, "Landscape indexed no open tunnel approach");

  // 1. Footprints of trunks, palm stems, poles and benches stay off every carriageway, their own way included.
  const char* kinds[] = {"trunk", "palm", "lamp", "bench"};
  size_t bad = 0, near = 0;
  for (const LandscapeSolid& s : landscapeSolids()) {
    int64_t way = 0; float c = idx.clear(s.p.x, s.p.z, &way) - s.radius;
    if (c < 0.f) { if (bad++ < 12) std::printf("  solid in carriageway: %s at (%.2f, %.2f) way %lld by %.2f m\n", kinds[int(s.kind)], s.p.x, s.p.z, (long long)way, -c); }
    else if (c < 0.3f) ++near;
  }
  std::printf("solids %zu: in a carriageway %zu, within 0.3 m of an edge %zu\n", landscapeSolids().size(), bad, near);
  CHECK(bad == 0, "%zu trunks, stems or poles stand in a carriageway", bad);

  // 2. Actual LOD0 meshes: the trunk, stem, pole and foliage triangles below the low canopy height.
  auto has = [&](const Mesh& m, uint32_t mat) { for (const Vertex& v : m.v) if (v.mat == mat) return true; return false; };
  std::unordered_map<uint32_t, int> cls;   // 1 tree or palm (Bark), 2 lamp (Lamp material)
  size_t meshBad[3] = {0, 0, 0}, checked = 0;
  for (const Instance& in : sc.objects) {
    if (in.nearD != 0) continue;
    auto it = cls.find(in.mesh);
    if (it == cls.end()) { const Mesh& m = sc.meshes[in.mesh]; it = cls.emplace(in.mesh, has(m, Bark) ? 1 : has(m, Lamp) ? 2 : 0).first; }
    if (!it->second || idx.clear(in.p.x, in.p.z) > 12.f) continue;
    ++checked;
    float cy = std::cos(in.yaw), sn = std::sin(in.yaw); bool hit = false; float worst = 0; int64_t way = 0;
    for (const Vertex& v : sc.meshes[in.mesh].v) {
      if (v.p.y * in.scale.y >= vergeclear::kLowCanopy) continue;
      float x = v.p.x * in.scale.x, z = v.p.z * in.scale.z;
      int64_t wy = 0; float c = idx.clear(in.p.x + x * cy - z * sn, in.p.z + x * sn + z * cy, &wy, &in.p.y);
      if (c < 0.f) { hit = true; if (c < worst) { worst = c; way = wy; } }
    }
    if (hit && meshBad[it->second]++ < 12) std::printf("  %s mesh %u at (%.2f, %.2f) reaches %.2f m into way %lld below %.1f m\n", it->second == 1 ? "plant" : "lamp", in.mesh, in.p.x, in.p.z, -worst, (long long)way, vergeclear::kLowCanopy);
  }
  std::printf("LOD0 instances near roads %zu: plants reaching a carriageway %zu, lamps %zu\n", checked, meshBad[1], meshBad[2]);
  CHECK(meshBad[1] == 0 && meshBad[2] == 0, "low trunks, foliage or poles reach a carriageway (%zu plants, %zu lamps)", meshBad[1], meshBad[2]);

  // 3. Reported sites: Lusail tunnel open approach and the Ras Bu Al Rubbi loop that passes its own start.
  struct Site { const char* name; float x, z; };
  for (Site s : {Site{"Lusail Street tunnel approach", -2372.88f, -382.85f}, Site{"Lusail Street tunnel west ramp", -2593.31f, -147.44f}, Site{"Ras Bu Al Rubbi loop", 1594.27f, 1318.40f}}) {
    float nearest = 1e9f;
    for (const LandscapeSolid& o : landscapeSolids()) nearest = std::min(nearest, std::hypot(o.p.x - s.x, o.p.z - s.z));
    std::printf("site %s: nearest solid %.2f m, carriageway clearance of nearest solid checked above\n", s.name, nearest);
    CHECK(nearest > 2.0f, "%s still has a solid %.2f m from the measured lane hit", s.name, nearest);
  }

  // 4. St Regis: no generic furniture on the raised deck or its flares, the two circles left to Landmarks.
  if (regis::matches(map)) {
    size_t onDeck = 0, beside = 0;
    for (const LandscapeSolid& o : landscapeSolids()) {
      if (regis::contains(o.p, 0.3f)) { if (onDeck++ < 8) std::printf("  on St Regis deck: %s at (%.2f, %.2f)\n", kinds[int(o.kind)], o.p.x, o.p.z); }
      else if (regis::contains(o.p, 3.f)) ++beside;
    }
    size_t inRing = 0;
    for (const Instance& in : sc.objects) {
      if (in.nearD != 0) continue;
      for (Vec3 c : {regis::lower, regis::upper}) if (std::hypot(in.p.x - c.x, in.p.z - c.z) < regis::outerUpper) ++inRing;
    }
    std::printf("St Regis: solids on deck %zu, within 3 m outside the edge %zu, near instances inside the circles %zu, rings skipped %zu, lamp stations skipped %zu\n", onDeck, beside, inRing, vc.regisRing, vc.regisLamps);
    CHECK(onDeck == 0, "%zu solids on the raised St Regis deck", onDeck);
    CHECK(inRing == 0, "%zu Landscape instances inside the St Regis circles", inRing);
    CHECK(vc.regisLamps > 0, "generic lamp stations on the graded St Regis ways were not skipped");
  } else std::printf("St Regis: map does not match the fitted drive, generic placement unchanged\n");

  // 5. Character: the island stays green.
  CHECK(st.trees > 500 && st.palms > 300 && st.lamps > 500 && st.hedgeRuns > 100, "too few placements");
  const char* minGreen = std::getenv("VERGE_MIN_GREEN");
  if (minGreen) CHECK(double(st.trees + st.palms) >= std::atof(minGreen), "trees and palms %zu below %s", st.trees + st.palms, minGreen);
  std::printf(fails ? "vergeclear: %d failures\n" : "vergeclear: ok\n", fails);
  return fails ? 1 : 0;
}
