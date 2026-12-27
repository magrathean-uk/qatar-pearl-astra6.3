// The Diplomatic Club drive bend streetlight (src/DriveLamp.hpp, docs/ReturnExit.md): the lantern on the inside of the
// right-angle bend of OSM 1258955844 stands at the back of its paving, off the apex. Portable C++26; lane: test (Linux).
// Checks the seat helper, the placed lamp (one rendered pole pair and one solid on the same seat and datum), the hard
// paving under the whole foot, the room gained, the local lamp count and the fallback for other ways and seats.
#include "DriveLamp.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "World.hpp"
#include <cmath>
#include <cstdio>
#include <vector>

using namespace pearl;
namespace {
int fails = 0;
void check(bool ok, const char* what) { std::printf("%s %s\n", ok ? "PASS" : "FAIL", what); if (!ok) ++fails; }

// Topmost road-layer surface at (x,z): material and height, from the Roads instances [0, n).
struct Hit { bool ok = false; float y = -1e9f; uint32_t mat = 0; };
Hit surface(const Scene& s, size_t n, float x, float z) {
  Hit h;
  for (size_t o = 0; o < n; ++o) {
    const Instance& in = s.objects[o];
    const Mesh& m = s.meshes[in.mesh];
    const float c = std::cos(in.yaw), sn = std::sin(in.yaw);
    auto W = [&](const Vec3& v) { Vec3 l{v.x * in.scale.x, v.y * in.scale.y, v.z * in.scale.z};
      return Vec3{in.p.x + l.x * c - l.z * sn, in.p.y + l.y, in.p.z + l.x * sn + l.z * c}; };
    for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
      const Vec3 a = W(m.v[m.i[i]].p), b = W(m.v[m.i[i + 1]].p), d = W(m.v[m.i[i + 2]].p);
      if (std::fmax(a.x, std::fmax(b.x, d.x)) < x || std::fmin(a.x, std::fmin(b.x, d.x)) > x) continue;
      if (std::fmax(a.z, std::fmax(b.z, d.z)) < z || std::fmin(a.z, std::fmin(b.z, d.z)) > z) continue;
      const float den = (b.z - d.z) * (a.x - d.x) + (d.x - b.x) * (a.z - d.z);
      if (std::fabs(den) < 1e-9f) continue;
      const float l1 = ((b.z - d.z) * (x - d.x) + (d.x - b.x) * (z - d.z)) / den;
      const float l2 = ((d.z - a.z) * (x - d.x) + (a.x - d.x) * (z - d.z)) / den, l3 = 1 - l1 - l2;
      if (l1 < -1e-5f || l2 < -1e-5f || l3 < -1e-5f) continue;
      const float y = l1 * a.y + l2 * b.y + l3 * d.y;
      if (y > 1.0f || y < h.y) continue;   // ignore anything above the pole base (signs, gantries)
      h = {true, y, m.v[m.i[i]].mat};
    }
  }
  return h;
}
bool hard(uint32_t m) { return m == Pavers || m == Concrete || m == Stone || m == Tile; }
}  // namespace

