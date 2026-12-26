// Three ticks before the short ring link. See docs/InsideTurn.md.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#define main queueRecoveryMain
#include "QueueRecoveryTest.cpp"  // independent rectangles and midpoints
#undef main

namespace {
using Sim = Motion::Impl;
using Car = Sim::Car;
int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) { std::printf("FAIL %s\n", what); ++failures; }
}

int arc(const Sim& sim, V2 point, float s) {
  for (int i = 0; i < int(sim.paths.size()); ++i) {
    const auto& t = sim.paths[i];
    if (t.conn && sim.paths[t.to].ring && t.len > s && len(sampleAt(t, s).p - point) < .002f) return i;
  }
  std::fprintf(stderr, "Missing ring arc at %.3f,%.3f\n", point.x, point.z);
  std::exit(2);
}

void approach(Sim& sim) {
  sim.resetPlayer({1202.65393f, 79.144577f}, 1.69638789f);
  auto& p = sim.P;
  p.u = 7.99667788f; p.v = -.231464073f; p.r = -.241436228f;
  p.steer = -.0939963758f; p.thr = .107218832f; p.brk = .0860846341f;
  p.rpm = 1786.26746f; p.gear = 3; p.aLong = .243704662f; p.aLat = -1.90959394f;
  sim.updatePose();
  sim.ap = {};
  sim.ap.goal = 1.3463378f; sim.ap.ringCount = 3;
  sim.ap.next = sim.ap.lastPath = arc(sim, {1200.7903f, 78.5599f}, 0);
  sim.ap.ringEdge = sim.paths[sim.paths[sim.ap.next].from].edge;
  sim.ap.travel.detour = 18;
  sim.spawnT = 1e9f;
  sim.rng.s = 11445243451658393808ULL;  // original exit draw
  sim.cars.clear();
  auto add = [&](unsigned id, unsigned style, V2 pos, float s, float yaw, float speed,
                 float acc, float decision, float scale, float headway) {
    Car c;
    c.id = id; c.style = style; c.path = arc(sim, pos, s); c.s = s;
    c.p = sampleAt(sim.paths[c.path], s).p; c.yaw = yaw;
    c.hl = carDims(style).length / 2; c.hw = carDims(style).width / 2;
    c.speed = speed; c.acc = acc; c.decT = decision; c.vScale = scale; c.T = headway;
    sim.cars.push_back(c);
  };
  add(41, 4, {1200.88635f, 75.1293488f}, 3.63358378f, 1.76533222f, 7.73578596f,
      .200045973f, .0250000022f, .971693695f, 1.45521045f);
  // One follower entering the ring and one circulating, with new IDs.
  add(12, 0, {1178.0863f, 37.9680595f}, 3.9889617f, -2.83380556f, 4.23602009f,
      .683422565f, .0100000044f, 1.02131414f, 1.465927f);
  add(85, 4, {1176.59387f, 60.8410492f}, 3.47432065f, 2.70587611f, 7.71782875f,
      -.648922741f, .0716666654f, .911751568f, 1.60225701f);
  sim.cars[1].waitingFor = sim.cars[0].id;
  sim.cars[2].waitingFor = Sim::kPlayerPass;
  sim.publish();
}

void choices(Motion& m) {
  auto& sim = *m.m;
  approach(sim);
  const int outer = sim.paths[sim.ap.next].to;
  for (int i = 0; i < 2; ++i) m.step(1.f / 120, m.autopilot());
  m.autopilot();
  // As in advance(), the path and speed have advanced to the new
  // link, while the body still has its last position and heading.
  Car c = sim.cars.front();
  const Path& incoming = sim.paths[c.path];
  c.path = incoming.to;
  c.s = incoming.outTrim + c.s + c.speed / 120 - incoming.len;
  c.decT -= 1.f / 120;
  c.speed += c.acc / 120;
  int through = -1, exit = -1;
  for (int n : sim.paths[c.path].nexts) (sim.paths[n].ring ? through : exit) = n;
  if (through < 0 || exit < 0) { check(false, "missing ring fork"); return; }
  c.nextConn = exit;
  auto choice = [&](Car test) {
    sim.chooseClearTurn(test);
    return test.nextConn;
  };
  check(choice(c) == through, "a braking Cruiser can still occupy the exit sweep");
  Car slow = c;
  slow.speed = 3;
  check(choice(slow) == exit, "a slow driver can still stop clear");
  Car staying = c;
  staying.nextConn = through;
  check(choice(staying) == through, "free circulation");
  // An obstruction on the alternative must still veto that route.
  Car blocker = c;
  blocker.id = 71; blocker.path = sim.paths[through].to; blocker.nextConn = -1;
  blocker.s = sim.paths[through].outTrim + 2.5f; blocker.speed = blocker.acc = 0;
  const auto at = sampleAt(sim.paths[blocker.path], blocker.s);
  blocker.p = at.p; blocker.yaw = yawOf(at.t);
  check(sim.forecastOverlap(staying, blocker, staying.acc, Sim::Forecast::Turn), "alternative really is blocked");
  sim.cars.push_back(blocker);
  check(choice(c) == exit, "never force a blocked alternative");
  sim.cars.pop_back();
  for (auto& a : sim.pilotSweep) a.h += 4;
  check(choice(c) == exit, "different deck");
  sim.pilotSweep.clear();
  check(choice(c) == exit, "manual driving");
  // Move the starting pose past the turning nose on the same ring.
  const auto ahead = sampleAt(sim.paths[outer], 6);
  sim.P.p = ahead.p; sim.P.yaw = yawOf(ahead.t);
  sim.updatePose();
  m.autopilot();
  check(!sim.pilotSweep.empty() && choice(c) == exit, "Cruiser already past");
}

