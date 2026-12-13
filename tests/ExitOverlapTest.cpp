// Adjacent exits at one node (docs/ExitOverlap.md), replayed on the shipped
// lane graph from the seed 3201, start 0 Linux drive. Only this probe sees the
// private traffic state. Coordinates locate the junction, never the rule.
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

int connectorAt(const Sim& sim, V2 entry) {
  for (int i = 0; i < int(sim.paths.size()); ++i) {
    const auto& p = sim.paths[i];
    if (p.conn && len(p.pts.front() - entry) < 0.05f) return i;
  }
  return -1;
}

void place(const Sim& sim, Car& c, int path, float s, unsigned style, float yawDeg = 1e9f) {
  c.path = path;
  c.s = s;
  c.style = style;
  c.hl = carDims(style).length / 2;
  c.hw = carDims(style).width / 2;
  const auto sample = sampleAt(sim.paths[path], s);
  c.p = sample.p;
  c.h = sample.h;
  c.yaw = yawDeg < 1e8f ? yawDeg * radians : yawOf(sample.t);
}

struct Exits { int turn, straight; };

// The logged lock: 1467 stopped 2.06 m into the turn with its heading still
// settling, 1253 braked from 45 km/h 0.44 m into the straight connector,
// a queue behind the turn and the stationary Cruiser behind the straight car.
void stage(Motion& motion, const Exits& j) {
  auto& sim = *motion.m;
  Car a, b, f;
  a.id = 1467; b.id = 1253; f.id = 1486;
  place(sim, a, j.turn, 2.0585f, 5, 136.765f);
  place(sim, b, j.straight, 0.4361f, 2, 107.596f);
  place(sim, f, sim.paths[j.turn].from, 94.7f, 0);
  f.nextConn = j.turn;
  for (Car* c : {&a, &b, &f}) { c->idle = 10; c->acc = -9.5f; c->braking = true; }
  a.leaderDbg = 1; a.waitingFor = b.id;
  b.leaderDbg = 0; b.waitingFor = a.id;
  f.leaderDbg = 0; f.waitingFor = a.id;
  sim.cars = {a, b, f};
  sim.spawnT = 1e9f;
  const int lane = sim.paths[j.straight].from;
  const auto at = sampleAt(sim.paths[lane], 94.5f);
  sim.resetPlayer(at.p, 107.84f * radians);
  sim.ap = {};
  sim.ap.path = lane;
  sim.ap.s = 94.5f;
  sim.ap.goal = 107.84f * radians;
  sim.publish();
}

float restGap(const Sim& sim, int self, int k) {
  const Car& c = sim.cars[self];
  const Car& q = sim.cars[k];
  return Sim::exitGap(mkObb(c.p, c.yaw, c.hl, c.hw), mkObb(q.p, q.yaw, q.hl, q.hw));
}

void statics(Motion& motion, const Exits& j) {
  auto& sim = *motion.m;
  stage(motion, j);
  const Car& a = sim.cars[0];
  const Car& b = sim.cars[1];
  const float now = restGap(sim, 0, 1);
  std::printf("rest separation %.3f m; ordinary pass straight %d turn %d; withdrawal turn %.2f m straight %.2f m\n",
              now, sim.sweepClear(1, a), sim.sweepClear(0, b), sim.backRoom(0, 1), sim.backRoom(1, 0));
  // Control: the fixture still shows the logged lock under the old rules.
  check(now > Sim::kExitFloor && now < Sim::kExitCushion, "fixture no longer rests inside the pass cushion");
  check(!sim.sweepClear(1, a) && !sim.sweepClear(0, b), "fixture already has an ordinary pass");
  check(sim.backRoom(0, 1) == 0 && sim.backRoom(1, 0) == 0, "fixture already has a withdrawal");
  check(!sim.reverseClear(0, mkObb(a.p, a.yaw, a.hl + 0.1f, a.hw + 0.1f), a.h), "turning car could take a reverse step");
  // The straight driver goes; the turning driver, across its path, does not.
  check(sim.exitOverlapPass(1, 0), "straight driver refused a pass that never closes the gap");
  check(!sim.exitOverlapPass(0, 1), "turning driver granted a pass across the other car");
  // Unrelated cases keep the old rules.
  check(!sim.exitOverlapPass(1, -1) && !sim.exitOverlapPass(1, 2), "the Cruiser or a follower took the pass");
  sim.cars[0].leaderDbg = -99;
  check(!sim.exitOverlapPass(1, 0), "a one-way wait took the pass");
  sim.cars[0].leaderDbg = 1;
  sim.cars[1].idle = 2;
  check(!sim.exitOverlapPass(1, 0), "an unsettled stop took the pass");
  stage(motion, j);
  sim.cars[0].speed = 0.5f;
  check(!sim.exitOverlapPass(1, 0), "a moving partner took the pass");
  stage(motion, j);
  sim.cars[0].yaw += PI;
  check(!sim.exitOverlapPass(1, 0), "an opposing partner took the pass");
  stage(motion, j);
  place(sim, sim.cars[0], sim.paths[j.turn].from, sim.paths[sim.paths[j.turn].from].len - 1.0f, 5);
  check(!sim.exitOverlapPass(1, 0), "a partner on its approach lane took the pass");
}

