// Traffic wheels roll instead of sliding: over a stretch of straight road the published spin of each car has to match the
// distance it covered divided by the radius of the tyre that is drawn. Synthetic circuit, no city map.
#include "Motion.hpp"
#include "WheelRadius.hpp"
#include <cmath>
#include <cstdio>
#include <map>
using namespace pearl;

static Way road(int64_t id, std::vector<Vec3> pts, const char* kind) {
  Way w; w.id = id; w.pts = std::move(pts); w.tags["highway"] = kind; w.tags["oneway"] = "yes";
  if (w.tags["highway"] == "primary") w.tags["lanes"] = "2";
  return w;
}

int main() {
  MapData map;
  map.ways.push_back(road(1, {{-200, 0, 0}, {0, 0, 0}}, "primary"));
  map.ways.push_back(road(2, {{0, 0, 0}, {200, 0, 0}}, "primary"));
  map.ways.push_back(road(3, {{200, 0, 0}, {200, 0, 160}, {-160, 0, 160}, {-200, 0, 160}, {-200, 0, 0}}, "primary"));
  map.ways.push_back(road(4, {{-160, 0, 160}, {-160, 0, 64}, {0, 0, 0}}, "residential"));
  Motion motion; motion.init(map); motion.setTrafficDensity(2.0f); motion.reset({0, 0, -30}, 0);

  double metres[kCarStyles]{}, turned[kCarStyles]{};
  std::map<uint32_t, Pose> before;
  for (int i = 0; i < 60 * 240; i++) {
    motion.step(1.0f / 60, Controls{});
    std::map<uint32_t, Pose> now;
    for (const TrafficCar& c : motion.traffic()) {
      now[c.id] = c.pose;
      const auto old = before.find(c.id);
      if (old == before.end()) continue;
      // Straight running only: in a bend or a lane change the centre of the car covers another distance than its path.
      const Vec3 d = c.pose.p - old->second.p;
      if (std::fabs(c.pose.yaw - old->second.yaw) > 1e-5f || std::fabs(dot(d, right(c.pose.yaw))) > 1e-3f) continue;
      const uint32_t s = c.style % kCarStyles;
      metres[s] += dot(d, forward(c.pose.yaw));
      turned[s] += std::remainder(double(c.pose.spin) - old->second.spin, 2 * 3.14159265358979);
    }
    before = std::move(now);
  }

  int fails = 0, measured = 0;
  for (uint32_t s = 0; s < kCarStyles; s++) {
    if (metres[s] < 50) { std::printf("style %u: %.0f m, too short to judge\n", s, metres[s]); continue; }
    const double perTurn = 2 * 3.14159265358979 * metres[s] / turned[s], rim = 2 * 3.14159265358979 * wheelRadius(s);
    std::printf("style %u: %.0f m, %.4f m per turn, tyre circumference %.4f m\n", s, metres[s], perTurn, rim);
    measured++;
    if (std::fabs(perTurn / rim - 1) > 0.01) { fails++; std::printf("FAIL style %u: the wheel slides by %.1f%%\n", s, 100 * (perTurn / rim - 1)); }
  }
  if (measured < 5) { fails++; std::printf("FAIL only %d styles drove far enough\n", measured); }
  return fails ? 1 : 0;
}
