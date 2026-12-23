// ClosedSpur (docs/ClosedSpur.md): a through-road driver held for room on a
// short side branch whose only ways on are full dead ends. Staged from the
// Street 110 incident (key 2 density 1, seed 12345 from 366 s at 0c704d1,
// seed 3201 from 484 s at 06ad519) on the shipped map, with the real
// decision code, then driven at 120 Hz with the hands-free player.
// Portable C++20, lane test. Built with -fno-access-control.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <cstring>
using namespace pearl;

namespace {
using Sim = Motion::Impl;
using Car = Sim::Car;
int failures = 0;
void check(bool ok, const char* what) {
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) ++failures;
}

Car car(const Sim& s, unsigned id, int path, float at, int turn, float idle) {
  Car c;
  c.id = id; c.path = path; c.nextConn = turn; c.s = at; c.style = 0; c.idle = idle;
  c.hl = carDims(c.style).length / 2; c.hw = carDims(c.style).width / 2;
  const auto p = sampleAt(s.paths[path], at);
  c.p = p.p; c.yaw = yawOf(p.t); c.h = p.h;
  return c;
}

struct Site { int lane = -1, spurConn = -1, spur = -1, exitConn = -1, end = -1, through = -1; };

// The through lane under the waiting driver's witnessed position, heading
// east, and its closed spur: found from the graph, then compared with the
// path numbers the incident logs printed.
Site find(const Sim& s) {
  Site j;
  const V2 at{770.6f, -609.9f};
  float best = 3.0f;
  for (int l : s.lanePaths) {
    const Path& L = s.paths[l];
    for (float d = 0; d <= L.len; d += 0.5f) {
      Smp p = sampleAt(L, d);
      if (len(p.p - at) < best && dot(p.t, fwd2(96.0f / 57.2958f)) > 0.9f) { best = len(p.p - at); j.lane = l; }
    }
  }
  if (j.lane < 0) return j;
  for (int n : s.paths[j.lane].nexts) {
    const Path& C = s.paths[n];
    if (s.mainNet[C.to] && !C.tight && C.to != j.lane) {
      if (j.through < 0 || std::fabs(C.turn) < std::fabs(s.paths[j.through].turn)) j.through = n;
    } else if (!s.mainNet[C.to] && !s.paths[C.to].nexts.empty()) {
      j.spurConn = n; j.spur = C.to;
    }
  }
  if (j.spur >= 0)
    for (int n : s.paths[j.spur].nexts) {
      const Path& C = s.paths[n];
      std::printf("spur exit %d to %d (%.1f m, main %d, ways on %zu, tight %d, turn %.2f)\n", n, C.to, s.paths[C.to].len,
                  int(s.mainNet[C.to]), s.paths[C.to].nexts.size(), int(C.tight), C.turn);
      if (j.exitConn < 0 && s.paths[C.to].nexts.empty()) { j.exitConn = n; j.end = C.to; }
    }
  return j;
}

// Two: the seed 3201 state at 492 s (06ad519), two cars queued on the spur.
enum class Spur { Full, FreeExit, Moving, Two };
// onTurn: the waiter is already on the spur connector, the turn in progress.
struct Stage { Spur spur = Spur::Full; bool onTurn = false; float held = 8; };

// The witnessed seed 12345 state at 374 s: car 625 at the line on the
// through lane, car 553 on the spur waiting for the dead end, car 425 in
// the dead end. Player behind on the through lane.
void place(Motion& m, const Site& j, Stage st) {
  Sim& s = *m.m;
  m.setTrafficDensity(0);
  Smp p = sampleAt(s.paths[j.lane], 18.8f);
  m.reset({p.p.x, p.h, p.p.z}, yawOf(p.t));
  Car waiter = st.onTurn ? car(s, 625, j.spurConn, 1.0f, -1, 6.4f) : car(s, 625, j.lane, 25.9f, j.spurConn, 6.4f);
  Car spur = car(s, 553, j.spur, 15.6f, j.exitConn, 11.8f);
  spur.yielding = true; spur.why = 4;
  if (st.spur == Spur::Moving) { spur.speed = 1.5f; spur.idle = 0; }
  s.cars = {waiter, spur};
  if (st.spur != Spur::FreeExit) s.cars.push_back(car(s, 425, j.end, 7.3f, -1, 16.0f));
  if (st.spur == Spur::Two) {
    // Car 656 at 8.4 m behind car 717 at 15.7 m; the waiter at 26.1 m.
    s.cars[0] = car(s, 625, j.lane, 26.1f, j.spurConn, 7.8f);
    s.cars[1] = car(s, 656, j.spur, 8.4f, j.exitConn, 15.7f);
    Car front = car(s, 717, j.spur, 15.7f, j.exitConn, 17.0f);
    s.cars[2] = car(s, 646, j.end, 7.2f, -1, 22.1f);
    for (Car* q : {&s.cars[1], &front}) { q->yielding = true; q->why = 4; }
    s.cars.push_back(front);
  }
  s.nextId = 1000;
  s.ap.held = st.held;
  s.publish();
}

