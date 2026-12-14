// Captured three-way standstill by the Floresta water bridge. See docs/BridgeWait.md.
// Linux capture on 864b553, check-noseclear key 4 seed 2011, 602.100 s: car 738
// has just reached the 4.9 m bridge lane 773 at 6.4 m/s and drawn the left turn
// 7278 whose arc car 759 (standing on 772 for its own left turn 7282) already
// crosses; the hands-free Cruiser follows 738 off 775. Without the fix the three
// stood from 602.8 s to the end of the 930 s run.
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
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) ++failures;
}

// state id,path,next,s,speed,acc,yaw,lat,latTarget,hl,hw,vScale,T,h,x,z,decT,waitingFor,idle,passId,stoppedFor,giveWay,
// then the car[] and extra rows: yield, leader (index in this table, -1 Cruiser, -99 none), why, gap, backLeft, stun, braking
struct Row {
  uint32_t id; int path, next; float s, speed, acc, yaw, lat, latT, hl, hw, vScale, T, h, px, pz, decT; uint32_t wait; float idle;
  uint32_t pass; float stopped, give; int yield, leader, why; float gap, back, stun; int braking;
};
const Row kRows[] = {
  {759,772,7282,2.4109f,0.00000f,-9.500000f,2.65608f,0.000000f,0.000000f,2.400000f,0.925000f,1.005285f,1.65983f,0.0000f,1288.18433f,201.445633f,0.033333f,738u,2.999998f,0u,3.475018f,0.000000f, 1,5,5,1.0f,0.000000f,0.00000f,1},
  {746,11589,-1,2.1936f,4.60427f,0.004410f,-1.07635f,0.000000f,0.000000f,2.650000f,0.975000f,0.822584f,1.57890f,0.0000f,1338.63538f,171.675858f,0.073333f,0u,0.000000f,0u,0.000000f,0.000000f, 0,-99,0,1000000000.0f,0.000000f,0.00000f,0},
  {772,11557,-1,8.0185f,3.45605f,1.031291f,2.74292f,0.000000f,0.000000f,1.950000f,0.850000f,0.995592f,1.47294f,0.0000f,1328.35889f,134.756683f,0.063333f,763u,0.000000f,0u,0.000000f,0.000000f, 0,9,0,15.0f,0.000000f,0.00000f,0},
  {776,5360,-1,14.8497f,0.00000f,-0.016565f,-2.00100f,0.000000f,0.000000f,2.100000f,0.900000f,0.883626f,1.11933f,0.0000f,1262.73315f,181.558716f,0.003333f,0u,1.550000f,0u,0.000000f,0.000000f, 0,-99,0,1000000000.0f,0.000000f,0.00000f,0},
  {752,5372,7304,63.4581f,4.51568f,0.565725f,3.11987f,0.000000f,0.000000f,2.475000f,0.990000f,0.863139f,1.56845f,0.0000f,1350.96118f,234.735519f,0.038333f,0u,0.000000f,0u,0.000000f,0.000000f, 0,-99,0,1000000000.0f,0.000000f,0.00000f,0},
  {738,773,7278,1.3928f,6.39900f,-9.500000f,-0.49122f,0.000000f,0.000000f,2.600000f,1.000000f,0.917812f,1.37893f,0.0000f,1291.44092f,200.974869f,0.051667f,759u,0.000000f,0u,0.000000f,0.000000f, 0,0,0,3.0f,0.000000f,0.00000f,1},
  {750,4498,-1,25.6122f,0.01526f,-0.013198f,1.04692f,0.000000f,0.000000f,2.400000f,0.925000f,0.940111f,1.52498f,0.0000f,1297.17188f,160.302414f,0.050000f,0u,2.549999f,0u,0.000000f,0.000000f, 0,-99,0,1000000000.0f,0.000000f,0.00000f,0},
  {758,2875,11592,16.4372f,4.82264f,-0.069717f,0.92303f,0.000000f,0.000000f,1.950000f,0.850000f,0.899186f,1.51092f,0.0000f,1304.70251f,194.167923f,0.035000f,0u,0.000000f,0u,0.000000f,0.000000f, 1,1,9,35.0f,0.000000f,0.00000f,0},
  {770,774,7287,12.5285f,0.71929f,0.175121f,2.61930f,0.000000f,0.000000f,2.400000f,0.925000f,0.994776f,1.56204f,0.0000f,1295.62659f,214.561462f,0.063333f,756u,0.000000f,0u,0.000000f,0.000000f, 0,11,0,3.0f,0.000000f,0.00000f,0},
  {763,11561,-1,1.3809f,4.86538f,0.118906f,-1.80108f,0.000000f,0.000000f,1.950000f,0.850000f,0.986052f,1.42214f,0.0000f,1339.19629f,148.463333f,0.055000f,746u,0.000000f,0u,0.000000f,0.000000f, 0,1,0,23.0f,0.000000f,0.00000f,0},
  {748,778,7299,21.4165f,8.84531f,1.695414f,2.61437f,0.000000f,0.000000f,2.600000f,1.000000f,0.904105f,1.61284f,0.0000f,1317.86475f,253.039230f,0.006667f,0u,0.000000f,0u,0.000000f,0.000000f, 0,-99,0,1000000000.0f,0.000000f,0.00000f,0},
  {756,7288,-1,0.2186f,2.48248f,2.049555f,2.65728f,0.000000f,0.000000f,2.600000f,1.000000f,0.883983f,1.64005f,0.0000f,1299.98584f,222.162384f,0.061667f,0u,0.000000f,0u,0.000000f,0.000000f, 0,-99,0,1000000000.0f,0.000000f,0.00000f,0},
};
// event 4 602.100 1298.25 0.00 212.90 -29.92 18.23 (km/h) held=0.0
constexpr V2 kPlayer{1298.25f, 212.90f};
constexpr float kPlayerYaw = -29.92f * PI / 180, kPlayerU = 18.23f / 3.6f;

