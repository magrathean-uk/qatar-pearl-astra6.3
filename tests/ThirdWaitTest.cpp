// Captured three-way standstill on the real map. See docs/ThirdWait.md.
// Native ARM capture, seed 3201, density 1, start 5, 230.0 s: the Cruiser
// waits on car 244, 244 on 268, 268 for room beside the Cruiser.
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

// state id,path,next,s,speed,acc,yaw,lat,latTarget,hl,hw,vScale,T,h,x,z,decT,waitingFor,idle,passId,stoppedFor,giveWay
struct Row { uint32_t id; int path, next; float s, speed, acc, yaw, lat, latT, hl, hw, vScale, T, h, px, pz, decT; uint32_t wait; float idle; uint32_t pass; float stopped, give; };
const Row kRows[] = {
  {293,5373,7298,139.3295f,0.16737f,-0.149369f,-2.07778f,0.000000f,0.000000f,2.475000f,0.990000f,0.917215f,1.48812f,0.0000f,1316.75842f,227.290161f,0.053333f,241u,0.150000f,0u,0.000000f,0.000000f},
  {265,2858,11554,9.8525f,4.93824f,0.191310f,-0.36488f,0.000000f,0.000000f,2.100000f,0.900000f,1.019404f,1.34531f,0.0000f,1333.74805f,141.050339f,0.051667f,262u,0.000000f,0u,0.000000f,0.000000f},
  {264,5373,7298,127.5460f,2.49809f,-0.571564f,-2.07777f,0.000000f,0.000000f,2.600000f,1.000000f,0.892604f,1.77870f,0.0000f,1327.05969f,221.568817f,0.028333f,241u,0.000000f,0u,0.000000f,0.000000f},
  {296,4498,-1,25.6224f,0.01119f,-0.016888f,1.04692f,0.000000f,0.000000f,2.400000f,0.925000f,0.975468f,1.28030f,0.0000f,1297.18066f,160.297287f,0.026667f,0u,1.600000f,0u,0.000000f,0.000000f},
  {299,5519,7292,42.3819f,4.14638f,0.885549f,3.08035f,0.000000f,0.000000f,2.450000f,0.925000f,0.936185f,1.79266f,0.0000f,1255.42603f,222.417175f,0.073333f,0u,0.000000f,0u,0.000000f,0.000000f},
  {259,5373,7297,105.8422f,3.78447f,1.141203f,-1.63025f,0.000000f,0.000000f,2.600000f,1.000000f,1.009424f,1.62456f,0.0000f,1347.07837f,213.614960f,0.081667f,264u,0.000000f,0u,0.000000f,0.000000f},
  {268,2876,7286,44.8146f,0.00013f,0.000000f,-2.21855f,0.000000f,0.000000f,2.650000f,0.975000f,0.982676f,1.46577f,0.0000f,1298.44507f,195.266052f,0.060000f,4294967295u,44.749603f,0u,59.222076f,0.000000f},
  {229,2876,7286,37.6416f,0.00000f,-6.600000f,-2.21855f,0.000000f,0.000000f,2.450000f,0.925000f,0.845562f,1.31262f,0.0000f,1304.16516f,190.937881f,0.025000f,268u,20.999966f,0u,24.466379f,0.000000f},
  {244,7284,-1,5.1359f,0.00000f,-0.673470f,0.37663f,0.000000f,0.000000f,2.650000f,0.975000f,1.041083f,1.68308f,0.0000f,1294.77002f,202.955566f,0.073333f,268u,30.349823f,0u,55.521286f,0.000000f},
  {241,777,7289,1.2624f,3.85771f,1.676150f,-0.52292f,0.000000f,0.000000f,2.450000f,0.925000f,1.026894f,1.40716f,0.0000f,1309.17236f,231.872192f,0.026667f,4294967295u,0.000000f,0u,0.000000f,0.000000f},
  {281,776,7294,3.7669f,0.00000f,-9.500000f,2.61866f,0.000000f,0.000000f,2.600000f,1.000000f,0.960116f,1.12565f,0.0000f,1305.22827f,231.237610f,0.061667f,241u,1.000000f,0u,1.474999f,0.000000f},
};
constexpr V2 kPlayer{1296.53f, 209.89f};
constexpr float kPlayerYaw = -29.93f * PI / 180, kHeld = 53.26f;

