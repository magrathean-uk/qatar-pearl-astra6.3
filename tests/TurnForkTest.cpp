// Replay of the Abraj ring-entry hold, endurance key 6 seed 12345 at 1001 s.
// See docs/TurnFork.md.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#define main queueRecoveryMain
#include "QueueRecoveryTest.cpp"  // independent box separation and interpolation
#undef main
#include <cstdlib>
#include <map>

namespace {
using Sim = Motion::Impl;
using Car = Sim::Car;
int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) { std::printf("FAIL %s\n", what); ++failures; }
}
constexpr float kDeg = PI / 180;

// Path numbers from the Mac trace. The map build is deterministic; check
// the geometry so a changed map fails loudly instead of replaying elsewhere.
void expectMouth(const Sim& sim, int path, V2 at) {
  if (path >= int(sim.paths.size()) || len(sim.paths[path].pts.front() - at) > .1f) {
    std::fprintf(stderr, "path %d moved\n", path); std::exit(2);
  }
}

Car make(const Sim& sim, uint32_t id, unsigned style, int path, int next, float s, float speed, float yawDeg) {
  Car c;
  c.id = id; c.style = style; c.hl = carDims(style).length / 2; c.hw = carDims(style).width / 2;
  c.path = path; c.nextConn = next; c.s = s; c.speed = speed;
  const auto sm = sampleAt(sim.paths[path], s);
  c.p = sm.p; c.h = sm.h; c.yaw = yawDeg * kDeg;
  return c;
}

// Every traffic car in the pocket at 999.000 s, 40 Hz dump of the Mac run
// (moreTrace28): id path next s speed acc yaw lat latTarget hl hw vScale T
// height x z decT waitingFor idle passId stoppedFor giveWay. Order as in the
// fleet. The player was at -2337.86,65.61, yaw 138.52 deg, 21.76 km/h.
const char* const kPocket[] = {
    "1104 3289 12133 33.1120 1.24653 -1.199861 -0.32955 0.000000 0.000000 2.600000 1.000000 1.048988 1.10701 0.0000 -2344.23877 197.068314 0.010000 4294967295 0.000000 0 0.000000 0.000000",
    "1110 12139 -1 1.4075 1.28244 0.715154 2.09378 0.000000 0.000000 2.450000 0.925000 0.924909 1.45868 0.0000 -2367.97852 186.111099 0.031667 1101 0.000000 0 0.000000 0.000000",
    "1102 4701 13147 24.2330 4.96787 -0.417712 -2.93361 0.000000 0.000000 2.650000 0.975000 1.019963 1.13579 0.0000 -2370.42236 236.771439 0.050000 1143 0.000000 0 0.000000 0.000000",
    "1101 12136 -1 0.9222 3.46433 0.588422 -1.52213 0.000000 0.000000 2.450000 0.925000 1.008154 1.19821 0.0000 -2356.99585 187.985260 0.090000 1149 0.000000 0 0.000000 0.000000",
    "1067 4915 13412 22.7091 0.00000 -6.600000 -0.23134 0.000000 0.000000 2.475000 0.990000 0.962584 1.17998 0.0000 -2374.61304 170.223679 0.025000 1151 0.800000 0 0.924999 0.000000",
    "1149 3288 12143 5.4404 4.78221 -0.300100 -2.51952 0.000000 0.000000 2.650000 0.975000 0.849766 1.75803 0.0000 -2368.37109 194.165359 0.011667 1150 0.000000 0 0.000000 0.000000",
    "1133 3285 12135 4.6652 2.10913 -1.021331 -2.74796 0.000000 0.000000 2.400000 0.925000 0.825728 1.63156 0.0000 -2354.42920 177.358429 0.051667 1101 0.000000 0 0.000000 0.000000",
    "1151 4916 12139 15.5720 0.78682 0.002942 2.85105 0.000000 0.000000 2.400000 0.925000 0.976910 1.25445 0.0000 -2376.88818 172.961197 0.003333 1110 0.000000 0 0.000000 0.000000",
    "1141 4916 12139 23.5199 0.72983 0.095000 2.57377 0.000000 0.000000 2.650000 0.975000 1.058579 1.37435 0.0000 -2373.50269 180.123993 0.071667 1110 0.000000 0 0.000000 0.000000",
    "1076 12100 -1 2.4626 6.80816 -0.446798 -3.03943 0.000000 0.000000 2.650000 0.975000 0.820864 1.63193 0.0000 -2345.91357 137.812607 0.048333 1133 0.000000 0 0.000000 0.000000",
    "1158 4921 13417 5.0624 5.04016 0.039588 1.76088 0.000000 0.000000 2.650000 0.975000 0.904006 1.14072 0.0000 -2407.61279 152.960373 0.051667 0 0.000000 0 0.000000 0.000000",
    "1091 4915 13412 9.9707 0.00000 -9.500000 -0.71007 0.000000 0.000000 2.400000 0.925000 0.894929 1.58329 0.0000 -2368.85815 181.436783 0.030000 1110 1.300000 0 2.166667 0.000000",
    "1150 12144 -1 5.8027 4.60637 -0.179493 3.07111 0.000000 0.000000 2.450000 0.925000 1.035222 1.57064 0.0000 -2366.18115 214.911118 0.071667 1102 0.000000 0 0.000000 0.000000",
};