// Paths by measured endpoints, not graph numbers.
int pathAt(const Sim& sim, V2 a, V2 b, bool conn) {
  for (int i = 0; i < int(sim.paths.size()); ++i) {
    const auto& p = sim.paths[i];
    if (p.conn == conn && len(p.pts.front() - a) < .02f && len(p.pts.back() - b) < .02f) return i;
  }
  std::fprintf(stderr, "Missing measured path %.2f,%.2f\n", a.x, a.z);
  std::exit(2);
}
struct Graph { int lane772, lane773, lane775, turn7278, turn7282, turn7283; };
Graph graph(const Sim& sim) {
  Graph g;
  g.lane772 = pathAt(sim, {1287.06f, 199.31f}, {1289.35f, 203.65f}, false);
  g.lane773 = pathAt(sim, {1292.09f, 202.21f}, {1289.80f, 197.87f}, false);
  g.lane775 = pathAt(sim, {1306.03f, 226.43f}, {1292.06f, 202.16f}, false);
  g.turn7278 = pathAt(sim, {1290.83f, 199.82f}, {1281.56f, 200.80f}, true);
  g.turn7282 = pathAt(sim, {1288.32f, 201.70f}, {1297.44f, 199.66f}, true);
  g.turn7283 = pathAt(sim, {1292.46f, 202.85f}, {1291.72f, 201.50f}, true);
  return g;
}
int remap(const Sim& sim, const Graph& g, int path) {
  switch (path) {
    case 772: return g.lane772; case 773: return g.lane773; case 775: return g.lane775;
    case 7278: return g.turn7278; case 7282: return g.turn7282; case 7283: return g.turn7283;
    default: return path < int(sim.paths.size()) ? path : -1;
  }
}
int index(const Sim& sim, uint32_t id) {
  for (int i = 0; i < int(sim.cars.size()); ++i) if (sim.cars[i].id == id) return i;
  return -1;
}