// Paths are found by measured geometry, not graph numbers.
int pathAt(const Sim& sim, V2 a, V2 b, bool conn) {
  for (int i = 0; i < int(sim.paths.size()); ++i) {
    const auto& p = sim.paths[i];
    if (p.conn == conn && len(p.pts.front() - a) < .02f && len(p.pts.back() - b) < .02f) return i;
  }
  std::fprintf(stderr, "Missing measured path %.2f,%.2f\n", a.x, a.z);
  std::exit(2);
}
struct Graph { int lane775, lane2876, turn7284, turn7286, exit774, turn7283; };
Graph graph(const Sim& sim) {
  Graph g;
  g.lane775 = pathAt(sim, {1306.03f, 226.43f}, {1292.06f, 202.16f}, false);
  g.lane2876 = pathAt(sim, {1333.97f, 168.03f}, {1289.84f, 201.77f}, false);
  g.turn7284 = pathAt(sim, {1295.37f, 207.90f}, {1296.88f, 200.09f}, true);
  g.turn7286 = pathAt(sim, {1295.13f, 197.77f}, {1292.68f, 209.45f}, true);
  g.turn7283 = pathAt(sim, {1292.46f, 202.85f}, {1291.72f, 201.50f}, true);
  g.exit774 = sim.paths[g.turn7286].to;
  return g;
}
int remap(const Sim& sim, const Graph& g, int path) {
  // The capture's numbering at bd3acef, mapped to the measured paths.
  switch (path) {
    case 775: return g.lane775; case 2876: return g.lane2876; case 7284: return g.turn7284; case 7286: return g.turn7286;
    default: return path < int(sim.paths.size()) ? path : -1;
  }
}

void scene(Motion& m, const Graph& g, bool fresh = true) {
  auto& sim = *m.m;
  sim.ap = {};
  sim.pilotSweep.clear();
  sim.resetPlayer(kPlayer, kPlayerYaw);
  sim.ap.held = kHeld;
  sim.spawnT = 1e9f;
  sim.cars.clear();
  if (fresh) sim.thirdWaitReset();
  for (const Row& r : kRows) {
    Car c;
    c.id = r.id; c.path = remap(sim, g, r.path); c.nextConn = r.next < 0 ? -1 : remap(sim, g, r.next); c.s = r.s;
    c.speed = r.speed; c.acc = r.acc; c.yaw = r.yaw; c.lat = r.lat; c.latTarget = r.latT; c.hl = r.hl; c.hw = r.hw;
    c.vScale = r.vScale; c.T = r.T; c.h = r.h; c.p = {r.px, r.pz}; c.decT = r.decT; c.waitingFor = r.wait;
    c.idle = r.idle; c.passId = r.pass; c.stoppedFor = r.stopped; c.giveWay = r.give;
    const auto sm = sampleAt(sim.paths[c.path], c.s);
    if (len(sm.p - c.p) > .01f) { std::fprintf(stderr, "car %u is off its captured path\n", c.id); std::exit(2); }
    sim.cars.push_back(c);
  }
  sim.publish();
  m.autopilot();  // the Cruiser's sweep and wait, as in the drive loop
}
int index(const Sim& sim, uint32_t id) {
  for (int i = 0; i < int(sim.cars.size()); ++i) if (sim.cars[i].id == id) return i;
  return -1;
}
bool room(Sim& sim, const Graph& g, uint32_t id = 268) {
  const int k = index(sim, id);
  const Car& c = sim.cars[k];
  std::vector<Sim::Body> B; sim.buildBodies(B);
  Sim::Drv d{k, c.p, c.yaw, c.speed, c.path, c.s, c.nextConn, c.lat, c.hl, c.hw, c.vScale, c.T, c.id};
  // Asked at every decision (0.05 s): closed at first sighting and through
  // the confirmation, open once the proof has held for 0.25 s.
  bool early = false;
  for (int i = 0; i < 4; ++i, sim.simTime += .05f) early |= !sim.noRoom(d, g.turn7286, B);
  sim.simTime += .1f;
  const bool again = sim.noRoom(d, g.turn7286, B);
  if (early) std::printf("     released without confirmation\n");
  return !early && !again;
}
#ifndef THIRDWAIT_CONTROL
// One ask at the current time, no confirmation stepping.
bool ask(Sim& sim, const Graph& g, uint32_t id = 268) {
  const int k = index(sim, id);
  const Car& c = sim.cars[k];
  std::vector<Sim::Body> B; sim.buildBodies(B);
  Sim::Drv d{k, c.p, c.yaw, c.speed, c.path, c.s, c.nextConn, c.lat, c.hl, c.hw, c.vScale, c.T, c.id};
  return !sim.noRoom(d, g.turn7286, B);
}

