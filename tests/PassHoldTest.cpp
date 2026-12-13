// Pass hold replay (docs/PassHold.md). Real map, recorded ARM trace of the key 2 trap:
// Apple ARM, 120 Hz, 31f609d, density 1, seed 3201 (motion-arm/2-3201.log). Car 409 on 3212 backed 6.29 -> 4.04
// for car 446 on 5187 (bound for 12030); 446 was granted the pass over 409 at 218.725 s, 409's 2 s giveWay ran out
// at 218.75 s, it crept to 5.02 and both stood 0.029 m apart for good. The Cruiser stood behind 304 on 3543.
// Scenes are placed from the logged state rows through Motion's private state (-fno-access-control).
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace pearl;
using Sim = Motion::Impl;

// Logged fields: id, path, next, s, speed, acc, hl, hw, vScale, T, waitingFor, idle, passId, stoppedFor, giveWay,
// and the logged x, z for a pose check.
struct Rec { uint32_t id; int path, next; float s, speed, acc, hl, hw, vScale, T; uint32_t wait; float idle;
             uint32_t pass; float stopped, giveWay, x, z; };
struct Scene { const char* name; float t, held; Rec cars[4]; };
constexpr float kCruiserX = 82.10f, kCruiserZ = -155.92f, kCruiserYaw = 112.01f * 3.14159265f / 180;
// 216.750 s: 409 has just finished its withdrawal (giveWay 1.98 s left), 446 stands at 4.55 before its pass.
constexpr Scene kAfterBack{"216.750 s, 409 just withdrawn", 216.75f, 5.3f, {
    {304, 3543, 12043, 162.2637f, 0.65941f, 0.365544f, 1.95f, 0.85f, 0.831593f, 1.12623f, 397, 0, 0, 0, 0, 98.93043f, -149.155792f},
    {397, 12042, -1, 3.3912f, 0.59786f, 0.091955f, 2.45f, 0.925f, 0.925119f, 1.47255f, 409, 0, 0, 0, 0, 105.09696f, -146.426773f},
    {446, 5187, 12030, 4.5483f, 0, 0, 2.6f, 1.0f, 0.865602f, 1.77187f, 409, 0.4f, 0, 0.566666f, 0, 111.64230f, -141.363846f},
    {409, 3212, 12025, 4.0379f, 0, 0, 2.6f, 1.0f, 1.042684f, 1.14152f, 446, 7.0f, 0, 0.016667f, 1.983333f, 102.59404f, -142.000366f}}};
// 213.500 s: the approach, before 409 starts backing (both nose to nose, each waiting on the other).
constexpr Scene kApproach{"213.500 s, approach before the withdrawal", 213.5f, 2.0f, {
    {304, 3543, 12043, 161.8389f, 0.79338f, -0.024089f, 1.95f, 0.85f, 0.831593f, 1.12623f, 397, 0, 0, 0, 0, 98.53491f, -149.311050f},
    {397, 12042, -1, 2.8927f, 0, -6.6f, 2.45f, 0.925f, 0.925119f, 1.47255f, 409, 2.05f, 0, 3.750022f, 0, 104.68832f, -146.711365f},
    {446, 5187, 12030, 3.8956f, 0, -6.6f, 2.6f, 1.0f, 0.865602f, 1.77187f, 409, 1.6f, 0, 2.65834f, 0, 112.28770f, -141.461395f},
    {409, 3212, 12025, 6.2879f, 0, -6.6f, 2.6f, 1.0f, 1.042684f, 1.14152f, 446, 4.6f, 0, 6.074993f, 0, 104.71423f, -141.247269f}}};