// Restore the captured frame. 738's turn choice on arrival (advance ->
// chooseTrafficTurn -> chooseClearTurn) is replayed by asking chooseClearTurn
// once on the captured draw, as the drive loop did at 602.1 s.
void scene(Motion& m, const Graph& g, bool choose = true) {
  auto& sim = *m.m;
  sim.ap = {};
  sim.pilotSweep.clear();
  sim.resetPlayer(kPlayer, kPlayerYaw);
  sim.P.u = kPlayerU;
  sim.spawnT = 1e9f;
  sim.cars.clear();
  for (const Row& r : kRows) {
    Car c;
    c.id = r.id; c.path = remap(sim, g, r.path); c.nextConn = r.next < 0 ? -1 : remap(sim, g, r.next); c.s = r.s;
    c.speed = r.speed; c.acc = r.acc; c.yaw = r.yaw; c.lat = r.lat; c.latTarget = r.latT; c.hl = r.hl; c.hw = r.hw;
    c.vScale = r.vScale; c.T = r.T; c.h = r.h; c.p = {r.px, r.pz}; c.decT = r.decT; c.waitingFor = r.wait;
    c.idle = r.idle; c.passId = r.pass; c.stoppedFor = r.stopped; c.giveWay = r.give;
    c.yielding = r.yield; c.leaderDbg = r.leader; c.why = r.why; c.gapDbg = r.gap; c.backLeft = r.back; c.stun = r.stun;
    c.braking = r.braking;
    const auto sm = sampleAt(sim.paths[c.path], c.s);
    if (len(sm.p - c.p) > .01f) { std::fprintf(stderr, "car %u is off its captured path\n", c.id); std::exit(2); }
    sim.cars.push_back(c);
  }
  if (choose) sim.chooseClearTurn(sim.cars[index(sim, 738)]);
  sim.publish();
  m.autopilot();
}

// 738 asked about 7278 with 759 changed by `change`.
// arcOnly: the arc test alone, without the short-link class gate.
template <class F> bool held(Motion& m, const Graph& g, F change, bool arcOnly = false) {
  auto& sim = *m.m;
  scene(m, g, false);
  change(sim);
  Car test = sim.cars[index(sim, 738)];
  test.nextConn = g.turn7278;
  return arcOnly ? sim.bridgeWaitArcCrossed(test, false) : sim.bridgeWaitArcHeld(test);
}

