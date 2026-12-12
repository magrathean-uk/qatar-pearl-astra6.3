// Full-sized vehicles, real starts, unmodified traffic, and the normal 120 Hz controls.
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
struct Journey { int key; uint32_t seed; int seconds; float metres; };

// Independent oriented rectangles. Contact counts alone miss a slow overlap.
float separation(const Pose& a, CarDims ad, const Pose& b, CarDims bd) {
  Vec3 af = forward(a.yaw), ar = right(a.yaw), bf = forward(b.yaw), br = right(b.yaw);
  float gap = -100;
  for (Vec3 axis : {af, ar, bf, br}) {
    float spanA = ad.length * std::abs(dot(axis, af)) + ad.width * std::abs(dot(axis, ar));
    float spanB = bd.length * std::abs(dot(axis, bf)) + bd.width * std::abs(dot(axis, br));
    gap = std::max(gap, std::abs(dot(b.p - a.p, axis)) - (spanA + spanB) * 0.5f);
  }
  return gap;
}

bool drive(Motion& m, Journey j) {
  std::ifstream starts("assets/spawns.txt");
  Vec3 start;
  float yaw = 0;
  int row = 0, target = j.key == 0 ? 10 : j.key;
  for (std::string line; std::getline(starts, line);)
    if ((std::istringstream(line) >> start.x >> start.z >> yaw) && ++row == target) break;
  if (row != target) return false;
  m.setSeed(j.seed);
  m.reset(start, yaw * (3.14159265358979323846f / 180.f));
  int held = 0, longest = 0;
  float gap = 100, pairGap = 100;
  std::string problem;
  for (int i = 0; i < 120 * j.seconds; ++i) {
    m.step(1.f / 120, m.autopilot());
    Pose p = m.player();
    held = std::abs(p.speed) < 0.3f ? held + 1 : 0;
    longest = std::max(longest, held);
    for (const auto& a : m.traffic()) {
      if (length(p.p - a.pose.p) > 12 || std::abs(p.p.y - a.pose.p.y) > 1.3f) continue;
      gap = std::min(gap, separation(p, {4.95f, 1.98f}, a.pose, carDims(a.style)));
      for (const auto& b : m.traffic()) {
        if (a.id == b.id || length(a.pose.p - b.pose.p) > 7 || std::abs(a.pose.p.y - b.pose.p.y) > 1.3f) continue;
        pairGap = std::min(pairGap, separation(a.pose, carDims(a.style), b.pose, carDims(b.style)));
      }
    }
    if (problem.empty() && (held > 30 * 120 || m.telemetry().hits || gap <= 0 || pairGap <= 0))
      problem = m.debugState();
  }
  const auto& t = m.telemetry();
  std::printf("Key %d seed %u %d s, %.1f m, stop %.2f s, %d hits, player gap %.3f m, traffic gap %.3f m\n",
              j.key, j.seed, j.seconds, t.odometer, longest / 120.f, t.hits, gap, pairGap);
  bool ok = t.odometer >= j.metres && !t.hits && longest <= 30 * 120 && gap > 0 && gap < 12 && pairGap > 0;
  if (!ok) std::fputs(problem.empty() ? m.debugState().c_str() : problem.c_str(), stdout);
  return ok;
}
} // namespace

int main(int argc, char** argv) {
  pearl::Motion m;
  m.init(pearl::loadMap("assets/pearl.map"));
  bool ok = true;
  // The old queues stopped at 1211 m, 832 m and 960 m respectively.
  for (Journey j : {Journey{0, 451, 245, 1300}, {4, 3201, 225, 1100}, {6, 451, 225, 1150}})
    ok &= drive(m, j);
  if (argc == 2 && std::string(argv[1]) == "--long") {
    for (Journey j : {Journey{5, 12345, 1200, 3450}, {6, 12345, 1200, 6600},
                      {7, 12345, 1200, 6300}, {8, 12345, 1200, 3300}})
      ok &= drive(m, j);
  }
  return ok ? 0 : 1;
}
