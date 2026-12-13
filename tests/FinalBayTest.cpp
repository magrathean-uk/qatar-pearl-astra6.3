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

Car car(const Sim& s, unsigned id, int path, float at, int turn = -1, unsigned style = 0) {
  Car c;
  c.id = id; c.path = path; c.nextConn = turn; c.s = at; c.style = style;
  c.hl = carDims(c.style).length / 2; c.hw = carDims(c.style).width / 2;
  const auto p = sampleAt(s.paths[path], at);
  c.p = p.p; c.yaw = yawOf(p.t); c.h = p.h;
  return c;
}

struct Fork { int player, approach, through, feeder, end, direct, entry, straight, finalTurn, side; };

// Two Qanat feeders have several upstream turns, but only one entrance
// to the terminal. Even with a full terminal, leave their draws alone.
void ordinary(Sim& s, V2 start) {
  int feeder = laneAt(s, start);
  if (feeder < 0 || s.paths[feeder].nexts.size() != 1) { check(false, "ordinary feeder missing"); return; }
  int turn = s.paths[feeder].nexts.front(), end = s.paths[turn].to;
  int tested = 0;
  for (int l : s.lanePaths) {
    int entry = to(s, l, feeder);
    if (entry < 0 || !s.mainNet[l]) continue;
    const Path& lane = s.paths[l];
    float at = lane.len - lane.stopTrim - 2;
    bool alternative = false;
    for (int n : lane.nexts) {
      const Path& p = s.paths[n];
      alternative |= s.mainNet[p.to] && !p.tight && p.to != l && lane.len - p.inTrim - at >= 0.25f;
    }
    if (!alternative || at < 0) continue;
    s.cars = {car(s, 1, l, at, entry), car(s, 2, end, 15), car(s, 3, end, 8)};
    check(s.deadEndFull(0, turn), "ordinary control has spare room");
    s.avoidFullSpur(s.cars[0]);
    check(s.cars[0].nextConn == entry, "single entrance diverted ordinary traffic");
    ++tested;
  }
  check(tested > 0, "ordinary control never exercised a fork");
}

void commitments(Sim& s, const Fork& j, int east) {
  int entry = to(s, east, j.feeder), through = to(s, east, j.through);
  if (entry < 0 || through < 0) { check(false, "staggered approach missing"); return; }
  // Straight ahead is still six metres away when the last through
  // alternative peels off. The car between the two is already committed.
  float split = s.paths[east].len - s.paths[through].inTrim;
  Car along = car(s, 1, east, split + 0.5f, entry);
  Car direct = car(s, 2, j.direct, 23, j.side);
  direct.follow = j.side;
  s.cars = {along, direct};
  s.avoidFullSpur(s.cars[1]);
  check(s.cars[1].nextConn != j.side && s.cars[1].follow == -1, "direct turn stole committed bay");
  s.cars = {along, car(s, 2, j.approach, 3.8f, j.entry)};
  s.avoidFullSpur(s.cars[1]);
  check(s.cars[1].nextConn == j.straight, "second feeder entry stole committed bay");
  s.cars = {car(s, 1, east, split - 0.5f, entry), direct};
  s.cars[0].speed = 5;
  s.avoidFullSpur(s.cars[1]);
  check(s.cars[1].nextConn != j.side, "split crossed between decisions");
  s.cars = {car(s, 1, east, split - 1, entry), direct};
  s.avoidFullSpur(s.cars[1]);
  check(s.cars[1].nextConn == j.side, "uncommitted driver claimed bay");
  s.cars[1] = car(s, 2, j.direct, s.paths[j.direct].len - s.paths[j.side].inTrim - 0.1f, j.side);
  s.cars[1].speed = 3;
  s.avoidFullSpur(s.cars[0]);
  check(s.cars[0].nextConn == through, "imminent direct turn missed before split");
  s.cars[0] = car(s, 1, east, split - 1, entry);
  for (int n : s.paths[j.direct].nexts)
    if (s.mainNet[s.paths[n].to]) s.cars[1].nextConn = n;
  s.avoidFullSpur(s.cars[0]);
  check(s.cars[0].nextConn == entry, "withdrawn reservation persisted");

  // A compact can keep its choice 8.4 m before the stop line, then
  // reconsider at one standing space with the through exit still ahead.
  s.cars = {car(s, 1, east, 38.485f, entry, 5), car(s, 2, j.side, 0.15f)};
  s.cars[0].speed = 4.54f;
  s.avoidFullSpur(s.cars[0]);
  check(s.cars[0].nextConn == entry, "arrival rerouted beyond braking and standing distance");
  s.cars[0] = car(s, 1, east, 40.558f, entry, 5);
  s.cars[0].speed = 4.37f;
  s.avoidFullSpur(s.cars[0]);
  check(s.cars[0].nextConn == through, "compact committed despite direct arrival");

  // The ordinary 16 m spawn radius does not cover the far end of this
  // junction. Check admission before the new car has an ID or a route.
  s.cars = {along};
  check(s.finalBaySpawnFull(j.end, direct.hl), "terminal spawn stole the last bay");
  s.cars = {car(s, 1, j.entry, 0.1f)};
  check(s.finalBaySpawnFull(j.end, direct.hl), "spawn ignored a turning car");
  s.cars = {car(s, 1, j.end, 9.3f)};
  check(s.finalBaySpawnFull(j.feeder, direct.hl), "spawn fed a full bay");
  s.cars = {car(s, 1, j.feeder, 4, j.finalTurn, 5)};
  check(!s.finalBaySpawnFull(j.end, carDims(5).length / 2), "compact counted twice");
  s.cars = {car(s, 1, east, split - 3, entry)};
  check(!s.finalBaySpawnFull(j.end, direct.hl), "tentative approach prevented a spawn");
}

