// Street 201 east of the Qanat bridge (docs/CanalVerge.md): the clipped hedge behind the walk on the approach and the
// understorey and screen masses in garden 1035999942 beyond the water. Portable C++23; lane: test (Linux).
// Build: tests/check-canalverge.sh (needs src/Landscape.cpp with the CanalVerge hook).
#include "CanalVerge.hpp"
#include "Geo.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "NightLights.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include "World.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <vector>
using namespace pearl;
namespace cv = pearl::canalverge;
namespace {
int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
using Kind = LandscapeSolidKind;
float dist(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
struct Hit { float y = -100; uint32_t mat = Count; };
struct Surface {   // visible terrain and road triangles round the bridge (as CanalLampsTest)
  struct Face { Vec3 a, b, c; uint32_t mat; };
  std::vector<Face> faces;
  void add(const Scene& scene) {
    for (const auto& o : scene.objects) {
      if (o.nearD || o.yaw || o.farD < 1000) continue;
      const auto& m = scene.meshes[o.mesh];
      for (size_t i = 0; i < m.i.size(); i += 3) {
        const auto& v = m.v[m.i[i]];
        Vec3 a = v.p + o.p, b = m.v[m.i[i + 1]].p + o.p, c = m.v[m.i[i + 2]].p + o.p;
        if (std::min({a.x, b.x, c.x}) > -290 || std::max({a.x, b.x, c.x}) < -395 || std::min({a.z, b.z, c.z}) > -780 ||
            std::max({a.z, b.z, c.z}) < -935 || cross(b - a, c - a).y < 1.e-7f || v.mat == RoadMark) continue;
        faces.push_back({a, b, c, v.mat});
      }
    }
  }
  Hit at(Vec3 p) const {
    Hit h;
    for (const auto& [a, b, c, mat] : faces) {
      if (p.x < std::min({a.x, b.x, c.x}) || p.x > std::max({a.x, b.x, c.x}) || p.z < std::min({a.z, b.z, c.z}) || p.z > std::max({a.z, b.z, c.z})) continue;
      float det = cross(b - a, c - a).y, u = cross(p - a, c - a).y / det, v = cross(b - a, p - a).y / det;
      if (u < -1.e-5f || v < -1.e-5f || u + v > 1.00001f) continue;
      float y = a.y + (b.y - a.y) * u + (c.y - a.y) * v;
      if (y > h.y) h = {y, mat};
    }
    return h;
  }
};
float segD(Vec3 p, Vec3 a, Vec3 b) { return cv::segDist(p.x, p.z, a, b); }
float wayDist(const Way& w, Vec3 p) { float d = 1e9f; for (size_t i = 1; i < w.pts.size(); ++i) d = std::min(d, segD(p, w.pts[i - 1], w.pts[i])); return d; }
// planar footprint sample points of a hedge piece (kit hedge long on local x)
std::vector<Vec3> footprint(const cv::Item& it, float len, float wid) {
  std::vector<Vec3> v; Vec3 d{std::cos(it.yaw), 0, std::sin(it.yaw)}, n{-d.z, 0, d.x};
  for (float u : {-.5f, -.25f, 0.f, .25f, .5f}) for (float s : {-.5f, 0.f, .5f}) v.push_back(it.p + d * (u * len) + n * (s * wid));
  return v;
}
}  // namespace

int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  Surface floor;
  { Scene s; buildTerrainStats(s, map); floor.add(s); }
  { Scene s; buildRoadsStats(s, map); floor.add(s); }
  RoadFootprint roads(map);
  const Way *garden = nullptr, *gwalk = nullptr; std::vector<const Way*> paths, carriage, water;
  for (const Way& w : map.ways) {
    if (w.id == cv::kGarden) garden = &w;
    if (w.id == cv::kGardenWalk) gwalk = &w;
    if (w.get("pearl") == "path") paths.push_back(&w);
    if (w.get("pearl") == "road" && isDrivable(w)) carriage.push_back(&w);
    if (w.get("pearl") == "water" && w.closed) water.push_back(&w);
  }
  CHECK(garden && gwalk, "garden 1035999942 or walk 772666895 missing");
  if (!garden || !gwalk) return 1;
  Scene scene; buildLandscape(scene, map);
  const auto solids = landscapeSolids();
  const cv::Stats st = cv::stats();
  const auto plan = cv::pieces();
  std::printf("canalverge: hedge pieces %d of %zu (verge strip %d, skipped %d, generic low plants cleared %d) length %.2f m; garden under %d palm-foot %d screen %d rejected %d\n",
              st.hedgePieces, plan.size(), st.verge, st.hedgeSkipped, st.cleared, st.hedgeLen, st.under, st.palmFoot, st.screen, st.rejected);
  for (size_t k = 0; k < st.why.size(); ++k) if (st.why[k]) std::printf("hedge piece %zu blocked: reasons %u\n", k, st.why[k]);
  CHECK(st.hedgePieces + st.verge == int(plan.size()) && st.hedgeSkipped == 0, "every hedge piece outside the 9 m verge strip placed");
  CHECK(st.verge <= 2, "%d pieces held back by the verge strip", st.verge);
  if (std::getenv("CANALVERGE_PROBE")) {   // ground across the hedge line: along s every 1 m, across -2.5..+3 m (+ east)
    for (float s = 0; s <= cv::hedgeLength() + .01f; s += 1.f) {
      cv::HedgeAt h = cv::hedgeAt(s); std::printf("probe s %5.1f (%.2f, %.2f):", s, h.x, h.z);
      for (float o = -2.5f; o <= 3.01f; o += .5f) { Vec3 q{h.x - h.dz * o, 0, h.z + h.dx * o}; Hit g = floor.at(q); std::printf(" %+.2f%c", g.y, g.mat == Grass ? 'g' : g.mat == Pavers ? 'p' : g.mat == Sand ? 's' : '?'); }
      std::printf("\n");
    }
  }
  CHECK(st.hedgeLen > 12.f && st.hedgeLen < 20.f, "hedge length %.2f", st.hedgeLen);
  CHECK(st.under + st.palmFoot >= 18 && st.screen >= 8, "garden counts under %d palm %d screen %d", st.under, st.palmFoot, st.screen);
  CHECK(st.under + st.palmFoot + st.screen <= 90, "garden budget");

