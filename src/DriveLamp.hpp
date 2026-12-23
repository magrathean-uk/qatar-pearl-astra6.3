#pragma once
// One streetlight seat on the inside 90 degree bend of The Diplomatic Club customer drive (OSM 1258955844,
// docs/ReturnExit.md). The generic verge rule stands this lantern 3.90 m from the centreline, the middle of the
// 1.5 m implicit pavement at the bend apex, where a car turning from the loop onto the drive cuts the corner and
// its body brushes the pole. The real bend is clear (survey lanes17/safliya24.jpg). The pole moves to the back of
// the same pavement and a short way along it, off the apex. Header private to Landscape.cpp; geometry only, no ids
// beyond the way itself, no random draw, no state.
#include "Pearl.hpp"
#include <cmath>
#include <cstdint>
#include <string>

namespace pearl::drivelamp {

constexpr int64_t kWay = 1258955844;
// The seat the generic rule gives on the current survey, and how far a recomputed seat may differ and still be it.
constexpr float kSeatX = -2036.763f, kSeatZ = 436.032f, kMatch = 0.25f;
// Roads cross-section beside a plain service way (Roads.cpp kKerbW and pavementOf): kerb 0.24 m, then 1.5 m paving.
constexpr float kKerbW = 0.24f, kPave = 1.5f;
// Pole foot radius (tryLamp solid) and the paving kept behind it.
constexpr float kFoot = 0.22f, kInset = 0.07f;
// Distance moved along the walk, away from the bend apex. 2.6 m keeps the generic palm behind the paving (3.27 m from
// the old seat, 3.04 m lamp spacing needed, 3.17 m from the new one), so no other placement changes.
constexpr float kAlong = 2.6f;

struct Seat { float x = 0, z = 0; };

inline float segDist(float px, float pz, Vec3 a, Vec3 b, float* t = nullptr) {
  const float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
  float u = l2 > 1e-12f ? ((px - a.x) * dx + (pz - a.z) * dz) / l2 : 0.f;
  u = u < 0 ? 0 : u > 1 ? 1 : u;
  if (t) *t = u;
  return std::hypot(a.x + dx * u - px, a.z + dz * u - pz);
}
// Planar distance to the way's centreline.
inline float centreDist(const Way& w, float x, float z) {
  float best = 1e30f;
  for (size_t i = 0; i + 1 < w.pts.size(); ++i) best = std::fmin(best, segDist(x, z, w.pts[i], w.pts[i + 1]));
  return best;
}
// Roads gives this way paving on both sides (no sidewalk tag, not a driveway, aisle or drive-through).
inline bool paved(const Way& w) {
  if (w.get("highway") != "service") return false;
  const std::string sv = w.get("service"), sw = w.get("sidewalk");
  if (sv == "parking_aisle" || sv == "drive-through" || sv == "driveway") return false;
  return sw.empty() || sw == "both" || sw == "yes";
}

// half: roadHalfWidth of the way (Roads' carriageway half width). base: the seat the generic verge rule chose.
// True with the moved seat when base is the bend lamp of this way and the new seat is on the same paving with more
// room; false (keep base) for any other way, any other lamp, a changed survey or a cross-section that does not fit.
inline bool seat(const Way& w, float half, Seat base, Seat& out) {
  if (w.id != kWay || w.closed || w.pts.size() < 3 || !paved(w)) return false;
  if (std::hypot(base.x - kSeatX, base.z - kSeatZ) > kMatch) return false;
  // The leg beside the seat, and the bend it leaves: the turn at the leg's end nearer the seat must be a real corner.
  size_t leg = 0; float best = 1e30f, t = 0;
  for (size_t i = 0; i + 1 < w.pts.size(); ++i) {
    float u; const float d = segDist(base.x, base.z, w.pts[i], w.pts[i + 1], &u);
    if (d < best) { best = d; leg = i; t = u; }
  }
  const Vec3 a = w.pts[leg], b = w.pts[leg + 1];
  const float L = std::hypot(b.x - a.x, b.z - a.z);
  if (L < kAlong + 4.f) return false;
  const float ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
  const bool fromA = t < 0.5f;   // the bend sits at the nearer end; walk away from it
  // The straight before the rounded corner: the first segment of 4 m or more within 10 m of arc behind the leg.
  float arc = 0, vx = 0, vz = 0, vl = 0;
  for (size_t i = fromA ? leg : leg + 1; arc <= 10.f;) {   // segment [i-1, i] going back, or [i, i+1] going forward
    if (fromA ? i == 0 : i + 1 >= w.pts.size()) return false;
    const Vec3 p = fromA ? w.pts[i - 1] : w.pts[i], q = fromA ? w.pts[i] : w.pts[i + 1];
    const float sl = std::hypot(q.x - p.x, q.z - p.z);
    if (sl >= 4.f) { vx = q.x - p.x; vz = q.z - p.z; vl = sl; break; }
    arc += sl; fromA ? --i : ++i;
  }
  if (vl < 1e-3f) return false;
  const float turn = std::acos(std::fmax(-1.f, std::fmin(1.f, (vx * ux + vz * uz) / vl)));
  if (turn < 1.2f || turn > 1.95f) return false;   // about a right angle (69 to 112 deg)
  // Foot of the seat on the leg, the side it stands on, then back of the paving and along the walk.
  const float s = t * L, fx = a.x + ux * s, fz = a.z + uz * s;
  float nx = base.x - fx, nz = base.z - fz; const float nl = std::hypot(nx, nz);
  if (nl < 1e-3f) return false;
  nx /= nl; nz /= nl;
  const float lat = half + kKerbW + kPave - kFoot - kInset, along = fromA ? kAlong : -kAlong;
  const Seat q{fx + ux * along + nx * lat, fz + uz * along + nz * lat};
  // The whole foot stays on the paving of this way (clear of kerb and back edge) and gains room on every leg.
  const float d0 = centreDist(w, base.x, base.z), d1 = centreDist(w, q.x, q.z);
  if (d1 < half + kKerbW + kFoot + kInset || d1 > half + kKerbW + kPave - kFoot - kInset + 1e-3f || d1 < d0 + 0.3f) return false;
  out = q;
  return true;
}

}  // namespace pearl::drivelamp