unsigned styleOf(float hl, float hw) {
  for (unsigned s = 0; s < 12; ++s)
    if (std::fabs(carDims(s).length / 2 - hl) < 1e-3f && std::fabs(carDims(s).width / 2 - hw) < 1e-3f) return s;
  std::fprintf(stderr, "no style %.3f x %.3f\n", hl, hw); std::exit(2);
}

// Unrecorded in the trace: body styles and 1133's exact place on its approach.
struct Setup { unsigned s1110 = 1, s1133 = 1, s1101 = 1; float lead = 0; float v1133 = 3.5f; bool log = false; bool exact = false; };
// standoff: longest time 1110 and 1133 both stood on their turns.
struct Result { float t = -1, gap = 100, step = 0, braking = 0; int hits = 0; bool recovery = false; float standoff = 0; };

Motion* world() {
  static Motion* m = [] { auto* w = new Motion; w->init(loadMap("assets/pearl.map")); return w; }();
  return m;
}
Result replay(const Setup& u) {
  Motion& m = *world();
  auto& sim = *m.m;
  // Runtime state only; the road network is built once.
  static const auto rng0 = sim.rng; static const auto tel0 = sim.tel; static const auto pose0 = sim.pose;
  static const float t0 = sim.simTime, near0 = sim.nearT, len0 = sim.nearLen; static const auto segs0 = sim.nearSegs;
  static const uint32_t id0 = sim.nextId;
  sim.rng = rng0; sim.tel = tel0; sim.pose = pose0; sim.simTime = t0; sim.nearT = near0; sim.nearLen = len0;
  sim.nearSegs = segs0; sim.nextId = id0; sim.ap = {}; sim.pilotSweep.clear(); sim.ctlStuck = 0; sim.P = {};
  expectMouth(sim, 12139, {-2369.1f, 185.3f});
  expectMouth(sim, 12135, {-2356.9f, 183.3f});
  expectMouth(sim, 12140, {-2363.4f, 189.6f});
  if (u.exact) { sim.resetPlayer({-2337.86f, 65.61f}, 138.52f * kDeg); sim.P.u = 21.76f / 3.6f; }
  else { sim.resetPlayer({-2334.29f, 76.46f}, 175.71f * kDeg); sim.P.u = 6.44f; }  // 23.19 km/h at 1001 s
  sim.ap.goal = sim.P.yaw;
  sim.spawnT = 1e9f;
  const int approach = sim.paths[12135].from;
  // 999.0 s. 1133 is off-turn here; it entered 12135 at 1001.9 s at 3.5 m/s.
  Car a = make(sim, 1110, u.s1110, 12139, -1, 1.4f, 1.3f, 120);
  Car b = make(sim, 1101, u.s1101, 12136, -1, 0.9f, 3.5f, -87);
  float s33 = sim.paths[approach].len - sim.paths[12135].inTrim - u.v1133 * 2.9f + u.lead;
  Car c = make(sim, 1133, u.s1133, approach, 12135, s33, u.v1133, -158);
  c.yaw = yawOf(sampleAt(sim.paths[approach], s33).t);
  Car d = make(sim, 1141, 1, 4916, 12139, 24.8f, 0, 145);
  a.waitingFor = 1101; a.leaderDbg = 1; a.gapDbg = 3;
  d.idle = .1f; d.waitingFor = 1110; d.yielding = true; d.why = 5; d.leaderDbg = 0;
  sim.cars = {a, b, c, d};
  if (u.exact) {
    sim.cars.clear();
    for (const char* row : kPocket) {
      Car q; unsigned path, next, wait, pass; int ip, in;
      std::sscanf(row, "%u %d %d %f %f %f %f %f %f %f %f %f %f %f %f %f %f %u %f %u %f %f", &q.id, &ip, &in, &q.s, &q.speed, &q.acc,
                  &q.yaw, &q.lat, &q.latTarget, &q.hl, &q.hw, &q.vScale, &q.T, &q.h, &q.p.x, &q.p.z, &q.decT, &wait, &q.idle, &pass, &q.stoppedFor, &q.giveWay);
      (void)path; (void)next;
      q.path = ip; q.nextConn = in; q.waitingFor = wait; q.passId = pass; q.style = styleOf(q.hl, q.hw);
      q.braking = q.acc < -0.7f;
      sim.cars.push_back(q);
    }
  }
  sim.publish();
  Result r;
  std::map<uint32_t, CarDims> dims;
  for (const Car& q : sim.cars) dims[q.id] = carDims(q.style);
  const int ticks = 40 * 120;
  int tick = 0;
  float standing = 0;
  for (; tick < ticks; ++tick) {
    const auto before = m.traffic();
    m.step(1.f / 120, m.autopilot());
    const auto& after = m.traffic();
    for (size_t i = 0; i < after.size(); ++i) {
      for (size_t k = 0; k < before.size(); ++k) if (before[k].id == after[i].id) {
        r.step = std::max(r.step, length(after[i].pose.p - before[k].pose.p));
        r.braking = std::max(r.braking, 120 * (before[k].pose.speed - after[i].pose.speed));
        for (size_t j = i + 1; j < after.size(); ++j) for (size_t l = 0; l < before.size(); ++l) if (before[l].id == after[j].id) {
          r.gap = std::min({r.gap, separation(after[i].pose, dims[after[i].id], after[j].pose, dims[after[j].id]),
                            separation(midpoint(before[k].pose, after[i].pose), dims[after[i].id],
                                       midpoint(before[l].pose, after[j].pose), dims[after[j].id])});
        }
      }
    }
    const Car* x = nullptr; const Car* y = nullptr;
    for (const Car& q : sim.cars) { if (q.id == 1110) x = &q; if (q.id == 1133) y = &q; r.recovery |= q.passId != 0 || q.backLeft > 0; }
    if (!x || !y) { check(false, "lost a driver"); break; }
    standing = x->path == 12139 && y->path == 12135 && x->speed < .05f && y->speed < .05f ? standing + 1 / 120.f : 0;
    r.standoff = std::max(r.standoff, standing);
    if (u.log && tick % 60 == 0) {
      std::printf("%7.2f", 999 + (tick + 1) / 120.f);
      for (const Car& q : sim.cars) std::printf(" | %u p%d s%.1f v%.1f L%d g%.0f w%d wf%u bk%.1f ps%u", q.id, q.path, q.s, q.speed, q.leaderDbg, std::min(q.gapDbg, 99.f), q.why, q.waitingFor, q.backLeft, q.passId);
      std::printf(" | P %d s%.1f u%.1f\n", sim.ap.path, sim.ap.s, sim.P.u);
    }
    if (false)
      std::printf("%7.3f 1110 p%d s%.2f v%.2f a%.2f lead%d gap%.1f why%d | 1133 p%d s%.2f v%.2f a%.2f lead%d gap%.1f why%d\n",
                  999 + (tick + 1) / 120.f, x->path, x->s, x->speed, x->acc, x->leaderDbg, x->gapDbg, x->why,
                  y->path, y->s, y->speed, y->acc, y->leaderDbg, y->gapDbg, y->why),
      std::printf("        P %d s%.1f u%.2f at %.1f,%.1f\n", sim.ap.path, sim.ap.s, sim.P.u, sim.P.p.x, sim.P.p.z);
    if (x->path != 12139 && y->path != 12135 && y->path != approach) { r.t = (tick + 1) / 120.f; break; }
  }
  r.hits = m.telemetry().hits;
  return r;
}
#ifndef TF_BASELINE
// Frozen decisions at the site, independent of the replay timing.
void decisions() {
  Motion& m = *world();
  auto& sim = *m.m;
  sim.ap = {}; sim.pilotSweep.clear();
  const int approach = sim.paths[12135].from;
  const float line = sim.paths[approach].len - sim.paths[12135].inTrim;
  auto entrant = [&](float s, float v) { Car c = make(sim, 1133, 1, approach, 12135, s, v, 0); c.yaw = yawOf(sampleAt(sim.paths[approach], s).t); return c; };
  auto ask = [&](const Car& self, int conn, bool viaMustYield = false) {
    std::vector<Sim::Body> B; sim.buildBodies(B);
    int k = -1; for (int i = 0; i < int(sim.cars.size()); ++i) if (sim.cars[i].id == self.id) k = i;
    Sim::Drv d{k, self.p, self.yaw, self.speed, self.path, self.s, self.nextConn, self.lat, self.hl, self.hw, self.vScale, self.T, self.id};
    if (viaMustYield) return sim.mustYield(d, conn, std::max(0.f, line - self.s), B);
    return sim.turnForkBlocked(d, conn, B);
  };
  Car waiting = make(sim, 1110, 1, 12139, -1, 1.9f, 0, 115);
  Car c = entrant(line - 5, 3.0f);
  sim.cars = {waiting, c};
  check(ask(c, 12135), "entrant gives way while the hairpin is in use");
  check(ask(c, 12135, true), "mustYield asks the turn fork (hook in place)");
  Car x = waiting; x.path = 4916; x.nextConn = 12139; x.s = 10; x.speed = 0;
  sim.cars = {x, c};
  check(!ask(c, 12135), "hairpin driver still far back on its approach");
  x = waiting; x.path = 4916; x.nextConn = 12139; x.speed = 3;
  x.s = sim.paths[4916].len - sim.paths[12139].inTrim - 2.5f;
  sim.cars = {x, c};
  check(ask(c, 12135), "hairpin driver committed to its turn");
  x = make(sim, 1110, 1, sim.paths[12139].to, -1, 3, 3, 0);
  sim.cars = {x, c};
  check(!ask(c, 12135), "hairpin driver already merged");
  x = waiting; x.speed = 0; x.idle = 3; x.leaderDbg = 1;
  Car y = c; y.speed = 0; y.idle = 3;
  sim.cars = {x, y};
  check(!ask(y, 12135), "a driver waiting on us is ignored");
  x = waiting; x.h += 3;
  sim.cars = {x, c};
  check(!ask(c, 12135), "another deck");
  sim.cars = {waiting};
  { std::vector<Sim::Body> B; sim.buildBodies(B);
    Sim::Drv d{1, c.p, c.yaw, c.speed, c.path, c.s, c.nextConn, c.lat, c.hl, c.hw, c.vScale, c.T, 0};
    check(!sim.turnForkBlocked(d, 12135, B), "the Cruiser keeps its own rules"); }
  // The other order: the entrant is on its turn, the hairpin driver arrives.
  Car on = make(sim, 1133, 1, 12135, -1, 1.0f, 3.0f, -160);
  x = waiting; x.path = 4916; x.nextConn = 12139; x.speed = 2;
  x.s = sim.paths[4916].len - sim.paths[12139].inTrim - 6;
  sim.cars = {x, on};
  check(ask(x, 12139), "hairpin driver gives way while the entry is in use");
  on.path = approach; on.nextConn = 12135; on.s = line - 12; on.speed = 0;
  sim.cars = {x, on};
  check(!ask(x, 12139), "entrant still waiting at its own line");
  sim.cars.clear();
}