void decisions(Motion& m, const Graph& g) {
  auto& sim = *m.m;
  scene(m, g, false);
  check(sim.cars[index(sim, 738)].nextConn == g.turn7278, "captured draw: 738 turns left on 7278");
#ifndef BRIDGEWAIT_CONTROL
  auto none = [](Sim&) {};
  check(held(m, g, none), "759 standing across 7278 holds the turn");
  auto shift = [&](float ds) {
    return [=](Sim& s) {
      Car& q = s.cars[index(s, 759)];
      // along 759's own path, into its turn when past the lane end
      std::vector<Sim::FS> fs; float dS; int sC;
      s.walk(q.path, q.s, q.nextConn, q.lat, ds + .01f, .01f, false, 0, 0, fs, dS, sC);
      q.p = fs.back().p; q.yaw = yawOf(fs.back().t);
    };
  };
  // Exact edge: the first forward shift (0.01 m steps) that clears the arc,
  // then an independent measurement of the 0.15 m margin at that shift.
  float edge = -1;
  for (float ds = 0; ds < 3 && edge < 0; ds += .01f) if (!held(m, g, shift(ds))) edge = ds;
  std::printf("     759 clears 7278 after %.2f m forward\n", edge);
  check(edge > .05f && edge < 2.5f && held(m, g, shift(edge - .01f)), "spatial edge: held 0.01 m before, clear at the edge");
  {
    scene(m, g, false); shift(edge)(sim);
    const Car& q = sim.cars[index(sim, 759)];
    Car t = sim.cars[index(sim, 738)]; t.nextConn = g.turn7278;
    std::vector<Sim::FS> fs; float dS; int sC;
    sim.walk(t.path, t.s, t.nextConn, t.lat, 30, .05f, false, 0, 0, fs, dS, sC);
    float sep = 100;
    for (const auto& f : fs) sep = std::min(sep, separation(Pose{{f.p.x, 0, f.p.z}, yawOf(f.t), 0}, CarDims{2 * t.hl, 2 * t.hw},
                                                           Pose{{q.p.x, 0, q.p.z}, q.yaw, 0}, CarDims{2 * q.hl, 2 * q.hw}));
    std::printf("     independent arc-to-body gap at the edge %.3f m\n", sep);
    check(sep > .12f && sep < .2f, "edge matches the 0.15 m arc margin");
  }
  check(!held(m, g, [](Sim& s) { s.cars[index(s, 759)].speed = .5f; }), "a moving 759 does not hold it");
  check(!held(m, g, [](Sim& s) { s.cars[index(s, 759)].idle = 1.0f; }), "a fresh stop does not hold it");
  check(!held(m, g, [](Sim& s) { s.cars[index(s, 759)].yielding = false; }), "a car not at a give-way does not hold it");
  check(!held(m, g, [](Sim& s) { s.cars[index(s, 759)].backLeft = .5f; }), "a withdrawing car does not hold it");
  // The same standing waiter queued on 7278's exit lane, lined up with it.
  // The arc test alone (without the short-link gate) separates a queue from
  // a body across the arc; the exit lane itself is an ordinary lane.
  auto onExit = [&](float turnBy) {
    return [&, turnBy](Sim& s) {
      Car& q = s.cars[index(s, 759)];
      const Path& turn = s.paths[g.turn7278];
      q.path = turn.to; q.nextConn = -1; q.s = turn.outTrim + 3;
      const auto sm = sampleAt(s.paths[q.path], q.s); q.p = sm.p; q.yaw = yawOf(sm.t) + turnBy; };
  };
  check(!held(m, g, onExit(0), true), "arc test: a waiter lined up on the exit lane (a queue) does not cross it");
  // ... and the same body turned across that lane at the same spot does.
  check(held(m, g, onExit(PI / 2), true), "arc test: the same waiter standing across the exit lane crosses it");
  {
    const Path& turn = sim.paths[g.turn7278];
    std::printf("     738 lane %.2f m, 759 lane %.2f m, 7278 exit lane %.2f m; standing room 738 %.2f m, 759 %.2f m\n",
                sim.paths[g.lane773].len, sim.paths[g.lane772].len, sim.paths[turn.to].len,
                sim.standingRoom(2.6f), sim.standingRoom(2.4f));
    check(sim.bridgeWaitShortLane(g.lane773, 2.6f) && sim.bridgeWaitShortLane(g.lane772, 2.4f), "both bridge lanes are in the short-link class");
    check(sim.paths[turn.to].len <= sim.standingRoom(2.4f) || !held(m, g, onExit(PI / 2)),
          "a waiter across an ordinary exit lane is outside the class");
  }
  check(!held(m, g, [](Sim& s) { s.cars.erase(s.cars.begin() + index(s, 759)); }), "no 759, no hold");
  {
    scene(m, g, false);
    Car t = sim.cars[index(sim, 738)];
    for (int n : sim.paths[t.path].nexts) if (n != g.turn7278) { t.nextConn = n; check(!sim.bridgeWaitArcHeld(t), "738's other turn is clear"); }
  }
  scene(m, g);
  std::printf("     738 now turns via %d (7278 is %d)\n", sim.cars[index(sim, 738)].nextConn, g.turn7278);
  check(sim.cars[index(sim, 738)].nextConn != g.turn7278, "chooseClearTurn takes the clear turn");
  { // reordered fleet, same choice
    auto& s = sim; scene(m, g, false);
    std::reverse(s.cars.begin(), s.cars.end());
    s.chooseClearTurn(s.cars[index(s, 738)]);
    check(s.cars[index(s, 738)].nextConn != g.turn7278, "same choice with the fleet reordered");
  }
#else
  scene(m, g);
  check(sim.cars[index(sim, 738)].nextConn == g.turn7278, "control: 738 keeps 7278");
#endif
}

