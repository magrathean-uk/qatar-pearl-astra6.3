// Real junction, measured positions. See docs/TripleYield.md.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#define main queueRecoveryMain
#include "QueueRecoveryTest.cpp"  // independent oriented rectangles and midpoints
#undef main

namespace {
using Sim = Motion::Impl;
using Car = Sim::Car;
int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) { std::printf("FAIL %s\n", what); ++failures; }
}

// The three stopped turns and their two queued approaches. Locate the
// turns by measured centreline sample so graph numbering can change.
int turnAt(const Sim& sim, float s, V2 p) {
  for (int i = 0; i < int(sim.paths.size()); ++i) {
    const auto& t = sim.paths[i];
    if (t.conn && t.len > s && len(sampleAt(t, s).p - p) < .002f) return i;
  }
  std::fprintf(stderr, "Missing measured turn at %.3f,%.3f\n", p.x, p.z);
  std::exit(2);
}

std::vector<Car> stand(const Sim& sim) {
  std::vector<Car> cars;
  auto add = [&](uint32_t id, int path, float s, unsigned style, int next = -1) {
    Car c;
    c.id = id; c.path = path; c.s = s; c.style = style; c.nextConn = next;
    c.hl = carDims(style).length / 2; c.hw = carDims(style).width / 2;
    const auto sm = sampleAt(sim.paths[path], s);
    c.p = sm.p; c.h = sm.h; c.yaw = yawOf(sm.t);
    c.idle = c.stoppedFor = 5;
    cars.push_back(c);
  };
  const int first = turnAt(sim, 2.028159f, {1312.00244f, 230.02400f});
  const int middle = turnAt(sim, 5.525114f, {1313.09473f, 233.68932f});
  const int last = turnAt(sim, .778959f, {1305.87549f, 232.20337f});
  add(91, first, 2.028159f, 2);
  add(17, middle, 5.525114f, 7);
  add(42, last, .778959f, 4);
  for (int i = 0; i < int(sim.paths.size()); ++i) {
    const auto& t = sim.paths[i];
    if (t.conn && t.to == sim.paths[last].from && t.turn > 0)
      add(33, t.from, 100.9f, 1, i);
  }
  for (int i : sim.paths[sim.paths[first].from].nexts)
    if (sim.paths[i].turn < 0) add(62, sim.paths[first].from, 137.7f, 1, i);
  if (cars.size() != 5) { std::fputs("Missing measured approaches\n", stderr); std::exit(2); }
  const int leaders[] = {2, 0, 1, 2, 0};
  for (int i = 0; i < 5; ++i) {
    cars[i].leaderDbg = leaders[i];
    cars[i].waitingFor = cars[leaders[i]].id;
  }
  cars[0].passId = cars[1].id;
  cars[1].passId = cars[2].id;
  cars[2].giveWay = .4f;
  return cars;
}