// Scope. The key 2 seed 12345 drive (300 s) held traffic at ordinary nodes and
// on the ring under the earlier, wider rule: 344 holds at these seven pairs,
// one wait of 40.6 s (12043 for 12016), and the drive fell short of 3000 m.
// Each pair fits the wider shape, and its swept bodies meet, so each control
// below would have held there. Now every one keeps its usual right of way.
bool widerShape(const Sim& s, int conn, int other, float hl) {
  const Path& C = s.paths[conn];
  if (!s.paths[C.to].conn)
    for (int n : s.paths[C.to].nexts)
      if (s.turnForkRoom(conn, n) < 2 * hl)
        for (int c2 : s.paths[n].conflicts) if (c2 == other) return true;
  const Path& T = s.paths[other];
  if (!s.paths[T.to].conn)
    for (int n : s.paths[T.to].nexts)
      if (std::find(C.conflicts.begin(), C.conflicts.end(), n) != C.conflicts.end() && s.turnForkRoom(other, n) < 2 * hl) return true;
  return false;
}
void scope() {
  Motion& m = *world();
  auto& sim = *m.m;
  sim.ap = {}; sim.pilotSweep.clear();
  const float hl = carDims(1).length / 2, hw = carDims(1).width / 2;
  struct Site { int conn, other; const char* what; };
  const Site sites[] = {
      {12043, 12016, "ordinary node, 137 holds up to 40.6 s"}, {13300, 13295, "ring turn for a turn off the ring, 112 holds"},
      {11359, 11346, "ordinary node, 31 holds"}, {12043, 12006, "ordinary node, 23 holds"},
      {6187, 6836, "ring entry for a circulating ring turn, 18 holds"}, {8833, 8831, "ordinary node, 17 holds"},
      {12419, 12415, "ordinary node, 6 holds"}};
  int held = 0;
  for (const Site& x : sites) {
    if (std::max(x.conn, x.other) >= int(sim.paths.size()) || !sim.paths[x.conn].conn || !sim.paths[x.other].conn) {
      std::fprintf(stderr, "site %d/%d moved\n", x.conn, x.other); std::exit(2);
    }
    char what[160];
    std::snprintf(what, sizeof what, "control %d for %d (%s) was in the wider rule's scope", x.conn, x.other, x.what);
    check(widerShape(sim, x.conn, x.other, hl) || widerShape(sim, x.other, x.conn, hl), what);
    const int approach = sim.paths[x.conn].from;
    const float line = sim.paths[approach].len - std::max(sim.paths[x.conn].inTrim, sim.paths[approach].stopTrim);
    Car me = make(sim, 2, 1, approach, x.conn, std::max(0.f, line - 1), 0, 0);
    me.yaw = yawOf(sampleAt(sim.paths[approach], me.s).t);
    bool any = false;
    for (float s : {0.f, 1.f, 2.f, 3.f}) {
      Car q = make(sim, 1, 1, x.other, -1, s, 3, 0);
      q.yaw = yawOf(sampleAt(sim.paths[x.other], s).t);
      any |= sim.turnForkMeet(x.conn, 0, hl + Sim::kTurnForkClear, hw + Sim::kTurnForkClear, x.other, s, hl, hw);
      sim.cars = {q, me};
      std::vector<Sim::Body> B; sim.buildBodies(B);
      Sim::Drv d{1, me.p, me.yaw, me.speed, me.path, me.s, me.nextConn, me.lat, me.hl, me.hw, me.vScale, me.T, me.id};
      held += sim.turnForkBlocked(d, x.conn, B);
    }
    std::snprintf(what, sizeof what, "control %d for %d: swept bodies meet", x.conn, x.other);
    check(any, what);
  }
  check(held == 0, "no hold at the drive's ordinary and ring-through sites");
  // The same entrant and hairpin, but the hairpin car is on a turn that does
  // not enter the ring: the rule must not stretch to it.
  const int approach = sim.paths[12135].from;
  const float line = sim.paths[approach].len - sim.paths[12135].inTrim;
  Car c = make(sim, 1133, 1, approach, 12135, line - 5, 3.0f, 0);
  c.yaw = yawOf(sampleAt(sim.paths[approach], c.s).t);
  int ring = -1, through = -1;
  for (int n : sim.paths[sim.paths[12135].to].nexts) if (sim.turnForkPair(12135, n, 12139, hl)) ring = n;
  for (int n : sim.paths[sim.paths[12135].to].nexts) if (n != ring) through = n;
  check(ring >= 0, "the Abraj pair qualifies: entry, short ring lane, ring turn giving way to the hairpin entry");
  check(!sim.turnForkPair(12139, ring, 12135, hl), "the pair is ordered along the ring");
  if (ring >= 0) {
    Car r = make(sim, 1101, 1, ring, -1, 0.5f, 3, 0);
    sim.cars = {r, c};
    std::vector<Sim::Body> B; sim.buildBodies(B);
    Sim::Drv d{1, c.p, c.yaw, c.speed, c.path, c.s, c.nextConn, c.lat, c.hl, c.hw, c.vScale, c.T, c.id};
    check(!sim.turnForkBlocked(d, 12135, B), "a circulating car on the ring turn is not a fork (normal ring rules)");
  }
  std::printf("scope: Abraj short ring lane %d has %zu next turns (ring turn %d, other %d)\n",
              sim.paths[12135].to, sim.paths[sim.paths[12135].to].nexts.size(), ring, through);
  sim.cars.clear();
}
#endif
}  // namespace

