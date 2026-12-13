// Replay the two approaches before the G 7 standstill and the key 6 seed
// 3201 gateway diverge. See docs/LanePinch.md. -DLP_BASELINE builds against
// a Motion.cpp without the pinchGhostBody hook and expects the diverge hold.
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

// Gateway diverge, key 6 seed 3201 at 1,248 s (023728e, Linux -O3, 120 Hz).
// Car 1390 on lane 4557 bears right over 8259 onto the single exit lane
// 1179, across lane 4558. Car 1257 runs 3 m behind on 4558 towards 8263.
// The bend's look-ahead ghost pointed straight on, so 1257 saw nothing
// until 1390's body was in its lane; 1390 braked for 1257's ghost and
// both stopped across each other at 1,250.35 s. Fields as in the dump:
// id path next s speed acc yaw lat latTarget hl hw vScale T height x z
// decT waitingFor idle passId stoppedFor giveWay.
const char* kDiverge[] = {
    "1505 760 6579 495.8171 18.22288 0.000120 1.22498 0.000000 0.000000 2.400000 0.925000 0.820040 1.56533 -6.0042 -1250.81628 -216.107010 0.038333 0 0.000000 0 0.000000 0.000000",
    "1510 428 6519 12.3386 8.02563 -0.629588 -1.49026 0.000000 0.000000 2.450000 0.925000 0.949653 1.13423 0.0000 -1319.35742 -234.563614 0.035000 1524 0.000000 0 0.000000 0.000000",
    "1523 760 6579 433.7948 19.49802 0.056736 1.35616 0.000000 0.000000 2.450000 0.925000 0.882989 1.68863 -6.1000 -1309.94482 -197.501175 0.011667 0 0.000000 0 0.000000 0.000000",
    "1257 3574 6139 40.5307 9.27118 0.204541 0.33745 0.000000 0.000000 2.450000 0.925000 0.880455 1.27420 0.0000 -1266.81506 -158.459457 0.056667 0 0.000000 0 0.000000 0.000000",
    "1390 3573 6138 42.2758 8.65878 -0.593179 0.31402 0.000000 0.000000 1.950000 0.850000 0.897196 1.57201 0.0000 -1268.87341 -163.132446 0.035000 0 0.000000 0 0.000000 0.000000",
    "1490 6123 -1 1.8450 7.63660 -1.865975 1.69370 0.000000 0.000000 2.650000 0.975000 1.049403 1.20912 0.0000 -1323.98389 -121.834305 0.043333 0 0.000000 0 0.000000 0.000000",
    "1519 1179 8264 12.8479 8.24678 1.658367 0.64619 0.000000 0.000000 1.950000 0.850000 1.026047 1.13425 0.0000 -1258.91357 -185.457458 0.036667 0 0.000000 0 0.000000 0.000000",
};
Car parseRow(const char* line) {
  Car c; unsigned id, wf, pass; float x, z;
  std::sscanf(line, "%u %d %d %f %f %f %f %f %f %f %f %f %f %f %f %f %f %u %f %u %f %f", &id, &c.path, &c.nextConn, &c.s,
              &c.speed, &c.acc, &c.yaw, &c.lat, &c.latTarget, &c.hl, &c.hw, &c.vScale, &c.T, &c.h, &x, &z, &c.decT, &wf,
              &c.idle, &pass, &c.stoppedFor, &c.giveWay);
  c.id = id; c.waitingFor = wf; c.passId = pass; c.p = {x, z};
  for (uint32_t st = 0; st < kCarStyles; ++st) {
    const CarDims cd = carDims(st);
    if (std::fabs(cd.length * .5f - c.hl) < 1e-3f && std::fabs(cd.width * .5f - c.hw) < 1e-3f) c.style = st;
  }
  return c;
}
float bodyOverlap(const Car& a, const Car& b) {
  V2 n; float d;
  return satObb(mkObb(a.p, a.yaw, a.hl, a.hw), mkObb(b.p, b.yaw, b.hl, b.hw), n, d) ? d : 0.0f;
}
struct Diverge { float hold = 0, overlap = 0, braking = 0, gain = 0, jump = 0, out1390 = -1, out1257 = -1; bool recovery = false; };