// Stale allowance: every way an episode can end must leave nothing a later
// car (or the same id after a reset) can ride on.
void stale(Motion& m, const Graph& g) {
  auto& sim = *m.m;
  auto opened = [&] { scene(m, g); return room(sim, g); };
  check(opened() && ask(sim, g), "open episode stays open on the next decision");
  // Silence: nobody asks for 1 s (Cruiser out of the 4.5 m test, car gone
  // quiet), then a fresh stop the open path would not have looked at.
  sim.simTime += 1;
  sim.cars[index(sim, 268)].stoppedFor = 1;
  check(!ask(sim, g), "stale open episode does not survive a silent second");
  check(opened(), "re-proved after silence");
  // Cruiser re-held (moved and stopped again: hold restarted).
  sim.ap.held = 12; sim.cars[index(sim, 268)].stoppedFor = 1;
  check(!ask(sim, g), "re-held Cruiser ends the episode");
  // Real Motion::reset, then the same ids on the same turn at once.
  opened();
  m.reset(Vec3{kPlayer.x, 0, kPlayer.z}, kPlayerYaw);
  check(sim.thirdWait.car == 0 && !sim.thirdWait.open, "Motion::reset empties the episode");
  scene(m, g, false);
  sim.cars[index(sim, 268)].stoppedFor = 1;
  check(!ask(sim, g), "reused id after reset is not released");
  // Stale first sighting: seen once, silence, seen again.
  scene(m, g);
  check(!ask(sim, g), "first sighting closed");
  sim.simTime += 2;
  check(!ask(sim, g), "old sighting gives no instant release");
  // Withdrawal ends it; coming back needs the whole proof again.
  opened();
  sim.cars[index(sim, 268)].backLeft = .5f;
  check(!ask(sim, g) && sim.thirdWait.car == 0, "withdrawal ends the episode");
  sim.cars[index(sim, 268)].backLeft = 0;
  check(!ask(sim, g), "back at the line it starts over");
  // The car leaves the world: the next ask by anyone clears its episode.
  opened();
  sim.cars.erase(sim.cars.begin() + index(sim, 268));
  ask(sim, g, 229);
  check(sim.thirdWait.car == 0, "removed car's episode cleared");
  // Another turn by the same car ends it.
  check(opened(), "re-proved for the turn");
  {
    Car& c = sim.cars[index(sim, 268)];
    for (int n : sim.paths[c.path].nexts) if (n != g.turn7286) c.nextConn = n;
    ask(sim, g);  // 7286 asked for a car now routed elsewhere
    c.nextConn = g.turn7286; c.stoppedFor = 1;
  }
  check(!ask(sim, g), "a different turn does not keep the allowance");
  // Only one episode: 229 behind 268 cannot open a second one.
  opened();
  check(!sim.thirdWaitRoom(Sim::Drv{index(sim, 229), {}, 0, 0, sim.cars[index(sim, 229)].path, 0,
                                     sim.cars[index(sim, 229)].nextConn, 0, 0, 0, 0, 0, 229},
                           g.turn7286, sampleAt(sim.paths[sim.paths[g.turn7286].to], 0), Sim::Body{}) &&
        sim.thirdWait.car == 268, "a second car leaves the running episode alone");
}
#endif