int main(int argc, char** argv) {
  const MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  const Way* way = nullptr;
  for (const Way& w : map.ways) if (w.id == drivelamp::kWay) way = &w;
  if (!way) { std::puts("FAIL stale survey: no way 1258955844"); return 1; }
  const float half = roadHalfWidth(*way);
  const drivelamp::Seat old{drivelamp::kSeatX, drivelamp::kSeatZ};
  drivelamp::Seat seat;
  check(drivelamp::seat(*way, half, old, seat), "the bend seat moves on the current survey");
  const float d0 = drivelamp::centreDist(*way, old.x, old.z), d1 = drivelamp::centreDist(*way, seat.x, seat.z);
  const float back = half + drivelamp::kKerbW + drivelamp::kPave, kerb = half + drivelamp::kKerbW;
  std::printf("seat %.3f %.3f -> %.3f %.3f, moved %.2f m; centreline %.2f -> %.2f m; foot %.2f m behind the kerb, %.2f m before the back edge\n",
              old.x, old.z, seat.x, seat.z, std::hypot(seat.x - old.x, seat.z - old.z), d0, d1, d1 - drivelamp::kFoot - kerb,
              back - d1 - drivelamp::kFoot);
  check(d1 - d0 >= 0.4f && std::hypot(seat.x - old.x, seat.z - old.z) < 3.f, "short move with at least 0.4 m more room from the carriageway");
  check(d1 - drivelamp::kFoot >= kerb + 0.05f && d1 + drivelamp::kFoot <= back - 0.05f, "whole foot inside the 1.5 m paving band");

  // Fallbacks: other seats, other ways, and this way without its paving keep the generic base.
  drivelamp::Seat q;
  check(!drivelamp::seat(*way, half, {old.x + 0.5f, old.z}, q), "another seat on the same way is untouched");
  Way other = *way; other.id = 1;
  check(!drivelamp::seat(other, half, old, q), "another way is untouched");
  Way bare = *way; bare.tags["sidewalk"] = "no";
  check(!drivelamp::seat(bare, half, old, q), "no paving, no move");
  Way straight = *way; for (auto& p : straight.pts) p.x = drivelamp::kSeatX - 3.9f;
  check(!drivelamp::seat(straight, half, old, q), "no right-angle bend, no move");

  Scene scene;
  buildRoads(scene, map);
  const size_t roadObjects = scene.objects.size();
  buildLandmarks(scene, map);
  const size_t before = scene.objects.size();
  buildLandscape(scene, map);
  const auto& solids = landscapeSolids();
  int atOld = 0, atNew = 0, local = 0, localInst = 0; float y = 0, r = 0;
  for (const LandscapeSolid& s : solids) {
    if (s.kind != LandscapeSolidKind::Lamp) continue;
    if (std::hypot(s.p.x - old.x, s.p.z - old.z) < 0.3f) ++atOld;
    if (std::hypot(s.p.x - seat.x, s.p.z - seat.z) < 1e-3f) { ++atNew; y = s.p.y; r = s.radius; }
    if (std::hypot(s.p.x - old.x, s.p.z - old.z) < 30.f) ++local;
  }
  int near = 0;
  for (const LandscapeSolid& s : solids) near += std::hypot(s.p.x - old.x, s.p.z - old.z) < 30.f;
  int poles = 0; bool sameSeat = true;
  for (size_t i = before; i < scene.objects.size(); ++i) {
    const Instance& in = scene.objects[i];
    if (std::hypot(in.p.x - seat.x, in.p.z - seat.z) < 1e-3f) { ++poles; sameSeat &= std::fabs(in.p.y - y) < 1e-6f; }
    if (std::hypot(in.p.x - old.x, in.p.z - old.z) < 0.3f) ++localInst;
  }
  std::printf("lamp solids at old seat %d, at new seat %d (y %.3f r %.3f), lamp solids within 30 m %d, instances there %d\n", atOld, atNew,
              y, r, local, poles);
  check(atOld == 0 && localInst == 0, "nothing left at the old seat");
  check(atNew == 1 && std::fabs(y - 0.10f) < 1e-6f && std::fabs(r - 0.22f) < 1e-6f, "one lamp solid, same datum and radius");
  check(poles == 2 && sameSeat, "rendered pole (two LOD bands) on the same seat and height as the solid");
  check(local == 9, "lamp count within 30 m unchanged (9)");
  check(near == 14, "every landscape solid within 30 m kept (14)");

  // Hard paving under the whole foot, as it was under the old seat.
  const Hit h0 = surface(scene, roadObjects, old.x, old.z);
  bool allHard = true; float lo = 1e9f, hi = -1e9f;
  for (int k = -1; k < 12; ++k) {
    const float a = float(k) * 6.2831853f / 12.f, rr = k < 0 ? 0.f : drivelamp::kFoot;
    const Hit h = surface(scene, roadObjects, seat.x + rr * std::cos(a), seat.z + rr * std::sin(a));
    allHard &= h.ok && hard(h.mat);
    if (h.ok) { lo = std::fmin(lo, h.y); hi = std::fmax(hi, h.y); }
  }
  std::printf("paving under old seat: material %u y %.3f; under the new foot y %.3f..%.3f\n", h0.mat, h0.y, lo, hi);
  check(h0.ok && hard(h0.mat), "old seat stood on hard paving");
  check(allHard, "centre and 12 rim points of the new foot on hard paving");
  check(lo > -0.05f && hi < y + 0.05f && hi - lo < 0.05f, "level paving at the pole datum");
  std::printf("%s\n", fails ? "drive lamp: FAIL" : "drive lamp: PASS");
  return fails ? 1 : 0;
}