// Through the real 120 Hz controllers, with the autopilot driving the Cruiser.
void replay(Motion& motion, const Exits& j) {
  auto& sim = *motion.m;
  stage(motion, j);
  const int turnTo = sim.paths[j.turn].to, straightTo = sim.paths[j.straight].to;
  bool done[2]{};
  float gap = 100, cruiser = 100, decel = 0, step = 0, firstBack = -1;
  for (int tick = 0; tick < 40 * 120 && !(done[0] && done[1]); ++tick) {
    const auto& before = motion.traffic();
    if (before.size() != 3) { check(false, "lost a driver"); return; }
    const Pose prior[] = {before[0].pose, before[1].pose, before[2].pose};
    const uint32_t ids[] = {before[0].id, before[1].id, before[2].id};
    const unsigned styles[] = {sim.cars[0].style, sim.cars[1].style, sim.cars[2].style};
    const Pose pilotBefore = motion.player();
    auto control = motion.autopilot();
    motion.step(1.f / 120, control);
    const auto& after = motion.traffic();
    if (after.size() != 3) { check(false, "lost a driver"); return; }
    for (int i = 0; i < 3; ++i) {
      if (after[i].id != ids[i]) { check(false, "drivers reordered"); return; }
      decel = std::max(decel, 120 * (prior[i].speed - after[i].pose.speed));
      step = std::max(step, length(after[i].pose.p - prior[i].p));
      cruiser = std::min({cruiser, separation(motion.player(), {4.95f, 1.98f}, after[i].pose, carDims(styles[i])),
                          separation(midpoint(pilotBefore, motion.player()), {4.95f, 1.98f},
                                     midpoint(prior[i], after[i].pose), carDims(styles[i]))});
      for (int k = i + 1; k < 3; ++k)
        gap = std::min({gap, separation(after[i].pose, carDims(styles[i]), after[k].pose, carDims(styles[k])),
                        separation(midpoint(prior[i], after[i].pose), carDims(styles[i]),
                                   midpoint(prior[k], after[k].pose), carDims(styles[k]))});
    }
    if (firstBack < 0 && sim.cars[1].passId == sim.cars[0].id) firstBack = tick / 120.f;
    done[0] |= sim.cars[0].path == turnTo;
    done[1] |= sim.cars[1].path == straightTo;
  }
  std::printf("replay: pass from %.2f s, exits %d/%d, traffic gap %.4f m, Cruiser gap %.4f m, "
              "peak braking %.3f m/s2, largest step %.3f m, hits %d\n",
              firstBack, done[0], done[1], gap, cruiser, decel, step, motion.telemetry().hits);
  check(firstBack >= 0, "the straight driver never took the pass");
  check(done[0] && done[1], "both drivers must reach their own exits");
  check(gap > 0.05f && cruiser > 0.05f && decel < 9.6f && step < 0.3f && !motion.telemetry().hits, "unsafe movement");
}

// The approach case (seed 3201, start 0, 1384.9 s, with the LaneSupply
// integration option): 1664 at the end of the straight connector off 5049,
// 1608 braked to a stop on the neighbouring approach lane 5048 with its turn
// chosen, its nose corner 0.047 m from 1664's flank, the Cruiser held behind
// 1664. Full-precision poses. No pass (docs/ExitOverlap.md): 1664's way on
// swings its rear to 0.013 m at the 9.4 degree kink onto 300. 1664 withdraws.
struct Approach { int straight, turn; };

void stageApproach(Motion& motion, const Approach& j) {
  auto& sim = *motion.m;
  Car a, b;
  a.id = 1664; b.id = 1608;
  place(sim, a, j.straight, 2.289767f, 2);
  place(sim, b, sim.paths[j.turn].from, 27.390953f, 6);
  a.yaw = -1.5165093f;
  b.yaw = -1.3885715f;
  b.nextConn = j.turn;
  for (Car* c : {&a, &b}) { c->idle = 12; c->braking = true; }
  b.acc = -9.5f;
  a.leaderDbg = 1; a.waitingFor = b.id;
  b.leaderDbg = 0; b.waitingFor = a.id;
  sim.cars = {a, b};
  sim.spawnT = 1e9f;
  const int lane = sim.paths[j.straight].from;
  const auto at = sampleAt(sim.paths[lane], 23.1f);
  sim.resetPlayer(at.p, yawOf(at.t));
  sim.ap = {};
  sim.ap.path = lane;
  sim.ap.s = 23.1f;
  sim.ap.goal = yawOf(at.t);
  sim.publish();
}

