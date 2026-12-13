// Roundabout entry across the end of a circulating lane (docs/CircleEntry.md).
// Real lane graph, driver decisions and 120 Hz traffic steps. The site is
// the Mac key 2 seed 3201 hold: entry 380 -> 6448 -> ring 422 against
// circulating 419 -> 6446 -> 422 at 753,-224 (cars 873 and 885).
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <cstdlib>

namespace {
using namespace pearl;
using Sim = Motion::Impl;
using Car = Sim::Car;
int failures = 0;
void check(bool ok, const char* why) { if (!ok) { std::printf("FAIL %s\n", why); ++failures; } }

Car vehicle(Sim& s, int path, float s0, int next, float speed) {
  Car c;
  c.path = path; c.s = s0; c.nextConn = next; c.speed = speed;
  const auto at = sampleAt(s.paths[path], s0);
  c.p = at.p; c.yaw = yawOf(at.t); c.h = at.h;
  c.id = s.nextId++;
  return c;
}
// Penetration depth of two bodies, 0 when apart.
float overlap(const Car& a, const Car& b) {
  V2 n; float d;
  return satObb(mkObb(a.p, a.yaw, a.hl, a.hw), mkObb(b.p, b.yaw, b.hl, b.hw), n, d) ? d : 0.0f;
}
struct Spec { int path; float s; int next; float v; float idle; float stun = 0; };
struct Run { float longest = 0, overlap = 0; };
// Only the listed cars, no spawning, the Cruiser parked far back and braked.
Run replay(Motion& m, const std::vector<Spec>& specs, float secs) {
  Sim& s = *m.m;
  s.cars.clear();
  std::vector<uint32_t> ids;
  for (const Spec& k : specs) {
    Car c = vehicle(s, k.path, k.s, k.next, k.v);
    c.idle = k.idle; c.stun = k.stun;
    s.cars.push_back(c); ids.push_back(c.id);
  }
  std::vector<float> still(ids.size(), 0);
  Run r;
  Controls hold; hold.brake = 1;
  for (int t = 0; t < int(120 * secs); ++t) {
    m.step(1.f / 120, hold);
    for (size_t k = 0; k < ids.size(); ++k) {
      auto it = std::find_if(s.cars.begin(), s.cars.end(), [&](const Car& c) { return c.id == ids[k]; });
      if (it == s.cars.end()) continue;
      still[k] = it->speed < 0.05f ? still[k] + 1.f / 120 : 0;
      r.longest = std::max(r.longest, still[k]);
      for (const Car& q : s.cars) if (q.id != it->id && len(q.p - it->p) < 8) r.overlap = std::max(r.overlap, overlap(*it, q));
    }
  }
  return r;
}
}  // namespace

int main() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  m.setTrafficDensity(0);
  m.setSeed(1);
  Sim& s = *m.m;
  auto far = sampleAt(s.paths[380], 300);
  m.reset({far.p.x, 0, far.p.z}, yawOf(far.t));
  const int entryLane = 380, entry = 6448, ringLane = 419, ringTurn = 6446;
  check(s.paths[entry].from == entryLane && s.paths[ringTurn].from == ringLane &&
        s.paths[entry].to == s.paths[ringTurn].to && s.paths[s.paths[entry].to].ring, "site topology changed");

  // 1. Order seen at t=547.8..549.7: the entrant is already in its turn,
  // briefly held (902 alongside), when the circulating car arrives and
  // gives way to the occupied turn. Then the entrant restarts.
  int locks = 0, runs = 0, bad = 0;
  for (float at : {0.5f, 1.2f, 2.2f})
    for (float held : {1.5f, 3.f, 5.f})
      for (float rs : {6.f, 12.f, 18.f, 19.5f, 20.5f})
        for (float rv : {3.f, 6.f, 8.f}) {
          Run r = replay(m, {{entry, at, -1, 0, 0, held}, {ringLane, rs, ringTurn, rv, 0}, {ringLane, rs - 8, ringTurn, rv, 0}}, 60);
          ++runs;
          if (r.longest > 30) { ++locks; std::printf("lock: in turn at %.1f held %.1fs, ring s %.0f v %.0f: %.1fs\n", at, held, rs, rv, r.longest); }
          if (r.overlap > 0.02f) { ++bad; std::printf("overlap: at %.1f held %.1f rs %.0f rv %.0f %.2f\n", at, held, rs, rv, r.overlap); }
        }
  // 2. Other order: the circulating car stands at its give-way (held), the
  // entrant arrives at a range of speeds, then the ring car is released.
  for (float es : {452.f, 458.f, 462.f, 465.f})
    for (float ev : {2.f, 4.f, 6.f})
      for (float held : {2.f, 4.f}) {
        Run r = replay(m, {{ringLane, 23.9f, ringTurn, 0, 3, held}, {entryLane, es, entry, ev, 0}, {entryLane, es - 9, entry, ev, 0}}, 60);
        ++runs;
        if (r.longest > 30) { ++locks; std::printf("lock: ring held %.0fs, entrant s %.0f v %.0f: %.1fs\n", held, es, ev, r.longest); }
        if (r.overlap > 0.02f) { ++bad; std::printf("overlap: entrant s %.0f v %.0f held %.0f %.2f\n", es, ev, held, r.overlap); }
      }
  std::printf("site replays: %d holds over 30 s, %d overlaps, %d runs\n", locks, bad, runs);
  check(!locks, "mutual hold at the entry");
  check(!bad, "bodies overlapped");