// Ordinary-junction negative controls (key 7 seed 12345, Linux, 14 Dec 2026):
// before the class gate the hold fired at both, on lanes of 14.25 m and 9.35 m
// against waiters on 22.12 m and 36.34 m lanes, and the first retimed the
// plain route into a 112.89 m/s^2 clamp at 75.975 s. Lanes are found by a
// measured point on them and their length; the arc still crosses the waiter
// (the old rule's answer), the class gate now keeps the turn.
struct Arrival { V2 at; float laneLen, s, speed, hl, connLen; V2 qAt; float qLaneLen, qs, qhl, qConnLen; };
int laneAt(const Sim& sim, V2 at, float s, float length) {
  for (int i = 0; i < int(sim.paths.size()); ++i) {
    const auto& p = sim.paths[i];
    if (!p.conn && std::fabs(p.len - length) < .02f && s <= p.len && len(sampleAt(p, s).p - at) < .08f) return i;
  }
  return -1;
}
int connFrom(const Sim& sim, int lane, float length) {
  for (int n : sim.paths[lane].nexts) if (std::fabs(sim.paths[n].len - length) < .02f) return n;
  return -1;
}
void ordinary(Motion& m) {
  auto& sim = *m.m;
  const Arrival cases[] = {
    {{-138.8f, -700.1f}, 14.25f, 6.43f, 4.21f, 2.45f, 7.89f, {-132.8f, -696.7f}, 22.12f, 5.13f, 2.10f, 10.61f},
    {{-358.6f, -550.2f}, 9.35f, 2.45f, 8.71f, 2.65f, 6.78f, {-371.0f, -540.1f}, 36.34f, 19.29f, 2.47f, 9.90f},
  };
  for (const Arrival& a : cases) {
    const int lane = laneAt(sim, a.at, a.s, a.laneLen), qLane = laneAt(sim, a.qAt, a.qs, a.qLaneLen);
    const int conn = lane >= 0 ? connFrom(sim, lane, a.connLen) : -1, qConn = qLane >= 0 ? connFrom(sim, qLane, a.qConnLen) : -1;
    if (conn < 0 || qConn < 0) { check(false, "ordinary junction found on the map"); continue; }
    sim.cars.clear();
    Car c, q;
    c.id = 1; c.path = lane; c.nextConn = conn; c.s = a.s; c.speed = a.speed; c.hl = a.hl;
    const auto cs = sampleAt(sim.paths[lane], a.s); c.p = cs.p; c.yaw = yawOf(cs.t);
    q.id = 2; q.path = qLane; q.nextConn = qConn; q.s = a.qs; q.speed = 0; q.idle = 2; q.yielding = true; q.hl = a.qhl;
    const auto qs = sampleAt(sim.paths[qLane], a.qs); q.p = qs.p; q.yaw = yawOf(qs.t);
    sim.cars = {c, q};
    std::printf("     ordinary junction: lane %.2f m (room %.2f), waiter lane %.2f m (room %.2f)\n",
                sim.paths[lane].len, sim.standingRoom(a.hl), sim.paths[qLane].len, sim.standingRoom(a.qhl));
    check(sim.bridgeWaitArcCrossed(sim.cars[0], false), "ordinary junction: the waiter does cross the arc (old rule held)");
    check(!sim.bridgeWaitArcHeld(sim.cars[0]), "ordinary junction: outside the short-link class, no hold");
  }
}

