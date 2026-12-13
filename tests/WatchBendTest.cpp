// WatchBend (docs/WatchBend.md): BrakeWatch on two neighbouring short
// doglegs. The G 7 lane-pinch pair: the leading car's corridor swings about
// 0.8 rad across its 2.5 m connector while the follower on the parallel lane
// still faces the approach. The two-axis corridor envelope reports the
// follower; the leader's box, turned with its real lagging heading, clears
// it. Positive: the leader no longer names the follower. Adjacent negatives:
// a neighbour truly inside the turned box, stalled or rolling, still stops it.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
using namespace pearl;

namespace {
using Sim = Motion::Impl;
using Car = Sim::Car;
int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) { std::printf("FAIL %s\n", what); ++failures; }
}
Car approach(const Sim& sim, V2 mouth, unsigned style, float s, float speed, float acc, float decision, float headway,
             float scale) {
  for (int i = 0; i < int(sim.paths.size()); ++i) {
    const Path& turn = sim.paths[i];
    if (!turn.conn || len(turn.pts.front() - mouth) > .01f) continue;
    Car c;
    c.path = turn.from; c.nextConn = i; c.s = s;
    c.style = style; c.hl = carDims(style).length / 2; c.hw = carDims(style).width / 2;
    const auto sm = sampleAt(sim.paths[c.path], s);
    c.p = sm.p; c.h = sm.h; c.yaw = yawOf(sm.t);
    c.speed = speed; c.acc = acc; c.decT = decision; c.T = headway; c.vScale = scale;
    return c;
  }
  std::fprintf(stderr, "Missing connector near %.3f,%.3f\n", mouth.x, mouth.z);
  std::exit(2);
}
Sim::Drv drv(const Sim& sim, int i) {
  const Car& c = sim.cars[i];
  return {i, c.p, c.yaw, c.speed, c.path, c.s, c.nextConn, c.lat, c.hl, c.hw, c.vScale, c.T, c.id};
}
// BrakeWatch alone on top of an empty coarse result, as evalDrv calls it.
int watch(const Sim& sim, int self, float& gap) {
  std::vector<Sim::Body> B;
  sim.buildBodies(B);
  const Sim::Drv d = drv(sim, self);
  std::vector<Sim::FS> fs; float dStop; int stopConn;
  sim.walk(d.path, d.s, d.nextConn, d.lat, 48.0f, 2.0f, false, 0, 0, fs, dStop, stopConn);
  int leader = -99; float vl = 0; gap = 1e9f;
  sim.brakeWatch(d, fs, B, false, 0, 0, gap, leader, vl);
  return leader;
}
// The hard case: a fine sample on a sharp stretch whose envelope meets the
// other car while no coarse sample does.
bool envelopeOnly(const Sim& sim, int self, int other) {
  const Sim::Drv d = drv(sim, self);
  const Car& b = sim.cars[other];
  std::vector<Sim::FS> fs, fine; float dStop; int stopConn;
  sim.walk(d.path, d.s, d.nextConn, d.lat, 48.0f, 2.0f, false, 0, 0, fs, dStop, stopConn);
  sim.walk(d.path, d.s, d.nextConn, d.lat, 4.0f, Sim::kWatchStep, false, 0, 0, fine, dStop, stopConn);
  auto hit = [&](const Sim::FS& f) { return Sim::brakeWatchHit(f.p, f.t, b.p, b.yaw, b.hl, b.hw, d.hl, d.hw); };
  if (std::any_of(fs.begin(), fs.end(), hit)) return false;
  for (const Sim::FS& f : fine)
    if (sim.paths[f.path].conn && hit(f)) return true;
  return false;
}
}  // namespace

