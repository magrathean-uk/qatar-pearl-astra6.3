// Real, unmodified Qanat start. At 291.367 s a Cruiser turning west into 618352038
// hit a car stopped at its line on the opposite lane. The lane follower saw no leader.
#include "Map.hpp"
#include "Motion.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

namespace {
using namespace pearl;

// A separating-axis gap is a lower bound on clearance. Use the complete public footprints,
// so crawling into the other car below the impact threshold cannot pass this check.
float clearance(const Pose& p, const TrafficCar& q) {
  CarDims dims = carDims(q.style);
  Vec3 f = forward(p.yaw), r = right(p.yaw), g = forward(q.pose.yaw), s = right(q.pose.yaw);
  float gap = -100;
  for (Vec3 a : {f, r, g, s}) {
    float player = 2.475f * std::abs(dot(f, a)) + 0.99f * std::abs(dot(r, a));
    float other = 0.5f * (dims.length * std::abs(dot(g, a)) + dims.width * std::abs(dot(s, a)));
    gap = std::max(gap, std::abs(dot(q.pose.p - p.p, a)) - player - other);
  }
  return gap;
}
} // namespace

int main() {
  using namespace pearl;
  std::ifstream starts("assets/spawns.txt");
  Vec3 start{};
  float yaw = 0;
  bool found = false;
  for (std::string line; std::getline(starts, line);) {
    if (std::istringstream(line) >> start.x >> start.z >> yaw) { found = true; break; }
  }
  if (!found) return 2;
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  m.reset(start, yaw * (3.14159265358979323846f / 180.f));
  int held = 0, longest = 0;
  bool past = false, met = false;
  float gap = 100;
  for (int i = 1; i <= 300 * 120; ++i) {
    m.step(1.f / 120, m.autopilot());
    Pose p = m.player();
    held = std::abs(p.speed) < 0.3f ? held + 1 : 0;
    longest = std::max(longest, held);
    if (p.p.z > -265 && p.p.z < -240 && p.p.x < -1555 && p.p.x > -1605) {
      if (p.p.x < -1585) past = true;
      for (const auto& q : m.traffic()) {
        if (std::abs(q.pose.p.y - p.p.y) > 1.3f || length(q.pose.p - p.p) > 10) continue;
        if (dot(forward(p.yaw), forward(q.pose.yaw)) < -0.5f) met = true;
        gap = std::min(gap, clearance(p, q));
      }
    }
  }
  const auto& t = m.telemetry();
  std::printf("Qanat 300 s, %.1f m, longest stop %.2f s, %d hits, met %d, passed %d, minimum bend gap %.3f m\n",
              t.odometer, longest / 120.f, t.hits, met, past, gap);
  if (!met || !past || gap < 0.01f || t.hits || longest > 15 * 120 || t.odometer < 2040) {
    std::fputs(m.debugState().c_str(), stdout);
    return 1;
  }
  return 0;
}