void replay(Motion& m, float delta, bool arriving=false) {
  auto& sim = *m.m;
  approach(sim);
  sim.P.u += delta;
  sim.updatePose();
  const auto initial = m.traffic();
  const int link = sim.paths[sim.cars[0].path].to;
  const int outer = sim.paths[sim.ap.next].to;
  if(arriving) {
    // Browser, key 9 / 12345 at 1022.95 s. The outer car is still
    // completing the preceding arc when the inside driver draws an exit.
    const int lane=sim.paths[sim.ap.next].from;
    int incoming=-1;
    for(size_t i=0;i<sim.paths.size();++i)
      if(sim.paths[i].conn && sim.paths[i].ring && sim.paths[i].to==lane)incoming=int(i);
    if(incoming<0){check(false,"missing outer feed");return;}
    sim.ap.next=sim.ap.lastPath=incoming;
    sim.ap.ringEdge=sim.paths[sim.paths[incoming].from].edge;
    sim.ap.ringCount=2;
    sim.P.p={1200.14f,78.738f};sim.P.yaw=1.7816f;
    sim.P.u=7.77f+delta;
    sim.updatePose();
  }
  int through = -1;
  for (int n : sim.paths[link].nexts) if (sim.paths[n].ring) through = n;
  if (through < 0) { check(false, "missing continuation"); return; }
  const auto rng = sim.rng;
  const int exit = sim.chooseRandom(link);
  const auto drawn = sim.rng;
  sim.rng = rng;
  check(!sim.paths[exit].ring, "recorded draw takes the exit");
  float gap = 100, step = 0, minSpeed = 100, brake = 0;
  bool stunned = false;
  for (int i = 1; i <= 4 * 120; ++i) {
    const auto before = m.traffic();
    const Pose player = m.player();
    m.step(1.f / 120, m.autopilot());
    const auto& after = m.traffic();
    if (i == 3) {
      check(sim.cars[0].path == link && sim.cars[0].nextConn == through, "decline the unsafe exit at lane entry");
      check(sim.rng.s == drawn.s, "no extra route draw");
    }
    if (after.size() != initial.size()) { check(false, "lost a driver"); return; }
    minSpeed = std::min(minSpeed, m.player().speed);
    step = std::max(step, length(m.player().p - player.p));
    for (size_t j = 0; j < after.size(); ++j) {
      const auto& a = after[j];
      if (a.id != initial[j].id) { check(false, "replaced a driver"); return; }
      stunned |= sim.cars[j].stun > 0;
      minSpeed = std::min(minSpeed, a.pose.speed);
      step = std::max(step, length(a.pose.p - before[j].pose.p));
      brake = std::max(brake, 120 * (before[j].pose.speed - a.pose.speed));
      auto measure = [&](const Pose& old, const Pose& now, CarDims dims) {
        gap = std::min({gap, separation(a.pose, carDims(a.style), now, dims),
                        separation(midpoint(before[j].pose, a.pose), carDims(a.style), midpoint(old, now), dims)});
      };
      measure(player, m.player(), {4.95f, 1.98f});
      for (size_t k = j + 1; k < after.size(); ++k)
        measure(before[k].pose, after[k].pose, carDims(after[k].style));
    }
  }
  std::printf("Cruiser %+.2f m/s, travel %.2f m, gap %.4f m, step %.4f m, min speed %.3f m/s, peak AI brake %.3f m/s^2, hits %d\n",
              delta, m.telemetry().odometer, gap, step, minSpeed, brake, m.telemetry().hits);
  check(sim.ap.path == outer && sim.cars[0].path == sim.paths[through].to, "both reach parallel lanes");
  check(!m.telemetry().hits && !stunned && gap > .25f, "clear of contact and proximity stop");
  check(step < .15f && minSpeed > 1 && brake < 9.6f && m.telemetry().odometer > 25, "continuous progress");
}
}  // namespace

int main() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  choices(m);
  for (float delta : {0.f, -.5f, .5f}) {
    replay(m, delta);
    replay(m, delta, true);
  }
  return failures ? 1 : 0;
}