float gap(const Sim::Car& a, const Sim::Car& b) {
  return Sim::passHoldGap(mkObb(a.p, a.yaw, a.hl, a.hw), mkObb(b.p, b.yaw, b.hl, b.hw));
}
int find(const Sim& s, uint32_t id) {
  for (size_t i = 0; i < s.cars.size(); ++i) if (s.cars[i].id == id) return int(i);
  return -1;
}
float poseError = 0;
void place(Motion& m, const Scene& sc) {
  Sim& s = *m.m;
  m.reset(Vec3{kCruiserX, 0, kCruiserZ}, kCruiserYaw);
  s.cars.clear();
  s.passHolds.clear();
  for (const Rec& r : sc.cars) {
    Sim::Car c;
    c.id = r.id; c.path = r.path; c.nextConn = r.next; c.s = r.s; c.speed = r.speed; c.acc = r.acc;
    c.hl = r.hl; c.hw = r.hw; c.vScale = r.vScale; c.T = r.T; c.idle = r.idle; c.stoppedFor = r.stopped;
    c.waitingFor = r.wait; c.passId = r.pass; c.giveWay = r.giveWay; c.braking = r.speed < 0.05f;
    for (uint32_t k = 0; k < kCarStyles; ++k)
      if (std::fabs(kDims[k].length * 0.5f - r.hl) < 1e-3f && std::fabs(kDims[k].width * 0.5f - r.hw) < 1e-3f) c.style = k;
    Smp sm = sampleAt(s.paths[c.path], c.s);
    c.p = sm.p; c.yaw = yawOf(sm.t); c.h = sm.h;
    poseError = std::max(poseError, len(c.p - V2{r.x, r.z}));
    s.cars.push_back(c);
  }
  s.ap.held = sc.held;
  s.nextId = 500;
}

struct Outcome {
  int hits = 0;
  float minGap = 100, pairMin = 100, holdMax = 0, s409min = 100, s409max = -100, cruiserMoved = 0;
  float passAt = -1, leftAt = -1, depart409 = -1, creepDuringPass = 0;
  float closing = 0, pairLast = -1, s409Last = -1;
  bool overlap = false, leftOnto12030 = false, passed409 = false;
};
// mergeGrid false switches off only the later MergeGrid hold (69b9b37, src/MergeGrid.inl), which landed after the
// trace and shortens 409's creep in Scene B by 0.13 m: the stock code as it stood when the trap was logged.
Outcome run(Motion& m, const Scene& sc, bool hook, int seconds, float freeze446 = 0, bool mergeGrid = true) {
  Sim& s = *m.m;
  place(m, sc);
  s.passHoldOn = hook;
  s.mergeGridEnabled = mergeGrid;
  Outcome out;
  const float cruiserX = s.P.p.x, cruiserZ = s.P.p.z;
  float start409 = s.cars[find(s, 409)].s;
  for (int i = 1; i <= seconds * 120; ++i) {
    if (freeze446 > 0) {  // the stale case: the passer can never move (a long stun, as after touching the Cruiser)
      const int q = find(s, 446);
      if (q >= 0 && s.cars[q].passId == 409) s.cars[q].stun = std::max(s.cars[q].stun, 0.5f);
    }
    m.step(1.f / 120, m.autopilot());
    const float t = i / 120.f;
    for (size_t a = 0; a < s.cars.size(); ++a)
      for (size_t b = a + 1; b < s.cars.size(); ++b) {
        if (len(s.cars[a].p - s.cars[b].p) > 12 || std::fabs(s.cars[a].h - s.cars[b].h) > 1.3f) continue;
        const float g = gap(s.cars[a], s.cars[b]);
        out.minGap = std::min(out.minGap, g);
        if (g <= 0) out.overlap = true;
      }
    const int c = find(s, 409), q = find(s, 446);
    if (c >= 0) {
      const Sim::Car& v = s.cars[c];
      if (v.path == 3212) { out.s409min = std::min(out.s409min, v.s); out.s409max = std::max(out.s409max, v.s); }
      if (out.depart409 < 0 && (v.path != 3212 || v.s > start409 + 3.0f)) out.depart409 = t;
    }
    if (q >= 0) {
      const Sim::Car& w = s.cars[q];
      if (w.passId == 409) {
        if (out.passAt < 0) { out.passAt = t; start409 = c >= 0 ? s.cars[c].s : start409; }
        if (c >= 0 && s.cars[c].path == 3212) out.creepDuringPass = std::max(out.creepDuringPass, s.cars[c].s - start409);
        // 409 driving forward while the pass is on must never close on the passer.
        if (c >= 0) {
          const float g = gap(s.cars[c], w);
          if (out.pairLast >= 0 && s.cars[c].path == 3212 && s.cars[c].s > out.s409Last + 1e-4f)
            out.closing += std::max(0.0f, out.pairLast - g);  // cumulative
          out.pairLast = g; out.s409Last = s.cars[c].path == 3212 ? s.cars[c].s : 1e9f;
        }
      } else out.pairLast = -1;
      if (c >= 0 && (w.path == 5187 || w.path == 12030)) out.pairMin = std::min(out.pairMin, gap(s.cars[c], w));
      if (w.path == 12030 && w.s > 3.0f) out.leftOnto12030 = true;
      if (out.leftAt < 0 && (w.path != 5187 && w.path != 12030)) out.leftAt = t;
      if (out.leftAt < 0 && w.path == 12030 && w.s > 3.0f) out.leftAt = t;
    } else if (out.leftAt < 0) out.leftAt = t;
    for (const auto& h : s.passHolds) out.holdMax = std::max(out.holdMax, h.held);
  }
  s.mergeGridEnabled = true;
  out.hits = m.telemetry().hits;
  out.cruiserMoved = len(s.P.p - V2{cruiserX, cruiserZ});
  return out;
}
void show(const char* tag, const Outcome& o) {
  std::printf("  %-7s hits %d minGap %.3f pair409/446 %.3f pass@%.2f creep-in-pass %.2f m 446-clear@%.2f 409-depart@%.2f "
              "409 s %.2f..%.2f closing-in-pass %.3f m hold %.2f s Cruiser moved %.1f m\n",
              tag, o.hits, o.minGap, o.pairMin, o.passAt, o.creepDuringPass, o.leftAt, o.depart409, o.s409min, o.s409max, o.closing,
              o.holdMax, o.cruiserMoved);
}
}  // namespace

