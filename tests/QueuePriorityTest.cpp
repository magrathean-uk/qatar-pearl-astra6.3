// Queue priority (docs/QueuePriority.md). Real map, key 2 seed 5762, Medina shallow fork at 151,-182, Linux f336caf.
// Built twice from this one file: part 1 includes Motion.cpp (private state through -fno-access-control) and holds the
// recorded snapshot probes; part 2 includes the stock fleet observer from QueueRecoveryTest.cpp for the natural drive.
#if QP_PART == 1
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <cmath>
#include <cstdio>

using namespace pearl;
using Sim = Motion::Impl;

void queuePrioritySet(Motion& m, bool on) { m.m->queuePriorityOn = on; }

namespace {
// 280.000 s of the 40 Hz trace (state rows). Fields: id, path, next, s, speed, yaw (rad), hl, hw, x, z, idle, leader id
// (0: none, kCruiser: the Cruiser), gap. 513 is the next car down lane 1822 (row of 296.9 s, moving, 23 m behind 423).
constexpr uint32_t kNone = 0, kCruiser = 1;
struct Rec { uint32_t id; int path, next; float s, speed, yaw, hl, hw, x, z, idle; uint32_t lead; float gap; };
constexpr Rec kSnap[] = {
    {481u, 713, 7123, 27.5647f, 0.0f, 0.60140f, 1.95f, 0.85f, 151.40378f, -182.014679f, 1.95f, kNone, 1e9f},
    {423u, 1822, 7124, 69.7550f, 0.0f, 0.22785f, 1.95f, 0.85f, 151.84760f, -175.630402f, 0.75f, 481u, 1.0f},
    {363u, 713, 7123, 7.1133f, 4.11903f, 0.48928f, 2.4f, 0.925f, 139.90323f, -165.108734f, 0.0f, kCruiser, 9.0f},
    {513u, 1822, 7124, 43.1f, 5.8f, -0.5934f, 2.4f, 0.925f, 156.8f, -150.0f, 0.0f, 423u, 23.0f},
};
int find(const Sim& s, uint32_t id) {
  for (size_t i = 0; i < s.cars.size(); ++i) if (s.cars[i].id == id) return int(i);
  return -1;
}
void place(Motion& m) {
  Sim& s = *m.m;
  m.reset(Vec3{147.72f, 0, -176.75f}, 34.79f * 3.14159265f / 180);
  s.cars.clear();
  for (const Rec& r : kSnap) {
    Sim::Car c;
    c.id = r.id; c.path = r.path; c.nextConn = r.next; c.s = r.s; c.speed = r.speed; c.yaw = r.yaw; c.hl = r.hl;
    c.hw = r.hw; c.p = {r.x, r.z}; c.idle = r.idle; c.gapDbg = r.gap;
    c.h = sampleAt(s.paths[c.path], c.s).h;
    s.cars.push_back(c);
  }
  for (size_t i = 0; i < s.cars.size(); ++i) {
    uint32_t l = kSnap[i].lead;
    s.cars[i].leaderDbg = l == kNone ? -99 : l == kCruiser ? -1 : find(s, l);
  }
  s.queuePriorityOn = true;
}
}  // namespace