// Control: the rule stays out of the approach case, in both directions.
void approachStatics(Motion& motion, const Approach& j) {
  auto& sim = *motion.m;
  stageApproach(motion, j);
  const Car& a = sim.cars[0];
  const Car& b = sim.cars[1];
  const V2 la{-1690.360474f, -251.130768f}, lb{-1685.478516f, -248.516418f};
  const float now = restGap(sim, 0, 1);
  std::printf("approach: pose error %.4f/%.4f m, rest separation %.4f m, ordinary pass %d/%d, exit pass %d/%d\n",
              len(a.p - la), len(b.p - lb), now, sim.sweepClear(0, b), sim.sweepClear(1, a), sim.exitOverlapPass(0, 1),
              sim.exitOverlapPass(1, 0));
  check(len(a.p - la) < 0.01f && len(b.p - lb) < 0.01f, "approach fixture off the logged poses");
  check(now > 0 && now < Sim::kExitFloor, "approach fixture no longer rests under the floor");
  check(!sim.sweepClear(0, b) && !sim.sweepClear(1, a), "approach fixture already has an ordinary pass");
  check(!sim.exitOverlapPass(0, 1) && !sim.exitOverlapPass(1, 0), "a pass under the floor beside an approach car");
  // The planned withdrawal clears the approach car's turn, but its first
  // reverse step's 0.1 m box meets that car. Only that step is let through.
  const auto [next, yaw, h] = sim.backPose(a, 1.f / 120);
  std::printf("approach withdrawal: planned %.2f m, step box clear %d, step allowed %d/%d\n", sim.backRoom(0, 1),
              sim.reverseClear(0, mkObb(next, yaw, a.hl + 0.1f, a.hw + 0.1f), h), sim.exitBackStep(0, next, yaw, h),
              sim.exitBackStep(1, b.p - fwd2(b.yaw) * (1.f / 120), b.yaw, b.h));
  check(sim.backRoom(0, 1) > 0 && !sim.reverseClear(0, mkObb(next, yaw, a.hl + 0.1f, a.hw + 0.1f), h),
        "approach fixture no longer blocks the first reverse step");
  check(sim.exitBackStep(0, next, yaw, h), "connector driver refused a reverse step that keeps its distance");
  check(!sim.exitBackStep(1, b.p - fwd2(b.yaw) * (1.f / 120), b.yaw, b.h), "approach car exempted from its reverse box");
  // Unsafe controls: a step towards the partner, onto it, a moving or one-way
  // partner, a partner on its connector, and a third body inside the box.
  const V2 toward = norm(b.p - a.p) * 0.02f;
  check(!sim.exitBackStep(0, next + toward, yaw, h), "a step towards the partner was let through");
  check(!sim.exitBackStep(0, next + norm(b.p - a.p) * 0.06f, yaw, h), "a step onto the partner was let through");
  sim.cars[1].speed = 0.5f;
  check(!sim.exitBackStep(0, next, yaw, h), "a step beside a moving partner was let through");
  stageApproach(motion, j);
  sim.cars[1].leaderDbg = -99;
  check(!sim.exitBackStep(0, next, yaw, h), "a one-way wait took the reverse step");
  stageApproach(motion, j);
  place(sim, sim.cars[1], j.turn, 0.5f, 6);
  check(!sim.exitBackStep(0, next, yaw, h), "a partner on its connector took the reverse step");
  stageApproach(motion, j);
  Car third = sim.cars[1];
  third.id = 1700;
  third.p = sim.cars[0].p - fwd2(sim.cars[0].yaw) * (sim.cars[0].hl + third.hl + 0.05f);
  third.yaw = sim.cars[0].yaw;
  sim.cars.push_back(third);
  check(!sim.exitBackStep(0, next, yaw, h), "a step with another body in the box was let through");
}

