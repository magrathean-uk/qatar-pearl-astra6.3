// Merge pocket (docs/MergePocket.md). Replays the measured Venezia junction
// standstill (V drive, seed 12345, from t1560 at -2355.52,180.34): car 1825
// kept a pass on 1973, which had fallen five metres behind it, and stood
// head-on with 1994, each the other's leader, so no lock rule ran for either.
// Only this probe sees the private state.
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

// Measured at t1605 (debugState): id, path, s, next, idle, trace x, z, yaw.
struct Seen { uint32_t id; int path; float s; int next; float idle; float x, z, yaw; };
constexpr Seen seen[] = {
    {1825, 4915, 6.3f, 13412, 36.8f, -2366.2f, 184.0f, -50},   // passer, pass held on 1973
    {1994, 12139, 1.0f, -1, 33.2f, -2368.3f, 185.9f, 120},     // head-on partner
    {1973, 12141, 1.1f, -1, 32.7f, -2364.5f, 189.8f, -85},     // the passed car, now behind 1825
    {1931, 4916, 24.0f, 12139, 33.9f, -2373.3f, 180.5f, 147},  // queued behind 1994
    {2002, 4924, 20.6f, 12142, 35.9f, -2376.2f, 189.4f, 102},
    {1960, 3290, 4.1f, 12136, 32.2f, -2352.9f, 188.6f, -75},
    {1891, 12134, 0.3f, -1, 26.0f, -2347.2f, 192.3f, -43},
};
constexpr int kCars = int(std::size(seen));
enum { Passer, Partner, Passed, Behind };

int index(uint32_t id) {
  for (int i = 0; i < kCars; ++i) if (seen[i].id == id) return i;
  return -1;
}

// Styles of the passer, its partner and the passed car (not in the trace).
// With the two 5.3 m bodies the stock rules stand still for good, as measured.
uint32_t styles[3] = {2, 2, 0};

std::vector<Car> measured(const Sim& sim) {
  std::vector<Car> cars;
  for (const Seen& m : seen) {
    Car c;
    c.style = &m - seen < 3 ? styles[&m - seen] : 0;
    c.id = m.id;
    c.path = m.path;
    c.s = m.s;
    c.nextConn = m.next;
    c.idle = c.stoppedFor = m.idle;
    c.hl = carDims(c.style).length / 2;
    c.hw = carDims(c.style).width / 2;
    const auto sample = sampleAt(sim.paths[m.path], m.s);
    c.p = sample.p;
    c.h = sample.h;
    c.yaw = yawOf(sample.t);
    // the lane's own entry connector, when the graph has just one
    int in = -1, n = 0;
    if (!sim.paths[m.path].conn)
      for (int i = 0; i < int(sim.paths.size()); ++i)
        if (sim.paths[i].conn && sim.paths[i].to == m.path) { in = i; ++n; }
    if (n == 1) c.prevConn = in;
    cars.push_back(c);
  }
  // the measured wait edges and leaders
  const uint32_t waits[] = {1994, 1825, 1994, 1994, 1973, 1973, 1960};
  for (int i = 0; i < kCars; ++i) cars[i].waitingFor = waits[i];
  cars[Passer].passId = 1973;
  cars[Passer].leaderDbg = Partner;
  cars[Partner].leaderDbg = Passer;
  cars[Passed].leaderDbg = Partner;
  cars[Behind].leaderDbg = Partner;
  cars[index(1960)].leaderDbg = Passed;
  cars[index(1891)].leaderDbg = index(1960);
  return cars;
}

uint32_t afterCheck(Sim& sim, const std::vector<Car>& cars, int leader) {
  sim.cars = cars;
  Sim::DrvOut o;
  o.leader = leader;
  o.gap = 1;
  sim.sideLockCheck(sim.cars[Passer], o);
  return sim.cars[Passer].passId;
}

void statics(Sim& sim) {
  const auto base = measured(sim);
  for (int i = 0; i < kCars; ++i) {
    const float off = len(base[i].p - V2{seen[i].x, seen[i].z});
    if (off > 0.3f) { std::printf("car %u is %.2f m from its measured position\n", seen[i].id, off); check(false, "fixture: measured pose"); }
  }
  sim.cars = base;
  check(dot(base[Passed].p - base[Passer].p, fwd2(base[Passer].yaw)) < -base[Passer].hl, "fixture: passed car not behind");
  check(sim.cycleLength(1825) == 2, "fixture: no two-car stopped cycle");
  // Regression: the pass on the car behind gives way to the lock rules.
  check(afterCheck(sim, base, Partner) != 1973, "kept a pass on a car behind while locked head-on");
  // Controls: each of these keeps the pass exactly as before.
  auto moving = base;
  moving[Partner].speed = 0.3f;
  moving[Partner].idle = 0;
  check(afterCheck(sim, moving, Partner) == 1973, "dropped a pass while the partner is moving");
  auto fresh = base;
  fresh[Passer].idle = 2;
  check(afterCheck(sim, fresh, Partner) == 1973, "dropped a pass before the passer stood 4 s");
  auto oneWay = base;
  oneWay[Partner].leaderDbg = Behind;
  oneWay[Partner].waitingFor = 1931;
  oneWay[Passer].waitingFor = 0;
  check(afterCheck(sim, oneWay, Partner) == 1973, "dropped a pass without a confirmed wait on the passer");
  auto alongside = base;  // the passed car still level with the passer
  alongside[Passed].p = alongside[Passer].p + perp(fwd2(alongside[Passer].yaw)) * 2.6f;
  alongside[Passed].yaw = alongside[Passer].yaw;
  check(afterCheck(sim, alongside, Partner) == 1973, "dropped a pass on a car still alongside");
  check(afterCheck(sim, base, -99) == 1973, "dropped a pass with no leader");
  check(afterCheck(sim, base, Passed) == 1973, "dropped a pass with the passed car as leader");
  // No inappropriate pass: anything granted after the drop clears that car's body.
  const uint32_t now = afterCheck(sim, base, Partner);
  if (now && now != 1973) check(sim.sweepClear(Passer, sim.cars[index(now)]), "granted a pass whose sweep is blocked");
  std::printf("Merge pocket statics: pass after check %u\n", now);
}