#ifndef CE_BASELINE
  // 3. Exact frozen geometry. The entrant's sweep from its line meets the
  // standing ring car's nose: hold at the line, never start the turn.
  auto setPair = [&](Car a, Car b) { s.cars.clear(); s.cars.push_back(a); s.cars.push_back(b); };
  auto drv = [&](int self) {
    const Car& c = s.cars[self];
    return Sim::Drv{self, c.p, c.yaw, c.speed, c.path, c.s, c.nextConn, c.lat, c.hl, c.hw, 1, 1.4f, c.id};
  };
  Car e = vehicle(s, entryLane, 462, entry, 2), q = vehicle(s, ringLane, 23.9f, ringTurn, 0);
  q.idle = 5;
  setPair(e, q);
  check(!s.sweepClear(0, s.cars[1], 0.0f), "frozen site: sweep should meet the ring car");
  check(s.circleEntryBlocked(drv(0), entry), "standing ring car in the entry sweep");
  Car back = vehicle(s, ringLane, 17.f, ringTurn, 0);
  setPair(e, back);
  check(s.sweepClear(0, s.cars[1], 0.15f) == !s.circleEntryBlocked(drv(0), entry), "decision must match the sweep");
  check(!s.circleEntryBlocked(drv(0), entry), "ring car well back is not in the way");
  Car moving = q; moving.speed = 4;
  setPair(e, moving);
  check(!s.circleEntryBlocked(drv(0), entry), "moving traffic stays with the gap rules");
  Car waiting = q; waiting.waitingFor = e.id;
  setPair(e, waiting);
  check(!s.circleEntryBlocked(drv(0), entry), "a car waiting on us must not be waited for");
  Car player = e;  // the Cruiser keeps its own rules (self == cars.size())
  setPair(q, q); s.cars.pop_back();
  check(!s.circleEntryBlocked(Sim::Drv{1, player.p, player.yaw, 2, player.path, player.s, player.nextConn, 0, HL, HW, 1, 1.4f, Sim::kPlayerPass}, entry),
        "player untouched");

  // 4. The frozen hold itself (t=570.8..1859): entrant at 2.2 m in its
  // turn, ring car nose-in at 23.9 m. Each corridor holds the other at
  // gap 0 and neither swept body clears the other: no forward move exists.
  {
    Car in = vehicle(s, entry, 2.2f, -1, 0), ring = vehicle(s, ringLane, 23.9f, ringTurn, 0);
    in.idle = ring.idle = 20;
    setPair(in, ring);
    std::vector<Sim::Body> B; s.buildBodies(B);
    Sim::DrvOut oa = s.evalDrv(drv(0), B, false, 0, 0), ob = s.evalDrv(drv(1), B, false, 0, 0);
    check(oa.leader == 1 && ob.leader == 0 && oa.gap < 0.5f && ob.gap < 0.5f, "frozen pair should hold each other");
    check(!s.sweepClear(0, s.cars[1], 0.0f) && !s.sweepClear(1, s.cars[0], 0.0f), "frozen pair should block both sweeps");
    // The same entrant with the ring car at its normal give-way stand.
    std::vector<Sim::FS> fs; float dStop; int sc;
    s.walk(ringLane, 12, ringTurn, 0, 48, 2, false, 0, 0, fs, dStop, sc);
    const float line = 12 + dStop - ring.hl - 0.8f;
    Car stand = vehicle(s, ringLane, line, ringTurn, 0);
    setPair(in, stand);
    check(s.sweepClear(0, s.cars[1], Sim::kHoldClear), "normal give-way stand clears the entrant");
    std::printf("frozen: ring give-way stand at %.1f m, hold formed at 23.9 m (%.1f m past it)\n", line, 23.9f - line);
    // Waiting placement: the normal line is left alone; a stand pushed
    // into the turn's sweep is pulled back until it clears.
    Car approach = vehicle(s, ringLane, 12, ringTurn, 3);
    setPair(in, approach);
    float stop = dStop;
    s.circleEntryHold(drv(1), ringTurn, 0.8f, stop);
    check(stop == dStop, "normal give-way line unchanged");
    float deep = dStop + (23.9f - line);
    stop = deep;
    s.circleEntryHold(drv(1), ringTurn, 0.8f, stop);
    Car pulled = vehicle(s, ringLane, 12 + stop - ring.hl - 0.8f, ringTurn, 0);
    check(stop < deep && s.sweepClear(0, pulled, Sim::kHoldClear - 0.05f), "deep stand pulled clear of the turn");
    // Committed arrival: a ring car at circulating speed inside its
    // comfort distance still stops at the line while the turn is occupied.
    Car fast = vehicle(s, ringLane, 19.0f, ringTurn, 6);
    setPair(in, fast);
    s.walk(ringLane, 19.0f, ringTurn, 0, 48, 2, false, 0, 0, fs, dStop, sc);
    const bool committed = dStop - fast.hl < 36 / 11.f;
    check(committed && s.circleEntryMustStop(drv(1), ringTurn, dStop), "committed ring car must stop for the occupied turn");
    Car empty = vehicle(s, 418, 5, -1, 0);
    setPair(empty, fast);
    check(!s.circleEntryMustStop(drv(1), ringTurn, dStop), "no occupant, keep committed");
    Car waits = in; waits.waitingFor = fast.id;
    setPair(waits, fast);
    check(!s.circleEntryMustStop(drv(1), ringTurn, dStop), "occupant waiting on us keeps the old rules");
    Car late = vehicle(s, ringLane, 22.5f, ringTurn, 8);
    setPair(in, late);
    s.walk(ringLane, 22.5f, ringTurn, 0, 48, 2, false, 0, 0, fs, dStop, sc);
    check(!s.circleEntryMustStop(drv(1), ringTurn, dStop), "too late for a firm stop keeps the old rules");
  }

  // 5. Every ring entry in the map that merges with a circulating turn.
  // A car standing at the circulating give-way: compare the decision with
  // the independent sweep test and record the crossing angles covered.
  int sites = 0, blocked = 0, mism = 0; float lo = 9, hi = -9;
  for (size_t ci = 0; ci < s.paths.size(); ++ci) {
    const Path& E = s.paths[ci];
    if (!E.conn || s.paths[E.from].ring || s.paths[E.from].conn || !s.paths[E.to].ring) continue;
    for (int c2 : E.conflicts) {
      const Path& R2 = s.paths[c2];
      if (!s.paths[R2.from].ring || R2.to != E.to) continue;
      const Path& lane = s.paths[E.from];
      const Path& rl = s.paths[R2.from];
      float es = std::max(0.0f, lane.len - lane.stopTrim - 3.0f);
      float rs = std::max(0.0f, rl.len - rl.stopTrim - 2.4f);
      Car a = vehicle(s, E.from, es, int(ci), 2), b = vehicle(s, R2.from, rs, c2, 0);
      b.idle = 4;
      if (std::fabs(a.h - b.h) > 1.3f) continue;
      setPair(a, b);
      bool dec = s.circleEntryBlocked(drv(0), int(ci));
      bool sweep = !s.sweepClear(0, s.cars[1], Sim::kEntryClear);
      ++sites; blocked += dec; mism += dec != sweep;
      float ang = std::fabs(wrap(yawOf(sampleAt(E, 0).t) - yawOf(sampleAt(rl, rl.len).t)));
      lo = std::min(lo, ang); hi = std::max(hi, ang);
    }
  }
  std::printf("ring merges: %d, standing give-way in entry sweep at %d, mismatches %d, crossing angle %.0f..%.0f deg\n",
              sites, blocked, mism, lo * 57.3f, hi * 57.3f);
  check(sites >= 3 && blocked >= 1 && blocked < sites && !mism, "ring merge survey");
#endif
  std::printf(failures ? "CircleEntryTest FAILED\n" : "CircleEntryTest passed\n");
  return failures ? 1 : 0;
}
