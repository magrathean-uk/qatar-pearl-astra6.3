// Start from the two measured decisions. The platform-specific arrival
// order no longer matters. Only this probe sees the private traffic state.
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

int turnAt(const Sim& sim, V2 entry) {
  for (int i = 0; i < int(sim.paths.size()); ++i) {
    const auto& p = sim.paths[i];
    if (p.conn && len(p.pts.front() - entry) < 0.02f && p.turn > 0) return i;
  }
  return -1;
}

void place(const Sim& sim, Car& c, int path, float s, unsigned style) {
  c.path = path;
  c.s = s;
  c.style = style;
  c.hl = carDims(style).length / 2;
  c.hw = carDims(style).width / 2;
  const auto sample = sampleAt(sim.paths[path], s);
  c.p = sample.p;
  c.h = sample.h;
  c.yaw = yawOf(sample.t);
}

void encounter(Motion& motion, bool approach) {
  auto& sim = *motion.m;
  const int turn = turnAt(sim, approach ? V2{-2404.845f,46.589f} : V2{753.010f,-703.744f});
  const int other = turnAt(sim, approach ? V2{-2410.783f,47.893f} : V2{748.979f,-710.886f});
  check(turn >= 0 && other >= 0, "missing mapped turn");
  if (turn < 0 || other < 0) return;
  const auto& conflicts = sim.paths[turn].conflicts;
  check(std::find(conflicts.begin(), conflicts.end(), other) == conflicts.end(), "centrelines already conflict");

  Car c, q;
  c.id = 2;
  q.id = 1;
  place(sim, c, turn, approach ? 4.655f : 2.116f, approach ? 0 : 4);
  place(sim, q, approach ? sim.paths[other].from : other, approach ? 60.5234f : 0.4702f, approach ? 1 : 0);
  c.yaw = (approach ? -85.7f : -21.8f) * radians;  // body lags the sampled tangent
  c.speed = approach ? 2.875f : 2.336f;
  c.decT = approach ? 0.05f : 0.06f;
  c.T = approach ? 1.48f : 1.78f;
  c.vScale = approach ? 0.882f : 0.905f;
  q.nextConn = approach ? other : -1;
  q.idle = approach ? 1.7f : 0.7f;
  q.why = approach ? 5 : 0;
  q.acc = -9.5f;
  q.waitingFor = c.id;
  sim.cars = {c, q};

  auto decision = [&] {
    Sim::DrvOut out;
    out.acc = approach ? 0.95f : -0.341f;
    sim.brakeForPair(0, out);
    return out;
  };
  const auto stop = decision();
  check(stop.acc == -Sim::kPairBrake && stop.leader == 1, "lost the stopped opponent before braking");
  sim.cars[1].waitingFor = 0;
  check(decision().leader == -99, "unrelated wait acquired a turn hold");
  sim.cars[1] = q;
  sim.cars[1].speed = 0.1f;
  check(decision().leader == -99, "moving traffic acquired a turn hold");
  sim.cars[1] = q;
  place(sim, sim.cars[0], turn, c.s - 1, c.style);
  check(decision().leader == -99, "braked with a clear stopping envelope");

  if (approach) {
    sim.cars[0] = c;
    sim.cars[1].nextConn = -1;
    check(decision().leader == -99, "claimed a conflict without a chosen turn");
    sim.cars[1] = q;
    // At the start of the withdrawal a half-metre sweep misses the
    // corner of the car still on its lane. It cannot offer a pass yet.
    place(sim, sim.cars[0], turn, 5.0896f, c.style);
    place(sim, sim.cars[1], q.path, 60.45f, q.style);
    const auto& waiting = sim.cars[1];
    check(sim.sweepClear(0, waiting.p, waiting.yaw, waiting.hl, waiting.hw, 0.15f, 0.5f),
          "fixture no longer exercises a missed corner");
    check(!sim.sweepClear(0, waiting), "prospective turn passed an occupied corner");
    place(sim, sim.cars[1], q.path, q.s - 0.25f, q.style);
    check(!sim.sweepClear(0, waiting, 0.3f), "withdrawal ended inside the turn margin");
    place(sim, sim.cars[1], q.path, q.s - 0.5f, q.style);
    check(sim.sweepClear(0, waiting, 0.3f), "failed to recognise a safe withdrawal");
  }

  // Continue both cars through the real 120 Hz driver and sweep checks.
  // Start with just the pair and the queued Cruiser in this unit fixture.
  sim.ap = {};
  sim.ap.goal = (approach ? 94.21f : -41.67f) * radians;
  sim.resetPlayer(approach ? V2{-2422.06f,47.99f} : V2{757.15f,-701.69f}, sim.ap.goal);
  sim.spawnT = 20;
  c.decT = 0;
  sim.cars = {c, q};
  sim.publish();
  bool exited[2]{};
  float gap = 100, decel = 0, step = 0;
  const auto ad = carDims(c.style), bd = carDims(q.style);
  for (int tick = 0; tick < 15 * 120 && !(exited[0] && exited[1]); ++tick) {
    const Pose before[] = {motion.traffic()[0].pose, motion.traffic()[1].pose};
    motion.step(1.f/120, motion.autopilot());
    const auto& after = motion.traffic();
    if (after.size() != 2) { check(false, "lost a driver"); return; }
    for (int i : {0, 1}) {
      exited[i] |= sim.cars[i].path == sim.paths[i ? other : turn].to;
      decel = std::max(decel, 120 * (before[i].speed - after[i].pose.speed));
      step = std::max(step, length(after[i].pose.p - before[i].p));
    }
    gap = std::min({gap, separation(after[0].pose, ad, after[1].pose, bd),
                    separation(midpoint(before[0], after[0].pose), ad,
                               midpoint(before[1], after[1].pose), bd)});
  }
  std::printf("%s exits %d/%d, gap %.4f m, peak braking %.3f m/s², largest step %.3f m\n",
              approach ? "Approach" : "Street 178", exited[0], exited[1], gap, decel, step);
  check(exited[0] && exited[1], "both drivers must finish their turns");
  check(gap > 0.1f && decel < 9.6f && step < 0.3f && !motion.telemetry().hits, "unsafe movement");
}
}  // namespace

int main() {
  pearl::Motion motion;
  motion.init(pearl::loadMap("assets/pearl.map"));
  encounter(motion, true);
  encounter(motion, false);
  return failures ? 1 : 0;
}
