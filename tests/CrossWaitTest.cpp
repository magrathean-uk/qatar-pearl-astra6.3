// CrossWait (docs/CrossWait.md): the facing-body test on its own, then the
// real key 4 drive that starved at the narrow eastern junction near
// (190, 76) behind a stream of oncoming cars. Portable C++20, lane test.
#include "Map.hpp"
#include "Motion.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <numbers>
#include <sstream>
#include <string>
#include <vector>

namespace pure {
constexpr float PI = std::numbers::pi_v<float>;
struct V2 { float x = 0, z = 0; };
inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.z - b.z}; }
inline float wrap(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
inline float yawOf(V2 d) { return std::atan2(d.x, -d.z); }
inline V2 fwd2(float yaw) { return {std::sin(yaw), -std::cos(yaw)}; }
struct Impl {
#define PEARL_CROSSWAIT_PURE
#include "CrossWait.inl"
#undef PEARL_CROSSWAIT_PURE
};
constexpr float deg = PI / 180;
}  // namespace pure

namespace {
using namespace pearl;
constexpr int hz = 120;
int failures = 0;
void expect(bool ok, const char* what) {
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) ++failures;
}

void facing() {
  using pure::Impl; using pure::V2; using pure::fwd2; using pure::deg;
  // Connector end and the standing eastbound car from the measured lock.
  V2 at{191.1f, 75.4f}, t = fwd2(-62 * deg);
  expect(Impl::crossWaitFacing(at, t, 0, {188.2f, 77.3f}, 74 * deg, 2.4f, 0.925f, 0, 2.475f, 0.99f),
         "oncoming car standing at the narrow part is in the corridor");
  expect(!Impl::crossWaitFacing(at, t, 0, {188.2f, 77.3f}, -62 * deg, 2.4f, 0.925f, 0, 2.475f, 0.99f),
         "a car facing our way is ordinary car-following, not a waiter");
  expect(!Impl::crossWaitFacing(at, t, 0, {188.2f, 77.3f}, 74 * deg, 2.4f, 0.925f, 6.0f, 2.475f, 0.99f),
         "a car on another deck is ignored");
  // Ordinary two-way road: opposing centrelines 3.5 m apart, cars head-on.
  V2 road{0, 0}, north = fwd2(0);
  expect(!Impl::crossWaitFacing(road, north, 0, {3.5f, -6}, 180 * deg, 2.4f, 0.95f, 0, 2.4f, 0.95f),
         "oncoming car in its own lane 3.5 m across is not in the way");
  expect(Impl::crossWaitFacing(road, north, 0, {1.5f, -2}, 180 * deg, 2.4f, 0.95f, 0, 2.4f, 0.95f),
         "oncoming car 1.5 m across overlaps a single-file section");
}

float clearance(const Pose& a, const TrafficCar& b) {
  Vec3 f = forward(a.yaw), r = right(a.yaw), g = forward(b.pose.yaw), s = right(b.pose.yaw);
  CarDims size = carDims(b.style);
  float gap = -100;
  for (Vec3 axis : {f, r, g, s}) {
    float player = 2.475f * std::abs(dot(f, axis)) + 0.99f * std::abs(dot(r, axis));
    float other = 0.5f * (size.length * std::abs(dot(g, axis)) + size.width * std::abs(dot(s, axis)));
    gap = std::max(gap, std::abs(dot(b.pose.p - a.p, axis)) - player - other);
  }
  return gap;
}

bool drive(Motion& m, int key, int seconds, float capSeconds) {
  std::ifstream starts("assets/spawns.txt");
  Vec3 start; float yaw = 0; int row = 0;
  for (std::string line; std::getline(starts, line);)
    if ((std::istringstream(line) >> start.x >> start.z >> yaw) && ++row == key) break;
  if (row != key) return false;
  m.reset(start, yaw * (std::numbers::pi_v<float> / 180));
  int stopped = 0, longest = 0, longestEnd = 0;
  float gap = 100;
  for (int tick = 1; tick <= seconds * hz; ++tick) {
    m.step(1.f / hz, m.autopilot());
    stopped = std::abs(m.player().speed) < 0.3f ? stopped + 1 : 0;
    if (stopped > longest) { longest = stopped; longestEnd = tick; }
    Pose p = m.player();
    for (const auto& car : m.traffic()) {
      Vec3 delta = car.pose.p - p.p;
      if (std::abs(delta.y) <= 1.3f && dot(delta, delta) <= 144) gap = std::min(gap, clearance(p, car));
    }
  }
  const auto& t = m.telemetry();
  std::printf("Key %d %d s: %.1f m, gap %.4f m, stop %.2f s ending %.1f s, hits %d\n", key, seconds,
              t.odometer, gap, float(longest) / hz, float(longestEnd) / hz, t.hits);
  return gap >= 0.01f && !t.hits && longest <= capSeconds * hz;
}
}  // namespace

int main(int argc, char** argv) {
  facing();
  if (argc < 2 || std::string(argv[1]) != "--pure") {
    pearl::Motion m;
    m.init(pearl::loadMap("assets/pearl.map"));
    // Same fleet history as TrafficSpacingTest: key 2 first, then key 4.
    expect(drive(m, 2, 165, 30), "key 2 merge drive keeps moving without contact");
    expect(drive(m, 4, 240, 30), "key 4 passes the narrow eastern junction within 30 s");
  }
  return failures ? 1 : 0;
}
