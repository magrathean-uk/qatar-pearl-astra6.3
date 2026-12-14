#pragma once
// Chassis arc (docs/ChassisArc.md). Private to src/Motion.cpp and tests/ChassisArcTest.cpp.
// The hands-free driver's steering reserve (src/RouteClearance.hpp) reads the lane trace's point curvature. Where a
// connector joins lanes of different offset (two lanes into one, a one-way centreline into a two-lane side) the
// Bezier compresses the lateral step into a short S: lobes of 0.2-1.3 1/m, each shorter than the wheelbase, with
// little net heading change. A rigid chassis whose axles both stay on that trace never yaws at the lobe curvature:
// its yaw is the direction of the wheelbase chord between the axles, and the chord averages the lobes. These helpers
// measure that chassis yaw rate and apply it only where the trace turns both ways within one wheelbase. A bend that
// turns one way (ring arcs, U turns, polygonal corners, tight connectors) keeps its point curvature unchanged.
#include <algorithm>
#include <cmath>
#include <vector>
namespace pearl::chassisarc {

constexpr float kWheelbase = 2.85f;  // Motion WB
constexpr float kReversal = 0.05f;   // rad each way: below this a turn back is polyline noise, not an S

struct Pt { float x, z, d; };  // trace point and distance along the route, d increasing

inline float wrapPi(float a) {
  constexpr float kPi = 3.14159265358979f;
  while (a > kPi) a -= 2 * kPi;
  while (a < -kPi) a += 2 * kPi;
  return a;
}

// Position at distance s, linear between trace points, clamped to the ends.
inline void at(const std::vector<Pt>& tr, float s, float& x, float& z) {
  if (s <= tr.front().d) { x = tr.front().x; z = tr.front().z; return; }
  if (s >= tr.back().d) { x = tr.back().x; z = tr.back().z; return; }
  auto it = std::upper_bound(tr.begin(), tr.end(), s, [](float v, const Pt& p) { return v < p.d; });
  const Pt& b = *it; const Pt& a = *(it - 1);
  float f = b.d > a.d ? (s - a.d) / (b.d - a.d) : 0;
  x = a.x + (b.x - a.x) * f; z = a.z + (b.z - a.z) * f;
}

// Yaw of the chassis with its rear axle at s and front axle a wheelbase further along the trace.
inline float chordYaw(const std::vector<Pt>& tr, float s) {
  float ax, az, bx, bz; at(tr, s, ax, az); at(tr, s + kWheelbase, bx, bz);
  return std::atan2(bz - az, bx - ax);
}

// Chassis yaw rate per metre (1/m) while the rear axle travels from s - h to s + h, h half a wheelbase. On a circle
// it is the circle's curvature; on a kink of angle a it is a / wheelbase; on a sub-wheelbase S it is the chord's.
inline float chassisCurvature(const std::vector<Pt>& tr, float s) {
  const float h = 0.5f * kWheelbase;
  return std::fabs(wrapPi(chordYaw(tr, s + h) - chordYaw(tr, s - h))) / (2 * h);
}

// True when the trace turns both ways by at least kReversal within one wheelbase either side of s.
inline bool reverses(const std::vector<Pt>& tr, float s) {
  float pos = 0, neg = 0, prev = 0; bool have = false;
  for (size_t i = 1; i < tr.size(); ++i) {
    if (tr[i].d < s - kWheelbase || tr[i - 1].d > s + kWheelbase) continue;
    float dx = tr[i].x - tr[i - 1].x, dz = tr[i].z - tr[i - 1].z;
    if (dx * dx + dz * dz < 1e-8f) continue;
    float yaw = std::atan2(dz, dx);
    if (have) { float t = wrapPi(yaw - prev); (t > 0 ? pos : neg) += std::fabs(t); }
    prev = yaw; have = true;
  }
  return std::min(pos, neg) >= kReversal;
}

// Curvature the steering reserve should plan for at trace distance s, given the planner's point/window value k.
// Unchanged unless the trace reverses there; then the highest chassis yaw rate of any wheelbase chord that covers s,
// never above k (the chord can only average the lobes it spans).
inline float demand(const std::vector<Pt>& tr, float s, float k) {
  if (tr.size() < 2 || !reverses(tr, s)) return k;
  float c = 0;
  for (float r = s - kWheelbase; r <= s + 1e-3f; r += 0.25f) c = std::max(c, chassisCurvature(tr, r));
  return std::min(k, c);
}
}  // namespace pearl::chassisarc
