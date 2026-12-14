// Focused check of src/PlayerInterlock.inl (docs/PlayerInterlock.md). six::run replays the captured key 6 / 3201 lock
// (turning car at the Cruiser's corner) and the opening pass; the rest covers the checked opening reverse step for a traffic
// car standing inside the 0.3 m cushion of the standing Cruiser in a two-party wait, its controls, and the hold it
// arms. Uses the real road graph; picks any straight level lane by geometry, never by number.
#include "../src/Motion.cpp"
#include <cmath>
#include <cstdio>

using namespace pearl;
static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { ++failures; std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

// ---- Captured two-party lock (docs/PlayerInterlock.md, "Turning car at the Cruiser's corner") -------------------
// Native ARM capture at e72e48d, key 6, seed 3201, density 1, 120 Hz, log rc23mac/holdSix32/motion-arm/6-3201.log.
// state id,path,next,s,speed,acc,yaw,lat,latTarget,hl,hw,vScale,T,h,x,z,decT,waitingFor,idle,passId,stoppedFor,giveWay
namespace six {
using Sim = Motion::Impl;
using Car = Sim::Car;
struct Row { uint32_t id; int path, next; float s, speed, acc, yaw, lat, latT, hl, hw, vScale, T, h, px, pz, decT; uint32_t wait; float idle; uint32_t pass; float stopped, give; };
// 760.000 s: stable lock (958 stood 13 s, the Cruiser held 12 s) and every logged neighbour.
const Row k760[] = {
  {958u,8501,-1,1.5772f,0.00000f,-9.500000f,1.03162f,0.000000f,0.000000f,2.400000f,0.925000f,1.056184f,1.22444f,0.0000f,-2497.40308f,178.051590f,0.035000f,4294967295u,10.750023f,0u,14.333200f,0.000000f},
  {974u,1304,8507,6.9998f,2.38682f,-2.463266f,0.08776f,0.000000f,0.000000f,2.600000f,1.000000f,0.963726f,1.70496f,0.0000f,-2498.77979f,189.970032f,0.090000f,4294967295u,0.000000f,0u,0.000000f,0.000000f},
  {932u,4925,8503,96.1451f,0.19782f,-0.130761f,-1.80559f,0.000000f,0.000000f,1.950000f,0.850000f,1.013237f,1.77730f,0.0000f,-2489.78809f,173.191864f,0.080000f,4294967295u,0.050000f,0u,0.000000f,0.000000f},
  {902u,3263,12086,54.7127f,8.67616f,0.008962f,-3.11783f,0.000000f,0.000000f,1.950000f,0.850000f,0.975820f,1.77594f,0.0000f,-2499.54053f,110.537231f,0.053333f,0u,0.000000f,0u,0.000000f,0.000000f},
};
// 748.000 s: the Cruiser still rolling at 0.55 m/s, 958 just stopped; the lock forms from here.
const Row k748[] = {
  {958u,8501,-1,1.5772f,0.00000f,-9.500000f,1.03162f,0.000000f,0.000000f,2.400000f,0.925000f,1.056184f,1.22444f,0.0000f,-2497.40308f,178.051590f,0.035000f,4294967295u,1.749999f,0u,2.333336f,0.000000f},
  {948u,5486,13704,41.0967f,5.75224f,0.197925f,2.82268f,0.000000f,0.000000f,2.600000f,1.000000f,1.051380f,1.46151f,0.0000f,-2476.63989f,236.023376f,0.050000f,0u,0.000000f,0u,0.000000f,0.000000f},
  {974u,3784,12620,90.5146f,5.39545f,0.002381f,0.64175f,0.000000f,0.000000f,2.600000f,1.000000f,0.963726f,1.70496f,0.0000f,-2537.75366f,226.479706f,0.081667f,0u,0.000000f,0u,0.000000f,0.000000f},
  {932u,4925,8503,40.9874f,9.01497f,0.002792f,-1.36977f,0.000000f,0.000000f,1.950000f,0.850000f,1.013237f,1.77730f,0.0000f,-2435.97266f,174.097244f,0.080000f,0u,0.000000f,0u,0.000000f,0.000000f},
  {942u,3792,12635,64.6712f,5.25424f,0.000025f,1.83480f,0.000000f,0.000000f,2.450000f,0.925000f,0.938261f,1.25178f,0.0000f,-2536.84985f,118.016609f,0.016667f,0u,0.000000f,0u,0.000000f,0.000000f},
};
// 753.000 s unrounded (rc23mac/corner33/motion-arm/6-3201.log, "corner gap" and "npc q"): Cruiser and 958 exact,
// neighbours from the 752.950 state rows. Real gap 0.29999995 m: below the strict 0.3 m test, so the lock held 482 s.
const Row k753[] = {
  {958u,8501,-1,1.577179909f,0.00000f,-9.500000f,1.0316234827f,0.000000f,0.000000f,2.4000000954f,0.9250000119f,1.056184f,1.22444f,0.0000f,-2497.403076172f,178.051589966f,0.018333f,4294967295u,5.450003f,0u,7.283308f,0.000000f},
  {974u,12620,-1,0.6856f,5.17333f,-0.072391f,0.65160f,0.000000f,0.000000f,2.600000f,1.000000f,0.963726f,1.70496f,0.0000f,-2521.92163f,205.304504f,0.081667f,958u,0.000000f,0u,0.000000f,0.000000f},
  {932u,4925,8503,79.5908f,5.80666f,-0.890128f,-1.82736f,0.000000f,0.000000f,1.950000f,0.850000f,1.013237f,1.77730f,0.0000f,-2473.91553f,169.201797f,0.046667f,4294967295u,0.000000f,0u,0.000000f,0.000000f},
  {942u,12635,-1,8.5535f,3.81822f,1.340667f,0.27645f,0.000000f,0.000000f,2.450000f,0.925000f,0.938261f,1.25178f,0.0000f,-2516.98975f,117.890915f,0.025000f,0u,0.000000f,0u,0.000000f,0.000000f},
};
// yawRad/steer: exact pilot heading (radians) and wheel when captured; floor: the least real gap the replay accepts.
struct Shot { const Row* rows; int n; V2 p; float yawDeg, u, held; const char* name; float yawRad = 0, steer = 0, floor = 0.29f; };
const Shot kShots[] = {{k760, 4, {-2501.30f, 180.29f}, -177.87f, 0.0f, 12.0f, "760"}, {k748, 5, {-2501.30f, 180.28f}, -177.88f, 0.55f, 0.0f, "748"},
                       {k753, 4, {-2501.295166016f, 180.288543701f}, 0, 0.0f, 5.0f, "753x", -3.1044893265f, 0.0082073379f, 0.297f}};
int idx(const Sim& s, uint32_t id) { for (int i = 0; i < int(s.cars.size()); ++i) if (s.cars[i].id == id) return i; return -1; }
bool restore(Motion& m, const Shot& sh) {
  auto& sim = *m.m;
  sim.ap = {}; sim.pilotSweep.clear();
  sim.resetPlayer(sh.p, sh.yawRad ? sh.yawRad : sh.yawDeg * PI / 180); sim.P.u = sh.u; sim.P.steer = sh.steer; sim.ap.held = sh.held;
  sim.spawnT = 1e9f; sim.cars.clear();
  for (int i = 0; i < sh.n; ++i) {
    const Row& r = sh.rows[i]; Car c;
    c.id = r.id; c.path = r.path; c.nextConn = r.next; c.s = r.s; c.speed = r.speed; c.acc = r.acc; c.yaw = r.yaw;
    c.lat = r.lat; c.latTarget = r.latT; c.hl = r.hl; c.hw = r.hw; c.vScale = r.vScale; c.T = r.T; c.h = r.h;
    c.p = {r.px, r.pz}; c.decT = r.decT; c.waitingFor = r.wait; c.idle = r.idle; c.passId = r.pass;
    c.stoppedFor = r.stopped; c.giveWay = r.give;
    if (c.path < 0 || c.path >= int(sim.paths.size()) || len(sampleAt(sim.paths[c.path], c.s).p - c.p) > .01f) {
      CHECK(false, "car %u is off its captured path (graph changed since e72e48d)", c.id); return false;
    }
    sim.cars.push_back(c);
  }
  sim.publish();
  m.autopilot();
  return true;
}
// Decisions at the captured stable pose: the lock is closed and two-party; the grant is refused for every
// condition the case does not meet.
void decisions(Motion& m) {
  auto& sim = *m.m;
  if (!restore(m, kShots[0])) return;
  const int k = idx(sim, 958); Car& c = sim.cars[k];
  c.leaderDbg = -1; sim.ap.passId = 0;  // logged: 958 leader=-1 (the Cruiser); the decision is asked before any grant
  float g0 = sim.cruiserGap(c.p, c.yaw, c.hl, c.hw);
  std::printf("six: 958 gap %.3f m, Cruiser waits %u, cycle %d\n", g0, sim.ap.waitingFor, sim.cycleLength(Sim::kPlayerPass));
  CHECK(sim.ap.waitingFor == 958 && c.waitingFor == Sim::kPlayerPass && sim.cycleLength(Sim::kPlayerPass) == 2, "captured two-party lock not reproduced");
  CHECK(g0 > 0.3f && g0 < 0.31f, "captured gap %.3f", g0);
  // The withdrawal cannot help: its own reverse path swings within 0.1 m of the Cruiser.
  float dip = 1e9f;
  for (float x = 0.025f; x <= 0.75f; x += 0.025f) { auto [p, yaw, h] = sim.backPose(c, x); (void)h; dip = std::min(dip, sim.cruiserGap(p, yaw, c.hl, c.hw)); }
  std::printf("six: reverse dip %.3f m, backRoom %.2f\n", dip, sim.backRoom(k, -1));
  CHECK(dip < 0.1f && sim.backRoom(k, -1) == 0, "withdrawal unexpectedly open (dip %.3f)", dip);
  CHECK(sim.openingPass(k), "opening pass refused at the captured pose");
  auto neg = [&](const char* what, auto mut) {
    if (!restore(m, kShots[0])) return;
    sim.cars[idx(sim, 958)].leaderDbg = -1; sim.ap.passId = 0;
    mut(sim, sim.cars[idx(sim, 958)]);
    CHECK(!sim.openingPass(idx(sim, 958)), "opening pass granted: %s", what);
  };
  neg("Cruiser moving", [](Sim& s, Car&) { s.P.u = 1.0f; });
  neg("Cruiser held under 3 s", [](Sim& s, Car&) { s.ap.held = 2; });
  neg("car moving", [](Sim&, Car& q) { q.speed = 0.5f; });
  neg("car not waiting on the Cruiser", [](Sim&, Car& q) { q.waitingFor = 0; });
  neg("car withdrawing", [](Sim&, Car& q) { q.backLeft = 0.5f; });
  neg("car inside the cushion", [](Sim& s, Car& q) { V2 d = s.P.p - q.p; q.p = q.p + d * (0.08f / len(d)); });
  neg("car ahead in the sweep", [](Sim& s, Car& q) { q.p = q.p + fwd2(s.P.yaw) * 1.5f; });
  neg("third party waiting", [](Sim& s, Car& q) { Car o = q; o.id = 999; o.p = q.p + fwd2(q.yaw) * -6.0f; o.waitingFor = Sim::kPlayerPass; q.waitingFor = 999; s.cars.push_back(o); });
  // Exposure: the unrounded t753 pose stands at 0.3 m to float noise (0.29999995 on the Mac ARM capture, 0.30000019 on
  // Linux x86-64) and its sweep dips about 1 mm under 0.3 m before opening; the 2 mm slack lets it pass.
  const Shot& x = kShots[2];
  auto exact = [&]() { if (!restore(m, x)) return false; sim.cars[idx(sim, 958)].leaderDbg = -1; sim.ap.passId = 0; return true; };
  if (!exact()) return;
  const int kx = idx(sim, 958);
  float gx = sim.cruiserGap(sim.cars[kx].p, sim.cars[kx].yaw, sim.cars[kx].hl, sim.cars[kx].hw);
  std::printf("six 753x: 958 gap %.8f m, Cruiser waits %u, cycle %d\n", gx, sim.ap.waitingFor, sim.cycleLength(Sim::kPlayerPass));
  CHECK(std::fabs(gx - 0.3f) < 1e-4f && sim.ap.waitingFor == 958 && sim.cycleLength(Sim::kPlayerPass) == 2, "753x lock or raw gap not reproduced (%.8f)", gx);
  CHECK(sim.openingPass(kx), "753x: opening pass refused within the 2 mm slack");
  // Controls: move 958 toward the Cruiser until the present gap is 'target' (bisection along the centre line).
  auto closer = [&](float target) {
    if (!exact()) return -1.0f;
    Car& q = sim.cars[idx(sim, 958)]; const V2 p0 = q.p, d = (sim.P.p - p0) * (1.0f / len(sim.P.p - p0));
    float lo = 0, hi = 0.02f;
    for (int i = 0; i < 40; ++i) { float mid = 0.5f * (lo + hi); q.p = p0 + d * mid; (sim.cruiserGap(q.p, q.yaw, q.hl, q.hw) > target ? lo : hi) = mid; }
    q.p = p0 + d * hi; return sim.cruiserGap(q.p, q.yaw, q.hl, q.hw);
  };
  float g35 = closer(0.2965f);
  CHECK(g35 < 0.2966f && !sim.openingPass(idx(sim, 958)), "753x: granted 3.5 mm under the cushion (%.5f)", g35);
  float g15 = closer(0.2985f);  // present gap inside the slack, but the +0.5 m dip now falls about 2.4 mm under 0.3 m
  CHECK(g15 >= 0.298f && !sim.openingPass(idx(sim, 958)), "753x: granted a sweep that worsens past the slack (%.5f)", g15);
  std::printf("six 753x controls: present %.5f and %.5f refused\n", g35, g15);
  if (exact()) {  // unclosed: the sweep cut before 1 m never reaches the 0.4 m margin
    while (sim.pilotSweep.size() > 2 && sim.pilotSweep.back().d >= 1.0f) sim.pilotSweep.pop_back();
    CHECK(!sim.openingPass(idx(sim, 958)), "753x: granted a sweep that never opens to 0.4 m");
  }
}
// Real stepping at 120 Hz from both captured states, 40 s. Real rectangles at both ends and the midpoint of every
// substep for the Cruiser against every car and car against car.
void replay(Motion& m, const Shot& sh) {
  auto& sim = *m.m;
  if (!restore(m, sh)) return;
  const V2 p0 = sim.P.p; V2 c0 = sim.cars[idx(sim, 958)].p;
  float tOut = -1, tCruiser = -1, gap = 100, gapCars = 100, step = 0, brakeCars = 0, brakeCruiser = 0;
  int hits0 = m.telemetry().hits; uint32_t brakeId = 0;
  for (int tick = 0; tick < 40 * 120; ++tick) {
    const V2 pp = sim.P.p; const float pyaw = sim.P.yaw, pu = sim.P.u;
    std::vector<Car> before = sim.cars;
    m.step(1.f / 120, m.autopilot());
    const float t = (tick + 1) / 120.f;
    step = std::max(step, len(sim.P.p - pp));
    brakeCruiser = std::max(brakeCruiser, 120 * (pu - sim.P.u));
    V2 mp = (pp + sim.P.p) * 0.5f; float myaw = pyaw + 0.5f * wrap(sim.P.yaw - pyaw);
    for (const Car& c : sim.cars) {
      const Car* was = nullptr; for (const Car& b : before) if (b.id == c.id) was = &b;
      if (!was) continue;
      step = std::max(step, len(c.p - was->p));
      if (120 * (was->speed - c.speed) > brakeCars) { brakeCars = 120 * (was->speed - c.speed); brakeId = c.id; }
      V2 cm = (c.p + was->p) * 0.5f; float cy = was->yaw + 0.5f * wrap(c.yaw - was->yaw);
      Obb me = mkObb(c.p, c.yaw, c.hl, c.hw), mid = mkObb(cm, cy, c.hl, c.hw);
      gap = std::min({gap, Sim::obbGap(me, mkObb(sim.P.p, sim.P.yaw, HL, HW)), Sim::obbGap(mid, mkObb(mp, myaw, HL, HW))});
      for (const Car& o : sim.cars) if (o.id > c.id) gapCars = std::min(gapCars, Sim::obbGap(me, mkObb(o.p, o.yaw, o.hl, o.hw)));
    }
    int k = idx(sim, 958);
    if (tOut < 0 && (k < 0 || len(sim.cars[k].p - c0) > 6)) tOut = t;
    if (tCruiser < 0 && len(sim.P.p - p0) > 6) tCruiser = t;
    if (tOut > 0 && tCruiser > 0 && t > std::max(tOut, tCruiser) + 3) break;
  }
  const int hits = m.telemetry().hits - hits0;
  std::printf("six %s: 958 out %.3f s, Cruiser 6 m %.3f s; min gap Cruiser-car %.4f m, car-car %.4f m; step %.4f m; braking cars %.2f (car %u) Cruiser %.2f m/s^2; hits %d\n",
              sh.name, tOut, tCruiser, gap, gapCars, step, brakeCars, brakeId, brakeCruiser, hits);
#ifdef PLAYERINTERLOCK_CONTROL
  CHECK(tOut < 0 && tCruiser < 0, "control %s: the capture lock should hold 40 s without the hook", sh.name);
#else
  CHECK(tOut > 0 && tCruiser > 0, "%s: lock not released", sh.name);
  CHECK(gap >= sh.floor && gapCars > 0.05f && step < 0.3f && brakeCruiser < 6.0f && hits == 0, "%s: clearance, jump, braking or contact", sh.name);
#endif
}
void run() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  m.setSeed(3201);
  decisions(m);
  for (const Shot& sh : kShots) replay(m, sh);
}
}  // namespace six