// Exercise both update orders with the player still. In the Mac witness
// the driver on the south arm is due to reconsider one tick later.
enum class Race { South, Direct, Witness };
void race(Motion& motion, const Fork& j, int east, Race mode, bool reversed) {
  auto& s = *motion.m;
  auto p = sampleAt(s.paths[j.player], 34);
  motion.setTrafficDensity(0);
  motion.reset({p.p.x, p.h, p.p.z}, yawOf(p.t));
  const float split = s.paths[east].len - s.paths[to(s, east, j.through)].inTrim;
  int approach = mode == Race::Direct ? j.direct : j.approach;
  int turn = mode == Race::Direct ? j.side : j.entry;
  Car first = car(s, 1, east, split + 0.5f, to(s, east, j.feeder));
  Car second = car(s, 2, approach, s.paths[approach].len - s.paths[turn].inTrim - 0.35f, turn);
  first.speed = 3;
  second.speed = 2.5f;
  if (mode == Race::Witness) {
    first = car(s, 1, j.approach, 6.591f, j.entry, 6);
    first.speed = 5.084f; first.acc = 1.44f; first.decT = 2.f / 120;
    approach = east;
    turn = to(s, east, j.feeder);
    second = car(s, 2, east, 46.612f, turn, 7);
    second.speed = 4.596f;
  }
  s.cars = {first, second};
  if (reversed) std::swap(s.cars[0], s.cars[1]);
  s.publish();
  bool diverted = false, arrived = false;
  float gap = 100;
  for (int tick = 0; tick < 120 * 16; ++tick) {
    const auto before = motion.traffic();
    motion.step(1.f / 120, {});
    const auto& after = motion.traffic();
    if (after.size() != 2) { check(false, "lost a racing car"); return; }
    const auto& a = s.cars[reversed], &b = s.cars[!reversed];
    if (b.path == turn || b.path == j.feeder || b.path == j.end) {
      check(false, "rival committed to the occupied route");
      break;
    }
    diverted |= b.path != approach && !s.paths[b.path].conn && s.mainNet[b.path];
    arrived |= a.path == j.end;
    gap = std::min({gap, separation(after[0].pose, carDims(after[0].style), after[1].pose, carDims(after[1].style)),
                    separation(midpoint(before[0].pose, after[0].pose), carDims(after[0].style),
                               midpoint(before[1].pose, after[1].pose), carDims(after[1].style))});
    if (diverted && arrived) break;
  }
  std::printf("race %d reversed %d, arrived %d, diverted %d, minimum gap %.3f m, %d hits\n",
              int(mode), reversed, arrived, diverted, gap, motion.telemetry().hits);
  check(arrived && diverted && gap > 0 && !motion.telemetry().hits, "shared bay race did not clear safely");
}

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
  ordinary(s, {-395.9f, -681.9f});
  ordinary(s, {-327.9f, -900.4f});
  int east = laneAt(s, {307.0f, 287.4f});
  if (east < 0 || to(s, east, j.through) < 0 || to(s, east, j.feeder) < 0) return 4;
  commitments(s, j, east);
  for (Race mode : {Race::South, Race::Direct, Race::Witness})
    for (bool reversed : {false, true}) race(motion, j, east, mode, reversed);
  replay(motion, j, false);
  replay(motion, j, true);
  return failures ? 1 : 0;
}