void decisions(Motion& m, const Graph& g) {
  auto& sim = *m.m;
  scene(m, g);
  check(sim.ap.waitingFor == 244 && sim.ap.next == g.turn7283, "the Cruiser waits on 244 before its own turn");
  check(sim.cycleLength(Sim::kPlayerPass) == 3 && sim.inPilotWaitCycle(268), "closed stopped three-way wait");
  const Path& C = sim.paths[g.turn7286];
  const Smp es = sampleAt(sim.paths[C.to], C.outTrim + 4);
  const V2 r = sim.P.p - es.p;
  std::printf("     exit point %.3f m from the Cruiser, %.3f m across, heading dot %.3f\n", len(r), dot(r, perp(es.t)), dot(fwd2(sim.P.yaw), es.t));
  check(len(r) < 4.5f && std::fabs(dot(r, perp(es.t))) > 3 && dot(fwd2(sim.P.yaw), es.t) < -.99f, "Cruiser beside the exit, opposing lane");
#ifdef THIRDWAIT_CONTROL
  check(!room(sim, g), "control: no room for 268");
#else
  check(room(sim, g), "268 has room in the proven cycle");
  auto neg = [&](const char* what, auto change) {
    scene(m, g);
    change(sim);
    check(!room(sim, g), what);
  };
  neg("short hold keeps the room check", [](Sim& s) { s.ap.held = 5; });
  neg("moving Cruiser keeps it", [](Sim& s) { s.P.u = .3f; });
  neg("Cruiser facing along the exit keeps it", [&](Sim& s) { s.resetPlayer(kPlayer, kPlayerYaw + PI); s.ap.held = kHeld; m.autopilot(); });
  neg("Cruiser in the exit lane keeps it", [&](Sim& s) { s.resetPlayer(es.p - es.t * 1.0f, yawOf(es.t * -1.0f)); s.ap.held = kHeld; m.autopilot(); });
  neg("Cruiser too close to the swept turn keeps it", [&](Sim& s) {
    s.resetPlayer(kPlayer + perp(es.t) * .8f, kPlayerYaw); s.ap.held = kHeld; m.autopilot(); });
  neg("open wait keeps it", [](Sim& s) { s.cars[index(s, 244)].waitingFor = 0; });
  neg("moving 268 is not newly released", [](Sim& s) { s.cars[index(s, 268)].speed = .5f; });
  neg("fresh stop keeps it", [](Sim& s) { s.cars[index(s, 268)].stoppedFor = 1; });
  neg("withdrawal keeps it", [](Sim& s) { s.cars[index(s, 268)].backLeft = .5f; });
  neg("other route keeps it", [](Sim& s) {
    Car& c = s.cars[index(s, 268)]; const int was = c.nextConn;
    for (int n : s.paths[c.path].nexts) if (n != was) c.nextConn = n; });
  // A traffic body in the exit lane stays an occupant with the Cruiser released.
  scene(m, g);
  {
    Car c = sim.cars[index(sim, 229)];
    c.id = 900; c.path = g.exit774; c.nextConn = -1; c.s = C.outTrim + 3; c.speed = 0;
    const Smp sm = sampleAt(sim.paths[c.path], c.s); c.p = sm.p; c.yaw = yawOf(sm.t); c.waitingFor = 0;
    sim.cars.push_back(c);
    check(!room(sim, g), "car standing in the exit still blocks");
  }
  // Same measured scene with the fleet reordered.
  scene(m, g);
  std::reverse(sim.cars.begin(), sim.cars.end());
  sim.publish(); m.autopilot();
  check(room(sim, g), "same release after fleet reorder");
#endif
}