int main() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  Sim& sim = *m.m;
  sim.resetPlayer({-829.9f, -472.36f}, 56.72f * PI / 180);
  sim.ap.goal = sim.P.yaw;
  sim.spawnT = 100;
  Car c = approach(sim, {-821.216f, -480.241f}, 4, 31.582359f, 1.607772f, -2.246218f, .025f, 1.184723f, 1.027884f);
  Car q = approach(sim, {-820.071f, -477.040f}, 7, 33.672264f, 1.801610f, 2.074146f, .035f, 1.537566f, .868605f);
  c.id = 1; q.id = 2; c.waitingFor = q.id;
  sim.cars = {c, q};
  sim.publish();
  int env = 0, named = 0, tick = 0;
  bool recovery = false, snapped = false;
  std::vector<Car> snap;
  auto snapP = sim.P;
  auto snapPose = sim.pose;
  for (; tick < 12 * 120; ++tick) {
    if (envelopeOnly(sim, 1, 0)) {
      ++env;
      if (!snapped) { snap = sim.cars; snapP = sim.P; snapPose = sim.pose; snapped = true; }
    }
    float g;
    if (watch(sim, 1, g) == 0) ++named;
    m.step(1.f / 120, m.autopilot());
    for (int i : {0, 1}) recovery |= sim.cars[i].passId != 0 || sim.cars[i].backLeft > 0;
    if (sim.cars[0].path == sim.paths[c.nextConn].to && sim.cars[1].path == sim.paths[q.nextConn].to) break;
  }
  std::printf("Dogleg pair: %.3f s, envelope-only ticks %d, leader names follower %d ticks, recovery %d\n",
              (tick + 1) / 120.f, env, named, int(recovery));
  check(env > 0, "hard case: the envelope alone reports the follower on the leader's dogleg");
  check(named == 0, "leader does not brake for a follower its turned box clears");
  check(!recovery && tick < 12 * 120, "both drivers clear without a pass or withdrawal");
  if (!snapped) { std::printf("WatchBendTest FAILED\n"); return 1; }

  // Adjacent negatives at the first envelope-only pose: the follower moved
  // along and across its lane towards the leader, stalled or rolling. Any
  // body the leader's own path, swept bare at the corridor heading (its
  // heading at a crawl), truly touches must still be found by evalDrv, and
  // BrakeWatch itself must find some of them.
  int touching = 0, missed = 0, byWatch = 0;
  for (float ahead : {0.0f, 0.5f, 1.0f, 1.5f})
    for (float across = 0.2f; across <= 1.61f; across += 0.2f)
      for (float v : {0.0f, 1.0f}) {
        sim.cars = snap; sim.P = snapP; sim.pose = snapPose;
        Car& f = sim.cars[0];
        const Car& l = sim.cars[1];
        const auto at = sampleAt(sim.paths[f.path], f.s + ahead);
        f.s += ahead; f.h = at.h; f.yaw = yawOf(at.t); f.speed = v;
        const V2 side = perp(at.t) * (dot(l.p - at.p, perp(at.t)) > 0 ? 1.0f : -1.0f);
        f.p = at.p + side * across;
        if (sim.sweepClear(1, f.p, f.yaw, f.hl, f.hw, 0.0f, 0.125f)) continue;
        ++touching;
        std::vector<Sim::Body> B;
        sim.buildBodies(B);
        const Sim::DrvOut o = sim.evalDrv(drv(sim, 1), B, false, 0, 0);
        float g;
        const bool watched = watch(sim, 1, g) == 0;
        byWatch += watched;
        missed += o.leader != 0;
        if (o.leader != 0 || watched)
          std::printf("  touching follower +%.1f m, %.1f m across, %.0f m/s: evalDrv leader %d gap %.2f, BrakeWatch %s\n",
                      ahead, across, v, o.leader, o.gap, watched ? "names it" : "-");
      }
  std::printf("Touching neighbours %d, found by BrakeWatch %d, missed %d\n", touching, byWatch, missed);
  check(touching > 0 && !missed, "every neighbour the turned body touches is found");
  check(byWatch > 0, "BrakeWatch still finds a touching neighbour the coarse scan misses");

  // Leader at a crawl: its heading follows the corridor, so the box turns fully.
  sim.cars = snap; sim.P = snapP; sim.pose = snapPose;
  sim.cars[1].speed = 0;
  float g;
  const int crawl = watch(sim, 1, g);
  std::printf("  leader at a crawl: BrakeWatch leader %d gap %.2f\n", crawl, g);
  std::printf(failures ? "WatchBendTest FAILED\n" : "WatchBendTest passed\n");
  return failures ? 1 : 0;
}
