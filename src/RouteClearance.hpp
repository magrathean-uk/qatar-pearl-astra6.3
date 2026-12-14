#pragma once
// Steering-feasible speed for the hands-free driver (docs/RouteClearance.md). Private to src/Motion.cpp and its test.
// The Land Cruiser's front-wheel limit falls with speed (Motion steerMax: 0.5 rad / (1 + (u/7)^2)). A bend of
// curvature k needs atan(WB k) at the front wheels; the lateral-grip limit alone (sqrt(2.4/k)) put the car on an
// 8 m loop at 15.8 km/h with 95% of the available lock, so any tracking error ran it wide into kerbs and walls.
// These helpers keep a reserve of the steering range for correction: the speed at which the bend needs at most
// kSteerShare of the limit, and a curvature measured over a car-length window so polygonal corners are not
// averaged away.
#include <algorithm>
#include <cmath>
namespace pearl::clearance {

constexpr float kWheelbase = 2.85f;     // Motion WB
constexpr float kLockRad = 0.50f;       // Motion steerMax at rest
constexpr float kLockSpeed = 7.0f;      // Motion steerMax fall-off speed, m/s
constexpr float kSteerShare = 0.85f;     // share of the limit a steady bend may use; the rest corrects tracking error
constexpr float kCrawl = 2.0f;          // m/s: a bend tighter than the reserve allows is taken at walking pace

inline float steerLimit(float u) { float a = std::fabs(u) / kLockSpeed; return kLockRad / (1 + a * a); }

// Highest speed at which a bend of curvature k (1/m) needs no more than kSteerShare of the steering limit.
inline float steerSpeed(float k) {
  k = std::fabs(k);
  if (k < 1e-4f) return 1e9f;
  float need = std::atan(kWheelbase * k), r = kSteerShare * kLockRad / need - 1;
  return r <= 0 ? kCrawl : std::max(kCrawl, kLockSpeed * std::sqrt(r));
}

// Speed allowed now for a bend of curvature k that starts d metres ahead, braking at decel m/s^2.
inline float approachSpeed(float k, float d, float decel) {
  float v = steerSpeed(k);
  return v >= 1e8f ? v : std::sqrt(v * v + 2 * decel * std::max(d, 0.0f));
}

// Heading change (rad) between two planar tangents (x, z), any sign.
inline float turnBetween(float ax, float az, float bx, float bz) {
  return std::fabs(std::atan2(ax * bz - az * bx, ax * bx + az * bz));
}
}  // namespace pearl::clearance
