#pragma once
// The picture between two simulation steps, for the live view only. The display
// rarely divides 120 Hz evenly, so whole steps would move the view by one, two or
// three steps a frame. Physics, sound, telemetry and every capture keep the whole
// steps. Portable, header only.
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
namespace pearl::appblend {
inline constexpr float kCut = 3.f; // m: no car covers this in one step, so it is a new place
inline bool cut(const Pose &a, const Pose &b) {
  const Vec3 d = b.p - a.p;
  return !(dot(d, d) <= kCut * kCut);
}
inline float turn(float a, float b, float part) {
  return a + part * std::remainder(b - a, 2 * 3.14159265358979323846f);
}
// part: 0 at a, 1 at b.
inline Pose between(const Pose &a, const Pose &b, float part) {
  if (cut(a, b))
    return b;
  auto mix = [&](float x, float y) { return x + part * (y - x); };
  Pose p;
  p.p = a.p + (b.p - a.p) * part;
  p.yaw = turn(a.yaw, b.yaw, part);
  p.pitch = mix(a.pitch, b.pitch);
  p.roll = mix(a.roll, b.roll);
  p.speed = mix(a.speed, b.speed);
  p.steer = mix(a.steer, b.steer);
  p.spin = turn(a.spin, b.spin, part); // wraps at one turn
  return p;
}
// The cars of b in their own order, each blended from the car with the same id in
// a. A car that is new in b is drawn where it is.
inline void between(const std::vector<TrafficCar> &a, const std::vector<TrafficCar> &b, float part,
                    std::vector<TrafficCar> &out) {
  out = b;
  for (size_t i = 0; i < out.size(); ++i) {
    // Most cars keep their place. Only a removed car lets the last one move up.
    auto was = i < a.size() && a[i].id == b[i].id
                   ? a.begin() + i
                   : std::find_if(a.begin(), a.end(), [&](const TrafficCar &c) { return c.id == b[i].id; });
    if (was != a.end())
      out[i].pose = between(was->pose, b[i].pose, part);
  }
}
} // namespace pearl::appblend
