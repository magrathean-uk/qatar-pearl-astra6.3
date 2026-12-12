// Full-sized vehicles, real starts, unmodified traffic, and the normal 120 Hz controls.
#include "Map.hpp"
#include "Motion.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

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

bool drive(Motion& m, Journey j, bool fleet = false) {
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
  int overlaps = 0;
  std::string problem;
  for (int i = 0; i < 120 * j.seconds; ++i) {
    m.step(1.f / 120, m.autopilot());
    Pose p = m.player();
    held = std::abs(p.speed) < 0.3f ? held + 1 : 0;
    longest = std::max(longest, held);
    for (const auto& a : m.traffic()) {
      bool nearby = length(p.p - a.pose.p) <= 12 && std::abs(p.p.y - a.pose.p.y) <= 1.3f;
      if (nearby) gap = std::min(gap, separation(p, {4.95f, 1.98f}, a.pose, carDims(a.style)));
      if (!nearby && !fleet) continue;
      for (const auto& b : m.traffic()) {
        if (a.id == b.id || (fleet && b.id < a.id)) continue;
        Vec3 r = a.pose.p - b.pose.p;
        if (std::abs(r.x) > 7 || std::abs(r.z) > 7 || std::abs(r.y) > 1.3f) continue;
        float distance = separation(a.pose, carDims(a.style), b.pose, carDims(b.style));
        pairGap = std::min(pairGap, distance);
        if (distance < 0 && ++overlaps == 1)
          std::printf("First overlap, %.3f s, cars %u and %u at (%.1f, %.1f), %.1f m from player\n",
                      (i + 1) / 120.f, a.id, b.id, a.pose.p.x, a.pose.p.z, length(p.p - a.pose.p));
      }
    }
    if (problem.empty() && (held > 30 * 120 || m.telemetry().hits || gap <= 0 || pairGap <= 0))
      problem = m.debugState();
  }
  const auto& t = m.telemetry();
  std::printf("Key %d seed %u %d s, %.1f m, stop %.2f s, %d hits, player gap %.3f m",
              j.key, j.seed, j.seconds, t.odometer, longest / 120.f, t.hits, gap);
  if (fleet) std::printf(", fleet gap %.3f m, %d overlapping pair samples\n", pairGap, overlaps);
  else if (pairGap < 100) std::printf(", nearby traffic gap %.3f m\n", pairGap);
  else std::puts(", no close traffic pair near the player");
  bool ok = t.odometer >= j.metres && !t.hits && longest <= 30 * 120 && gap > 0 && gap < 12 && pairGap > 0;
  if (!ok) std::fputs(problem.empty() ? m.debugState().c_str() : problem.c_str(), stdout);
  return ok;
}
} // namespace

int main(int argc, char** argv) {
  pearl::Motion m;
  m.init(pearl::loadMap("assets/pearl.map"));
  if (argc == 5 && std::string_view(argv[1]) == "--fleet") {
    Journey j{};
    auto parse = [](std::string_view s, auto& n) {
      auto end = s.data() + s.size();
      auto result = std::from_chars(s.data(), end, n);
      return result.ec == std::errc{} && result.ptr == end;
    };
    if (!parse(argv[2], j.key) || j.key < 0 || j.key > 9 || !parse(argv[3], j.seed) ||
        !parse(argv[4], j.seconds) || j.seconds < 1 || j.seconds > 3600) return 2;
    return drive(m, j, true) ? 0 : 1;
  }
  if (argc != 1 && !(argc == 2 && std::string_view(argv[1]) == "--long")) return 2;
  bool ok = true;
  // The old queues stopped at 1211 m, 832 m and 960 m respectively.
  for (Journey j : {Journey{0, 451, 245, 1300}, {4, 3201, 225, 1100}, {6, 451, 225, 1150}})
    ok &= drive(m, j);
  if (argc == 2) {
    for (Journey j : {Journey{1, 12345, 1200, 7000}, {3, 12345, 1200, 5500},
                      {5, 12345, 1200, 3450}, {6, 12345, 1200, 6600},
                      {7, 12345, 1200, 6300}, {8, 12345, 1200, 3300},
                      {7, 451, 600, 3800}, {7, 3201, 600, 3800}})
      ok &= drive(m, j);
  }
  return ok ? 0 : 1;
}
