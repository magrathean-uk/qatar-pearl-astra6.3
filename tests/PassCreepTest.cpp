// Pass creep (docs/PassCreep.md): the measured long jam of the seed 3201, density 1, key 2 drive (Linux and ARM,
// 845.7 s from about 106 s), replayed on the shipped lane graph from the 110.000 s snapshot of the instrumented log.
// Car 221 backed off its connector into the standing Cruiser's 0.25 m contact bubble; the bubble re-armed its stun
// every substep while it held the pass over car 96 alongside. Built twice by tests/check-passcreep.sh: with
// PASSCREEP_BEFORE against Motion.cpp without the hook (the jam must reproduce) and normally (the jam must clear with
// no contact and no standing Cruiser). Lane indices come from the log and are verified against the logged positions.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace pearl;
namespace {
using Sim = Motion::Impl;
using Car = Sim::Car;
constexpr float kDeg = PI / 180.f;
int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) { std::printf("FAIL %s\n", what); ++failures; }
}

// id path next s speed acc yaw hl hw vScale T x z waitingFor idle passId stoppedFor stun  (2-1-3201.log, t=110.000)
struct Rec { uint32_t id; int path, next; float s, v, acc, yaw, hl, hw, vScale, T, x, z; uint32_t wf; float idle; uint32_t pass; float stopped, stun; };
constexpr uint32_t kPlayer = 4294967295u;
const Rec kSnap[] = {
  {212, 472, 6584, 12.8463f, 0.63036f, 0.004457f, 1.22690f, 2.45f, 0.925f, 0.927911f, 1.57497f, -840.62811f, -469.685852f, 96, 0, 0, 0, 0},
  {119, 471, 6583, 20.8172f, 0.0f, -6.6f, 1.22730f, 2.45f, 0.925f, 1.025373f, 1.45140f, -834.47650f, -475.498230f, kPlayer, 0.4f, 0, 0.758333f, 0},
  {9, 471, 6583, 3.7550f, 1.72188f, -0.280091f, 1.16228f, 1.95f, 0.85f, 0.946382f, 1.70981f, -850.43939f, -469.491791f, 221, 0, 0, 0, 0},
  {221, 471, 6583, 32.9018f, 0.0f, -8.0f, 1.22730f, 2.40f, 0.925f, 0.862345f, 1.58997f, -823.09790f, -479.568085f, 0, 0, 96, 0, 1.0f},
  {213, 472, 6584, 26.0287f, 0.27400f, -0.234052f, 1.22730f, 2.45f, 0.925f, 0.871063f, 1.47241f, -828.21613f, -474.126495f, 96, 0, 0, 0, 0},
  {219, 470, 6582, 13.8975f, 0.81021f, -0.183050f, 1.11000f, 2.10f, 0.90f, 1.055758f, 1.26438f, -866.71613f, -457.837006f, 115, 0, 0, 0, 0},
  {115, 472, 6584, 5.5507f, 0.71825f, 0.032891f, 1.16227f, 2.60f, 1.00f, 0.839538f, 1.34549f, -847.44080f, -467.084930f, 96, 0, 0, 0, 0},
  {96, 472, 6584, 33.1884f, 0.0f, -6.6f, 1.22730f, 2.45f, 0.925f, 1.014209f, 1.71600f, -821.47467f, -476.537750f, 221, 1.05f, 0, 1.383332f, 0},
  {27, 471, 6583, 13.3430f, 0.78931f, -0.034019f, 1.22689f, 2.60f, 1.00f, 0.969085f, 1.13836f, -841.51379f, -472.980164f, 221, 0, 0, 0, 0},
  {86, 472, 6584, 19.4531f, 0.59594f, -0.016440f, 1.22730f, 1.95f, 0.85f, 1.032185f, 1.63386f, -834.40765f, -471.911926f, 96, 0, 0, 0, 0},
  {190, 470, 6582, 21.8377f, 0.25638f, -0.168750f, 1.11000f, 2.60f, 1.00f, 0.823927f, 1.79035f, -859.60406f, -461.367767f, 115, 0, 0, 0, 0},
};
// The Cruiser: event line at 110.000 and "player path 471 s=27.8 ... wait player on 221 held=3.67".
const V2 kCruiser{-827.89f, -477.87f};
constexpr float kCruiserYaw = 70.70f * kDeg, kHeld = 3.67f;

