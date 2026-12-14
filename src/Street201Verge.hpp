#pragma once
// Street 201 park verge (docs/Street201Verge.md): Qanat Quartier opening, park side of way 256499053.
// The surveyed photos (Q_0870..Q_0894, v02-1017) show turf running from the pale kerb at kerb-top level, one narrow
// pale cross path at the beacon crossing and one continuous pale walk (way 771916787) down the park. Roads draws the
// verge in place of the footway; Terrain paints the mapped walk and cross path pale. Portable C++20, header only.
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
namespace pearl::verge201 {
constexpr int64_t kRoad = 256499053, kPark = 1035999941, kWalk = 771916787, kWalkSpur = 772666886, kCross = 771916803;
constexpr float kCrossHalf = 0.75f;  // narrow dusty band across the turf at the beacon (Q_0882, VergeSurvey)
constexpr float kFlatExtra = 1.2f;   // turf stays level past the old footway line to the palms (6-7 m off the axis)
constexpr float kBankRun = 2.5f;     // horizontal run of the grass bank per metre of drop
constexpr float kBankMin = 0.35f;
constexpr float kFoot = -0.07f;      // bank toe, just under the park lawn (-0.055) and the paths (-0.018)
constexpr float kWalkHalf = 1.0f, kWalkClear = 0.15f;
// North of this the road climbs onto the Qanat deck and the footway carries on over it (RoadsTest crest footway, t04/t22).
constexpr float kNorthZ = -821.f;
constexpr Color kLawn{0.405f, 0.565f, 0.235f}, kDust{0.84f, 0.79f, 0.68f};

struct Park {
  bool ok = false, hasCross = false;
  std::vector<Vec3> ring;                     // garden 1035999941
  std::vector<std::vector<Vec3>> walks;       // mapped walk and its spur: the verge never covers them
  Vec3 crossA{}, crossB{};                    // cross path at the beacon, road node to walk
};
inline Park load(const MapData& m) {
  Park p;
  for (const Way& w : m.ways) {
    if (w.id == kPark && w.closed && w.pts.size() > 2) p.ring = w.pts;
    else if ((w.id == kWalk || w.id == kWalkSpur) && w.pts.size() > 1) p.walks.push_back(w.pts);
    else if (w.id == kCross && w.pts.size() > 1) { p.crossA = w.pts.front(); p.crossB = w.pts.back(); p.hasCross = true; }
  }
  p.ok = !p.ring.empty();
  return p;
}
inline bool inside(const std::vector<Vec3>& r, float x, float z) {
  bool in = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
    if ((r[i].z > z) != (r[j].z > z) && x < (r[j].x - r[i].x) * (z - r[i].z) / (r[j].z - r[i].z) + r[i].x) in = !in;
  return in;
}
inline float segDist(float x, float z, Vec3 a, Vec3 b, float* tOut = nullptr) {
  float dx = b.x - a.x, dz = b.z - a.z, L2 = dx * dx + dz * dz;
  float t = L2 > 0 ? std::clamp(((x - a.x) * dx + (z - a.z) * dz) / L2, 0.f, 1.f) : 0.f;
  if (tOut) *tOut = t;
  return std::hypot(x - a.x - dx * t, z - a.z - dz * t);
}
inline float walkDist(const Park& p, float x, float z) {
  float b = 1e9f;
  for (const auto& w : p.walks) for (size_t i = 1; i < w.size(); i++) b = std::min(b, segDist(x, z, w[i - 1], w[i]));
  return b;
}
// Signed offset of (x,z) from the cross path centreline (positive to its right) and whether it lies beside the path.
inline float crossOffset(const Park& p, float x, float z, bool* beside = nullptr) {
  float dx = p.crossB.x - p.crossA.x, dz = p.crossB.z - p.crossA.z, L = std::hypot(dx, dz);
  if (!p.hasCross || L < 1e-3f) { if (beside) *beside = false; return 1e9f; }
  float t = ((x - p.crossA.x) * dx + (z - p.crossA.z) * dz) / (L * L);
  if (beside) *beside = t > -0.05f && t < 1.05f;
  return ((x - p.crossA.x) * -dz + (z - p.crossA.z) * dx) / L;
}
// Verge profile from the kerb face E outward along n: turf level to flat (from E), then a bank to kFoot ending at
// toe (from E). maxExt is the clear distance (walk or carriageway) from E. All in metres.
struct Profile { float flat = 0, toe = 0; };
inline Profile profile(float kerbW, float pave, float drop, float maxExt) {
  float run = std::max(kBankMin, drop * kBankRun), flat = pave + kFlatExtra;
  if (kerbW + flat + run > maxExt) {
    flat = std::max(pave, maxExt - kerbW - run);
    run = std::max(kBankMin, maxExt - kerbW - flat);
  }
  return {kerbW + flat, kerbW + flat + run};
}
}  // namespace pearl::verge201
