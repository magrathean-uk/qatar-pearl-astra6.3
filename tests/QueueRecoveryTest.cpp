// Full-sized vehicles, real starts, unmodified traffic, and the normal 120 Hz controls.
#include "Map.hpp"
#include "Motion.hpp"
#ifdef PEARL_WORLD_MEASURE
#include "World.hpp"
#include "WorldObstacles.hpp"
#endif
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <numbers>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace {
using namespace pearl;
struct Journey {
  int key;
  uint32_t seed;
  int seconds;
  float metres;
  int splitSeconds = 0;
  float splitMetres = 0;
};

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

Pose midpoint(const Pose& a, const Pose& b) {
  Pose p;
  p.p = (a.p + b.p) * 0.5f;
  p.yaw = a.yaw + 0.5f * std::remainder(b.yaw - a.yaw, 2 * std::numbers::pi_v<float>);
  return p;
}

bool drive(Motion& m, Journey j, bool fleet = false, bool checkMotion = false) {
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
  float maxStep = 0, maxDecel = 0;
  unsigned movingTicks = 0;
  bool passedSplit = !j.splitSeconds;
  std::vector<Pose> lastPose;
  int overlaps = 0;
  std::string problem;
  for (int i = 0; i < 120 * j.seconds; ++i) {
    m.step(1.f / 120, m.autopilot());
    if (i+1 == 120*j.splitSeconds) {
      float metres = m.telemetry().odometer;
      passedSplit = metres >= j.splitMetres;
      std::printf("Key %d at %d s, %.1f m (need %.1f)\n", j.key, j.splitSeconds, metres, j.splitMetres);
    }
    Pose p = m.player();
    held = std::abs(p.speed) < 0.3f ? held + 1 : 0;
    longest = std::max(longest, held);
    for (const auto& a : m.traffic()) {
      if (checkMotion && a.id < lastPose.size()) {
        const Pose& old = lastPose[a.id];
        maxStep = std::max(maxStep, length(a.pose.p - old.p));
        maxDecel = std::max(maxDecel, 120 * (old.speed - a.pose.speed));
      }
      bool nearby = length(p.p - a.pose.p) <= 12 && std::abs(p.p.y - a.pose.p.y) <= 1.3f;
      if (nearby) gap = std::min(gap, separation(p, {4.95f, 1.98f}, a.pose, carDims(a.style)));
      if (!nearby && !fleet) continue;
      for (const auto& b : m.traffic()) {
        if (a.id == b.id || (fleet && b.id < a.id)) continue;
        Vec3 r = a.pose.p - b.pose.p;
        if (std::abs(r.x) > 7 || std::abs(r.z) > 7 || std::abs(r.y) > 1.3f) continue;
        float distance = separation(a.pose, carDims(a.style), b.pose, carDims(b.style));
        pairGap = std::min(pairGap, distance);
        if (checkMotion && a.id < lastPose.size() && b.id < lastPose.size()) {
          Pose x = midpoint(lastPose[a.id], a.pose), y = midpoint(lastPose[b.id], b.pose);
          if (std::abs(x.p.y - y.p.y) <= 1.3f)
            pairGap = std::min(pairGap, separation(x, carDims(a.style), y, carDims(b.style)));
        }
        if (distance < 0 && ++overlaps == 1)
          std::printf("First overlap, %.3f s, cars %u and %u at (%.1f, %.1f), %.1f m from player\n",
                      (i + 1) / 120.f, a.id, b.id, a.pose.p.x, a.pose.p.z, length(p.p - a.pose.p));
      }
    }
    // IDs are monotonic and the array order can change at despawn.
    if (checkMotion) for (const auto& a : m.traffic()) {
      if (a.id >= lastPose.size()) lastPose.resize(a.id + 1);
      lastPose[a.id] = a.pose;
      movingTicks += a.pose.speed > 0.3f;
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
  bool ok = passedSplit && t.odometer >= j.metres && !t.hits && longest <= 30 * 120 && gap > 0 && gap < 12 && pairGap > 0;
  if (checkMotion) {
    float moving = movingTicks / (120.f * j.seconds);
    std::printf("Mean moving cars %.1f, largest step %.3f m, peak braking %.2f m/s²\n", moving, maxStep, maxDecel);
    ok &= moving >= 20 && maxStep < 0.3f && maxDecel < 9.6f;
  }
#ifdef PEARL_WORLD_MEASURE
  std::printf("Fixtures %zu, contacts %llu\n", m.fixtures().size(), (unsigned long long)m.fixtureStats().contacts);
  ok &= !m.fixtureStats().contacts;
#endif
  if (!ok) std::fputs(problem.empty() ? m.debugState().c_str() : problem.c_str(), stdout);
  return ok;
}
} // namespace

int main(int argc, char** argv) {
  pearl::Motion m;
#ifdef PEARL_WORLD_MEASURE
  auto map = pearl::loadMap("assets/pearl.map");
  m.init(map);
  {
    pearl::Scene scene;
    pearl::buildRoads(scene, map);
    pearl::buildLandmarks(scene, map);
    pearl::buildLandscape(scene, map);
    m.setRoadBarriers(scene.barriers);
  }
  if (!pearl::applyWorldFixtures(m, map) || m.fixtureStats().invalid) return 3;
#else
  m.init(pearl::loadMap("assets/pearl.map"));
#endif
  if (argc == 2 && std::string_view(argv[1]) == "--pairclear") {
    bool ok = true;
    // Opposing turns, two late roundabout exits and adjoining tight bends.
    // Check every car regardless of player range, including a stationary nose swing.
    // After removing the second set of lanes on the same roundabouts, the
    // close pass comes after 90 s. Retain the old distance split as well.
    for (Journey j : {Journey{8, 12345, 225, 1200}, {5, 12345, 85, 550},
                      {5, 3201, 50, 400}, {2, 12345, 40, 500}, {0, 12345, 125, 950, 90, 840}})
      ok &= drive(m, j, true, true);
    return ok ? 0 : 1;
  }
  if (argc == 2 && std::string_view(argv[1]) == "--routequeue") {
    // Two-party holds with the Cruiser after the Gewan realignment (docs/RouteQueue.md): on key 2 it gave way at a
    // merge to car 417 standing behind it (stock 2,710.1 m, 972 s stopped over 1,200 s); on key 7 it stood beside car
    // 1077 on a bend of 4699 (stock 6,159.6 m, 223.9 s stopped). Every pair, the motion limits and a 30 s stop cap.
    bool ok = true;
    for (Journey j : {Journey{2, 12345, 300, 3000}, {7, 12345, 1200, 6500}}) ok &= drive(m, j, true, true);
    return ok ? 0 : 1;
  }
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