int index(const Sim& sim, uint32_t id) {
  for (int i = 0; i < int(sim.cars.size()); ++i) if (sim.cars[i].id == id) return i;
  return -1;
}

bool stage(Motion& motion, bool blocker) {
  auto& sim = *motion.m;
  sim.cars.clear();
  for (const Rec& r : kSnap) {
    if (r.path < 0 || r.path >= int(sim.paths.size())) return false;
    const auto& lane = sim.paths[r.path];
    const auto at = sampleAt(lane, r.s);
    if (len(at.p - V2{r.x, r.z}) > 0.05f) { std::printf("car %u: lane %d no longer passes the logged position\n", r.id, r.path); return false; }
    if (std::find(lane.nexts.begin(), lane.nexts.end(), r.next) == lane.nexts.end()) { std::printf("car %u: lane %d lost its next %d\n", r.id, r.path, r.next); return false; }
    Car c;
    c.id = r.id; c.path = r.path; c.nextConn = r.next; c.s = r.s; c.speed = r.v; c.acc = r.acc;
    c.p = at.p; c.h = at.h; c.yaw = r.yaw; c.hl = r.hl; c.hw = r.hw; c.vScale = r.vScale; c.T = r.T;
    for (uint32_t st = 0; st < 64; ++st) {
      const CarDims d = carDims(st);
      if (std::fabs(d.length - 2 * r.hl) < 1e-3f && std::fabs(d.width - 2 * r.hw) < 1e-3f) { c.style = st; break; }
    }
    c.waitingFor = r.wf; c.idle = r.idle; c.passId = r.pass; c.stoppedFor = r.stopped; c.stun = r.stun;
    c.braking = c.acc < -0.7f;
    sim.cars.push_back(c);
  }
  for (Car& c : sim.cars) c.leaderDbg = c.waitingFor == kPlayer ? -1 : index(sim, c.waitingFor);
  if (blocker) {
    // Danger control: a car standing on 221's connector a metre past its nose. Releasing the stun must not let 221
    // run into it; the ordinary driver and the swept-body check still hold it.
    const Car& a = sim.cars[index(sim, 221)];
    Car b = a;
    b.id = 9001; b.path = a.nextConn; b.nextConn = -1; b.passId = 0; b.stun = 0; b.waitingFor = 0; b.idle = 0;
    b.speed = 0; b.acc = 0; b.giveWay = 1e9f;
    auto clear = [&] {
      for (const Car& q : sim.cars)
        if (Sim::exitGap(mkObb(b.p, b.yaw, b.hl, b.hw), mkObb(q.p, q.yaw, q.hl, q.hw)) < (q.id == a.id ? 1.0f : 0.05f)) return false;
      return true;
    };
    // The first spot a metre clear of 221's nose on its connector or the lane beyond it.
    bool found = false;
    for (int path : {a.nextConn, sim.paths[a.nextConn].to}) {
      for (float s = 0.5f; !found && s < std::min(sim.paths[path].len, 30.f); s += 0.25f) {
        const auto at = sampleAt(sim.paths[path], s);
        b.path = path; b.s = s; b.p = at.p; b.h = at.h; b.yaw = yawOf(at.t);
        b.nextConn = path == a.nextConn ? -1 : (sim.paths[path].nexts.empty() ? -1 : sim.paths[path].nexts.front());
        found = clear();
      }
      if (found) break;
    }
    if (!clear()) {
      std::printf("connector %d len %.2f: no clear standing spot\n", b.path, sim.paths[b.path].len);
      for (const Car& q : sim.cars) std::printf("  %u gap %.3f\n", q.id, Sim::exitGap(mkObb(b.p, b.yaw, b.hl, b.hw), mkObb(q.p, q.yaw, q.hl, q.hw)));
      return false;
    }
    std::printf("standing car on path %d at s=%.2f, %.3f m past car 221\n", b.path, b.s,
                Sim::exitGap(mkObb(b.p, b.yaw, b.hl, b.hw), mkObb(a.p, a.yaw, a.hl, a.hw)));
    sim.cars.push_back(b);
  }
  sim.spawnT = 1e9f;
  sim.resetPlayer(kCruiser, kCruiserYaw);
  sim.ap = {};
  sim.ap.path = 471;
  sim.ap.s = 27.8f;
  sim.ap.goal = kCruiserYaw;
  sim.ap.waitingFor = 221;
  sim.ap.held = kHeld;
  sim.publish();
  return true;
}