int main() {
  six::run();
  auto map = loadMap("assets/pearl.map");
  Motion motion;
  motion.setTrafficDensity(0);
  motion.init(map);
  auto& I = *motion.m;
  using Car = Motion::Impl::Car;
  // A straight lane with room to back 3 m and to stand a car 12 m in.
  int lane = -1;
  for (int i = 0; i < int(I.paths.size()) && lane < 0; ++i) {
    const auto& p = I.paths[i];
    if (p.conn || p.len < 40) continue;
    Smp a = sampleAt(p, 4), b = sampleAt(p, 12), c = sampleAt(p, 20);
    if (dot(a.t, b.t) > 0.9999f && dot(b.t, c.t) > 0.9999f && std::fabs(a.h - c.h) < 0.05f) lane = i;
  }
  CHECK(lane >= 0, "no straight lane");
  if (lane < 0) return 1;
  const Smp at = sampleAt(I.paths[lane], 12);
  auto place = [&](Car& c, uint32_t id, float s) {
    Smp q = sampleAt(I.paths[lane], s);
    c = Car{}; c.id = id; c.path = lane; c.s = s; c.p = q.p; c.yaw = yawOf(q.t); c.h = q.h;
    c.hl = 2.3f; c.hw = 0.9f; c.idle = 6; c.waitingFor = Motion::Impl::kPlayerPass;
  };
  // Stand the Cruiser across the lane, its side 'gap' ahead of the car's nose (or behind its tail), shifted 'along'
  // its own axis. The car waits on the Cruiser and the Cruiser on the car.
  auto scene = [&](float gap, float along, bool ahead) {
    I.cars.assign(1, Car{});
    place(I.cars[0], 77, 12);
    const Car& c = I.cars[0];
    V2 f = fwd2(c.yaw), r = perp(f);
    float side = c.hl + gap + HW;
    I.P.p = c.p + f * (ahead ? side : -side) + r * along;
    I.P.yaw = c.yaw + 1.5707963f; I.P.u = 0; I.P.y = c.h; I.P.slope = 0;
    I.ap.waitingFor = c.id; I.ap.held = 6;
  };
  auto step = [&](float x) { auto [p, yaw, h] = I.backPose(I.cars[0], x); return I.openingBackStep(0, x, p, yaw, h); };
  int accepted = 0, refused = 0;
  for (float gap : {0.08f, 0.15f, 0.246f, 0.29f})
    for (float along : {-1.0f, -0.5f, 0.0f, 0.5f, 1.0f}) {
      scene(gap, along, true);
      // Reversing away from a Cruiser ahead opens the gap: the first half metre may enter the cushion.
      bool ok = step(0.25f) && step(0.5f);
      CHECK(ok, "opening step refused gap=%.3f along=%.1f", gap, along);
      accepted += ok;
      CHECK(!step(0.75f), "accepted beyond half a metre gap=%.3f", gap);
      // Control: the Cruiser behind the car; reversing closes the gap.
      scene(gap, along, false);
      bool closing = step(0.25f);
      CHECK(!closing, "closing step accepted gap=%.3f along=%.1f", gap, along);
      refused += !closing;
    }
  // Controls on the opening case.
  scene(0.2f, 0, true);
  I.P.u = 1.0f;  CHECK(!step(0.25f), "accepted while the Cruiser moves");
  scene(0.2f, 0, true);
  I.ap.waitingFor = 0; CHECK(!step(0.25f), "accepted without the Cruiser waiting on the car");
  scene(0.2f, 0, true);
  I.cars[0].waitingFor = 0; CHECK(!step(0.25f), "accepted without the car waiting on the Cruiser");
  scene(0.2f, 0, true);
  I.cars[0].speed = 0.5f; CHECK(!step(0.25f), "accepted for a moving car");
  scene(0.03f, 0, true);
  CHECK(!step(0.25f), "accepted with the bodies 0.03 m apart");
  scene(0.2f, 0, true);
  { Car q; place(q, 78, 12 - 2 * 2.3f - 0.4f); I.cars.push_back(q); }  // a follower 0.4 m behind: inside its cushion
  CHECK(!step(0.25f), "accepted with a follower inside the reverse cushion");
  // The hold is armed only for a withdrawal from inside the cushion, and never without a planned withdrawal.
  scene(0.2f, 0, true);
  I.cars[0].backLeft = 0; I.holdForCruiser(I.cars[0], -1); CHECK(I.cars[0].giveWay == 0, "hold without withdrawal");
  I.cars[0].backLeft = 1; I.holdForCruiser(I.cars[0], 3); CHECK(I.cars[0].giveWay == 0, "hold for a car partner");
  I.holdForCruiser(I.cars[0], -1);
  CHECK(I.cars[0].giveWay == 4 && I.cars[0].yieldTo == Motion::Impl::kPlayerPass, "hold not armed");
  scene(0.5f, 0, true);
  I.cars[0].backLeft = 1; I.holdForCruiser(I.cars[0], -1); CHECK(I.cars[0].giveWay == 0, "hold armed outside the cushion");
  // Outside the cushion a withdrawal is unchanged by the lateral allowance.
  { std::vector<Motion::Impl::FS> pf{{I.P.p, fwd2(I.P.yaw), 0, 0, lane, at.h}};
    CHECK(I.openedEnough(0, I.cars[0].p, I.cars[0].yaw, I.cars[0].h, pf), "lateral allowance applied outside the cushion");
    scene(0.2f, 0, true);
    pf[0].p = I.P.p; pf[0].t = fwd2(I.P.yaw);
    CHECK(!I.openedEnough(0, I.cars[0].p, I.cars[0].yaw, I.cars[0].h, pf), "lock withdrawal ended inside the allowance"); }
  std::printf("playerinterlock lane=%d accepted=%d refused=%d failures=%d\n", lane, accepted, refused, failures);
  return failures ? 1 : 0;
}
