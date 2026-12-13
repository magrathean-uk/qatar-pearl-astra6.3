// Focused check of src/TurnClash.hpp: a left turn from a short link across
// the oncoming Cruiser (docs/TurnClash.md). Geometry mirrors G 3201 at
// 1384,379: Cruiser 11.4 m/s north, car 11.6 m/s south in the opposite lane,
// about 3 m before its 6 m radius left turn when the turn becomes known.
#include "TurnClash.hpp"
#include <cmath>
#include <cstdio>
#include <vector>

namespace {
int failures = 0;
void expect(bool ok, const char* what) {
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) ++failures;
}
struct Box { float cx, cz, fx, fz, hl, hw; };
bool overlap(const Box& a, const Box& b) {
  const float axes[4][2] = {{a.fx, a.fz}, {-a.fz, a.fx}, {b.fx, b.fz}, {-b.fz, b.fx}};
  for (const auto& ax : axes) {
    auto extent = [&](const Box& o) {
      return o.hl * std::fabs(o.fx * ax[0] + o.fz * ax[1]) + o.hw * std::fabs(-o.fz * ax[0] + o.fx * ax[1]);
    };
    if (std::fabs((b.cx - a.cx) * ax[0] + (b.cz - a.cz) * ax[1]) > extent(a) + extent(b)) return false;
  }
  return true;
}
constexpr float kPi = 3.14159265358979f, kBrake = 9.5f, kLane = 3.5f, kRadius = 6.0f;
// Car in the opposite lane (x = -3.5) driving south (+z), then a left turn
// (to the east) of radius 6 m starting at z = turnZ.
Box carAt(float s, float gap, float turnZ) {
  const float hl = 2.4f + 0.15f, hw = 0.95f + 0.15f;
  if (s <= gap) return {-kLane, turnZ - gap + s, 0, 1, hl, hw};
  const float a = (s - gap) / kRadius;
  if (a <= kPi / 2) {
    const float cx = -kLane + kRadius;
    return {cx - kRadius * std::cos(a), turnZ + kRadius * std::sin(a), std::sin(a), std::cos(a), hl, hw};
  }
  return {-kLane + kRadius + (s - gap - kRadius * kPi / 2), turnZ + kRadius, 1, 0, hl, hw};
}
// brake: the Cruiser reaction allowed for. 0 is the old forecast (holds speed).
bool turnMeets(float u, float v0, float gap, float turnZ, float brake) {
  std::vector<Box> sweep;  // the Cruiser's planned footprints, north along x = 0, every 0.25 m
  std::vector<float> dist;
  for (float d = 0; d <= 40; d += 0.25f) { sweep.push_back({0, -d, 0, -1, 2.4f, 0.95f}); dist.push_back(d); }
  float s = 0, v = v0;
  Box car = carAt(0, gap, turnZ);
  const float end = v0 / kBrake + 0.3f;
  return pearl::turnclash::clash(
      u, brake, end, 0.02f, sweep.size(),
      [&](float, float dt) {
        const float next = std::max(0.0f, v - kBrake * dt);
        s += 0.5f * (v + next) * dt;
        v = next;
        car = carAt(s, gap, turnZ);
      },
      [&](std::size_t i) { return dist[i]; }, [&](std::size_t i) { return overlap(sweep[i], car); });
}
}  // namespace

int main() {
  using pearl::turnclash::reach;
  {
    auto r = reach(10, 0.5f, kBrake);
    expect(std::fabs(r.lo - 3.8125f) < 1e-4f && std::fabs(r.hi - 5) < 1e-4f, "reach while braking");
    r = reach(10, 2, kBrake);
    expect(std::fabs(r.lo - 100 / (2 * kBrake)) < 1e-3f && std::fabs(r.hi - 20) < 1e-4f, "reach after the stop");
    r = reach(0, 3, kBrake);
    expect(r.lo == 0 && r.hi == 0, "standing Cruiser stays put");
    r = reach(10, 1, 0);
    expect(r.lo == r.hi, "brake 0 is the old constant-speed forecast");
  }
  // The failure: held speed would clear the turn, but the Cruiser brakes for
  // the closing car and stands in the turn the car can no longer stop short of.
  expect(!turnMeets(11.4f, 11.6f, 3, -8, 0), "incident: constant-speed forecast misses it");
  expect(turnMeets(11.4f, 11.6f, 3, -8, kBrake), "incident: braking Cruiser is in the turn, refused");
  // Same turn decided earlier: the car can still stop short of the Cruiser's lane.
  expect(!turnMeets(11.4f, 11.6f, 5, -8, kBrake), "control: car can stop short, turn allowed");
  // The Cruiser is already through the crossing.
  expect(!turnMeets(11.4f, 11.6f, 3, -4, kBrake), "control: Cruiser already past, turn allowed");
  // A slow car near the stop line never reaches the Cruiser's lane.
  expect(!turnMeets(11.4f, 4.0f, 1, -8, kBrake), "control: slow car stops short, turn allowed");
  // No sweep, no refusal.
  expect(!pearl::turnclash::clash(10, kBrake, 1, 0.02f, 0, [](float, float) {}, [](std::size_t) { return 0.f; },
                                  [](std::size_t) { return true; }),
         "empty sweep");
  std::printf(failures ? "TurnClash: %d failed\n" : "TurnClash: all passed\n", failures);
  return failures ? 1 : 0;
}