  auto clearOfPaths = [&](Vec3 q) { float m = 1e9f; for (auto* w : paths) m = std::min(m, wayDist(*w, q) - .5f * tagFloat(*w, "pearl:width", 2.f)); return m; };
  auto clearOfRoads = [&](Vec3 q) { float m = 1e9f; for (auto* w : carriage) m = std::min(m, wayDist(*w, q) - roadHalfWidth(*w)); return m; };
  auto inWater = [&](Vec3 q) { for (auto* w : water) if (cv::ringHas(w->pts, q.x, q.z)) return true; return false; };
  auto waterEdge = [&](Vec3 q) { float m = 1e9f; for (auto* w : water) m = std::min(m, cv::ringEdge(w->pts, q.x, q.z)); return m; };

  // --- A. hedge pieces: on turf, seated, waist high, clear of the walk, the drive, the bridge and every stem
  float minPath = 1e9f, maxFront = 0, minRoad = 1e9f, minSolid = 1e9f, gLo = 1e9f, gHi = -1e9f, tLo = 1e9f, tHi = 0;
  std::vector<cv::Item> hedge;
  for (const auto& it : st.items) if (it.role == 0) hedge.push_back(it);
  for (size_t k = 0; k < hedge.size(); ++k) {
    const auto& it = hedge[k];
    const float len = it.scale.x * cv::kTemplateL, wid = it.scale.z * cv::kTemplateW, top = it.p.y + it.scale.y * cv::kTemplateH;
    float gmax = -1e9f, gmin = 1e9f;
    for (Vec3 q : footprint(it, len, wid)) {
      Hit h = floor.at(q);
      CHECK(h.mat == Grass, "hedge %zu: footprint on turf (mat %u at %.2f, %.2f)", k, h.mat, q.x, q.z);
      gmax = std::max(gmax, h.y); gmin = std::min(gmin, h.y);
      minPath = std::min(minPath, clearOfPaths(q)); minRoad = std::min(minRoad, clearOfRoads(q));
      CHECK(!roads.onCarriageway(q.x, q.z, h.y) && !inWater(q), "hedge %zu: off carriageway and water", k);
      for (const auto& s : solids) minSolid = std::min(minSolid, dist(s.p, q) - s.radius);
    }
    // the rendered near hedge: every foot vertex under the turf, the clipped top waist high over the walk side
    float footOver = -1e9f, footUnder = 1e9f, topLo = 1e9f, topHi = -1e9f; int verts = 0;
    for (const Instance& i : scene.objects) {
      if (dist(i.p, it.p) > .005f || i.nearD != 0) continue;
      const Mesh& m = scene.meshes[i.mesh]; Vec3 lo, hi; Geo::bounds(m, lo, hi);
      for (const Vertex& v : m.v) {
        Vec3 q = i.p + render::rotation(i.yaw, i.pitch, i.roll) * Vec3{v.p.x * i.scale.x, v.p.y * i.scale.y, v.p.z * i.scale.z};
        Hit h = floor.at(q); if (h.mat == Count) continue;
        if (v.p.y < lo.y + .02f) { footOver = std::max(footOver, q.y - h.y); footUnder = std::min(footUnder, q.y - h.y); ++verts; }
        if (v.p.y > hi.y - .02f) { topLo = std::min(topLo, q.y - h.y); topHi = std::max(topHi, q.y - h.y); }
      }
    }
    CHECK(verts > 8 && footOver <= .002f && footUnder > -.45f, "hedge %zu: foot %.3f..%.3f against the turf (%d verts)", k, footUnder, footOver, verts);
    CHECK(topLo > .72f && topHi < 1.45f, "hedge %zu: top %.2f..%.2f over the turf", k, topLo, topHi);
    gLo = std::min(gLo, gmin); gHi = std::max(gHi, gmax); tLo = std::min(tLo, topLo); tHi = std::max(tHi, topHi);
    maxFront = std::max(maxFront, clearOfPaths(it.p));
    std::printf("hedge %zu: centre (%.2f, %.3f, %.2f) yaw %.3f roll %.3f len %.2f depth %.2f top %.3f; turf %.3f..%.3f, foot %.3f..%.3f, top %.2f..%.2f over turf\n",
                k, it.p.x, it.p.y, it.p.z, it.yaw, it.roll, len, wid, top, gmin, gmax, footUnder, footOver, topLo, topHi);
    // two LOD bands on the kit hedge
    int bands = 0; float end = 0;
    for (const Instance& i : scene.objects) if (dist(i.p, it.p) < .005f && std::fabs(i.yaw - it.yaw) < 1e-4f) { CHECK(i.nearD <= end + 1e-3f, "hedge %zu: LOD gap", k); end = std::max(end, i.farD); ++bands; }
    CHECK(bands == 2 && end >= 400.f, "hedge %zu: %d bands to %.0f m", k, bands, end);
  }
  std::printf("hedge: turf %.3f..%.3f, top over turf %.2f..%.2f, path edge clearance %.2f (centre up to %.2f), carriageway %.2f, nearest stem/pole %.2f\n",
              gLo, gHi, tLo, tHi, minPath, maxFront, minRoad, minSolid);
  CHECK(minPath >= .3f && maxFront < 6.5f, "hedge faces the walk: clearance %.2f, centre %.2f", minPath, maxFront);
  CHECK(minRoad >= 1.5f && minSolid >= .25f, "hedge clear of the drive %.2f and stems %.2f", minRoad, minSolid);
  if (!hedge.empty()) {   // north end meets the parapet's south end (wallRight -355.88, -834.39); south end behind the bin
    const auto& n = hedge.front();
    Vec3 d{std::cos(n.yaw), 0, std::sin(n.yaw)}; Vec3 tip = n.p - d * (.5f * n.scale.x * cv::kTemplateL);
    if (tip.z > n.p.z) tip = n.p + d * (.5f * n.scale.x * cv::kTemplateL);
    std::printf("hedge north tip (%.2f, %.2f) to wall end %.2f m; bin (-360.22, -817.74) to hedge line %.2f m\n", tip.x, tip.z, dist(tip, {-355.88f, 0, -834.39f}),
                [&] { float m = 1e9f; for (const auto& h : hedge) m = std::min(m, dist(h.p, {-360.22f, 0, -817.74f})); return m; }());
    CHECK(dist(tip, {-355.88f, 0, -834.39f}) < (st.verge ? 6.5f : 2.4f), "hedge reaches towards the parapet end");
  }

