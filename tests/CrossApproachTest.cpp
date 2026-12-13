// Cross approach rest envelope (docs/CrossApproach.md). Replays the measured
// side contact on the shipped lane graph: key 9, seed 12345, t 1648.1. A car
// on a short lane braked hard for the Cruiser into a connector tighter than
// the Cruiser can steer, came to rest with its tail across the lane the
// Cruiser was entering, and the Cruiser, holding 44 km/h on the merge
// forecast, struck it. Only this probe sees the private state.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#define main queueRecoveryMain
#include "QueueRecoveryTest.cpp"  // independent full-size rectangles and midpoints
#undef main

namespace {
using Sim = Motion::Impl;
using Car = Sim::Car;
constexpr float radians = PI / 180.f;
int failures = 0;

void check(bool ok, const char* what) {
  if (!ok) { std::printf("FAIL %s\n", what); ++failures; }
}

// The lane through a measured pose, along the heading.
int laneAt(const Sim& sim, V2 p, float yawDeg, float tolerance) {
  int best = -1;
  float bestDist = tolerance;
  for (int i = 0; i < int(sim.paths.size()); ++i) {
    if (sim.paths[i].conn) continue;
    const auto l = sim.onPath(i, p);
    if (l.path < 0 || l.dist > bestDist) continue;
    if (std::fabs(wrap(yawOf(sampleAt(sim.paths[i], l.s).t) - yawDeg * radians)) > 3 * radians) continue;
    best = i;
    bestDist = l.dist;
  }
  return best;
}

struct Encounter { int lane, turn, straight, approach; };

Car turning(const Sim& sim, const Encounter& m, float s, float speed, float acc) {
  Car c;
  c.id = 2;
  c.style = 1;
  c.hl = carDims(1).length / 2;
  c.hw = carDims(1).width / 2;
  c.path = m.lane;
  c.s = s;
  c.nextConn = m.turn;
  c.speed = speed;
  c.acc = acc;
  c.braking = acc < -0.7f;
  const auto sample = sampleAt(sim.paths[m.lane], s);
  c.p = sample.p;
  c.h = sample.h;
  c.yaw = yawOf(sample.t);
  return c;
}

// The Cruiser as measured at t 1648.1, 12.28 m/s on its approach lane.
void cruiser(Motion& motion, Sim& sim, V2 at, float yawDeg, float speed, const std::vector<Car>& cars) {
  motion.reset({at.x, 0, at.z}, yawDeg * radians);
  sim.spawnT = 1e9f;
  sim.P.u = speed;
  sim.cars = cars;
  sim.publish();
  motion.autopilot();  // plans the route and the predicted sweep
}

const V2 kCruiser{1487.75f, 923.55f};
constexpr float kCruiserYaw = 131.1f, kCruiserSpeed = 12.28f;

void statics(Motion& motion, Sim& sim, const Encounter& m) {
  const Car measured = turning(sim, m, 1.88f, 8.67f, -9.5f);
  cruiser(motion, sim, kCruiser, kCruiserYaw, kCruiserSpeed, {measured});
  check(!sim.pilotSweep.empty(), "fixture: no predicted sweep");
  check(sim.mergingGap(sim.cars[0], kCruiserSpeed) > 1e8f, "fixture: the merge forecast now sees the car");
  const float gap = sim.crossApproachGap(sim.cars[0]);
  std::printf("Measured approach: rest envelope meets the sweep at %.2f m\n", gap);
  check(gap < 14.0f, "the braking car's rest across the lane is not seen");
  // The Cruiser can still stop short of it from the measured speed.
  check(gap - 0.8f - 0.22f * kCruiserSpeed > kCruiserSpeed * kCruiserSpeed / (2 * 9.5f), "seen too late to stop");

  // Controls: the same car is left alone when it is not braking, when its
  // stop falls short of the tight turn, when it goes straight on, and when
  // the Cruiser is far back or already past.
  auto alone = [&](Car c, V2 at, float yawDeg, const char* what) {
    cruiser(motion, sim, at, yawDeg, kCruiserSpeed, {c});
    check(sim.crossApproachGap(sim.cars[0]) > 1e8f, what);
  };
  alone(turning(sim, m, 1.88f, 8.67f, 1.0f), kCruiser, kCruiserYaw, "judged a car that is not braking");
  alone(turning(sim, m, 1.88f, 8.67f, -0.5f), kCruiser, kCruiserYaw, "judged a car easing off");
  alone(turning(sim, m, 1.88f, 3.0f, -9.5f), kCruiser, kCruiserYaw, "judged a car that stops before the tight turn");
  if (m.straight >= 0) {
    Car ahead = turning(sim, m, 1.88f, 8.67f, -9.5f);
    ahead.nextConn = m.straight;
    alone(ahead, kCruiser, kCruiserYaw, "judged a car going straight on");
  }
  const V2 back = kCruiser - fwd2(kCruiserYaw * radians) * 45.0f;
  alone(measured, back, kCruiserYaw, "judged a car far beyond the sweep");
  const V2 past = kCruiser + fwd2(kCruiserYaw * radians) * 24.0f;
  alone(measured, past, kCruiserYaw, "judged a car behind the Cruiser");
}

// The measured pair through the real 120 Hz driver: no contact, no lock.
void replay(Motion& motion, Sim& sim, const Encounter& m) {
  cruiser(motion, sim, kCruiser, kCruiserYaw, kCruiserSpeed, {turning(sim, m, 1.88f, 8.67f, -9.5f)});
  const CarDims dims[] = {CarDims{4.95f, 1.98f}, carDims(1)};
  float gap = 100, stood = 0, longest = 0, carStood = 0, carLongest = 0;
  bool carOut = false, cruiserOut = false;
  for (int tick = 0; tick < 20 * 120 && !(carOut && cruiserOut); ++tick) {
    const Pose before = motion.player();
    const Pose carBefore = motion.traffic().empty() ? Pose{} : motion.traffic()[0].pose;
    motion.step(1.f / 120, motion.autopilot());
    if (sim.cars.empty() || sim.cars[0].id != 2) { check(false, "lost the turning car"); return; }
    const Pose after = motion.player(), carAfter = motion.traffic()[0].pose;
    gap = std::min({gap, separation(after, dims[0], carAfter, dims[1]),
                    separation(midpoint(before, after), dims[0], midpoint(carBefore, carAfter), dims[1])});
    carOut = carOut || sim.cars[0].path == sim.paths[m.turn].to;
    cruiserOut = cruiserOut || motion.telemetry().odometer > 25.0f;
    stood = std::fabs(after.speed) < 0.3f ? stood + 1.f / 120 : 0;
    longest = std::max(longest, stood);
    carStood = sim.cars[0].speed < 0.05f ? carStood + 1.f / 120 : 0;
    carLongest = std::max(carLongest, carStood);
  }
  std::printf("Cross approach: car out %d, Cruiser out %d, gap %.3f m, longest stand %.1f s (car %.1f s), hits %d\n",
              carOut, cruiserOut, gap, longest, carLongest, motion.telemetry().hits);
  if (!(carOut && cruiserOut)) std::fputs(motion.debugState().c_str(), stdout);
  // The Cruiser stops with its braking reserve. Without the rule it scrapes
  // past the car's swung tail within 0.1 m even in this two-car replay.
  check(!motion.telemetry().hits && gap > 0.5f, "contact or near contact with the turning car");
  check(carOut && cruiserOut, "both drivers must go on");
  check(longest < 4.0f && carLongest < 4.0f, "prolonged wait after the stop");
}
// Counterexample, key 9, density 1, seed 3201, t 36.817 (-O3 endurance
// drive): a free-running car in the next lane, level with the Cruiser, sheds
// speed for a tight turn 21.7 m ahead (13.84 m/s, -4.14 m/s2, not yielding, no
// leader). Its rest pose 23 m on stood across the Cruiser's lane, so the
// Cruiser braked from 57 to 25 km/h for a car that rolls through the bend at
// curve speed. Only a car that is really stopping may be forecast to rest.
const V2 kBendCar{-73.319f, -249.387f}, kBendCruiser{-76.241f, -247.310f};
constexpr float kBendCarYaw = 131.597f, kBendCruiserYaw = 131.283f, kBendCruiserSpeed = 12.273f;

void bend(Motion& motion, Sim& sim) {
  const int lane = laneAt(sim, kBendCar, kBendCarYaw, 0.3f);
  int turn = -1;
  if (lane >= 0)
    for (int n : sim.paths[lane].nexts)
      if (sim.paths[n].tight && (turn < 0 || std::fabs(sim.paths[n].turn) > std::fabs(sim.paths[turn].turn))) turn = n;
  check(lane >= 0 && turn >= 0, "bend fixture: missing lane or tight turn");
  if (lane < 0 || turn < 0) return;
  const float s = sim.onPath(lane, kBendCar).s;
  auto car = [&](float at, float speed, float acc) {
    Car c = turning(sim, Encounter{lane, turn, -1, -1}, at, speed, acc);
    c.style = 5;
    c.hl = carDims(5).length / 2;
    c.hw = carDims(5).width / 2;
    return c;
  };
  auto gapOf = [&](const Car& c) {
    cruiser(motion, sim, kBendCruiser, kBendCruiserYaw, kBendCruiserSpeed, {c});
    return sim.crossApproachGap(sim.cars[0]);
  };
  const float approach = sim.paths[lane].len - sim.paths[turn].inTrim - s;
  const float measured = gapOf(car(s, 13.84f, -4.14f));
  std::printf("Bend approach: %.1f m to the tight turn, rest forecast %.2f m\n", approach, measured);
  check(approach > 18.0f && approach < 25.0f, "bend fixture: not the measured approach");
  check(measured > 1e8f, "a car slowing for its own bend is forecast to stop across the Cruiser");

  // Controls: the same car is still forecast to its rest when it is really
  // stopping, whether yielding, closing on a leader or braking hard.
  Car yielding = car(s, 13.84f, -4.14f);
  yielding.yielding = true;
  const float held = gapOf(yielding);
  std::printf("Bend approach yielding: rest forecast %.2f m\n", held);
  check(held < 30.0f, "a yielding car's rest across the lane is not seen");
  Car following = car(s, 13.84f, -4.14f);
  following.leaderDbg = 7;
  check(gapOf(following) < 30.0f, "a car closing on a leader is not forecast to rest");
  const float hard = gapOf(car(s + approach - 10.0f, 13.84f, -6.5f));
  std::printf("Bend approach braking hard 10 m short: rest forecast %.2f m\n", hard);
  check(hard < 30.0f, "a hard-braking car is not forecast to rest");
  // A car slowing for the bend is still followed into it for one second, so
  // a turn it enters within that second keeps its swung bodies in view.
  const float near = gapOf(car(s + approach - 3.0f, 7.0f, -3.0f));
  std::printf("Bend turn 3 m ahead at 7 m/s: forecast %.2f m\n", near);
  check(near < 30.0f, "a slowing car about to enter the tight turn is not seen");
}
}  // namespace

int main() {
  pearl::Motion motion;
  motion.init(pearl::loadMap("assets/pearl.map"));
  auto& sim = *motion.m;
  Encounter m{laneAt(sim, {1504.11f, 933.77f}, -47.6f, 0.05f), -1, -1, laneAt(sim, kCruiser, kCruiserYaw, 0.6f)};
  if (m.lane >= 0)
    for (int n : sim.paths[m.lane].nexts) {
      if (sim.paths[n].tight && sim.paths[n].turn > 1.5f) m.turn = n;
      else if (std::fabs(sim.paths[n].turn) < 0.3f) m.straight = n;
    }
  check(m.lane >= 0 && m.turn >= 0 && m.approach >= 0, "missing mapped paths");
  if (failures) return 1;
  statics(motion, sim, m);
  replay(motion, sim, m);
  bend(motion, sim);
  std::printf(failures ? "crossapproach FAILED\n" : "crossapproach ok\n");
  return failures ? 1 : 0;
}