// The same seven drivers through the real 120 Hz driver, withdrawal and sweep
// checks, with the Cruiser standing where it queued behind 1973.
bool replay(Motion& motion, Sim& sim, bool quiet = false) {
  sim.ap = {};
  sim.resetPlayer(V2{-2355.52f, 180.34f}, -160.67f * radians);
  sim.spawnT = 1e9f;
  sim.cars = measured(sim);
  sim.publish();
  std::vector<V2> start;
  for (const Car& c : sim.cars) start.push_back(c.p);
  float gap = 100, step = 0, decel = 0, cleared = -1;
  Controls hold;
  hold.brake = 1;
  auto moved = [&](uint32_t id) {
    for (const Car& c : sim.cars) if (c.id == id) return len(c.p - start[index(id)]);
    return 100.f;  // left the simulation, far from the Cruiser
  };
  int tick = 0;
  for (; tick < 90 * 120 && cleared < 0; ++tick) {
    std::vector<Pose> before;
    std::vector<uint32_t> ids = sim.pubIds;
    for (const auto& t : motion.traffic()) before.push_back(t.pose);
    motion.autopilot();
    motion.step(1.f / 120, hold);
    const auto& after = motion.traffic();
    if (after.size() != before.size() || sim.pubIds != ids) {
      bool far = true;
      for (size_t i = 0; i < ids.size(); ++i)
        if (std::find(sim.pubIds.begin(), sim.pubIds.end(), ids[i]) == sim.pubIds.end() &&
            len(V2{before[i].p.x, before[i].p.z} - V2{-2355.52f, 180.34f}) < 40) far = false;
      check(far, "lost a driver near the junction");
      break;
    }
    for (size_t i = 0; i < after.size(); ++i) {
      decel = std::max(decel, 120 * (before[i].speed - after[i].pose.speed));
      step = std::max(step, length(after[i].pose.p - before[i].p));
      for (size_t j = i + 1; j < after.size(); ++j)
        gap = std::min({gap, separation(after[i].pose, carDims(after[i].style), after[j].pose, carDims(after[j].style)),
                        separation(midpoint(before[i], after[i].pose), carDims(after[i].style), midpoint(before[j], after[j].pose),
                                   carDims(after[j].style))});
    }
    // the two cars the stand held: the passer and the car behind its partner
    if (moved(1825) > 4 && moved(1973) > 4) cleared = tick / 120.f;
    if (!quiet && std::getenv("PEARL_MERGEPOCKET_TRACE") && tick % 120 == 0)
      for (const Car& c : sim.cars)
        if (c.id == 1825 || c.id == 1994 || c.id == 1973 || c.id == 1931)
          std::printf("t%.0f %u v=%.2f path %d s=%.2f leader=%d wait=%u pass=%u back=%.2f give=%.1f idle=%.1f\n", tick / 120.f, c.id,
                      c.speed, c.path, c.s, c.leaderDbg < 0 ? c.leaderDbg : int(sim.cars[c.leaderDbg].id), c.waitingFor, c.passId, c.backLeft, c.giveWay, c.idle);
  }
  if (!quiet || cleared < 0 || gap <= 0.05f || decel >= 9.6f || step >= 0.3f || motion.telemetry().hits)
    std::printf("Merge pocket %u,%u,%u: cleared %.1f s (-1 never), moved 1825 %.1f 1994 %.1f 1973 %.1f m, gap %.4f m, peak braking %.3f m/s^2, largest step %.3f m\n",
              styles[0], styles[1], styles[2], cleared, moved(1825), moved(1994), moved(1973), gap, decel, step);
  if (cleared < 0 && !quiet) std::fputs(motion.debugState().c_str(), stdout);
  check(cleared >= 0, "the head-on stand must clear");
  check(gap > 0.05f && decel < 9.6f && step < 0.3f && !motion.telemetry().hits, "unsafe movement");
  return cleared >= 0;
}
}  // namespace

int main() {
  pearl::Motion motion;
  motion.init(pearl::loadMap("assets/pearl.map"));
  auto& sim = *motion.m;
  if (const char* e = std::getenv("PEARL_MERGEPOCKET_STYLES"))
    std::sscanf(e, "%u,%u,%u", &styles[0], &styles[1], &styles[2]);
  statics(sim);
  replay(motion, sim);
  // Every distinct body size for the passer and its partner (the stock rules
  // lock for good in 14 of these 49): each stand clears, safely.
  if (!std::getenv("PEARL_MERGEPOCKET_STYLES")) {
    int cleared = 0, runs = 0;
    for (uint32_t a : {0u, 1u, 2u, 3u, 4u, 5u, 7u})
      for (uint32_t b : {0u, 1u, 2u, 3u, 4u, 5u, 7u}) {
        styles[0] = a; styles[1] = b; styles[2] = 0;
        cleared += replay(motion, sim, true);
        ++runs;
      }
    std::printf("Merge pocket sizes: %d of %d stands cleared\n", cleared, runs);
  }
  std::printf(failures ? "mergepocket FAILED\n" : "mergepocket ok\n");
  return failures ? 1 : 0;
}