int main(int argc, char** argv) {
  if (argc > 1 && std::string(argv[1]) == "log") {
    Setup u; u.log = true; u.exact = argc == 2;
    if (argc > 3) { u.s1110 = std::atoi(argv[2]); u.s1133 = std::atoi(argv[3]); }
    if (argc > 4) u.lead = std::atof(argv[4]);
    Result r = replay(u);
    std::printf("clear %.3f s\n", r.t);
    return 0;
  }
#ifndef TF_BASELINE
  decisions();
  scope();
  {  // Where the rule can act: short-link turn pairs whose swept bodies meet.
    Sim& s = *world()->m;
    int wide = 0, pairs = 0;
    const float hl = 2.475f, hw = 0.99f;  // 4.95 x 1.98 m
    for (int c = 0; c < int(s.paths.size()); ++c) {
      const Path& C = s.paths[c];
      if (!C.conn || s.paths[C.to].conn) continue;
      for (int n : s.paths[C.to].nexts) {
        if (s.turnForkRoom(c, n) >= 2 * hl) continue;
        for (int c2 : s.paths[n].conflicts) {
          if (c2 == c) continue;
          ++wide;
          pairs += s.turnForkMeet(c, 0, hl + Sim::kTurnForkClear, hw + Sim::kTurnForkClear, c2, 0, hl, hw);
        }
      }
    }
    std::printf("census: %d turn pairs behind links too short to stand on, %d whose swept bodies meet\n", wide, pairs);
    // The rule's own scope: two entries onto one ring, a short ring lane apart.
    int forks = 0, meet = 0;
    for (int c = 0; c < int(s.paths.size()); ++c) {
      if (!s.turnForkEntry(c)) continue;
      for (int n : s.paths[s.paths[c].to].nexts)
        for (int c2 : s.paths[n].conflicts) {
          if (!s.turnForkPair(c, n, c2, hl)) continue;
          ++forks;
          const bool m = s.turnForkMeet(c, 0, hl + Sim::kTurnForkClear, hw + Sim::kTurnForkClear, c2, 0, hl, hw);
          meet += m;
          if (m) std::printf("  fork: entry %d, ring lane %d (%.2f m free), ring turn %d gives way to entry %d\n", c, s.paths[c].to, s.turnForkRoom(c, n), n, c2);
        }
    }
    std::printf("scope: %d ring entry pairs a short ring lane apart, %d whose swept bodies meet\n", forks, meet);
    check(meet > 0 && meet < 40, "the rule acts only at a handful of ring entry pairs");
  }
#endif
  // The recorded pocket from 999 s, then a reduced reconstruction (1110,
  // 1101, 1133, 1141 only) over body sizes and 1133's arrival, +-2 m.
  Setup rec; rec.exact = true;
  Result r = replay(rec);
  std::printf("recorded: %s after %.2f s, standoff %.2f s, gap %.3f m, step %.3f m, braking %.2f m/s^2, hits %d, pass or withdrawal %d\n",
              r.t < 0 ? "held at 40 s" : "both turns clear", r.t, r.standoff, r.gap, r.step, r.braking, r.hits, r.recovery);
  int stuck = 0, runs = 0, recover = 0, unsafe = 0;
  float gap = 100, step = 0, braking = 0, worst = 0, standoff = 0;
  for (unsigned a : {0u, 1u, 2u, 3u, 4u, 5u, 7u}) for (unsigned b : {0u, 1u, 2u, 3u, 4u, 5u, 7u}) for (float lead : {-2.f, -1.f, 0.f, 1.f, 2.f}) {
    Setup u; u.s1110 = a; u.s1133 = b; u.lead = lead;
    Result g = replay(u);
    ++runs; stuck += g.t < 0; recover += g.recovery; worst = std::max(worst, g.t); standoff = std::max(standoff, g.standoff);
    gap = std::min(gap, g.gap); step = std::max(step, g.step); braking = std::max(braking, g.braking);
    unsafe += g.hits > 0 || g.gap < .25f || g.step > .3f || g.braking > 9.51f;
  }
  std::printf("grid: %d runs, %d held at 40 s, %d with a pass or withdrawal, %d unsafe, slowest clear %.2f s, longest standoff %.2f s, min gap %.3f m, max step %.3f m, max braking %.2f m/s^2\n",
              runs, stuck, recover, unsafe, worst, standoff, gap, step, braking);
#ifdef TF_BASELINE
  check(r.standoff > 3 && stuck > 0, "baseline reproduces the hold");
#else
  check(r.t > 0 && r.standoff == 0 && !r.recovery && !r.hits && r.gap > .25f && r.step < .3f && r.braking < 9.51f,
        "recorded case clears without a standoff, contact or recovery");
  check(!stuck && !unsafe && !recover && standoff == 0, "every grid case clears safely");
#endif
  std::printf("%s\n", failures ? "FAILED" : "ok");
  return failures ? 1 : 0;
}