// One decision of the waiting driver with the real evalDrv and leaveQueue.
struct Decision { bool why2 = false, stalled = false, kept = true, still = true, rng = true; int next = -1; };
Decision decide(Motion& m, const Site& j, Stage st) {
  Sim& s = *m.m;
  place(m, j, st);
  std::vector<Sim::Body> B;
  s.buildBodies(B);
  Car& c = s.cars[0];
  const Car before = c;
  const auto rng = s.rng.s;
  Sim::Drv d{0, c.p, c.yaw, c.speed, c.path, c.s, c.nextConn, c.lat, c.hl, c.hw, c.vScale, c.T, c.id};
  Sim::DrvOut o = s.evalDrv(d, B, false, 0, 0);
  Decision r;
  r.why2 = o.yielding && o.reason.kind == Sim::Hold::NoRoom && o.reason.car == 1;
  r.stalled = r.why2 && s.closedSpurStalled(c, o.reason.car);
  s.leaveQueue(c, d, o, B);
  r.next = c.nextConn;
  r.kept = c.nextConn == before.nextConn;
  r.still = c.s == before.s && c.path == before.path && c.speed == before.speed && c.p.x == before.p.x && c.p.z == before.p.z;
  r.rng = s.rng.s == rng;
  return r;
}

struct Run { bool diverted = false, entered = false, passed = false, waiterGone = false; float maxStep = 0, maxDv = 0, playerM = 0,
             waiterM = 0; int hits = 0; uint64_t hash = 0; float divertedAt = -1, passedAt = -1; };

// Drive the staged state at 120 Hz with the hands-free player.
Run drive(Motion& m, const Site& j, Stage st, float seconds) {
  Sim& s = *m.m;
  place(m, j, st);
  Run r;
  const V2 start = s.P.p;
  const V2 waiterStart = s.cars[0].p;
  std::vector<std::pair<uint32_t, Pose>> last;
  for (const auto& t : m.traffic()) last.push_back({t.id, t.pose});
  constexpr int hz = 120;
  for (int tick = 1; tick <= int(seconds * hz); ++tick) {
    m.step(1.f / hz, m.autopilot());
    const float t = float(tick) / hz;
    const Car* w = nullptr;
    for (const Car& c : s.cars) if (c.id == 625) w = &c;
    if (w) {
      if (w->nextConn == j.through || w->path == j.through) { if (!r.diverted) r.divertedAt = t; r.diverted = true; }
      if (w->path == j.spurConn || w->path == j.spur) r.entered = true;
      r.waiterM = std::max(r.waiterM, len(w->p - waiterStart));
    } else r.waiterGone = true;
    if (!r.passed && s.ap.path != j.lane && len(s.P.p - start) > 15.0f) { r.passed = true; r.passedAt = t; }
    r.playerM = std::max(r.playerM, len(s.P.p - start));
    for (const auto& c : m.traffic())
      for (auto& [id, pose] : last)
        if (id == c.id) {
          r.maxStep = std::max(r.maxStep, length(c.pose.p - pose.p));
          r.maxDv = std::max(r.maxDv, std::fabs(c.pose.speed - pose.speed) * hz);
          pose = c.pose;
        }
    for (const auto& c : m.traffic())
      if (std::none_of(last.begin(), last.end(), [&](auto& e) { return e.first == c.id; })) last.push_back({c.id, c.pose});
  }
  r.hits = m.telemetry().hits;
  for (const Car& c : s.cars) r.hash = r.hash * 1000003u ^ (uint64_t(c.id) << 32) ^ uint32_t(std::lround(c.s * 1000)) ^ uint64_t(c.path) << 12;
  r.hash ^= uint64_t(std::lround(s.P.p.x * 1000)) * 31 + uint64_t(std::lround(s.P.p.z * 1000));
  std::printf("  diverted %d at %.2f s, entered spur %d, player passed %d at %.2f s, player %.1f m, waiter %.1f m, "
              "max step %.3f m, max dv %.2f m/s2, hits %d\n",
              r.diverted, r.divertedAt, r.entered, r.passed, r.passedAt, r.playerM, r.waiterM, r.maxStep, r.maxDv, r.hits);
  return r;
}
}  // namespace