struct Outcome { float moved221 = 0, moved96 = 0, cruiser = 0, minGap = 1e9f, minCruiser = 1e9f, longestStand = 0, released = -1, rolled = -1;
                 int hits = 0; uint32_t pair[2]{}; };

Outcome replay(Motion& motion, bool blocker, float seconds) {
  auto& sim = *motion.m;
  Outcome out;
  if (!stage(motion, blocker)) { check(false, "staging"); return out; }
  const V2 a0 = sim.cars[index(sim, 221)].p, b0 = sim.cars[index(sim, 96)].p, p0 = sim.P.p;
  float stand = 0;
  for (int tick = 0; tick < int(seconds * 120); ++tick) {
    auto control = motion.autopilot();
    motion.step(1.f / 120, control);
    const int a = index(sim, 221), b = index(sim, 96);
    if (std::getenv("PASSCREEP_TIMELINE") && tick % 30 == 0 && tick < 120 * 12) {
      for (int j : {a, b}) if (j >= 0) {
        const Car& c = sim.cars[j];
        std::printf("  t=%.2f %u path %d s=%.2f v=%.2f acc=%.2f stun=%.2f pass=%u wait=%u back=%.2f gw=%.2f idle=%.2f why=%d\n", tick / 120.f, c.id,
                    c.path, c.s, c.speed, c.acc, c.stun, c.passId, c.waitingFor, c.backLeft, c.giveWay, c.idle, c.why);
      }
      std::printf("  t=%.2f Cruiser u=%.2f waiting on %u held %.2f why %d\n", tick / 120.f, sim.P.u, sim.ap.waitingFor, sim.ap.held, sim.ap.why);
    }
    if (a >= 0) {
      out.moved221 = std::max(out.moved221, len(sim.cars[a].p - a0));
      if (out.released < 0 && sim.cars[a].stun <= 0) out.released = tick / 120.f;
    }
    if (b >= 0) out.moved96 = std::max(out.moved96, len(sim.cars[b].p - b0));
    out.cruiser = std::max(out.cruiser, len(sim.P.p - p0));
    if (out.rolled < 0 && len(sim.P.p - p0) > 1) out.rolled = tick / 120.f;
    stand = std::fabs(sim.P.u) < 0.3f ? stand + 1.f / 120 : 0;
    if (out.rolled >= 0 && stand > out.longestStand) {  // stands after the jam has cleared
      out.longestStand = stand;
      if (std::getenv("PASSCREEP_TRACE") && int(stand * 120) % 600 == 0)
        std::printf("  Cruiser stand %.1f s at (%.1f,%.1f) path %d waiting on %u why %d\n", stand, sim.P.p.x, sim.P.p.z, sim.ap.path,
                    sim.ap.waitingFor, sim.ap.why);
    }
    const Obb cruiser = mkObb(sim.P.p, sim.P.yaw, HL, HW);
    for (size_t i = 0; i < sim.cars.size(); ++i) {
      const Car& c = sim.cars[i];
      const Obb ci = mkObb(c.p, c.yaw, c.hl, c.hw);
      if (len(c.p - sim.P.p) < 12) out.minCruiser = std::min(out.minCruiser, Sim::exitGap(cruiser, ci));
      for (size_t k = i + 1; k < sim.cars.size(); ++k) {
        const Car& q = sim.cars[k];
        if (len(c.p - q.p) > 12 || std::fabs(c.h - q.h) > 1.3f) continue;
        const float g = Sim::exitGap(ci, mkObb(q.p, q.yaw, q.hl, q.hw));
        if (g < out.minGap) { out.minGap = g; out.pair[0] = c.id; out.pair[1] = q.id; }
        if (std::getenv("PASSCREEP_TRACE") && g < 0.1f)
          std::printf("  t=%.3f %u v=%.2f s=%.2f path %d / %u v=%.2f s=%.2f path %d gap %.3f\n", tick / 120.f, c.id, c.speed, c.s,
                      c.path, q.id, q.speed, q.s, q.path, g);
      }
    }
  }
  out.hits = motion.telemetry().hits;
  return out;
}

void print(const char* what, const Outcome& o) {
  std::printf("%s: car221 moved %.2f m (stun off at %.2f s), car96 %.2f m, Cruiser %.2f m (rolling from %.2f s), longest "
              "later Cruiser stand %.2f s, closest cars %.3f m (%u, %u), closest to Cruiser %.3f m, hits %d\n",
              what, o.moved221, o.released, o.moved96, o.cruiser, o.rolled, o.longestStand, o.minGap, o.pair[0], o.pair[1],
              o.minCruiser, o.hits);
}
}  // namespace