// Through the real 120 Hz controllers with the reverse-step hook in Motion.cpp.
void approachReplay(Motion& motion, const Approach& j) {
  auto& sim = *motion.m;
  stageApproach(motion, j);
  const float rest = restGap(sim, 0, 1);
  const int straightTo = sim.paths[j.straight].to, turnTo = sim.paths[j.turn].to;
  bool done[2]{};
  float gap = 100, cruiser = 100, decel = 0, step = 0, firstBack = -1;
  for (int tick = 0; tick < 40 * 120 && !(done[0] && done[1]); ++tick) {
    const auto& before = motion.traffic();
    if (before.size() != 2) { check(false, "lost a driver"); return; }
    const Pose prior[] = {before[0].pose, before[1].pose};
    const uint32_t ids[] = {before[0].id, before[1].id};
    const unsigned styles[] = {sim.cars[0].style, sim.cars[1].style};
    const Pose pilotBefore = motion.player();
    auto control = motion.autopilot();
    motion.step(1.f / 120, control);
    const auto& after = motion.traffic();
    if (after.size() != 2) { check(false, "lost a driver"); return; }
    for (int i = 0; i < 2; ++i) {
      if (after[i].id != ids[i]) { check(false, "drivers reordered"); return; }
      decel = std::max(decel, 120 * (prior[i].speed - after[i].pose.speed));
      step = std::max(step, length(after[i].pose.p - prior[i].p));
      cruiser = std::min({cruiser, separation(motion.player(), {4.95f, 1.98f}, after[i].pose, carDims(styles[i])),
                          separation(midpoint(pilotBefore, motion.player()), {4.95f, 1.98f},
                                     midpoint(prior[i], after[i].pose), carDims(styles[i]))});
    }
    gap = std::min({gap, separation(after[0].pose, carDims(styles[0]), after[1].pose, carDims(styles[1])),
                    separation(midpoint(prior[0], after[0].pose), carDims(styles[0]),
                               midpoint(prior[1], after[1].pose), carDims(styles[1]))});
    if (firstBack < 0 && sim.cars[0].backLeft > 0) firstBack = tick / 120.f;
    done[0] |= sim.cars[0].path == straightTo;
    done[1] |= sim.cars[1].path == turnTo;
  }
  std::printf("approach replay: withdrawal from %.2f s, exits %d/%d, traffic gap %.4f m (rest %.4f), Cruiser gap "
              "%.4f m, peak braking %.3f m/s2, largest step %.3f m, hits %d\n",
              firstBack, done[0], done[1], gap, rest, cruiser, decel, step, motion.telemetry().hits);
  check(firstBack >= 0, "the connector driver never withdrew");
  check(done[0] && done[1], "both approach drivers must reach their own exits");
  // Never closer than the pair already stood; the other margins as above.
  check(gap >= rest - 0.002f && cruiser > 0.05f && decel < 9.6f && step < 0.3f && !motion.telemetry().hits,
        "unsafe approach movement");
}
}  // namespace

int main() {
  pearl::Motion motion;
  motion.init(pearl::loadMap("assets/pearl.map"));
  auto& sim = *motion.m;
  Exits j{};
  j.turn = connectorAt(sim, V2{-2040.94f, -290.15f});      // left lane, angled exit across the neighbour
  j.straight = connectorAt(sim, V2{-2040.18f, -286.44f});  // right lane, straight on
  check(j.turn >= 0 && j.straight >= 0, "missing mapped connectors");
  if (failures) return 1;
  const auto& t = sim.paths[j.turn];
  const auto& s = sim.paths[j.straight];
  check(t.node == s.node && t.from != s.from && t.to != s.to && !t.ring && !s.ring, "connectors no longer adjacent exits");
  if (failures) return 1;
  // How many connector pairs the scope can cover on the shipped graph.
  int pairs = 0;
  for (int i = 0; i < int(sim.paths.size()); ++i)
    for (int k = i + 1; k < int(sim.paths.size()); ++k) {
      const auto& p = sim.paths[i];
      const auto& q = sim.paths[k];
      pairs += p.conn && q.conn && !p.ring && !q.ring && p.node == q.node && p.from != q.from;
    }
  std::printf("connector pairs at one node from different lanes: %d\n", pairs);
  statics(motion, j);
  replay(motion, j);
  Approach k{};
  k.straight = connectorAt(sim, V2{-1688.69f, -252.46f});  // off 5049, straight on to 300
  k.turn = connectorAt(sim, V2{-1686.21f, -248.65f});      // off the neighbouring 5048, turning across
  check(k.straight >= 0 && k.turn >= 0, "missing approach connectors");
  if (failures) return 1;
  check(sim.paths[k.straight].node == sim.paths[k.turn].node && sim.paths[k.straight].from != sim.paths[k.turn].from,
        "approach connectors no longer at one node from different lanes");
  if (failures) return 1;
  approachStatics(motion, k);
  approachReplay(motion, k);
  return failures ? 1 : 0;
}
