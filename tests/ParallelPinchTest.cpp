// Parallel pinch replay (docs/ParallelPinch.md). Real map, recorded approach of the key 8 trap:
// Apple ARM, commit 31f609d, seed 12345, density 1, 120 Hz. Car 666 on lane 802 heads for the 11.1 m link 804, where
// it draws the left turn 7384; car 667 is already on the right turn 7386 from 807. Both join lane 4347. Stock: 666
// enters 7384 at 10.5 m/s, both stand 3 mm apart from 495.65 s, each waiting on the other, the Cruiser held behind.
// Built twice by tests/check-parallelpinch.sh: -DPP_BASELINE (hook returns at once) and with the hook.
// Uses -fno-access-control: the scene is placed through Motion's private state.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <cmath>
#include <cstdio>

namespace {
using namespace pearl;
using Sim = Motion::Impl;

// Logged state: id, path, next, s, speed, acc, yaw, hl, hw, vScale, T, x, z, decT, waitingFor.
struct Rec { uint32_t id; int path, next; float s, speed, acc, yaw, hl, hw, vScale, T, x, z, decT; uint32_t wait; };
struct Snapshot { float t; Vec3 cruiser; float cruiserYawDeg, cruiserKmh; Rec cars[5]; };
const Snapshot kSnaps[] = {
  {494.0f, {1492.86f, 0, 766.40f}, -25.72f, 34.55f, {
   {667, 7386, -1, 3.1681f, 3.95815f, -1.499631f, 0.15340f, 1.95f, 0.85f, 1.018751f, 1.42475f, 1478.38196f, 729.066284f, 0.053333f, 0},
   {647, 4345, -1, 16.2337f, 1.96814f, -0.321135f, 1.25395f, 1.95f, 0.85f, 0.987981f, 1.35090f, 1487.26660f, 711.327881f, 0.035f, 644},
   {666, 802, 7377, 55.4974f, 13.86699f, 0.347453f, 2.84106f, 2.65f, 0.975f, 1.041176f, 1.16727f, 1468.84058f, 712.140198f, 0.036667f, 0},
   {644, 4345, -1, 25.0790f, 0.30739f, -0.218430f, 1.52370f, 2.475f, 0.99f, 0.926765f, 1.73422f, 1496.01074f, 710.200256f, 0.01f, 0},
   {654, 7380, -1, 4.1558f, 1.02376f, 1.901144f, 0.80515f, 2.4f, 0.925f, 0.882233f, 1.48042f, 1475.67358f, 716.143799f, 0.033333f, 647}}},
  {493.5f, {1494.96f, 0, 770.73f}, -26.20f, 34.61f, {
   {667, 7386, -1, 0.8095f, 5.52947f, -2.880715f, -0.31247f, 1.95f, 0.85f, 1.018751f, 1.42475f, 1478.39600f, 731.402710f, 0.028333f, 0},
   {647, 4345, -1, 15.1922f, 2.24526f, -0.989760f, 1.25109f, 1.95f, 0.85f, 0.987981f, 1.35090f, 1486.27686f, 711.652344f, 0.001667f, 644},
   {666, 802, 7377, 48.6114f, 13.66815f, 0.459821f, 2.84108f, 2.65f, 0.975f, 1.041176f, 1.16727f, 1466.80200f, 705.562805f, 0.011667f, 0},
   {644, 4345, -1, 24.8952f, 0.43533f, -0.299562f, 1.52370f, 2.475f, 0.99f, 0.926765f, 1.73422f, 1495.82703f, 710.208923f, 0.043333f, 0},
   {654, 7380, -1, 3.3090f, 2.41715f, -0.039109f, 0.60755f, 2.4f, 0.925f, 0.882233f, 1.48042f, 1475.10291f, 716.767334f, 0.008333f, 647}}},
};

bool ok = true;
void check(bool good, const char* what) { std::printf("  %-70s %s\n", what, good ? "pass" : "FAIL"); ok &= good; }
int find(const Sim& s, uint32_t id) { for (size_t i = 0; i < s.cars.size(); ++i) if (s.cars[i].id == id) return int(i); return -1; }
float gap(const Sim::Car& a, const Sim::Car& b) { return Sim::partnerGap(mkObb(a.p, a.yaw, a.hl, a.hw), mkObb(b.p, b.yaw, b.hl, b.hw)); }

void place(Motion& m, const Snapshot& snap) {
  Sim& s = *m.m;
  m.reset(snap.cruiser, snap.cruiserYawDeg * float(M_PI) / 180);
  s.P.u = snap.cruiserKmh / 3.6f;
  s.cars.clear();
  for (const Rec& r : snap.cars) {
    Sim::Car c;
    c.id = r.id; c.path = r.path; c.nextConn = r.next; c.s = r.s; c.speed = r.speed; c.acc = r.acc; c.yaw = r.yaw;
    c.hl = r.hl; c.hw = r.hw; c.vScale = r.vScale; c.T = r.T; c.decT = r.decT; c.waitingFor = r.wait; c.braking = r.acc < -0.7f;
    for (uint32_t k = 0; k < kCarStyles; ++k)
      if (std::fabs(kDims[k].length * 0.5f - r.hl) < 1e-3f && std::fabs(kDims[k].width * 0.5f - r.hw) < 1e-3f) c.style = k;
    const Smp sm = sampleAt(s.paths[c.path], c.s);
    c.p = sm.p; c.h = sm.h;
    if (len(c.p - V2{r.x, r.z}) > 0.01f) { std::printf("  car %u placed %.3f m off its log\n", r.id, len(c.p - V2{r.x, r.z})); ok = false; }
    s.cars.push_back(c);
  }
  s.nextId = 900;
}

struct Outcome {
  float firstEarly = -1, earlyAcc = 0, firstPair = -1, entry = -1, stop667 = -1, out667 = -1, out666 = -1, minGap = 100, pairEnd = 0;
  float peakBrake = 0, maxStep = 0, held = 0, cruiserMoved = 0; int turn666 = -1, hits = 0;
};
Outcome replay(Motion& m, const Snapshot& snap, float seconds, uint64_t stream) {
  Sim& s = *m.m;
  place(m, snap);
  if (stream) { s.rng = Rng(); s.rng.s ^= stream * 0x9E3779B97F4A7C15ull; }
  Outcome r;
  const int hits0 = m.telemetry().hits;
  const V2 cruiser0 = s.P.p;
  std::unordered_map<uint32_t, V2> last; for (auto& c : s.cars) last[c.id] = c.p;
  for (int k = 1; k <= int(seconds * 120); ++k) {
    m.step(1.f / 120, m.autopilot());
    const float t = k / 120.f;
    for (size_t a = 0; a < s.cars.size(); ++a)
      for (size_t b = a + 1; b < s.cars.size(); ++b)
        if (len(s.cars[a].p - s.cars[b].p) < 12 && std::fabs(s.cars[a].h - s.cars[b].h) < 1.3f)
          r.minGap = std::min(r.minGap, gap(s.cars[a], s.cars[b]));
    for (const Sim::Car& c : s.cars) {
      if (auto w = last.find(c.id); w != last.end()) r.maxStep = std::max(r.maxStep, len(c.p - w->second));
      last[c.id] = c.p;
    }
    const int a = find(s, 666), b = find(s, 667);
    if (a >= 0) {
      const Sim::Car& x = s.cars[a];
      r.peakBrake = std::max(r.peakBrake, -x.acc);
      if (r.firstEarly < 0 && x.acc < -0.7f && (x.path == 802 || x.path == 7377)) { r.firstEarly = t; r.earlyAcc = x.acc; }
      if (r.firstPair < 0 && x.acc <= -(Sim::kPairBrake - 1e-3f)) r.firstPair = t;
      if (r.entry < 0 && x.path == 804) r.entry = x.speed;
      if (x.path == 804 && x.nextConn >= 0) r.turn666 = x.nextConn;
      if (r.out666 < 0 && x.path != 802 && x.path != 7377 && x.path != 804 && !s.paths[x.path].conn) r.out666 = t;
    }
    if (b >= 0) {
      const Sim::Car& y = s.cars[b];
      if (r.stop667 < 0 && y.speed < 0.01f && y.path == 7386) r.stop667 = t;
      if (r.out667 < 0 && y.path != 7386) r.out667 = t;
    }
    if (a >= 0 && b >= 0) {
      const Sim::Car& x = s.cars[a]; const Sim::Car& y = s.cars[b];
      r.held = x.speed < 0.05f && y.speed < 0.05f && x.waitingFor == y.id && y.waitingFor == x.id ? r.held + 1.f / 120 : 0;
      r.pairEnd = gap(x, y);
    }
  }
  r.hits = m.telemetry().hits - hits0;
  r.cruiserMoved = len(s.P.p - cruiser0);
  return r;
}
void print(const char* what, const Outcome& r) {
  std::printf("%s: 666 early brake %.3f s (%.2f m/s^2), pair brake %.3f s, onto 804 at %.2f m/s, turn %d, 667 stops %.3f s, "
              "667 out %.3f s, 666 out %.3f s, mutual hold at end %.2f s, pair gap at end %.3f m, min gap %.3f m, peak brake "
              "%.2f m/s^2, largest step %.3f m, hits %d, Cruiser moved %.1f m\n",
              what, r.firstEarly, r.earlyAcc, r.firstPair, r.entry, r.turn666, r.stop667, r.out667, r.out666, r.held, r.pairEnd,
              r.minGap, r.peakBrake, r.maxStep, r.hits, r.cruiserMoved);
}
#ifndef PP_BASELINE
constexpr float kWarnS = 58.2f;  // m along 802
float probe(Motion& m, const Snapshot& snap, void (*edit)(Sim&)) {
  Sim& s = *m.m;
  place(m, snap);
  // 666 moved on along 802 to where the stock replay stands at its first warning (494.19 s).
  Sim::Car& c = s.cars[find(s, 666)];
  c.s = kWarnS; const Smp sm = sampleAt(s.paths[c.path], c.s); c.p = sm.p; c.h = sm.h;
  if (edit) edit(s);
  Sim::DrvOut o; o.acc = 0.3f;
  s.parallelPinch(find(s, 666), o);
  return o.acc;
}
#endif
}  // namespace