int main(int argc, char** argv) {
  const bool quick = argc > 1 && std::strcmp(argv[1], "--decisions") == 0;
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  Sim& s = *m.m;
  const Site j = find(s);
  std::printf("lane %d spur conn %d spur %d exit %d end %d through %d\n", j.lane, j.spurConn, j.spur, j.exitConn, j.end, j.through);
  if (j.lane < 0 || j.spur < 0 || j.end < 0 || j.through < 0) { check(false, "incident junction not found"); return 1; }
  check(j.lane == 1517 && j.spurConn == 8959 && j.spur == 4153 && j.exitConn == 12844 && j.end == 4155 && j.through == 8958,
        "graph matches the incident logs (1517, 8959, 4153, 12844, 4155, 8958)");
  const Path& L = s.paths[j.lane];
  const float split = L.len - s.paths[j.through].inTrim;
  std::printf("through lane %.2f m, through turn starts %.2f m, spur turn starts %.2f m, spur %.2f m, dead end %.2f m (out trim %.2f)\n",
              L.len, split, L.len - s.paths[j.spurConn].inTrim, s.paths[j.spur].len, s.paths[j.end].len, s.paths[j.exitConn].outTrim);
  check(!s.mainNet[j.spur] && s.paths[j.end].nexts.empty() && !s.mainNet[j.end], "spur is closed: only a dead end beyond it");
  check(25.9f < split - 0.25f, "witnessed stop is before the last through turn");

  // Decisions: the real evalDrv and leaveQueue for the waiting driver.
  Decision full = decide(m, j, {});
  check(full.why2 && full.stalled, "full stagnant spur: waiter holds for room and the spur is proven stalled");
  check(full.next == j.through && full.still && full.rng, "full stagnant spur: waiter takes the through turn, no move, no draw");
  Decision two = decide(m, j, {Spur::Two});
  check(two.why2 && two.stalled && two.next == j.through && two.still && two.rng, "two queued on the spur (seed 3201 state): through turn taken");
  Decision freeExit = decide(m, j, {Spur::FreeExit});
  check(!freeExit.stalled && freeExit.kept && freeExit.still && freeExit.rng, "free dead end: choice kept");
  Decision moving = decide(m, j, {Spur::Moving});
  check(!moving.stalled && moving.kept && moving.still, "spur car still moving: choice kept");
  for (int n : s.paths[j.spur].nexts)
    std::printf("  dead end %d: space behind rearmost %.2f m, a car needs %.2f m, storage full %d\n", s.paths[n].to,
                s.closedSpurSpace(n), Sim::standingRoom(s.cars[1].hl), int(s.deadEndFull(1, n)));
  // Here the through turn starts 6.1 m beyond the spur turn, so a driver
  // at the spur line always has it; too late means on the spur connector.
  Decision late = decide(m, j, {Spur::Full, true});
  check(late.kept && late.still && late.rng, "turn in progress: no change, no move, no draw");
  Decision free = decide(m, j, {Spur::Full, false, 0.0f});
  check(free.kept && free.still, "player not held: choice kept (existing leaveQueue gate)");
  if (quick) return failures ? 1 : 0;

  // Drives from the staged state: the jam clears without any special move.
  std::puts("Full stagnant spur");
  Run a = drive(m, j, {}, 60);
  check(a.diverted && !a.entered && a.passed && !a.hits, "waiter leaves by the through road, player passes the junction");
  check(a.maxStep < 0.3f && a.maxDv < 9.6f, "no traffic jump: per tick step under 0.3 m, speed change under 9.6 m/s2");
  Run b = drive(m, j, {}, 60);
  check(a.hash == b.hash && a.passedAt == b.passedAt, "deterministic: second run identical");
  std::puts("Two queued on the spur");
  Run w = drive(m, j, {Spur::Two}, 60);
  check(w.diverted && !w.entered && w.passed && !w.hits && w.maxStep < 0.3f && w.maxDv < 9.6f, "seed 3201 state: waiter and player pass, no jump");
  std::puts("Free dead end (control)");
  Run f = drive(m, j, {Spur::FreeExit}, 60);
  check(!f.diverted && f.entered && !f.hits, "free dead end: waiter turns into the side branch as drawn");
  check(f.maxStep < 0.3f && f.maxDv < 9.6f, "free dead end: no traffic jump");
  std::puts("Too late to divert (control)");
  Run t = drive(m, j, {Spur::Full, true}, 30);
  check(!t.diverted && t.entered && t.maxStep < 0.3f && t.maxDv < 9.6f && !t.hits, "too late: waiter keeps to the spur, no jump");
  return failures ? 1 : 0;
}
