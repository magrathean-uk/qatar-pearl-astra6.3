// Street 201 opening, east verge (docs/VergeTrees.md): the four measured fan palm stems, their crown heights and fan
// crowns, the whitewashed third foot, sapling and surveyed lanterns, open lawn and clear fixtures. Portable; lane test.
// Build: tests/check-fanrow.sh (c++ -std=c++23 -Isrc tests/VergeTest.cpp src/Landscape*.cpp src/Map.cpp).
#include "Geo.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "VergeTrees.hpp"
#include "World.hpp"
#include <algorithm>
#include <cstdio>
#include <set>
#include <string>
using namespace pearl;
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

// distance to a polyline and the signed lateral offset (+ east of the northbound Street 201 chain)
static float polyD(const std::vector<Vec3>& pts, float x, float z, float* lat = nullptr) {
  float best = 1e9f, sl = 0;
  for (size_t i = 0; i + 1 < pts.size(); i++) {
    float ax = pts[i].x, az = pts[i].z, dx = pts[i + 1].x - ax, dz = pts[i + 1].z - az, l2 = dx * dx + dz * dz;
    float t = l2 > 0 ? std::clamp(((x - ax) * dx + (z - az) * dz) / l2, 0.f, 1.f) : 0.f;
    float d = std::hypot(x - ax - dx * t, z - az - dz * t);
    if (d < best) { best = d; sl = (dx * (z - az) - dz * (x - ax)) > 0 ? 1.f : -1.f; }
  }
  if (lat) *lat = sl * best;
  return best;
}

