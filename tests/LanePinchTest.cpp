// Replay the two approaches before the G 7 standstill. See docs/LanePinch.md.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#define main queueRecoveryMain
#include "QueueRecoveryTest.cpp"  // independent box separation and interpolation
#undef main

namespace {
using Sim = Motion::Impl;
using Car = Sim::Car;
int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) { std::printf("FAIL %s\n", what); ++failures; }
}

// Locate the paired doglegs by their mouths, independent of path numbering.
Car approach(const Sim& sim, V2 mouth, unsigned style, float s, float speed,
             float acc, float decision, float headway, float scale) {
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

void decisions(Motion& m, Car c, Car q) {
  auto& sim = *m.m;
  // First mutual brake. The neighbour's centre is on the bend and
  // its body still faces nearly along the approach due to heading lag.
  auto place = [&](Car& a, float s, float speed) {
    const auto sm = sampleAt(sim.paths[a.path], s);
    a.s = s; a.speed = speed; a.p = sm.p; a.h = sm.h; a.yaw = yawOf(sm.t);
  };
  place(c, 32.330952f, 1.036129f);
  c.decT = .05f;
  q.path = q.nextConn; q.nextConn = -1;
  place(q, .441887f, 2.424221f);
  q.yaw = 1.611446f; q.acc = -Sim::kPairBrake; q.decT = .026667f;
  q.waitingFor = c.id; q.gapDbg = 0;
  sim.cars = {c, q};
  sim.publish();
  m.autopilot();
  auto brakes = [&](Car a, Car b, int leader = 1) {
    sim.cars = {a, b};
    Sim::DrvOut o;
    o.leader = leader; o.gap = 3; o.acc = -.15f;
    sim.brakeForPair(0, o);
    check((o.acc == -.15f && o.leader == leader && o.gap == 3) ||
          (o.acc == -Sim::kPairBrake && o.leader == 1 && o.gap == 0), "intact driver decision");
    return o.acc == -Sim::kPairBrake && o.leader == 1 && o.gap == 0;
  };
  check(brakes(c, q), "stop before closing the withdrawal space");
  check(!brakes(c, q, -99), "no extra brake in free flow");
  Car b = q;
  b.waitingFor = 0;
  check(!brakes(c, b), "no reciprocal wait");
  b = q; b.backLeft = 1;
  check(!brakes(c, b), "withdrawing neighbour");
  b = q; b.speed = 7;
  check(!brakes(c, b), "neighbour clears the bend before stopping");
  b = q; b.acc = 0;
  check(!brakes(c, b), "neighbour already moving away");
  Car a = c;
  place(a, c.s - 1, c.speed);
  check(!brakes(a, q), "same bend with another metre of room");
  auto& other = sim.paths[q.path];
  other.tight = false;
  check(!brakes(c, q), "gentle neighbour connector");
  other.tight = true;
  const int destination = other.to;
  other.to = sim.paths[c.nextConn].to;
  check(!brakes(c, q), "ordinary merge");
  other.to = destination;
  const auto heights = other.h;
  for (float& h : other.h) h += 3;
  b = q; b.h += 3;
  check(!brakes(c, b), "separate decks");
  other.h = heights;
  sim.pilotSweep.clear();
  sim.ap = {};
  sim.ap.goal = sim.P.yaw;
}

void replay(Motion& m, Car c, Car q) {
  auto& sim = *m.m;
  sim.cars = {c, q};
  sim.publish();
  float gap = 100, braking = 0, step = 0;
  bool recovery = false;
  int tick = 0;
  for (; tick < 12 * 120; ++tick) {
    const auto before = m.traffic();
    m.step(1.f / 120, m.autopilot());
    const auto& after = m.traffic();
    if (after.size() != 2 || after[0].id != c.id || after[1].id != q.id) {
      check(false, "lost or replaced a driver"); return;
    }
    for (int i : {0, 1}) {
      recovery |= sim.cars[i].passId != 0 || sim.cars[i].backLeft > 0;
      step = std::max(step, length(after[i].pose.p - before[i].pose.p));
      braking = std::max(braking, 120 * (before[i].pose.speed - after[i].pose.speed));
    }
    gap = std::min({gap, separation(after[0].pose, carDims(c.style), after[1].pose, carDims(q.style)),
                    separation(midpoint(before[0].pose, after[0].pose), carDims(c.style),
                               midpoint(before[1].pose, after[1].pose), carDims(q.style))});
    if (sim.cars[0].path == sim.paths[c.nextConn].to && sim.cars[1].path == sim.paths[q.nextConn].to) break;
  }
  std::printf("Lane pinch, %.3f s, gap %.4f m, step %.4f m, braking %.3f m/s^2, hits %d\n",
              std::min(tick + 1, 12 * 120) / 120.f, gap, step, braking, m.telemetry().hits);
  check(tick < 12 * 120, "both drivers must reach their exits");
  check(!recovery, "clear without a pass or withdrawal");
  check(gap > .25f && step < .3f && braking < 9.6f && !m.telemetry().hits, "continuous safe clearance");
}
}  // namespace

int main() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  auto& sim = *m.m;
  sim.resetPlayer({-829.9f, -472.36f}, 56.72f * PI / 180);
  sim.ap.goal = sim.P.yaw;
  sim.spawnT = 100;
  Car c = approach(sim, {-821.216f, -480.241f}, 4, 31.582359f, 1.607772f, -2.246218f, .025f, 1.184723f, 1.027884f);
  Car q = approach(sim, {-820.071f, -477.040f}, 7, 33.672264f, 1.801610f, 2.074146f, .035f, 1.537566f, .868605f);
  c.id = 1; q.id = 2; c.waitingFor = q.id;
  decisions(m, c, q);
  replay(m, c, q);
  return failures ? 1 : 0;
}