int main() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  Sim& s = *m.m;
  std::printf("Geometry: 804 %.2f m (draw to 7384 %.2f m), 7384 to %d, 7386 to %d, 7384 conflicts 7386 %d\n", s.paths[804].len,
              s.paths[804].len - s.paths[7384].inTrim - s.paths[7377].outTrim, s.paths[7384].to, s.paths[7386].to,
              int(std::find(s.paths[7384].conflicts.begin(), s.paths[7384].conflicts.end(), 7386) != s.paths[7384].conflicts.end()));
  const Snapshot& at494 = kSnaps[0];
  const Snapshot& at4935 = kSnaps[1];
#ifndef PP_BASELINE
  // Direct decisions on the recorded 494.000 s scene with 666 at s 58.2 on 802 (4.3 m before 804).
  const float now = probe(m, at494, nullptr);
  std::printf("Decision for 666 at 802 s %.1f, 13.87 m/s: acc %.2f m/s^2\n", kWarnS, now);
  check(now <= -Sim::kComfortBrake && now >= -Sim::kPairBrake, "Advance braking stays between the comfort and pair limits");
  check(probe(m, at494, [](Sim& s) { s.cars[find(s, 666)].s = 50.0f; }) == 0.3f, "refused: further back (802 s 50), comfort braking still enough later");
  check(probe(m, at494, [](Sim& s) { s.cars.erase(s.cars.begin() + find(s, 667)); }) == 0.3f, "refused: no car on the joining turn");
  check(probe(m, at494, [](Sim& s) { s.cars[find(s, 666)].speed = 11.0f; }) == 0.3f, "refused: approach already slow enough (11 m/s)");
  check(probe(m, at494, [](Sim& s) {
          Sim::Car& q = s.cars[find(s, 667)]; q.path = 7385; q.s = 0.8f;
          const Smp sm = sampleAt(s.paths[q.path], q.s); q.p = sm.p; q.yaw = yawOf(sm.t); q.h = sm.h;
        }) == 0.3f, "refused: car on a conflicting connector with another exit (7385)");
  check(probe(m, at494, [](Sim& s) { s.cars[find(s, 667)].h += 5; }) == 0.3f, "refused: joining car on another deck");
  check(probe(m, at494, [](Sim& s) {
          Sim::Car& q = s.cars[find(s, 667)]; q.s = 8.4f; q.speed = 4;
          const Smp sm = sampleAt(s.paths[q.path], q.s); q.p = sm.p; q.yaw = yawOf(sm.t); q.h = sm.h;
        }) == 0.3f, "refused: joining car already at its exit");
  check(probe(m, at494, [](Sim& s) { s.cars[find(s, 666)].backLeft = 0.5f; }) == 0.3f, "refused: approaching car reversing");