  // --- B. garden shrubs: inside the garden, on turf, off paving and water, breathing space round stems
  std::vector<cv::Item> sh; for (const auto& it : st.items) if (it.role) sh.push_back(it);
  auto boundsOf = [&](const cv::Item& it, Vec3& lo, Vec3& hi) {
    for (const Instance& i : scene.objects) if (dist(i.p, it.p) < .005f && i.nearD == 0 && std::fabs(i.yaw - it.yaw) < 1e-5f) { Geo::bounds(scene.meshes[i.mesh], lo, hi); return true; }
    return false;
  };
  float minTrunk = 1e9f, minPole = 1e9f, minWalk = 1e9f, minR = 1e9f, minW = 1e9f, hLo = 1e9f, hHi = 0, x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
  std::set<int> scales; int pav = 0;
  for (size_t k = 0; k < sh.size(); ++k) {
    const auto& it = sh[k]; const float r = cv::kShrubR * std::max(it.scale.x, it.scale.z);
    Vec3 lo, hi; CHECK(boundsOf(it, lo, hi), "shrub %zu: instance found", k);
    CHECK(cv::ringHas(garden->pts, it.p.x, it.p.z), "shrub %zu inside the garden", k);
    for (int j = -1; j < 8; ++j) {
      Vec3 q = j < 0 ? it.p : it.p + right(j * .785398f) * (r * .8f);
      Hit h = floor.at(q);
      if (h.mat != Grass) ++pav;
      if (j < 0) CHECK(it.p.y + lo.y * it.scale.y <= h.y + .001f && it.p.y + lo.y * it.scale.y > h.y - .12f, "shrub %zu: seated (%.3f vs turf %.3f)", k, it.p.y + lo.y * it.scale.y, h.y);
      CHECK(!roads.onCarriageway(q.x, q.z, h.y) && !inWater(q), "shrub %zu: off carriageway and water", k);
    }
    for (const auto& s : solids) {
      const float d = dist(s.p, it.p) - r - s.radius;
      if (s.kind == Kind::Trunk || s.kind == Kind::PalmTrunk) minTrunk = std::min(minTrunk, d); else minPole = std::min(minPole, d);
    }
    minWalk = std::min(minWalk, clearOfPaths(it.p) - r); minR = std::min(minR, clearOfRoads(it.p) - r); minW = std::min(minW, waterEdge(it.p));
    const float h = it.scale.y * hi.y; hLo = std::min(hLo, h); hHi = std::max(hHi, h);
    x0 = std::min(x0, it.p.x); x1 = std::max(x1, it.p.x); z0 = std::min(z0, it.p.z); z1 = std::max(z1, it.p.z);
    scales.insert(int(it.scale.x * 10));
    int bands = 0; float end = 0;
    for (const Instance& i : scene.objects) if (dist(i.p, it.p) < .005f && std::fabs(i.yaw - it.yaw) < 1e-5f) { CHECK(i.nearD <= end + 1e-3f, "shrub %zu: LOD gap", k); end = std::max(end, i.farD); ++bands; }
    CHECK(bands == 2 && end >= 500.f, "shrub %zu: %d bands to %.0f m", k, bands, end);
    if (k < 12 || it.role == 2) std::printf("shrub %zu role %u at (%.2f, %.3f, %.2f) scale %.2f/%.2f/%.2f height %.2f\n", k, it.role, it.p.x, it.p.y, it.p.z, it.scale.x, it.scale.y, it.scale.z, h);
  }
  std::printf("garden: %zu shrubs in x %.1f..%.1f z %.1f..%.1f, heights %.2f..%.2f m, %zu scale classes; edge to stems %.2f poles %.2f walk %.2f carriageway %.2f; centres to water %.2f; rim samples off turf %d\n",
              sh.size(), x0, x1, z0, z1, hLo, hHi, scales.size(), minTrunk, minPole, minWalk, minR, minW, pav);
  CHECK(minTrunk >= cv::kTrunkAir - .01f && minPole >= cv::kPoleAir - .01f, "breathing space round stems %.2f, poles %.2f", minTrunk, minPole);
  CHECK(minWalk >= cv::kPathM - .01f && minR >= cv::kRoadM - .01f && minW >= cv::kWaterM, "walk %.2f carriageway %.2f water %.2f", minWalk, minR, minW);
  CHECK(pav == 0, "%d shrub rim samples on paving", pav);
  CHECK(scales.size() >= 8 && hHi - hLo > 1.2f, "natural mix: %zu scale classes, heights %.2f..%.2f", scales.size(), hLo, hHi);
  // no box wall: along the east edge the screen masses leave gaps (coverage of the edge between 35 % and 92 %)
  {
    Vec3 a = garden->pts[0], b = garden->pts[1]; int cov = 0, n = 0;
    for (float t = .02f; t < .62f; t += .01f, ++n) {   // the edge segment inside the search window
      Vec3 q = a + (b - a) * t; bool hit = false;
      for (const auto& it : sh) if (it.role == 2 && cv::segDist(it.p.x, it.p.z, a, b) < 6.f) {
        Vec3 d = b - a; d = d / std::hypot(d.x, d.z); float along = (it.p.x - q.x) * d.x + (it.p.z - q.z) * d.z;
        if (std::fabs(along) < cv::kShrubR * it.scale.x) hit = true;
      }
      cov += hit;
    }
    std::printf("east screen covers %d of %d edge samples\n", cov, n);
    CHECK(cov > n * 35 / 100 && cov < n * 92 / 100, "screen coverage %d / %d", cov, n);
  }
  // screening: rays from film cameras 906, 909, 915 (eye) across the garden at 0.8..3 m over the turf
  {
    const Vec3 cams[3] = {{-360.05f, 2.86f, -835.21f}, {-356.65f, 3.12f, -842.97f}, {-349.58f, 3.34f, -858.34f}};
    for (const Vec3& cam : cams) {
      int hit = 0, n = 0;
      for (float x = -322.f; x <= -302.f; x += 1.f) for (float y : {.8f, 1.6f, 2.4f}) {
        // target: just inside the east edge at the same x
        Vec3 a = garden->pts[0], b = garden->pts[1]; float t = (x - a.x) / (b.x - a.x); Vec3 tg = a + (b - a) * t; tg.y = y; tg.x -= .5f;
        ++n; bool blocked = false;
        for (const auto& it : sh) {   // shrub as an ellipsoid
          Vec3 lo, hi; boundsOf(it, lo, hi);
          Vec3 c{it.p.x, it.p.y + .5f * hi.y * it.scale.y, it.p.z}; Vec3 rr{cv::kShrubR * it.scale.x, .5f * hi.y * it.scale.y, cv::kShrubR * it.scale.z};
          for (float s = 0; s <= 1.f && !blocked; s += .01f) { Vec3 p = cam + (tg - cam) * s, q = p - c; if (q.x * q.x / (rr.x * rr.x) + q.y * q.y / (rr.y * rr.y) + q.z * q.z / (rr.z * rr.z) < 1) blocked = true; }
          if (blocked) break;
        }
        hit += blocked;
      }
      std::printf("camera (%.1f, %.1f): %d of %d low rays to the garden's east edge pass through new greenery\n", cam.x, cam.z, hit, n);
    }
  }
  // determinism
  { Scene s2; buildLandscape(s2, map); CHECK(s2.objects.size() == scene.objects.size() && cv::stats().items.size() == st.items.size(), "non-deterministic build"); }
  std::printf("landscape: %zu instances, %zu meshes, %zu mesh bytes, %zu solids\n", landscapeStats().instances, landscapeStats().meshes, landscapeStats().meshBytes, solids.size());
  std::printf("%d checks, %d failures\n", checks, fails);
  return fails ? 1 : 0;
}