int queuePriorityUnit(Motion& m) {
  Sim& s = *m.m;
  int fails = 0;
  auto check = [&](const char* name, bool got, bool want) {
    std::printf("  %-74s %s (%d)\n", name, got == want ? "ok" : "FAIL", int(got));
    fails += got != want;
  };
  auto Q = [&](uint32_t a, uint32_t self) { return s.queuedBehindSubject(find(s, a), find(s, self)); };
  place(m);
  {
    const Sim::Car &a = s.cars[find(s, 481)], &b = s.cars[find(s, 423)];
    const auto& lane = s.paths[b.path];
    std::printf("Snapshot 280.000: 7123 to %d prio %.2f, 7124 to %d prio %.2f, conflict %d, 423 to line %.2f m, gap %.2f m, "
                "481 ahead %.2f m, headings cos %.3f\n",
                s.paths[7123].to, s.paths[7123].prio, s.paths[7124].to, s.paths[7124].prio,
                int(std::find(s.paths[7123].conflicts.begin(), s.paths[7123].conflicts.end(), 7124) != s.paths[7123].conflicts.end()),
                lane.len - s.paths[b.nextConn].inTrim - b.s, b.gapDbg, dot(a.p - b.p, fwd2(b.yaw)), dot(fwd2(a.yaw), fwd2(b.yaw)));
  }
  check("423 queued behind 481 (recorded, creeping, idle 0.75 s): skip", Q(423, 481), true);
  check("513 moving down 1822 behind 423 behind 481: moving approach, stock", Q(513, 481), false);
  s.cars[find(s, 513)].speed = 0.0f;
  check("513 standing down 1822 behind 423 behind 481: skip", Q(513, 481), true);
  s.cars[find(s, 513)].speed = 5.8f;
  s.cars[find(s, 423)].speed = 0.5f;
  check("423 creeping at 0.5 m/s (above waitsOn's 0.3): stock", Q(423, 481), false);
  s.cars[find(s, 423)].speed = 0.0f;
  check("481 towards 423 (481 has no leader)", Q(481, 423), false);
  check("363 behind 481 on 713, leader the Cruiser", Q(363, 481), false);
  s.queuePriorityOn = false;
  check("seam off: stock", Q(423, 481), false);
  s.queuePriorityOn = true;
  int b = find(s, 423), a = find(s, 481);
  auto restore = [&] { place(m); b = find(s, 423); a = find(s, 481); };
  s.cars[b].leaderDbg = -99; s.cars[b].gapDbg = 1e9f;
  check("free approach (no leader): yield as stock", Q(423, 481), false); restore();
  s.cars[b].gapDbg = 20.0f;
  check("leader past 423's stop line (gap 20 m > 10.9 m to line)", Q(423, 481), false); restore();
  s.cars[a].h += 3.0f;
  check("481 on another deck", Q(423, 481), false); restore();
  s.cars[a].yaw = s.cars[b].yaw + 1.6f;
  check("481 across 423's lane (90 degrees)", Q(423, 481), false); restore();
  s.cars[a].yaw = s.cars[b].yaw + 3.1416f;
  check("481 facing 423 (head on)", Q(423, 481), false); restore();
  s.cars[a].p = s.cars[b].p - fwd2(s.cars[b].yaw) * 6.0f;
  check("481 behind 423 (stale leader)", Q(423, 481), false); restore();
  s.cars[b].passId = 481;
  check("423 holds a pass", Q(423, 481), false); restore();
  s.cars[b].backLeft = 2.0f;
  check("423 reversing", Q(423, 481), false); restore();
  s.cars[b].leaderDbg = find(s, 513); s.cars[find(s, 513)].leaderDbg = b;
  check("leader loop 423<->513 without the subject terminates, no skip", Q(423, 481), false); restore();
  check("Cruiser as subject: stock", s.queuedBehindSubject(b, int(s.cars.size())), false);
  s.cars[find(s, 513)].leaderDbg = find(s, 363); s.cars[find(s, 363)].leaderDbg = b; s.cars[find(s, 363)].gapDbg = 30.0f;
  check("chain via a car on another lane whose gap exceeds its line distance", Q(513, 481), false); restore();
  std::printf("Unit %s, %d failures\n", fails ? "FAIL" : "pass", fails);
  return fails ? 1 : 0;
}

#else
#define main queueRecoveryMain
#include "QueueRecoveryTest.cpp"
#undef main

void queuePrioritySet(pearl::Motion& m, bool on);
int queuePriorityUnit(pearl::Motion& m);

int main(int argc, char** argv) {
  using namespace pearl;
  if (argc < 2) return 2;
  std::string_view mode(argv[1]);
  Motion m;
  auto map = loadMap("assets/pearl.map");
  m.init(map);
  if (mode == "unit") return queuePriorityUnit(m);
  if (mode != "on" && mode != "off") return 2;
  // check-waitrecovery case 4: key 2, seed 5762, real world and all fixtures, 2800 m by 310 s.
  {
    Scene scene;
    buildRoads(scene, map);
    buildLandmarks(scene, map);
    buildLandscape(scene, map);
    auto faces = m.setRoadBarriers(scene.barriers);
    if (!faces) return 3;
  }
  if (!applyWorldFixtures(m, map) || m.fixtureStats().invalid) return 3;
  queuePrioritySet(m, mode == "on");
  std::printf("Queue priority %s: ", argv[1]);
  return drive(m, Journey{2, 5762, 310, 2800}, true, true) ? 0 : 1;
}
#endif