void decisions(Sim& sim, const std::vector<Car>& base) {
  auto decide = [&](std::vector<Car> cars, bool transfer, const char* what) {
    sim.cars = cars;
    Sim::DrvOut o;
    o.leader = 0; o.gap = 0;
    sim.sideLockCheck(sim.cars[1], o);
    const auto& a = sim.cars[0];
    const auto& b = sim.cars[1];
    check(transfer ? (!a.passId && a.giveWay > 0 && b.passId == a.id) :
                     (a.passId == cars[0].passId && a.giveWay == 0 && b.passId == cars[1].passId), what);
  };
  sim.cars = base;
  check(sim.cycleLength(base[1].id) == 3 && !sim.cycleLength(base[3].id), "closed wait and queued outsider");
  check(!sim.sweepClear(0, base[2], 0) && !sim.sweepClear(2, base[1], 0), "the other two turns are blocked");
  check(sim.sweepClear(1, base[0], .25f) && sim.clearPass(1, base[2]), "middle driver has room");
  decide(base, true, "hand over the blocked pass");
  auto cars = base;
  cars[2].waitingFor = 0;
  decide(cars, false, "ordinary queue keeps its passes");
  cars = base;
  cars[2].waitingFor = Sim::kPlayerPass;
  decide(cars, false, "no player handover");
  cars = base;
  cars[0].speed = .4f;
  decide(cars, false, "moving leader");
  cars = base;
  cars[2].backLeft = .5f;
  decide(cars, false, "withdrawal still in progress");
  cars = base;
  cars[2].p = cars[1].p - fwd2(cars[1].yaw) * 5.5f;
  check(sim.sweepClear(0, cars[2], 0), "unobstructed leader fixture");
  decide(cars, false, "existing passer can finish");
  cars = base;
  cars[0].idle = .5f;
  decide(cars, false, "unsettled wait");
  cars = base;
  cars[0].p.z += .5f;
  check(!sim.sweepClear(1, cars[0], .25f), "blocked sweep fixture");
  decide(cars, false, "cannot pass through a corner");

  // Reorder the fleet, change the relative ID order and leave the
  // cached leader indices stale. Only the current decision is fresh.
  sim.cars = base;
  std::swap(sim.cars[0], sim.cars[2]);
  sim.cars[1].id = 100;
  sim.cars[0].waitingFor = sim.cars[2].passId = sim.cars[1].id;
  Sim::DrvOut fresh;
  fresh.leader = 2; fresh.gap = 0;
  sim.sideLockCheck(sim.cars[1], fresh);
  check(sim.cars[1].passId == sim.cars[2].id && !sim.cars[2].passId, "same handover after fleet reorder");
}

void replay(Motion& m, const std::vector<Car>& base) {
  auto& sim = *m.m;
  sim.ap = {};
  sim.ap.held = 15;
  sim.resetPlayer({1314.91f, 241.79f}, -30.19f * PI / 180);
  sim.spawnT = 1e9f;
  sim.cars = base;
  sim.publish();
  float gap = 100, braking = 0, step = 0;
  int tick = 0;
  for (; tick < 30 * 120; ++tick) {
    const auto before = m.traffic();
    const auto player = m.player();
    m.step(1.f / 120, m.autopilot());
    const auto& after = m.traffic();
    if (after.size() != base.size()) { check(false, "lost a driver"); return; }
    bool cleared = true;
    for (size_t i = 0; i < after.size(); ++i) {
      const auto& a = after[i];
      if (a.id != base[i].id) { check(false, "replaced a driver"); return; }
      if (i < 3 && (sim.cars[i].path == base[i].path || len(sim.cars[i].p - base[i].p) < 6)) cleared = false;
      step = std::max(step, length(a.pose.p - before[i].pose.p));
      braking = std::max(braking, 120 * (before[i].pose.speed - a.pose.speed));
      const auto mid = midpoint(before[i].pose, a.pose);
      auto measure = [&](const Pose& old, const Pose& now, CarDims dims) {
        gap = std::min({gap, separation(a.pose, carDims(a.style), now, dims),
                        separation(mid, carDims(a.style), midpoint(old, now), dims)});
      };
      measure(player, m.player(), {4.95f, 1.98f});
      for (size_t j = i + 1; j < after.size(); ++j)
        measure(before[j].pose, after[j].pose, carDims(after[j].style));
    }
    if (cleared) break;
  }
  std::printf("Triple yield: cleared=%s %.3f s, gap %.4f m, step %.4f m, braking %.3f m/s^2, hits %d\n",
              tick < 30 * 120 ? "yes" : "no", std::min(tick + 1, 30 * 120) / 120.f, gap, step, braking, m.telemetry().hits);
  check(tick < 30 * 120, "all three drivers must exit under their own power");
  check(gap > .05f && step < .3f && braking < 9.6f && !m.telemetry().hits, "safe continuous movement");
}
}  // namespace

int main() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  const auto cars = stand(*m.m);
  decisions(*m.m, cars);
  replay(m, cars);
  return failures ? 1 : 0;
}