// stale: open 268's episode, reset the world with Motion::reset, rebuild
// the same ids with the Cruiser held only 5 s, then step real traffic. No
// release may come before a new episode is proved (hold reaches 10 s).
void replay(Motion& m, const Graph& g, bool stale = false) {
  auto& sim = *m.m;
  scene(m, g);
#ifndef THIRDWAIT_CONTROL
  if (stale) {
    check(room(sim, g), "stale run: episode open before the reset");
    m.reset(Vec3{kPlayer.x, 0, kPlayer.z}, kPlayerYaw);
    scene(m, g, false);
    sim.ap.held = 5;
  }
#endif
  float still268 = 0;
  const std::vector<Car> base = sim.cars;
  auto find = [](const std::vector<TrafficCar>& v, uint32_t id) -> const TrafficCar* {
    for (const auto& c : v) if (c.id == id) return &c;
    return nullptr;
  };
  auto isKey = [](uint32_t id) { return id == 268 || id == 244 || id == 229; };
  float gap = 100, keyGap = 100, step = 0, braking = 0, cruiserGap = 100;
  int tick = 0, backs = 0;
  float t268 = -1, t244 = -1, tPlayer = -1;
  const V2 p0 = sim.P.p;
  const V2 start268 = base[index(sim, 268)].p, start244 = base[index(sim, 244)].p;
  for (; tick < 40 * 120; ++tick) {
    const auto before = m.traffic();
    const auto player = m.player();
    m.step(1.f / 120, m.autopilot());
    const auto& after = m.traffic();
    const float t = (tick + 1) / 120.f;
    for (uint32_t id : {268u, 244u})
      if ((id == 268 ? t268 : t244) < 0 && index(sim, id) < 0) { check(false, "a key driver vanished before leaving"); return; }
    for (const Car& c : sim.cars) if (c.backLeft > 0) ++backs;
    for (size_t i = 0; i < after.size(); ++i) {
      const TrafficCar* was = find(before, after[i].id);
      if (!was) continue;  // spawned this tick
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
    if (int k = index(sim, 268); t268 < 0 && sim.cars[k].path != g.lane2876 && len(sim.cars[k].p - start268) > 6) t268 = t;
    if (int k = index(sim, 244); t244 < 0 && sim.cars[k].path != g.turn7284 && len(sim.cars[k].p - start244) > 6) t244 = t;
    if (tPlayer < 0 && len(sim.P.p - p0) > 6) tPlayer = t;
    if (t < 4.5f) still268 = std::max(still268, len(sim.cars[index(sim, 268)].p - start268));
    if (t268 > 0 && t244 > 0 && tPlayer > 0 && t > tPlayer + 3) break;
  }
  std::printf("     %s268 moved %.3f m in 4.5 s; 268 out %.3f s, 244 out %.3f s, Cruiser 6 m %.3f s; min gap all %.4f m, key %.4f m, key-Cruiser %.4f m; step %.4f m; braking %.2f m/s^2; withdrawal ticks %d; hits %d\n",
              stale ? "stale run: " : "", still268, t268, t244, tPlayer, gap, keyGap, cruiserGap, step, braking, backs, m.telemetry().hits);
  // Capture-era BrakeWatch (THIRDWAIT_CAPTURE): 244 still sees 268 in
  // its corner envelope, so only the room release can open the cycle.
  // Current BrakeWatch: 244 is free and must keep going first.
  const bool clear = keyGap > .05f && cruiserGap > .3f && step < .3f && braking < 9.6f && !m.telemetry().hits && !backs;
  // Live: what the current code does with this state, reported and not
  // required (other guards may open it). The capture witness stays required.
  const bool locked = t268 < 0 && t244 < 0 && tPlayer < 0;
#if defined(THIRDWAIT_CONTROL) && defined(THIRDWAIT_CAPTURE)
  check(locked, "capture control: all three still stand after 40 s");
#elif defined(THIRDWAIT_CONTROL)
  std::printf("     live (scoped BrakeWatch, no hook): %s\n", locked ? "locked, all three stand 40 s" : "opens by itself");
  check(clear, "clearance, no contact, no jump, no withdrawal");
#else
  if (stale) check(still268 < .3f, "stale run: 268 stays at its line until a new episode is proved");
#ifdef THIRDWAIT_CAPTURE
  check(t268 > 0 && t244 > 0 && tPlayer > 0 && t268 < t244 && t244 < tPlayer, "capture fix: 268 turns, then 244, then the Cruiser");
#else
  check(t268 > 0 && t244 > 0 && tPlayer > 0, "current: all three leave");
  std::printf("     live order: %s\n", t268 < t244 ? "268 first (hook opened the cycle)" : "244 first (opened without the hook)");
#endif
  check(clear, "clearance, no contact, no jump, no withdrawal");
#endif
}
}  // namespace

int main() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  const Graph g = graph(*m.m);
  decisions(m, g);
#ifndef THIRDWAIT_CONTROL
  stale(m, g);
#endif
  replay(m, g);
#ifndef THIRDWAIT_CONTROL
  replay(m, g, true);
#endif
  return failures ? 1 : 0;
}
