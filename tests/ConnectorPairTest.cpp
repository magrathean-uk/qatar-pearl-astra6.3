// Connector pair lock replay (docs/ConnectorPair.md): key 1, seed 3201, traffic 1, real map with wall and fixture
// contacts, 120 Hz, exactly as tools/measure/drive.cpp. The run reaches the logged lock with the rule off, then either
// keeps it off (stock: the lock holds) or switches it on (the lock releases). Private state is read through
// -fno-access-control. Usage: check-connectorpair off|on
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include "World.hpp"
#include "WorldObstacles.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

namespace {
using namespace pearl;
using Sim = Motion::Impl;
bool ok = true;
void check(const char* what, bool pass) { std::printf("  %s %s\n", pass ? "ok  " : "FAIL", what); ok = ok && pass; }
int find(const Sim& s, uint32_t id) {
  for (size_t i = 0; i < s.cars.size(); ++i) if (s.cars[i].id == id) return int(i);
  return -1;
}
float gap(const Sim::Car& a, const Sim::Car& b) {
  return Sim::passHoldGap(mkObb(a.p, a.yaw, a.hl, a.hw), mkObb(b.p, b.yaw, b.hl, b.hw));
}
}  // namespace

int main(int argc, char** argv) {
  const bool on = argc > 1 && !std::strcmp(argv[1], "on");
  std::ifstream st("assets/spawns.txt");
  Vec3 x{}; float yaw = 0;
  for (std::string line; std::getline(st, line);)
    if (!line.empty() && line[0] != '#') { std::istringstream(line) >> x.x >> x.z >> yaw; break; }
  auto map = loadMap("assets/pearl.map");
  Motion m; m.setSeed(3201); m.init(map);
  { Scene scene; buildRoads(scene, map); buildLandmarks(scene, map); buildLandscape(scene, map); m.setRoadBarriers(scene.barriers); }
  if (!applyWorldFixtures(m, map)) return 4;
  m.setTrafficDensity(1);
  m.reset(x, yaw * 3.14159265358979f / 180.f);
  Sim& s = *m.m;
  s.connectorPairOn = false;
  constexpr int kLockStep = 1386 * 120, kEnd = 1440 * 120;
  for (int i = 1; i <= kLockStep; ++i) m.step(1.f / 120, m.autopilot());
  const int a = find(s, 1569), b = find(s, 1616);
  std::printf("lock at 1386 s (rule off so far):\n");
  check("1569 on lane 2640 and 1616 on connector 11058 hold each other, standing, < 0.01 m apart",
        a >= 0 && b >= 0 && s.cars[a].path == 2640 && s.cars[b].path == 11058 && s.cars[a].waitingFor == 1616 &&
        s.cars[b].waitingFor == 1569 && s.cars[a].speed == 0 && s.cars[b].speed == 0 && gap(s.cars[a], s.cars[b]) < 0.01f);
  if (!ok) return 1;
  const float gap0 = gap(s.cars[a], s.cars[b]);
  std::printf("  pair gap %.4f m; stock backRoom(1569) %.2f, backRoom(1616) %.2f\n", gap0, s.backRoom(a, b), s.backRoom(b, a));
  check("stock: neither can plan a retreat (first pose inside the 0.3 m cushion)", s.backRoom(a, b) == 0 && s.backRoom(b, a) == 0);
  if (on) {
    s.connectorPairOn = true;
    const float room = s.backRoom(a, b);
    std::printf("  rule on: backRoom(1569) %.2f\n", room);
    check("on: 1569 plans a retreat", room > 0);
    check("on: the opening pose 0.25 m back is allowed", s.connectorPairStep(a, 0.25f, 0.3f, true));
    check("negative: a planned pose past the first 0.5 m is not", !s.connectorPairStep(a, 0.75f, 0.3f, true));
    s.connectorPairOn = false;
    check("negative: seam off", !s.connectorPairStep(a, 0.25f, 0.3f, true) && s.backRoom(a, b) == 0);
    s.connectorPairOn = true;
    { const uint32_t w = s.cars[b].waitingFor; s.cars[b].waitingFor = 0;
      check("negative: partner not waiting on us (no two-car cycle)", !s.connectorPairStep(a, 0.25f, 0.3f, true));
      s.cars[b].waitingFor = w; }
    { const float idle = s.cars[b].idle; s.cars[b].idle = 1;
      check("negative: partner stood < 4 s", !s.connectorPairStep(a, 0.25f, 0.3f, true));
      s.cars[b].idle = idle; }
    { const int c3 = find(s, 1577); const V2 p = s.cars[c3].p; const float y = s.cars[c3].yaw;
      auto [bp, byaw, bh] = s.backPose(s.cars[a], 0.25f);
      s.cars[c3].p = bp - fwd2(byaw) * (2 * s.cars[a].hl + 0.2f); s.cars[c3].yaw = byaw;
      check("negative: a third car inside the cushion behind the pose", !s.connectorPairStep(a, 0.25f, 0.3f, true));
      s.cars[c3].p = p; s.cars[c3].yaw = y; }
    { const int c3 = find(s, 1577); const uint32_t w = s.cars[c3].waitingFor;
      // 1616 backing along its connector: its gap to 1569 must grow at every sample, or nothing is allowed.
      std::printf("  1616 opening pose allowed: %d\n", int(s.connectorPairStep(b, 0.25f, 0.3f, true)));
      s.cars[c3].waitingFor = w; }
  }
  float minGap = 100, back = 0; int hits0 = m.telemetry().hits; float released = -1;
  for (int i = kLockStep + 1; i <= kEnd; ++i) {
    const float before = (a < int(s.cars.size()) && s.cars[a].id == 1569) ? s.cars[a].backLeft : 0;
    m.step(1.f / 120, m.autopilot());
    if (a < int(s.cars.size()) && s.cars[a].id == 1569 && before > 0) back += before - s.cars[a].backLeft;
    for (size_t u = 0; u < s.cars.size(); ++u)
      for (size_t v = u + 1; v < s.cars.size(); ++v) {
        if (len(s.cars[u].p - s.cars[v].p) > 12 || std::fabs(s.cars[u].h - s.cars[v].h) > 1.3f) continue;
        minGap = std::min(minGap, gap(s.cars[u], s.cars[v]));
      }
    const int ja = find(s, 1569), jb = find(s, 1616);
    if (released < 0 && (ja < 0 || s.cars[ja].path != 2640) && (jb < 0 || s.cars[jb].path != 11058)) released = i / 120.f;
  }
  const auto& t = m.telemetry();
  std::printf("%s, 1386..1440 s: released %.3f, 1569 backed %.3f m, min gap all pairs %.4f m, hits %d -> %d, "
              "odometer %.1f m, Cruiser %.2f m/s\n", on ? "on" : "off", released, back, minGap, hits0, t.hits, t.odometer,
              m.player().speed);
  check("no body overlap at any step (positive clearance across all pairs)", minGap > 0);
  check("no Cruiser hits", t.hits == hits0);
  if (on) {
    check("on: the lock releases and the Cruiser drives on", released > 0 && released < 1400 && t.odometer > 9400);
    check("on: 1569 backs no more than the planned retreat (<= 1 m)", back > 0 && back <= 1.0f);
  } else {
    check("off: stock holds the lock to 1440 s (as recorded through 1520 s)", released < 0 && t.odometer < 9400);
  }
  std::printf(ok ? "connectorpair %s: all checks pass\n" : "connectorpair %s: FAILED\n", on ? "on" : "off");
  return ok ? 0 : 1;
}