void replay(Motion& m, const Graph& g) {
  auto& sim = *m.m;
  scene(m, g);
  auto find = [](const std::vector<TrafficCar>& v, uint32_t id) -> const TrafficCar* {
    for (const auto& c : v) if (c.id == id) return &c;
    return nullptr;
  };
  auto isKey = [](uint32_t id) { return id == 759 || id == 738; };
  float gap = 100, keyGap = 100, cruiserGap = 100, step = 0, braking = 0, reverse = 0;
  int backs = 0, tick = 0;
  float t759 = -1, t738 = -1, tPlayer = -1, stood = 0, stoodMax = 0, keyStood = 0, keyStoodMax = 0;
  int creeps = 0; uint32_t firstCreep = 0;  // creep ticks (bend relief crawls), first car to crawl
  const V2 start759 = sim.cars[index(sim, 759)].p, start738 = sim.cars[index(sim, 738)].p, startP = sim.P.p;
  for (; tick < 60 * 120; ++tick) {
    const auto before = m.traffic();
    const auto player = m.player();
    m.step(1.f / 120, m.autopilot());
    const auto& after = m.traffic();
    const float t = (tick + 1) / 120.f;
    for (uint32_t id : {759u, 738u})
      if ((id == 759 ? t759 : t738) < 0 && index(sim, id) < 0) { check(false, "a key driver vanished before leaving"); return; }
    for (const Car& c : sim.cars) {
      if (c.backLeft > 0) ++backs;
      if (c.creepLeft > 0) { ++creeps; if (!firstCreep) firstCreep = c.id; }
      reverse = std::max(reverse, -c.speed);
    }
    reverse = std::max(reverse, -sim.P.u);
    for (size_t i = 0; i < after.size(); ++i) {
      const TrafficCar* was = find(before, after[i].id);
      if (!was) continue;
      step = std::max(step, length(after[i].pose.p - was->pose.p));
      braking = std::max(braking, 120 * (was->pose.speed - after[i].pose.speed));
      const auto mid = midpoint(was->pose, after[i].pose);
      const bool key = isKey(after[i].id);
      auto measure = [&](const Pose& old, const Pose& now, CarDims dims, bool withKey, bool cruiser) {
        float s = std::min(separation(after[i].pose, carDims(after[i].style), now, dims),
                           separation(mid, carDims(after[i].style), midpoint(old, now), dims));
        gap = std::min(gap, s);
        if (key || withKey) keyGap = std::min(keyGap, s);
        if (cruiser && key) cruiserGap = std::min(cruiserGap, s);
      };
      measure(player, m.player(), {4.95f, 1.98f}, false, true);
      for (size_t j = i + 1; j < after.size(); ++j)
        if (const TrafficCar* o = find(before, after[j].id))
          measure(o->pose, after[j].pose, carDims(after[j].style), isKey(after[j].id), false);
    }
    step = std::max(step, length(m.player().p - player.p));
    if (int k = index(sim, 759); t759 < 0 && sim.cars[k].path != g.lane772 && len(sim.cars[k].p - start759) > 6) t759 = t;
    if (int k = index(sim, 738); t738 < 0 && len(sim.cars[k].p - start738) > 12) t738 = t;
    if (tPlayer < 0 && len(sim.P.p - startP) > 30) tPlayer = t;
    stood = std::fabs(sim.P.u) < .05f ? stood + 1.f / 120 : 0; stoodMax = std::max(stoodMax, stood);
    // 738 standing on its lane before it gets out (the stuck turn)
    if (int k = index(sim, 738); t738 < 0) {
      keyStood = sim.cars[k].speed < .05f ? keyStood + 1.f / 120 : 0; keyStoodMax = std::max(keyStoodMax, keyStood);
    }
    if (t759 > 0 && t738 > 0 && tPlayer > 0 && t > tPlayer + 3) break;
  }
  std::printf("     759 out %.3f s, 738 out %.3f s, Cruiser 30 m %.3f s, Cruiser longest stand %.2f s; min gap all %.4f m, key %.4f m, key-Cruiser %.4f m; step %.4f m; braking %.2f m/s^2; reverse %.3f m/s; withdrawal ticks %d; hits %d\n",
              t759, t738, tPlayer, stoodMax, gap, keyGap, cruiserGap, step, braking, reverse, backs, m.telemetry().hits);
  std::printf("     738 longest stand before out %.2f s; creep ticks %d (first car %u)\n", keyStoodMax, creeps, firstCreep);
  const bool clear = keyGap > .05f && cruiserGap > .3f && step < .3f && braking < 9.6f && reverse < 1e-3f && !m.telemetry().hits && !backs;
#if defined(BRIDGEWAIT_RELIEF)
  // Hook-free with production BendRelief: the blocked turn still jams 738, and
  // only bend relief's checked crawl clears it, inside 20 s, under every guarded check.
  check(keyStoodMax >= 4 && creeps > 0, "relief control: 738 stands stuck at least 4 s until bend relief crawls a car clear");
  check(t759 > 0 && t738 > 0 && tPlayer > 0 && t759 < 20 && t738 < 20 && tPlayer < 20,
        "relief control: 759, 738 and the Cruiser all get through inside 20 s");
  check(clear, "clearance, no contact, no jump, no reversal or withdrawal, braking within 9.5");
#elif defined(BRIDGEWAIT_CONTROL)
  check(t738 < 0 && t759 < 0 && tPlayer < 0, "control: 759, 738 and the Cruiser all still stand after 60 s");
#else
  check(t759 > 0 && t738 > 0 && tPlayer > 0, "fix: 759, 738 and the Cruiser all get through");
  check(clear, "clearance, no contact, no jump, no reversal or withdrawal, braking within 9.5");
#endif
}
}  // namespace

int main() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  const Graph g = graph(*m.m);
  decisions(m, g);
  replay(m, g);
#ifndef BRIDGEWAIT_CONTROL
  ordinary(m);
#endif
  return failures ? 1 : 0;
}
