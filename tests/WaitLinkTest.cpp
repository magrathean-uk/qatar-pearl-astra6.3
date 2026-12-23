// Wait links behind stuck traffic (issue #6), real map, cars placed through Motion's private state.
// 1. A stopped car at a roundabout exit, another car standing on the turn that crosses the exit, the Cruiser far away:
//    the first car waits on the second. noRoom used to overwrite the link, and the car was recorded as waiting on the
//    Cruiser.
// 2. Two stopped cars nose to nose, no hands-free drive since the reset (ap.path is -1): one of them backs off.
// 3. A reset sets the traffic clock back to zero, so that timed rules round alike in every drive.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
using namespace pearl;
using Sim = Motion::Impl;

static int fails = 0;
static void check(const char* what, bool ok) { std::printf("%s %s\n", ok ? "ok  " : "FAIL", what); fails += !ok; }

static Sim::Car standing(const Sim& s, uint32_t id, int path, float at) {
  Sim::Car c; c.id = id; c.style = 1;
  c.hl = carDims(c.style).length / 2; c.hw = carDims(c.style).width / 2;
  c.path = path; c.s = at;
  const Smp here = sampleAt(s.paths[path], at);
  c.p = here.p; c.yaw = yawOf(here.t); c.h = here.h; c.speed = 0; c.idle = 5; c.decT = 1;
  return c;
}

int main() {
  Motion motion;
  motion.init(loadMap("assets/pearl.map"));
  Sim& s = *motion.m;

  int scenes = 0, onBlocker = 0, onCruiser = 0;
  for (int lane = 0; lane < int(s.paths.size()); ++lane) {
    const Path& ring = s.paths[lane];
    if (!ring.ring || ring.conn) continue;
    for (int exit : ring.nexts) {
      if (s.paths[exit].ring) continue;
      for (int turn : s.paths[exit].conflicts) {
        const float line = ring.len - s.paths[exit].inTrim;
        if (line < 3 || s.paths[turn].from == lane) continue;
        motion.reset({ring.pts[0].x + 45, ring.h.empty() ? 0.f : ring.h[0], ring.pts[0].z}, 0);
        s.spawnT = 1e9f;
        s.cars = {standing(s, 1, lane, line - 2.5f), standing(s, 2, turn, s.paths[turn].len / 2)};
        s.cars[0].nextConn = exit;
        s.cars[0].decT = 0;
        motion.step(1.f / 120, Controls{});
        if (s.cars.size() != 2 || !s.cars[0].yielding || s.cars[0].why != 100000 + turn) continue;
        ++scenes;
        onBlocker += s.cars[0].waitingFor == 2;
        onCruiser += s.cars[0].waitingFor == Sim::kPlayerPass;
      }
    }
  }
  std::printf("ring exits held by a car on a crossing turn: %d, waiting on that car %d, on the Cruiser %d\n", scenes, onBlocker, onCruiser);
  check("the map has such exits", scenes >= 20);
  check("the car waits on the car in its way", onBlocker == scenes && onCruiser == 0);

  // The first car stands with its nose over the end of its lane, the second on a turn that needs that corner. Only
  // pairs that a short retreat of the first car sets free count, and neither may pass the other.
  int pairs = 0, backed = 0;
  for (int turn = 0; turn < int(s.paths.size()) && pairs < 40; ++turn) {
    if (!s.paths[turn].conn || s.paths[turn].ring) continue;
    for (int other : s.paths[turn].conflicts) {
      const int lane = s.paths[other].from;
      if (lane < 0 || lane == s.paths[turn].from || s.paths[lane].ring || s.paths[lane].len < 20) continue;
      motion.reset({s.paths[lane].pts[0].x + 60, 0, s.paths[lane].pts[0].z}, 0);
      s.spawnT = 1e9f;
      s.cars = {standing(s, 2, lane, s.paths[lane].len - 0.5f), standing(s, 1, turn, 1)};
      s.cars[0].nextConn = other;
      s.cars[0].leaderDbg = 1; s.cars[1].leaderDbg = 0;
      const Sim::Car &c = s.cars[0], &q = s.cars[1];
      if (s.sweepClear(0, q) || s.sweepClear(1, c) || !(s.backRoom(0, 1) > 0)) continue;
      if (s.ap.path != -1) check("a reset clears the hands-free route", false);
      Sim::DrvOut held{};
      held.leader = 1;
      s.unlockBack(s.cars[0], held);
      ++pairs; backed += s.cars[0].backLeft > 0;
      break;
    }
  }
  std::printf("nose to nose without a hands-free drive: %d pairs with room behind, %d back off\n", pairs, backed);
  check("the map has such pairs", pairs >= 10);
  check("the car with room behind it backs off", backed == pairs);

  for (int i = 0; i < 120; ++i) motion.step(1.f / 120, Controls{});
  const bool ran = s.simTime > 0.9f;
  motion.reset({0, 0, 0}, 0);
  check("a reset sets the traffic clock back to zero", ran && s.simTime == 0);
  return fails ? 1 : 0;
}