#endif
  // Each snapshot is replayed with eight traffic random streams (variant 0 is the stream reset() leaves). The stream
  // decides 666's turn on 804 and later spawns; only replays where 666 draws the left turn 7384 meet 667 in the pinch.
  float warnAt[2] = {-1, -1};
  for (const Snapshot* snap : {&at494, &at4935}) {
    int pinch = 0, held = 0, clean = 0;
    for (uint64_t v = 0; v < 8; ++v) {
      const Outcome r = replay(m, *snap, 30, v);
      char name[64]; std::snprintf(name, sizeof name, "Replay %.3f s stream %d", snap->t, int(v));
      print(name, r);
      const bool safe = r.hits == 0 && r.minGap > 0 && r.peakBrake <= Sim::kPairBrake + 1e-3f && r.maxStep < 0.2f;
      if (r.turn666 == 7384) { ++pinch; held += r.held > 20; }
      clean += safe && r.held < 0.5f && r.out667 > 0 && r.out666 > 0;
      if (v == 0) warnAt[snap == &at4935] = r.firstEarly < 0 ? -1 : snap->t + r.firstEarly;
      if (snap == &at494 && v == 0) {
#ifdef PP_BASELINE
        check(r.turn666 == 7384 && r.held > 20 && r.pairEnd < 0.05f, "recorded stream: baseline reproduces the 666/667 mutual hold");
#else
        check(r.turn666 == 7384 && r.held < 0.5f && r.out667 > 0 && r.out666 > 0, "recorded stream: 666 takes 7384 behind 667, both leave");
#endif
      }
    }
    std::printf("Snapshot %.3f s: %d of 8 streams draw 7384, %d of those held for good, %d of 8 clear and contact free\n", snap->t,
                pinch, held, clean);
#ifndef PP_BASELINE
    check(pinch > 0 && held == 0 && clean == 8, "every stream: no mutual hold, no contact, both leave, braking within limits");
#endif
  }
#ifndef PP_BASELINE
  std::printf("Warning starts at %.3f s from the 494.000 s snapshot and %.3f s from the 493.500 s one\n", warnAt[0], warnAt[1]);
  check(warnAt[0] > 494 && std::fabs(warnAt[0] - warnAt[1]) < 0.1f, "warning starts at the same place from both snapshots");
#else
  check(warnAt[0] < 0 && warnAt[1] < 0, "baseline: no early warning on 802 or 7377");
#endif
  std::puts(ok ? "ParallelPinch: pass" : "ParallelPinch: FAIL");
  return ok ? 0 : 1;
}