int main() {
  auto map = loadMap("assets/pearl.map");
  Motion motion;
  motion.setSeed(3201);
  motion.setTrafficDensity(0);
  motion.init(map);
  auto& sim = *motion.m;
  if (!stage(motion, false)) { std::printf("FAIL the logged geometry no longer matches the lane graph\n"); return 1; }
  {
    // The fixture rests inside the bubble, clear of the Cruiser's real body, with 221 ahead and leaving.
    const Car& a = sim.cars[index(sim, 221)];
    const float gap = Sim::exitGap(mkObb(sim.P.p, sim.P.yaw, HL, HW), mkObb(a.p, a.yaw, a.hl, a.hw));
    std::printf("staged gap Cruiser to car 221 %.3f m\n", gap);
    check(gap > 0 && gap < 0.25f, "car 221 does not rest inside the 0.25 m contact bubble");
  }
#ifdef PASSCREEP_BEFORE
  const Outcome o = replay(motion, false, 60);
  print("before", o);
  check(o.moved221 < 0.05f, "the jam did not reproduce: car 221 moved");
  check(o.moved96 < 0.05f, "the jam did not reproduce: car 96 moved");
  check(o.cruiser < 0.5f, "the jam did not reproduce: the Cruiser moved");
  check(o.released < 0, "the jam did not reproduce: the stun lapsed");
#else
  // Static gates of the rule on the logged pose.
  auto gate = [&](auto change) { stage(motion, false); sim.ap.held = 4.5f; change(); return sim.passCreepFree(sim.cars[index(sim, 221)]); };
  check(gate([] {}), "proven stagnation behind the car did not release the bubble");
  check(!gate([&] { sim.ap.held = 3.9f; }), "released before 4 s of proven standing");
  check(!gate([&] { sim.P.u = 0.5f; }), "released while the Cruiser rolls");
  check(!gate([&] { sim.P.u = -0.5f; }), "released while the Cruiser reverses");
  check(!gate([&] { sim.ap.waitingFor = 96; }), "released for a car the Cruiser is not waiting on");
  check(!gate([&] { sim.cars[index(sim, 221)].yaw += PI; }), "released a car facing the Cruiser");
  check(!gate([&] { sim.cars[index(sim, 221)].yaw += 1.2f; }), "released a car across the Cruiser");
  check(!gate([&] { sim.cars[index(sim, 221)].backLeft = 0.5f; }), "released a reversing car");
  check(!gate([&] { sim.cars[index(sim, 221)].giveWay = 2; }), "released a holding car");
  check(!gate([&] { sim.P.p = sim.P.p + fwd2(sim.P.yaw) * 0.3f; }), "released a car in real contact with the Cruiser");
  check(!gate([&] { sim.P.p = sim.P.p + fwd2(sim.P.yaw) * 10.4f; sim.ap.waitingFor = 221; }),
        "released a car the Cruiser stands ahead of");
  // The jam clears through the ordinary drivers, with no contact.
  const Outcome o = replay(motion, false, 60);
  print("after", o);
  check(o.released >= 0 && o.released < 2.5f, "the stun did not lapse within 1 s of 4 s proven standing");
  check(o.moved221 > 10, "car 221 did not drive on");
  check(o.moved96 > 10, "car 96 did not drive on");
  check(o.cruiser > 20, "the Cruiser did not drive on");
  check(o.longestStand < 40, "the Cruiser stood 40 s or more after the jam cleared");
  check(o.hits == 0, "the Cruiser hit something");
  check(o.minGap > 0, "two traffic bodies met");
  check(o.minCruiser > 0, "a traffic body met the Cruiser");
  // Danger control: with a car standing a metre past 221's nose the bubble still lets go, but 221 keeps clear.
  const Outcome d = replay(motion, true, 30);
  print("blocked", d);
  check(d.moved221 < 1.0f, "car 221 drove into the standing car");
  check(d.minGap > 0, "two traffic bodies met beside the standing car");
  check(d.minCruiser > 0 && d.hits == 0, "the Cruiser touched traffic beside the standing car");
#endif
  std::printf("passcreep failures=%d\n", failures);
  return failures ? 1 : 0;
}
