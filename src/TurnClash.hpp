#pragma once
// Turning across the oncoming Cruiser on a short link (docs/TurnClash.md).
// Portable C++26, no engine types: Motion.cpp supplies the car's braked
// motion and the Cruiser's planned footprints through callbacks.
#include <algorithm>
#include <cstddef>

namespace pearl::turnclash {

// Distance along its own route the Cruiser can have covered t seconds from
// now: at least what full braking at "brake" m/s2 leaves (it may brake for
// the turning car), at most what holding speed u gives.
struct Reach { float lo = 0, hi = 0; };
inline Reach reach(float u, float t, float brake) {
  u = std::max(u, 0.0f);
  t = std::max(t, 0.0f);
  const float stopT = brake > 0 ? u / brake : 1e9f;
  const float lo = t >= stopT ? 0.5f * u * stopT : u * t - 0.5f * brake * t * t;
  return {lo, u * t};
}

// Step the turning car forward under its own braking and, at every instant,
// test it against each Cruiser footprint the Cruiser could then occupy.
//   step(t, dt): advance the turning car from t to t + dt
//   dist(i):     footprint i's distance along the Cruiser route, ascending
//   hit(i):      the car's current body overlaps footprint i
// slack widens the reach band by the footprint spacing. True at the first
// overlap: no reaction of the Cruiser, holding on or braking, keeps clear.
template <class Step, class Dist, class Hit>
bool clash(float u, float brake, float end, float dt, std::size_t count, Step step, Dist dist, Hit hit,
           float slack = 0.25f) {
  if (dt <= 0 || end <= 0) return false;
  std::size_t first = 0;
  for (float t = 0; t < end; t += dt) {
    step(t, dt);
    const Reach r = reach(u, t + dt, brake);
    while (first < count && dist(first) < r.lo - slack) ++first;
    for (std::size_t i = first; i < count && dist(i) <= r.hi + slack; ++i)
      if (hit(i)) return true;
  }
  return false;
}

}  // namespace pearl::turnclash
