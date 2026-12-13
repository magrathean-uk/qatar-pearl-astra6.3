// Facing pass void (docs/FacingArcs.md). Replays the measured nose-to-nose
// lock on the shipped lane graph: a driver passed a stationary oncoming car
// on one turn, kept that pass over a three-metre link and swept straight
// into the same car on its next turn. Only this probe sees the private state.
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

// The path through a measured pose: on the centreline, along the heading.
int pathAt(const Sim& sim, V2 p, float yawDeg, bool conn) {
  for (int i = 0; i < int(sim.paths.size()); ++i) {
    if (sim.paths[i].conn != conn) continue;
    const auto l = sim.onPath(i, p);
    if (l.path < 0 || l.dist > 0.05f) continue;
    if (std::fabs(wrap(yawOf(sampleAt(sim.paths[i], l.s).t) - yawDeg * radians)) < 2 * radians) return i;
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

struct Lock { int first, link, next, facing; };

// The passer (id 1) and the stationary oncoming car (id 2) that waits on it.
std::vector<Car> pair(const Sim& sim, const Lock& m, bool onLink) {
  Car c, q;
  c.id = 1;
  q.id = 2;
  place(sim, c, onLink ? m.link : m.first, onLink ? 1.376f : 5.437f, 0);
  c.nextConn = onLink ? m.next : -1;
  c.prevConn = onLink ? m.first : -1;
  c.speed = onLink ? 1.912f : 0;
  c.idle = onLink ? 0 : 4.9f;
  c.passId = q.id;
  c.waitingFor = q.id;
  place(sim, q, m.facing, onLink ? 2.793f : 2.672f, 1);
  q.idle = 30;
  q.waitingFor = c.id;
  q.leaderDbg = 0;
  return {c, q};
}

bool keepsPass(Sim& sim, const std::vector<Car>& cars) {
  sim.cars = cars;
  Sim::DrvOut o;
  o.leader = 1;
  o.gap = 1;
  sim.sideLockCheck(sim.cars[0], o);
  return sim.cars[0].passId == cars[1].id;
}

void statics(Sim& sim, const Lock& m) {
  // Control: on the turn it was granted for the passer still clears the
  // withdrawn car, so the pass stays.
  auto granted = pair(sim, m, false);
  sim.cars = granted;
  check(sim.sweepClear(0, sim.cars[1], 0.0f), "fixture: granted pass no longer clears");
  check(keepsPass(sim, granted), "dropped a facing pass whose sweep still clears");
  // Control: a same-direction pass is not this rule's business.
  auto aligned = granted;
  aligned[1].yaw = aligned[0].yaw;
  sim.cars = aligned;
  check(keepsPass(sim, aligned) || !sim.sideBy(aligned[0].p, aligned[0].yaw, aligned[0].hl, aligned[1].p, true),
        "dropped a same-direction pass");
  // Control: an oncoming car that is moving is not a stationary lock.
  auto moving = pair(sim, m, true);
  moving[1].speed = 0.3f;
  check(keepsPass(sim, moving), "dropped a pass on a moving oncoming car");
  // Regression: over the short link the next turn sweeps into the same car.
  auto carried = pair(sim, m, true);
  sim.cars = carried;
  check(!sim.sweepClear(0, sim.cars[1], 0.0f), "fixture: next turn no longer meets the oncoming car");
  check(!keepsPass(sim, carried), "kept a facing pass into the oncoming car");
}

// The same two drivers through the real 120 Hz driver, withdrawal and sweep
// checks, with a queued follower behind the oncoming car.
void replay(Motion& motion, Sim& sim, const Lock& m) {
  sim.ap = {};
  // The Cruiser stands where it queued in the measured drive, behind the
  // passer's first turn. Traffic far from a stationary Cruiser is removed.
  sim.resetPlayer(V2{-2355.52f, 180.34f}, -160.03f * radians);
  sim.spawnT = 1e9f;
  auto cars = pair(sim, m, true);
  Car f;
  f.id = 3;
  const auto& turn = sim.paths[m.facing];
  place(sim, f, turn.from, sim.paths[turn.from].len - turn.inTrim - 6.6f, 2);
  f.nextConn = m.facing;
  f.idle = 30;
  f.waitingFor = cars[1].id;
  cars.push_back(f);
  sim.cars = cars;
  sim.publish();
  const CarDims dims[] = {carDims(0), carDims(1), carDims(2)};
  bool exited = false;
  float gap = 100, step = 0, decel = 0, stood = 0, longest = 0;
  Controls hold;
  hold.brake = 1;
  for (int tick = 0; tick < 60 * 120 && !exited; ++tick) {
    std::vector<Pose> before;
    for (const auto& t : motion.traffic()) before.push_back(t.pose);
    motion.autopilot();  // plans and sweeps as usual; the Cruiser keeps standing
    motion.step(1.f / 120, hold);
    const auto& after = motion.traffic();
    if (after.size() != 3) { check(false, "lost a driver"); return; }
    exited = sim.cars[0].path == sim.paths[m.next].to;
    stood = sim.cars[0].speed < 0.05f ? stood + 1.f / 120 : 0;
    longest = std::max(longest, stood);
    for (int i = 0; i < 3; ++i) {
      decel = std::max(decel, 120 * (before[i].speed - after[i].pose.speed));
      step = std::max(step, length(after[i].pose.p - before[i].p));
      for (int j = i + 1; j < 3; ++j)
        gap = std::min({gap, separation(after[i].pose, dims[i], after[j].pose, dims[j]),
                        separation(midpoint(before[i], after[i].pose), dims[i], midpoint(before[j], after[j].pose), dims[j])});
    }
  }
  std::printf("Facing pass: exited %d, longest stand %.1f s, gap %.4f m, peak braking %.3f m/s^2, largest step %.3f m\n",
              exited, longest, gap, decel, step);
  if (!exited) std::fputs(motion.debugState().c_str(), stdout);
  check(exited, "the passer must finish its next turn");
  check(gap > 0.05f && decel < 9.6f && step < 0.3f && !motion.telemetry().hits, "unsafe movement");
}
}  // namespace

int main() {
  pearl::Motion motion;
  motion.init(pearl::loadMap("assets/pearl.map"));
  auto& sim = *motion.m;
  Lock m{pathAt(sim, {-2359.318f, 188.023f}, -118.20f, true), pathAt(sim, {-2360.206f, 188.380f}, -103.90f, false), -1,
          pathAt(sim, {-2366.729f, 186.707f}, 112.14f, true)};
  if (m.link >= 0)
    for (int n : sim.paths[m.link].nexts)
      if (sim.onPath(n, {-2362.051f, 188.202f}).dist < 0.05f) m.next = n;
  check(m.first >= 0 && m.link >= 0 && m.next >= 0 && m.facing >= 0, "missing mapped paths");
  if (failures) return 1;
  check(sim.paths[m.first].to == m.link && sim.paths[m.next].from == m.link, "link does not join the two turns");
  statics(sim, m);
  replay(motion, sim, m);
  std::printf(failures ? "facingarcs FAILED\n" : "facingarcs ok\n");
  return failures ? 1 : 0;
}