int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  std::vector<Vec3> road, walk, chainCross; float hw = 3.1f;
  for (const Way& w : map.ways) {
    if (w.id == 256499053) { road.assign(w.pts.rbegin(), w.pts.rend()); hw = roadHalfWidth(w); }   // northbound
    if (w.id == 771916787) walk = w.pts;
    if (w.get("pearl") == "point" && w.get("highway") == "crossing" && !w.pts.empty()) chainCross.push_back(w.pts[0]);
    if (w.get("pearl") == "path" && w.get("footway") == "crossing") for (Vec3 p : w.pts) chainCross.push_back(p);
  }
  CHECK(road.size() > 3 && walk.size() > 3, "Street 201 (%zu) or walk 771916787 (%zu) missing", road.size(), walk.size());
  auto lat201 = [&](float x, float z) { float l = 0; polyD(road, x, z, &l); return l; };
  Scene sc; buildLandscape(sc, map);
  const LandscapeStats& st = landscapeStats();
  const auto& solids = landscapeSolids();
  std::printf("fanrow: landscape instances %zu, %.2f MB unique, palms %zu trees %zu lamps %zu, key1 %zu\n", st.instances, st.meshBytes / 1048576.0, st.palms, st.trees, st.lamps, st.key1Items);
  CHECK(st.meshBytes < 35u * 1048576u && st.instances <= 65000, "budgets: %.2f MB, %zu instances", st.meshBytes / 1048576.0, st.instances);

  // --- the four stems: one palm trunk each, on the measured foot, fan crowns at the measured heights
  std::vector<const Instance*> stemI(4, nullptr); std::set<uint32_t> meshes; float tops[4] = {};
  for (int k = 0; k < 4; k++) {
    const verge::Stem& m = verge::kStems[k];
    size_t n = 0; for (const LandscapeSolid& s : solids) if (s.kind == LandscapeSolidKind::PalmTrunk && std::hypot(s.p.x - m.x, s.p.z - m.z) < 0.35f) n++;
    CHECK(n == 1, "stem %d: %zu palm trunks at the survey point (%.2f, %.2f)", k + 1, n, m.x, m.z);
    for (const Instance& i : sc.objects) if (i.nearD == 0 && std::hypot(i.p.x - m.x, i.p.z - m.z) < 0.05f && i.farD > 40 && i.farD < 60) stemI[size_t(k)] = &i;
    const Instance* in = stemI[size_t(k)];
    CHECK(in, "stem %d: no near palm instance", k + 1); if (!in) continue;
    const Mesh& me = sc.meshes[in->mesh]; Vec3 lo, hi; Geo::bounds(me, lo, hi); meshes.insert(in->mesh);
    float top = hi.y * in->scale.y, reach = 0.5f * ((hi.x - lo.x) + (hi.z - lo.z)) * 0.5f * in->scale.x, foot = in->p.y, want = verge::kKerbTop + qanatCrest(m.z);
    tops[k] = top;
    size_t atlas = 0, blade = 0, bark = 0, white = 0;
    for (size_t t = 0; t + 2 < me.i.size(); t += 3) { const Vertex& a = me.v[me.i[t]]; if (a.mat == Leaves) (a.u >= 2 ? atlas : blade)++; }
    for (const Vertex& v : me.v) if (v.mat == Bark && v.p.y * in->scale.y < 0.9f && v.p.y > 0) { bark++; if (v.c.x > 0.75f && v.c.y > 0.75f) white++; }
    std::printf("stem %d (%.2f, %.2f) lat %.2f: foot %.2f (ground model %.2f) top %.2f (survey %.2f) crown reach %.2f scale %.3f/%.3f whitewash %zu/%zu\n",
                k + 1, m.x, m.z, lat201(m.x, m.z), foot, want, top, m.top, reach, in->scale.x, in->scale.y, white, bark);
    CHECK(std::fabs(top - m.top) < 0.3f, "stem %d crown top %.2f, survey %.2f", k + 1, top, m.top);
    CHECK(foot > want - 0.12f && foot < want + 0.06f, "stem %d foot %.2f off the verge model %.2f (floating or buried)", k + 1, foot, want);
    CHECK(lo.y * in->scale.y < -0.1f, "stem %d trunk must reach into the ground", k + 1);
    CHECK(atlas == 0 && blade > 1000, "stem %d needs a fan crown (atlas %zu, blade %zu)", k + 1, atlas, blade);
    CHECK(reach > 1.4f && reach < 2.8f, "stem %d crown reach %.2f (survey about 1.9 m)", k + 1, reach);
    if (k == 2) CHECK(white * 2 > bark, "stem 3 needs the whitewashed foot (%zu of %zu)", white, bark);
    else CHECK(white == 0, "stem %d must keep a plain trunk (%zu white)", k + 1, white);
  }
  CHECK(meshes.size() >= 3, "stems need varied trunks and crowns (%zu distinct templates)", meshes.size());
  for (int a = 0; a < 4; a++) for (int b = a + 1; b < 4; b++) CHECK(std::fabs(tops[a] - tops[b]) > 0.15f, "stems %d and %d share a crown height (%.2f)", a + 1, b + 1, tops[a]);
  CHECK(tops[0] > tops[1] && tops[0] > tops[2], "nearest crown reads tallest of the first three (%.2f %.2f %.2f)", tops[0], tops[1], tops[2]);

  // --- sapling and lanterns where surveyed; no extra lamps in the park patch
  size_t sap = 0; for (const LandscapeSolid& s : solids) if (s.kind == LandscapeSolidKind::Trunk && std::hypot(s.p.x - verge::kSapling[0], s.p.z - verge::kSapling[1]) < 0.3f) sap++;
  CHECK(sap == 1, "sapling at the survey point: %zu", sap);
  for (const Instance& i : sc.objects) if (i.nearD == 0 && std::hypot(i.p.x - verge::kSapling[0], i.p.z - verge::kSapling[1]) < 0.05f) {
    Vec3 lo, hi; Geo::bounds(sc.meshes[i.mesh], lo, hi); float h = hi.y * i.scale.y;
    CHECK(h > 2.5f && h < 5.5f, "sapling height %.2f", h);
  }
  size_t lampsPark = 0, streetL = 0, pathL = 0;
  for (const LandscapeSolid& s : solids) {
    if (s.kind != LandscapeSolidKind::Lamp || s.p.z > -770 || s.p.z < -840) continue;
    float lat = lat201(s.p.x, s.p.z); if (lat < 0 || lat > 26) continue;
    lampsPark++;
    if (std::hypot(s.p.x - verge::kStreetLantern[0], s.p.z - verge::kStreetLantern[1]) < 0.2f) streetL++;
    if (std::hypot(s.p.x - verge::kPathLantern[0], s.p.z - verge::kPathLantern[1]) < 0.2f) pathL++;
    if (lat > 6) CHECK(std::hypot(s.p.x - verge::kPathLantern[0], s.p.z - verge::kPathLantern[1]) < 0.2f, "unsurveyed park lamp at (%.1f, %.1f) lat %.1f", s.p.x, s.p.z, lat);
    else CHECK(std::fabs(lat - 4.45f) < 0.5f, "verge lamp off the lantern line at (%.1f, %.1f) lat %.2f", s.p.x, s.p.z, lat);
  }
  std::printf("park lamps %zu (street lantern %zu, path lantern %zu)\n", lampsPark, streetL, pathL);
  CHECK(streetL == 1 && pathL == 1, "surveyed lanterns: street %zu path %zu", streetL, pathL);
  // Film 01 shows no lantern on the east verge up the rise (Q_0888..Q_0918); tests/CanalLampsTest.cpp holds the rest.
  CHECK(lampsPark == 2, "park patch lamps %zu: the surveyed street and path lanterns only (docs/CanalLamps.md)", lampsPark);

  // --- verge strip: only the four stems and the sapling; no row of little trees, no beds or tufts on the future turf
  size_t vergeTrunks = 0, vergeLow = 0, lawnTall = 0, parkTrees = 0, bigNear = 0;
  for (const LandscapeSolid& s : solids) {
    if (s.p.z > -765 || s.p.z < -845) continue;
    float lat = lat201(s.p.x, s.p.z);
    bool tall = s.kind == LandscapeSolidKind::Trunk || s.kind == LandscapeSolidKind::PalmTrunk;
    if (tall && lat > hw && lat < 9.0f && s.p.z < -779 && s.p.z > -826 && s.kind == LandscapeSolidKind::Trunk) vergeTrunks++;
    if (tall && lat > hw && lat < 9.0f && s.kind == LandscapeSolidKind::PalmTrunk) {
      bool stem = false; for (const verge::Stem& m : verge::kStems) stem |= std::hypot(s.p.x - m.x, s.p.z - m.z) < 0.35f;
      if (!stem) vergeTrunks++;
    }
    if (tall && lat > 8.0f && lat < 12.5f && s.p.z < -779 && s.p.z > -826) lawnTall++;
    if (s.kind == LandscapeSolidKind::Trunk && lat > 9.5f && lat < 27.f) parkTrees++;
  }
  std::set<uint32_t> treeMeshes;
  for (const Instance& i : sc.objects) {
    if (i.nearD != 0 || i.p.z > -765 || i.p.z < -845) continue;
    float lat = lat201(i.p.x, i.p.z); const Mesh& me = sc.meshes[i.mesh]; Vec3 lo, hi; Geo::bounds(me, lo, hi);
    float h = hi.y * i.scale.y, wdt = (hi.x - lo.x) * i.scale.x;
    if (lat > hw && lat < 9.0f && h < 2.6f && i.farD < 60) vergeLow++;   // beds, tufts, shrubs on the verge
    if (lat > 9.5f && lat < 27.f && h > 4.f && wdt > 4.f && i.farD > 50 && i.farD < 60) treeMeshes.insert(i.mesh);
    if (lat > 10.f && lat < 18.f && i.p.z > -790 && wdt > 10.f && h > 7.f) bigNear++;
  }
  std::printf("verge: other trunks %zu, low plants %zu; lawn trunks 8-12.5 m %zu; park trees %zu (%zu templates), big spreading near the approach %zu\n", vergeTrunks, vergeLow, lawnTall, parkTrees, treeMeshes.size(), bigNear);
  CHECK(vergeTrunks == 0, "%zu small trees or extra palms on the verge where the four stems stand", vergeTrunks);
  CHECK(vergeLow == 0, "%zu beds, tufts or shrubs on the verge (future turf)", vergeLow);
  CHECK(lawnTall <= 1, "%zu trunks in the open lawn sightline", lawnTall);
  CHECK(parkTrees >= 10 && treeMeshes.size() >= 4, "the park needs varied shade trees beyond the walk and on the far border (%zu, %zu templates)", parkTrees, treeMeshes.size());
  CHECK(bigNear >= 1, "large spreading tree close to the approach missing");

  // --- fixtures clear: carriageway and kerb, walk 771916787, crossings, chain posts, beacon post
  size_t onWalk = 0, onRoad = 0, nearCross = 0, chain = 0, beacon = 0;
  for (const LandscapeSolid& s : solids) {
    if (s.p.z > -765 || s.p.z < -845 || s.p.x < -400 || s.p.x > -330) continue;
    float lat = lat201(s.p.x, s.p.z);
    if (polyD(walk, s.p.x, s.p.z) < 1.0f + s.radius) onWalk++;
    if (std::fabs(lat) < hw + 0.24f + s.radius) onRoad++;
    for (Vec3 c : chainCross) if (std::hypot(s.p.x - c.x, s.p.z - c.z) < 2.5f) { nearCross++; break; }
    // chain on posts at the back of the east pavement, z -789..-761 (StreetLife)
    if (s.p.z > -789.5f && lat > 0 && std::fabs(lat - (hw + 0.24f + 0.96f * 2.4f)) < 0.35f + s.radius) chain++;
    if (std::hypot(s.p.x - verge::kBeacon[0], s.p.z - verge::kBeacon[1]) < 1.0f + s.radius) beacon++;
  }
  std::printf("clearance: on walk %zu, on carriageway/kerb %zu, near crossings %zu, chain line %zu, beacon %zu\n", onWalk, onRoad, nearCross, chain, beacon);
  CHECK(onWalk == 0 && onRoad == 0 && nearCross == 0 && chain == 0 && beacon == 0, "fixtures blocked");

  // --- distant scene: every stem keeps its mid and far LOD and a far-chunk palm
  for (int k = 0; k < 4; k++) {
    const verge::Stem& m = verge::kStems[k]; size_t bands = 0;
    for (const Instance& i : sc.objects) if (std::hypot(i.p.x - m.x, i.p.z - m.z) < 0.05f) bands++;
    CHECK(bands == 3, "stem %d: %zu LOD bands", k + 1, bands);
  }
  if (argc > 2 && std::string(argv[2]) == "--list") {   // coordinates for ground alignment (docs/VergeTrees.md)
    const char* kn[4] = {"tree", "palm", "lamp", "bench"};
    for (const LandscapeSolid& s : solids) if (s.p.z < -765 && s.p.z > -845) { float lat = lat201(s.p.x, s.p.z); if (lat > 0 && lat < 27) std::printf("list %s x %.2f z %.2f y %.2f lat %.2f r %.2f\n", kn[int(s.kind)], s.p.x, s.p.z, s.p.y, lat, s.radius); }
  }
  // determinism
  { Scene s2; buildLandscape(s2, map); CHECK(s2.objects.size() == sc.objects.size(), "non-deterministic build"); }
  std::printf("fanrow: %d checks, %d failures\n", checks, fails);
  return fails ? 1 : 0;
}
