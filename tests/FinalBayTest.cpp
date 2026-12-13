// Exercise the real decision and motion code at the mapped double junction.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#define main queueRecoveryMain
#include "QueueRecoveryTest.cpp"  // independent body separation and midpoint checks
#undef main

namespace {
using Sim = Motion::Impl;
using Car = Sim::Car;
int failures = 0;
void check(bool ok, const char* message) {
  if (!ok) { ++failures; std::printf("FAIL %s\n", message); }
}

int laneAt(const Sim& s, V2 start) {
  for (int l : s.lanePaths) if (len(s.paths[l].pts.front() - start) < 0.12f) return l;
  return -1;
}

int to(const Sim& s, int lane, int dest) {
  for (int n : s.paths[lane].nexts) if (s.paths[n].to == dest) return n;
  return -1;
}

Car car(const Sim& s, unsigned id, int path, float at, int turn = -1) {
  Car c;
  c.id = id; c.path = path; c.nextConn = turn; c.s = at;
  c.hl = carDims(c.style).length / 2; c.hw = carDims(c.style).width / 2;
  const auto p = sampleAt(s.paths[path], at);
  c.p = p.p; c.yaw = yawOf(p.t); c.h = p.h;
  return c;
}

struct Fork { int player, approach, through, feeder, end, direct, entry, straight, finalTurn, side; };

void choices(Sim& s, const Fork& j) {
  const Car first = car(s, 1, j.approach, 3.8f, j.entry);
  const Car parked = car(s, 2, j.end, 9.2f);
  auto decide = [&](Car a, Car b) {
    s.cars = {a, b};
    auto rng = s.rng.s;
    s.avoidFullSpur(s.cars.front());
    check(s.rng.s == rng, "turn consumed a random draw");
    return s.cars.front().nextConn;
  };
  check(decide(first, parked) == j.straight, "full bay ignored at upstream choice");
  check(decide(first, car(s, 2, j.side, 2)) == j.straight, "car turning into bay missed");
  check(decide(first, car(s, 2, j.feeder, 4, j.finalTurn)) == j.straight, "forced feeder ignored");
  check(decide(first, car(s, 2, j.direct, 2, j.side)) == j.entry, "tentative approach reserved the bay");
  check(decide(first, car(s, 2, j.through, 2)) == j.entry, "empty bay lost its arrival");
  check(decide(car(s, 1, j.direct, 23, j.side), car(s, 2, j.entry, 3)) != j.side,
        "direct entrance took the bay from a committed driver");
  check(decide(car(s, 1, j.feeder, 4, j.finalTurn), parked) == j.finalTurn && s.deadEndFull(0, j.finalTurn),
        "driver already on the feeder lost the hold");
  check(decide(car(s, 1, j.entry, 3), parked) == -1, "changed a turn in progress");
  check(decide(car(s, 1, j.approach, 3.8f, j.straight), parked) == j.straight, "changed through traffic");

  Car small = first, compact = parked;
  small.hl = compact.hl = carDims(5).length / 2;
  check(decide(small, compact) == j.entry, "two short cars with space diverted");
  check(decide(first, compact) == j.straight, "ignored size of incoming car");
  Car passing = first;
  passing.passId = 3;
  check(decide(passing, parked) == j.entry, "changed a pass in progress");
  Car far = car(s, 1, j.direct, 2, j.side);
  check(decide(far, car(s, 2, j.feeder, 4, j.finalTurn)) == j.side, "distant driver diverted");
  auto& options = s.paths[j.approach].nexts;
  auto saved = options;
  options = {j.entry};
  check(decide(first, parked) == j.entry, "invented a way through");
  options = saved;

  int approaches = 0;
  for (int l : s.lanePaths) {
    int entry = to(s, l, j.feeder);
    if (entry < 0) continue;
    ++approaches;
    const Path& lane = s.paths[l];
    int turn = decide(car(s, 1, l, lane.len - lane.stopTrim - 2, entry), parked);
    check(turn >= 0 && s.mainNet[s.paths[turn].to], "a feeder approach still joins the queue");
  }
  check(approaches == 3, "mapped feeder approaches changed");
}

// Start just before commitment. In the control a stationary vehicle
// occupies the through lane, so a route choice must confer no priority.
void replay(Motion& motion, const Fork& j, bool blocked) {
  auto& s = *motion.m;
  auto p = sampleAt(s.paths[j.player], 44.2f);
  motion.setTrafficDensity(0);
  motion.reset({p.p.x, p.h, p.p.z}, yawOf(p.t));
  s.cars = {car(s, 1, j.approach, 3.8f, j.entry), car(s, 2, j.end, 9.2f)};
  if (blocked) {
    s.cars.push_back(car(s, 3, j.through, 3, s.paths[j.through].nexts.front()));
    s.cars.back().stun = 30;
  }
  s.publish();
  float gap = 100;
  bool passed = false, held = false;
  int ticks = 0;
  for (; ticks < 120 * (blocked ? 8 : 18); ++ticks) {
    const auto before = motion.traffic();
    const Pose pilot = motion.player();
    motion.step(1.f / 120, motion.autopilot());
    const auto& after = motion.traffic();
    if (before.size() != after.size()) { check(false, "lost traffic"); return; }
    for (size_t i = 0; i < after.size(); ++i) {
      const auto dims = carDims(after[i].style);
      for (size_t k = 0; k <= i; ++k) {
        Pose q = k == i ? motion.player() : after[k].pose;
        Pose prior = k == i ? pilot : before[k].pose;
        auto other = k == i ? CarDims{4.95f, 1.98f} : carDims(after[k].style);
        gap = std::min({gap, separation(after[i].pose, dims, q, other),
                        separation(midpoint(before[i].pose, after[i].pose), dims, midpoint(prior, q), other)});
      }
    }
    const auto& lead = s.cars[0];
    if (lead.path == j.entry || lead.path == j.feeder) { check(false, "entered full spur"); break; }
    held |= lead.yielding && lead.why == 2 && lead.roomDbg == 2;
    if (blocked && lead.path != j.approach) { check(false, "entered occupied exit"); break; }
    if (s.ap.path == j.through) { passed = true; break; }
  }
  std::printf("blocked %d, passed %d, held for blocker %d, %.2f s, minimum gap %.3f m, %d hits\n",
              blocked, passed, held, ticks / 120.f, gap, motion.telemetry().hits);
  check(blocked ? held && !passed : passed, "wrong through-lane outcome");
  check(s.cars[1].path == j.end && s.cars[1].id == 2, "terminal occupant lost");
  check(gap > 0 && !motion.telemetry().hits, "contact");
}
}  // namespace

int main() {
  Motion motion;
  motion.init(loadMap("assets/pearl.map"));
  auto& s = *motion.m;
  Fork j{};
  j.player = laneAt(s, {272.7f, 370.3f}); j.approach = laneAt(s, {272.9f, 314.7f});
  j.through = laneAt(s, {274.2f, 302.0f}); j.feeder = laneAt(s, {273.0f, 300.4f});
  j.end = laneAt(s, {264.5f, 298.1f}); j.direct = laneAt(s, {277.8f, 268.5f});
  if (std::min({j.player, j.approach, j.through, j.feeder, j.end, j.direct}) < 0) return 2;
  j.entry = to(s, j.approach, j.feeder); j.straight = to(s, j.approach, j.through);
  j.finalTurn = to(s, j.feeder, j.end); j.side = to(s, j.direct, j.end);
  if (std::min({j.entry, j.straight, j.finalTurn, j.side}) < 0) return 3;
  choices(s, j);
  replay(motion, j, false);
  replay(motion, j, true);
  return failures ? 1 : 0;
}