int main() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  Sim& s = *m.m;
  bool ok = true;
  auto check = [&](const char* what, bool good) { std::printf("  %-72s %s\n", what, good ? "pass" : "FAIL"); ok &= good; };

  place(m, kAfterBack);
  std::printf("replayed pose error vs logged x,z: %.3f m\n", poseError);
  check("recorded poses land on the logged road positions (< 0.15 m)", poseError < 0.15f);

  // Unit cases on the exact arrangement just after the withdrawal.
  {
    place(m, kAfterBack);
    const int c = find(s, 409), q = find(s, 446);
    std::printf("409/446 road-plane gap at 216.750: %.3f m (log 3.487)\n", gap(s.cars[c], s.cars[q]));
    check("no pass granted yet: no hold (stock behaviour)", s.passHolder(c) < 0);
    s.cars[q].passId = 409;
    check("446 passing 409, 409 under giveWay, creep closes on 446: hold", s.passHolder(c) == q);
    s.cars[c].giveWay = 0;
    check("negative: 409 has no giveWay left (never withdrew): no hold", s.passHolder(c) < 0);
    s.cars[c].giveWay = 1; s.cars[c].waitingFor = 304;
    check("negative: 409 is not waiting on the passer: no hold", s.passHolder(c) < 0);
    s.cars[c].waitingFor = 446; s.cars[c].speed = 0.5f;
    check("negative: 409 already moving: no hold", s.passHolder(c) < 0);
    s.cars[c].speed = 0; s.cars[q].backLeft = 1;
    check("negative: passer backing: no hold", s.passHolder(c) < 0);
    s.cars[q].backLeft = 0;
    // Mirror: put 409 behind the passer's side so its creep opens the gap (409 placed 6 m further along its lane
    // would leave the lane; instead move the passer behind 409's tail along 3212).
    Smp sm = sampleAt(s.paths[3212], std::max(0.0f, s.cars[c].s - 6.5f));
    s.cars[q].p = sm.p; s.cars[q].yaw = yawOf(sm.t);
    check("negative: creep forward opens the gap to the passer: no hold", s.passHolder(c) < 0);
  }

  s.passHolds.push_back({409, 446, 11, 1});
  m.reset(Vec3{kCruiserX, 0, kCruiserZ}, kCruiserYaw);
  check("new drive starts with no give-way history from reused vehicle IDs", s.passHolds.empty());

  std::printf("Scene A, %s, 40 s:\n", kAfterBack.name);
  Outcome before = run(m, kAfterBack, false, 40);
  show("before", before);
  Outcome after = run(m, kAfterBack, true, 40);
  show("after", after);
  check("before: stock code reproduces the trap (409 creeps > 0.5 m in 446's pass)", before.creepDuringPass > 0.5f);
  check("before: 446 never clears onto 12030", before.leftAt < 0);
  check("before: 409's creep closes on the passer (> 0.1 m)", before.closing > 0.1f);
  check("after: 409 never closes on 446 while the pass is on (< 0.005 m)", after.passAt > 0 && after.closing < 0.005f);
  check("after: 446 completes the pass and clears onto 12030", after.leftAt > 0);
  check("after: 409 departs once the pass is clear", after.depart409 > after.leftAt && after.leftAt > 0);
  check("after: no body overlap, no Cruiser hits", !after.overlap && after.hits == 0);
  check("after: hold bounded (<= kPassMax)", after.holdMax <= Sim::kPassMax + 0.01f);

  std::printf("Scene B, %s, 60 s:\n", kApproach.name);
  Outcome b0 = run(m, kApproach, false, 60);
  show("before", b0);
  Outcome b1 = run(m, kApproach, true, 60);
  show("after", b1);
  check("approach after: no body overlap, no Cruiser hits", !b1.overlap && b1.hits == 0);
  // With MergeGrid, stock 409 stops 0.13 m shorter and 446 squeezes out late; the creep still closes on the passer
  // to the logged lock distance (0.029 m), so the unguarded case stays a near-contact failure.
  check("approach before: 409 closes on 446 to near contact (< 0.05 m) in its pass", b0.closing > 0.1f && b0.pairMin < 0.05f);
  check("approach after: 446 clears and 409 departs", b1.leftAt > 0 && b1.depart409 > b1.leftAt);
  check("approach after: 409 never closes on 446 while the pass is on", b1.closing < 0.005f);
  check("approach after: 409/446 keep more than 0.3 m", b1.pairMin > 0.3f);

  // The original locked witness: the same approach with only MergeGrid off, as the code stood at the trace.
  std::printf("Scene B at the trace (MergeGrid off), %s, 60 s:\n", kApproach.name);
  Outcome l0 = run(m, kApproach, false, 60, 0, false);
  show("before", l0);
  Outcome l1 = run(m, kApproach, true, 60, 0, false);
  show("after", l1);
  check("trace before: stock trap reproduced (446 never clears, < 0.05 m)", l0.leftAt < 0 && l0.closing > 0.1f && l0.pairMin < 0.05f);
  check("trace after: 446 clears and 409 departs", l1.leftAt > 0 && l1.depart409 > l1.leftAt);
  check("trace after: 409 never closes on 446, no overlap, no hits", l1.closing < 0.005f && !l1.overlap && l1.hits == 0);

  std::printf("Stale intent: 446 granted the pass but held by a stun for good, 30 s:\n");
  Outcome st = run(m, kAfterBack, true, 30, 1);
  show("stale", st);
  check("stale: hold lapses within kPassStale + 1 s of the pass, 409 not held for good",
        st.passAt > 0 && st.holdMax <= Sim::kPassStale + 1.0f);
  check("stale: no body overlap", !st.overlap);
  check("stale: 409 moves on under its ordinary checks once the hold lapses", st.s409max > 4.04f + 0.5f);

  std::printf(ok ? "passhold: all checks pass\n" : "passhold: FAILED\n");
  return ok ? 0 : 1;
}