// Replays the seven recorded cars with the Cruiser on autopilot from its
// recorded pose. shift moves 1257 along its lane, dv changes its speed.
Diverge divergeReplay(float shift, float dv) {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  m.setTrafficDensity(0);
  m.setSeed(3201);
  Sim& s = *m.m;
  check(s.paths[8259].from == 4557 && s.paths[8263].from == 4558 && s.paths[8259].to == 1179 &&
        s.paths[8263].to == 4561 && s.paths[4557].edge == s.paths[4558].edge && !s.paths[8259].tight &&
        !s.paths[8259].ring, "diverge topology changed");
  s.resetPlayer({-1283.95f, -132.98f}, 50.07f * PI / 180);
  s.P.u = 30.93f / 3.6f;
  s.ap.goal = s.P.yaw;
  s.spawnT = 1e9f;
  s.cars.clear();
  for (const char* l : kDiverge) {
    Car c = parseRow(l);
    if (c.id == 1257 && (shift != 0 || dv != 0)) {
      c.s += shift; c.speed += dv;
      const auto at = sampleAt(s.paths[c.path], c.s);
      c.p = at.p; c.yaw = yawOf(at.t); c.h = at.h;
    }
    s.nextId = std::max(s.nextId, c.id + 1);
    s.cars.push_back(c);
  }
  s.publish();
  Diverge r;
  const float dt = 1.f / 120;
  std::unordered_map<uint32_t, V2> last;
  std::unordered_map<uint32_t, float> lastV;
  float held = 0;
  for (int k = 0; k < 20 * 120; ++k) {
    m.step(dt, m.autopilot());
    const float t = (k + 1) * dt;
    const Car *a = nullptr, *b = nullptr;
    for (const Car& c : s.cars) {
      if (last.count(c.id)) {
        r.gain = std::max(r.gain, (c.speed - lastV[c.id]) / dt);
        r.braking = std::max(r.braking, (lastV[c.id] - c.speed) / dt);
        r.jump = std::max(r.jump, len(c.p - last[c.id]) - std::max(c.speed, lastV[c.id]) * dt - 0.02f);
      }
      last[c.id] = c.p; lastV[c.id] = c.speed;
      for (const Car& q : s.cars) if (q.id < c.id && len(q.p - c.p) < 8) r.overlap = std::max(r.overlap, bodyOverlap(c, q));
      if (c.id == 1390) a = &c;
      if (c.id == 1257) b = &c;
    }
    if (a && b) {
      r.recovery |= a->passId || b->passId || a->backLeft > 0 || b->backLeft > 0;
      // Time on an exit lane. A shifted 1257 may draw its other turn.
      auto out = [&](const Car* c) { return !s.paths[c->path].conn && c->path != 3573 && c->path != 3574 &&
                                            c->path != 4557 && c->path != 4558; };
      if (r.out1390 < 0 && out(a)) r.out1390 = t;
      if (r.out1257 < 0 && out(b)) r.out1257 = t;
      const bool mutual = a->speed < .05f && b->speed < .05f && a->waitingFor == b->id && b->waitingFor == a->id;
      held = mutual ? held + dt : 0;
      r.hold = std::max(r.hold, held);
    }
  }
  return r;
}

void diverge() {
  const Diverge r = divergeReplay(0, 0);
  std::printf("Diverge replay: mutual hold %.2f s, 1390 exits at %.3f s, 1257 exits at %.3f s, overlap %.4f m, "
              "braking %.2f m/s^2, gain %.2f m/s^2, jump %.4f m, recovery %d\n",
              r.hold, r.out1390, r.out1257, r.overlap, r.braking, r.gain, r.jump, int(r.recovery));
  check(r.overlap < .02f && r.braking < 9.6f && r.gain < 2.25f && r.jump < .01f, "diverge: no overlap, hard stop, surge or jump");
#ifdef LP_BASELINE
  check(r.hold > 5, "baseline should reproduce the mutual hold");
#else
  check(r.hold < .5f, "diverge: no mutual hold");
  check(r.out1390 > 0 && r.out1390 < 3 && r.out1257 > 0 && r.out1257 < 6, "diverge: both reach their exits");
  check(!r.recovery, "diverge: clear without a pass or withdrawal");
  int bad = 0;
  for (float shift : {-1.5f, -.75f, .75f})
    for (float dv : {-1.f, 0.f, 1.f}) {
      const Diverge g = divergeReplay(shift, dv);
      const bool ok = g.hold < .5f && g.overlap < .02f && g.braking < 9.6f && g.gain < 2.25f && g.jump < .01f &&
                      g.out1390 > 0 && g.out1257 > 0;
      bad += !ok;
      std::printf("  1257 %+.2f m %+.0f m/s: hold %.2f s, exits %.2f / %.2f s, overlap %.4f m, braking %.2f m/s^2\n", shift, dv,
                  g.hold, g.out1390, g.out1257, g.overlap, g.braking);
    }
  check(!bad, "diverge variations: no hold, overlap, surge or jump");
#endif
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
  diverge();
  std::printf(failures ? "LanePinchTest FAILED\n" : "LanePinchTest passed\n");
  return failures ? 1 : 0;
}
