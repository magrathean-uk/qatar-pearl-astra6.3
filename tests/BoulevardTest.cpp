// Abraj approach roadside rhythm against the registered film stations (video 03, docs/AbrajLandscape.md).
// Projects the palm trunks the landscape layer plants on the raised Abraj bed into the nine e-stations
// (builds/rc12mac/survey manifest poses, 45.4 deg vertical lens, 16:9) and checks what the film shows:
// cones and hedge only in the median foreground from e3199 to e3212, no trunk in either carriageway sightline.
// Build: c++ -std=c++26 -O2 -Isrc tests/BoulevardTest.cpp src/Landscape*.cpp src/Map.cpp ; run from the repo root.
#include "Geo.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "World.hpp"
#include "AbrajLandscape.hpp"
#include <cstdio>
#include <cstring>
using namespace pearl;
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

namespace {
struct Station { const char* name; float x, y, z, yawDeg; };
// builds/rc12mac/survey/manifest.txt --eye poses (x, y, z, yaw); pitch is not needed for the horizontal checks
const Station kStations[] = {
  {"e3188", -2124.87f, 1.10f, -314.63f, 103.37f}, {"e3196", -1991.90f, 1.47f, -275.50f, 103.36f},
  {"e3199", -1938.49f, 2.02f, -260.66f, 102.53f}, {"e3200", -1919.84f, 2.27f, -256.84f, 101.95f},
  {"e3202", -1882.75f, 2.72f, -249.99f, 101.33f}, {"e3204", -1849.37f, 3.04f, -242.36f, 101.24f},
  {"e3208", -1781.85f, 3.28f, -225.88f, 100.84f}, {"e3212", -1716.73f, 2.99f, -211.46f, 100.14f},
  {"e3216", -1646.95f, 2.15f, -198.81f, 99.22f}};
constexpr float kTanHalf = 0.7444f;   // tan(hfov / 2) for vfov 45.4 deg at 16:9
}  // namespace

int main(int argc, char** argv) {
  const char* path = argc > 1 ? argv[1] : "assets/pearl.map";
  bool verbose = argc > 2 && std::strcmp(argv[2], "-v") == 0;
  MapData map = loadMap(path);
  Scene scene; buildLandscape(scene, map);
  const Way *slip = nullptr, *street = nullptr;
  for (const Way& w : map.ways) { if (w.get("pearl") != "road") continue; if (w.id == abraj::slip) slip = &w; if (w.id == abraj::street100) street = &w; }
  CHECK(slip && street, "Abraj ways missing");
  if (!slip || !street) { std::printf("%d checks, %d failures\n", checks, fails); return 1; }
  // distance into the planted median from its Al Safliya / Street 100 kerb line (negative: carriageway side)
  auto medianD = [&](Vec3 p, float* along) {
    float x = std::clamp(p.x, -2040.f, -1599.f);
    Vec3 e0 = abraj::medianEdge(*slip, *street, x, 0), e1 = abraj::medianEdge(*slip, *street, x, 1);
    float nx = e1.x - e0.x, nz = e1.z - e0.z, nl = std::hypot(nx, nz);
    if (along) *along = ((p.x - e0.x) * nz - (p.z - e0.z) * nx) / nl;
    return ((p.x - e0.x) * nx + (p.z - e0.z) * nz) / nl;
  };
  size_t medianPalms = 0, nearMedian = 0, sightline = 0, nearCones = 0;
  for (const Station& s : kStations) {
    float yaw = s.yawDeg * 3.14159265f / 180.f;
    Vec3 f = forward(yaw), r = right(yaw);
    int coneSeen = 0;
    for (const LandscapeSolid& q : landscapeSolids()) {
      if (q.kind != LandscapeSolidKind::PalmTrunk || q.p.x < abrajscape::x0 || q.p.x > abrajscape::x1) continue;
      float dx = q.p.x - s.x, dz = q.p.z - s.z, depth = dx * f.x + dz * f.z, lat = dx * r.x + dz * r.z;
      if (depth < 1.f || std::fabs(lat / depth) > kTanHalf) continue;
      float along = 0, d = medianD(q.p, &along);
      bool median = q.p.x > -2040 && q.p.x < -1599 && d > 0.f && d < 5.5f && std::fabs(along) < 3.f;
      float sx = 0.5f + 0.5f * lat / depth / kTanHalf;
      if (verbose) std::printf("  %s palm %-6s depth %6.1f m screen x %.2f at (%.1f, %.1f)\n", s.name, median ? "median" : "other", depth, sx, q.p.x, q.p.z);
      // film e3199..e3212 (Q_12796..Q_12848): the near median carries hedge and cones only, no trunks in the first 45 m
      if (median && s.x > -1950.f && depth < 45.f) nearMedian++;
      // the carriageway ahead stays clear of trunks for 150 m (screen band 0.44..0.58). Island palms behind the span at
      // 0.26..0.44 are in the film (Q_12800 x 330..560 of 1280) and stay.
      if (depth < 150.f && sx > 0.44f && sx < 0.58f) { sightline++; std::printf("  sightline: %s %s palm %.1f m ahead, screen x %.2f at (%.1f, %.1f)\n", s.name, median ? "median" : "other", depth, sx, q.p.x, q.p.z); }
    }
    for (const Instance& i : scene.objects) {   // cones (tall narrow items on the median) visible ahead, e3199..e3212
      if (i.nearD != 0 || i.p.x < -2040 || i.p.x > -1599 || s.x < -1950.f || s.x > -1700.f) continue;
      const Mesh& m = scene.meshes[i.mesh]; Vec3 lo, hi; Geo::bounds(m, lo, hi);
      if (hi.y < 2.0f || hi.y > 3.6f || hi.x - lo.x > 1.9f) continue;
      float dx = i.p.x - s.x, dz = i.p.z - s.z, depth = dx * f.x + dz * f.z, lat = dx * r.x + dz * r.z;
      float d = medianD(i.p, nullptr);
      if (depth > 5.f && depth < 60.f && std::fabs(lat / depth) < kTanHalf && d > 0.5f && d < 4.f) coneSeen++;
    }
    if (s.x > -1950.f && s.x < -1700.f) { nearCones += coneSeen > 0; std::printf("%s: %d median cones within 60 m\n", s.name, coneSeen); }
  }
  for (const LandscapeSolid& q : landscapeSolids()) if (q.kind == LandscapeSolidKind::PalmTrunk && q.p.x > -2040 && q.p.x < -1599) { float a = 0, d = medianD(q.p, &a); if (d > 0 && d < 5.5f && std::fabs(a) < 3.f) medianPalms++; }
  std::printf("abraj boulevard: %zu median palm trunks, %zu in the filmed near median, %zu in a carriageway sightline\n", medianPalms, nearMedian, sightline);
  CHECK(medianPalms == 0, "%zu palm trunks on the Al Safliya / Street 100 median (film shows none)", medianPalms);
  CHECK(nearMedian == 0, "%zu median palm trunks in the filmed e3199..e3212 foreground (film shows cones only)", nearMedian);
  CHECK(sightline == 0, "%zu palm trunks in a carriageway sightline", sightline);
  CHECK(nearCones >= 4, "conical topiary must read in the filmed median foreground (%zu of 5 stations)", nearCones);
  std::printf("%d checks, %d failures\n", checks, fails);
  return fails ? 1 : 0;
}
