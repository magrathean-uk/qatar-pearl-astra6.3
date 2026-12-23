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
  s.backMarks.clear();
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

// Withdrawal guard replay (key 9, seed 3201, Apple ARM 120 Hz at 57b11b9, motion-arm/9-3201.log, Medina). Car 712 on
// 3818 backed 44.65 -> 43.15 from 478.75 s for 665 on the parallel lane 3817 (single-car retreat, no giveWay). 665
// was granted the pass over 712 at 480.10 s and turned off into 7590; 712 drove back to 43.48 by 481.20 s, 665 stood
// 0.017 m from it from 482.7 s for good (747 s locked, no hits). The Cruiser waited on 3817 behind 638.
// slot: position in Motion's car vector with the logged index modulo 5 (car[4] 712, car[11] 638, car[12] 665, ...):
// the decision cadence is 0.05 + 0.01 * (index % 5) s, and 712 is updated before 665 as in the capture. Free slots
// hold stunned stand-ins queued far back on lane 3553 (behind 644 at s184). decT: the logged decision timer.
struct Scene9 { const char* name; float t; Vec3 cruiser; float cruiserYawDeg; int n; Rec cars[10]; int slot[10]; float decT[10]; };
constexpr Scene9 kMedinaBefore{"478.700 s, 712 about to withdraw", 478.7f, {87.72f, 0, -109.84f}, -146.33f, 10, {
    {712, 3818, 7591, 44.6511f, 0.00000f, -3.432000f, 2.650000f, 0.975000f, 0.999005f, 1.25207f, 665, 4.049997f, 0, 7.408306f, 0.000000f, 75.04942f, -96.415405f},
    {638, 3817, 7590, 38.5219f, 0.00000f, -0.001047f, 2.650000f, 0.975000f, 0.988478f, 1.22059f, 712, 2.899998f, 0, 3.408350f, 0.000000f, 81.02052f, -99.809982f},
    {665, 3817, 7590, 46.0955f, 0.00000f, -6.600000f, 2.100000f, 0.900000f, 0.843081f, 1.23049f, 712, 5.550003f, 0, 8.224960f, 0.000000f, 76.83458f, -93.498314f},
    {605, 3542, 7122, 9.6170f, 7.45920f, 1.564280f, 2.600000f, 1.000000f, 0.910838f, 1.60259f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 133.54582f, -153.189957f},
    {718, 3546, 11994, 53.6872f, 0.00000f, -1.928836f, 1.950000f, 0.850000f, 0.876065f, 1.67148f, 0, 15.800042f, 0, 0.000000f, 0.000000f, 104.37636f, -119.836967f},
    {644, 3553, 12409, 184.3459f, 0.00000f, -2.500000f, 2.100000f, 0.900000f, 1.021926f, 1.57468f, 0, 2.399999f, 0, 0.000000f, 0.000000f, 137.51062f, -136.203827f},
    {738, 3550, 8840, 54.7138f, 7.64763f, 0.001694f, 2.600000f, 1.000000f, 0.859437f, 1.17709f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 84.90927f, -67.946854f},
    {737, 3538, 12402, 6.3400f, 11.33975f, -1.462397f, 2.400000f, 0.925000f, 0.903655f, 1.19576f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 120.51176f, -135.560623f},
    {678, 12041, -1, 2.7602f, 1.40012f, -0.706823f, 2.450000f, 0.925000f, 0.919024f, 1.30124f, 605, 0.000000f, 0, 0.000000f, 0.000000f, 112.00896f, -145.094543f},
    {736, 1799, 7589, 78.0550f, 2.43296f, -2.178277f, 2.650000f, 0.975000f, 0.838422f, 1.54054f, 712, 0.000000f, 0, 0.000000f, 0.000000f, 79.02415f, -106.803474f}},
    {4, 1, 7, 13, 0, 9, 2, 12, 6, 14}, {0.040000f, 0.001667f, 0.028333f, 0.063333f, 0.025000f, 0.023333f, 0.011667f, 0.020000f, 0.010000f, 0.073333f}};
// 480.250 s: 712 has just finished backing (43.15, standing, giveWay 0); 665 holds its pass and has started off.
constexpr Scene9 kMedinaAfter{"480.250 s, 712 just withdrawn, 665 passing", 480.25f, {85.82f, 0, -107.01f}, -146.21f, 10, {
    {712, 3818, 7591, 43.1508f, 0.00000f, 0.000000f, 2.650000f, 0.975000f, 0.999005f, 1.25207f, 665, 4.900001f, 0, 0.016667f, 0.000000f, 75.87865f, -97.665741f},
    {638, 3817, 7590, 38.5219f, 0.00000f, -0.001047f, 2.650000f, 0.975000f, 0.988478f, 1.22059f, 665, 4.099998f, 0, 4.958344f, 0.000000f, 81.02052f, -99.809982f},
    {665, 3817, 7590, 46.1065f, 0.22000f, 2.199994f, 2.100000f, 0.900000f, 0.843081f, 1.23049f, 0, 0.000000f, 712, 0.000000f, 0.000000f, 76.82851f, -93.489151f},
    {718, 3546, 11994, 55.3191f, 2.59920f, 1.947877f, 1.950000f, 0.850000f, 0.876065f, 1.67148f, 678, 0.000000f, 0, 0.000000f, 0.000000f, 105.19366f, -121.249374f},
    {644, 3553, 12409, 184.3459f, 0.00000f, -2.500000f, 2.100000f, 0.900000f, 1.021926f, 1.57468f, 0, 3.249998f, 0, 0.000000f, 0.000000f, 137.51062f, -136.203827f},
    {738, 3550, 8840, 66.5686f, 7.64878f, 0.000253f, 2.600000f, 1.000000f, 0.859437f, 1.17709f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 91.27824f, -77.945595f},
    {737, 4696, 6587, 6.7397f, 10.22469f, 2.056061f, 2.400000f, 0.925000f, 0.903655f, 1.19576f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 135.47072f, -130.602432f},
    {717, 3544, 12426, 31.6660f, 6.70086f, -4.940674f, 2.475000f, 0.990000f, 1.011907f, 1.71850f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 40.80630f, -29.701616f},
    {678, 12011, -1, 0.8826f, 4.35927f, 1.991810f, 2.450000f, 0.925000f, 0.919024f, 1.30124f, 605, 0.000000f, 0, 0.000000f, 0.000000f, 116.23255f, -144.788086f},
    {736, 1799, 7589, 80.0442f, 0.63407f, -0.085432f, 2.650000f, 0.975000f, 0.838422f, 1.54054f, 712, 0.000000f, 0, 0.000000f, 0.000000f, 78.44542f, -104.900299f}},
    {4, 1, 7, 0, 9, 2, 12, 3, 6, 14}, {0.048333f, 0.051667f, 0.053333f, 0.050000f, 0.031667f, 0.036667f, 0.045000f, 0.046667f, 0.060000f, 0.081667f}};

float poseError9 = 0;
// pre712: where 712 stood before its retreat (the withdrawal memory of the first call after the backing).
void place9(Motion& m, const Scene9& sc, float pre712 = -1) {
  Sim& s = *m.m;
  m.reset(sc.cruiser, sc.cruiserYawDeg * 3.14159265f / 180);
  s.cars.clear();
  s.passHolds.clear();
  s.backMarks.clear();
  int slots = 0;
  for (int k = 0; k < sc.n; ++k) slots = std::max(slots, sc.slot[k] + 1);
  std::vector<Sim::Car> placed(slots);
  for (int k = 0; k < slots; ++k) {  // stand-ins: stunned for good, far from the scene (re-stunned each step)
    Sim::Car& d = placed[k];
    d.id = 900 + k; d.path = 3553; d.nextConn = 12409; d.s = 10.0f + 6.0f * k; d.hl = 2.1f; d.hw = 0.9f; d.stun = 1e4f;
    Smp sm = sampleAt(s.paths[d.path], d.s);
    d.p = sm.p; d.yaw = yawOf(sm.t); d.h = sm.h;
  }
  for (int k = 0; k < sc.n; ++k) {
    const Rec& r = sc.cars[k];
    Sim::Car c;
    c.id = r.id; c.path = r.path; c.nextConn = r.next; c.s = r.s; c.speed = r.speed; c.acc = r.acc;
    c.hl = r.hl; c.hw = r.hw; c.vScale = r.vScale; c.T = r.T; c.idle = r.idle; c.stoppedFor = r.stopped;
    c.waitingFor = r.wait; c.passId = r.pass; c.giveWay = r.giveWay; c.braking = r.speed < 0.05f;
    for (uint32_t st = 0; st < kCarStyles; ++st)
      if (std::fabs(kDims[st].length * 0.5f - r.hl) < 1e-3f && std::fabs(kDims[st].width * 0.5f - r.hw) < 1e-3f) c.style = st;
    Smp sm = sampleAt(s.paths[c.path], c.s);
    c.p = sm.p; c.yaw = yawOf(sm.t); c.h = sm.h;
    poseError9 = std::max(poseError9, len(c.p - V2{r.x, r.z}));
    c.decT = sc.decT[k];
    placed[sc.slot[k]] = c;
    if (r.id == 712 && pre712 > 0) {  // as the last call before the backing saw it
      Smp pre = sampleAt(s.paths[c.path], pre712);
      const V2 f = fwd2(yawOf(pre.t));
      s.backMarks.push_back({r.id, pre.p.x, pre.p.z, f.x, f.z, false});
    }
  }
  s.cars = placed;
  s.ap.held = 0;
  s.nextId = 800;
}

struct Out9 {
  int hits = 0;
  float minGap = 100, pairMin = 100, pairAt = -1, creepInPass = 0, s712min = 100, s712max = -100, cruiserMoved = 0;
  float passAt = -1, clearAt = -1, depart712 = -1, holdMax = 0, s712AtPass = -1;
  bool overlap = false;
  uint32_t minA = 0, minB = 0;
};
Out9 run9(Motion& m, const Scene9& sc, bool guard, int seconds, float pre712 = -1) {
  Sim& s = *m.m;
  place9(m, sc, pre712);
  s.passHoldOn = true;
  s.passWithdrawOn = guard;
  Out9 out;
  const V2 cruiser0 = s.P.p;
  const float start712 = s.cars[find(s, 712)].s;
  for (int i = 1; i <= seconds * 120; ++i) {
    m.step(1.f / 120, m.autopilot());
    const float t = i / 120.f;
    // Physical clearance on every 120 Hz substep, all car pairs.
    for (size_t a = 0; a < s.cars.size(); ++a)
      for (size_t b = a + 1; b < s.cars.size(); ++b) {
        if (len(s.cars[a].p - s.cars[b].p) > 12 || std::fabs(s.cars[a].h - s.cars[b].h) > 1.3f) continue;
        const float g = gap(s.cars[a], s.cars[b]);
        if (g < out.minGap) { out.minGap = g; out.minA = s.cars[a].id; out.minB = s.cars[b].id; }
        if (g <= 0) out.overlap = true;
      }
    const int c = find(s, 712), q = find(s, 665);
    if (std::getenv("PASSHOLD_TRACE") && c >= 0 && q >= 0 && i % 3 == 0 && t < 4.5f) {
      const Sim::Car &v = s.cars[c], &w = s.cars[q];
      std::printf("    t%.3f 712 s%.3f v%.2f a%.2f back%.2f wait%u lead%d gw%.2f idle%.2f | 665 p%d s%.2f v%.2f a%.2f pass%u wait%u | gap %.3f\n",
                  t, v.s, v.speed, v.acc, v.backLeft, v.waitingFor, v.leaderDbg, v.giveWay, v.idle, w.path, w.s, w.speed, w.acc,
                  w.passId, w.waitingFor, gap(v, w));
    }
    if (c >= 0) {
      const Sim::Car& v = s.cars[c];
      if (v.path == 3818) { out.s712min = std::min(out.s712min, v.s); out.s712max = std::max(out.s712max, v.s); }
      if (out.depart712 < 0 && (v.path != 3818 || v.s > start712 + 3.0f)) out.depart712 = t;
    }
    if (q >= 0 && c >= 0) {
      const Sim::Car& w = s.cars[q];
      const float g = gap(s.cars[c], w);
      if (g < out.pairMin) { out.pairMin = g; out.pairAt = t; }
      if (w.passId == 712) {
        if (out.passAt < 0) { out.passAt = t; out.s712AtPass = s.cars[c].s; }
        // 712 creeping forward while 665 drives the pass (counted from its lowest point in the pass).
        if (s.cars[c].path == 3818) {
          out.s712AtPass = std::min(out.s712AtPass, s.cars[c].s);
          out.creepInPass = std::max(out.creepInPass, s.cars[c].s - out.s712AtPass);
        }
      }
      if (out.clearAt < 0 && ((w.path == 7590 && w.s > 6.0f) || (w.path != 3817 && w.path != 7590))) out.clearAt = t;
    } else if (q < 0 && out.clearAt < 0) out.clearAt = t;
    for (const auto& h : s.passHolds) if (h.id == 712) out.holdMax = std::max(out.holdMax, h.held);
  }
  s.passWithdrawOn = true;
  out.hits = m.telemetry().hits;
  out.cruiserMoved = len(s.P.p - cruiser0);
  return out;
}
void show9(const char* tag, const Out9& o) {
  std::printf("  %-7s hits %d minGap %.3f pair665/712 %.3f@%.2f pass@%.2f creep-in-pass %.2f m 665-clear@%.2f "
              "712-depart@%.2f 712 s %.2f..%.2f hold %.2f s Cruiser moved %.1f m (min pair %u/%u)\n",
              tag, o.hits, o.minGap, o.pairMin, o.pairAt, o.passAt, o.creepInPass, o.clearAt, o.depart712, o.s712min,
              o.s712max, o.holdMax, o.cruiserMoved, o.minA, o.minB);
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
  s.backMarks.push_back({409, 0, 0, 0, 1, true});
  m.reset(Vec3{kCruiserX, 0, kCruiserZ}, kCruiserYaw);
  check("new drive starts with no give-way history from reused vehicle IDs", s.passHolds.empty() && s.backMarks.empty());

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

  // ---- Withdrawal guard: key 9 seed 3201 Medina (665 / 712) ----
  place9(m, kMedinaAfter, 44.65f);
  std::printf("Medina replayed pose error vs logged x,z: %.3f m\n", poseError9);
  check("Medina: recorded poses land on the logged road positions (< 0.15 m)", poseError9 < 0.15f);
  {
    const int c = find(s, 712), q = find(s, 665);
    float now = 0, ahead = 0;
    const int w = s.withdrawPasser(c, &now, &ahead);
    std::printf("712 vs 665 sweep at 480.250: now %.3f m, after a 1 m creep %.3f m; instantaneous gap %.3f m\n", now, ahead,
                gap(s.cars[c], s.cars[q]));
    check("Medina: 665 passing 712, 712 just withdrawn, creep closes on 665's sweep: passer found", w == q);
    check("Medina: the giveWay hold alone does not apply (no giveWay after a single-car retreat)", s.passHolder(c) < 0);
    check("Medina: the withdrawal is seen on the first call after the retreat", s.backMarkWithdrawn(c));
    place9(m, kMedinaAfter);  // no record of a retreat: the first sight of the car arms nothing
    check("negative: no withdrawal seen (car never backed): guard not armed", !s.backMarkWithdrawn(c));
    place9(m, kMedinaAfter, 44.65f);
    s.cars[q].passId = 0;
    check("negative: no pass granted: no passer", s.withdrawPasser(c) < 0);
    s.cars[q].passId = 712; s.cars[c].waitingFor = 638;
    check("negative: 712 not waiting on the passer: no passer", s.withdrawPasser(c) < 0);
    s.cars[c].waitingFor = 665; s.cars[q].backLeft = 0.5f;
    check("negative: passer backing: no passer", s.withdrawPasser(c) < 0);
    s.cars[q].backLeft = 0; s.cars[c].speed = 0.4f;
    check("negative: 712 already moving: no passer", s.withdrawPasser(c) < 0);
    s.cars[c].speed = 0; s.cars[c].giveWay = 1;
    check("negative: 712 under a giveWay (the giveWay hold's case): no passer here", s.withdrawPasser(c) < 0);
    s.cars[c].giveWay = 0;
    // The passer through: 665 placed 4 m into 877 (the lane after 7590, where it went), its sweep clear of 712.
    Smp far = sampleAt(s.paths[877], 4.0f);
    s.cars[q].path = 877; s.cars[q].s = 4.0f; s.cars[q].nextConn = -1;
    s.cars[q].p = far.p; s.cars[q].yaw = yawOf(far.t); s.cars[q].h = far.h;
    float now2 = 0, ahead2 = 0;
    s.withdrawPasser(c, &now2, &ahead2);
    std::printf("passer through (877 s4): sweep now %.3f m, after creep %.3f m\n", now2, ahead2);
    check("negative: passer through, sweep no longer closes: no passer", s.withdrawPasser(c) < 0);
    // A passer standing at its line, where advance() takes the turn: the whole sweep ahead of it is on the turn.
    // 7590 is too short to show it (2.4 m), so take the first turn longer than the sweep with a clear inTrim.
    place9(m, kMedinaAfter, 44.65f);
    Sim::Car& w2 = s.cars[q];
    int turnId = -1;
    for (size_t i = 0; i < s.paths.size() && turnId < 0; ++i)
      if (s.paths[i].conn && s.paths[i].from >= 0 && s.paths[i].inTrim > 3 && s.paths[i].len > Sim::kSweepAhead + 1) turnId = int(i);
    check("passer at its line: the map has a long turn with a clear inTrim", turnId >= 0);
    if (turnId >= 0) {
      const auto& turn = s.paths[turnId];
      const auto& lane = s.paths[turn.from];
      w2.path = turn.from; w2.nextConn = turnId; w2.s = lane.len - turn.inTrim;
      Smp line = sampleAt(lane, w2.s), end = sampleAt(turn, Sim::kSweepAhead);
      w2.p = line.p; w2.yaw = yawOf(line.t); w2.h = line.h;
      const V2 nose = end.p + end.t * (w2.hl - 0.1f);  // just inside the nose of the body at the end of the sweep
      const float probe = s.passSweepGap(w2, nose, yawOf(end.t), 0.05f, 0.05f);
      std::printf("passer at its line on %d for %d: inTrim %.2f m, turn %.2f m, sweep to a probe 8 m into the turn %.3f m\n",
                  turn.from, turnId, turn.inTrim, turn.len, probe);
      check("passer at its line: the sweep includes the turn", probe < 0);
    }
  }
  std::printf("Medina A, %s, 40 s:\n", kMedinaAfter.name);
  Out9 ma0 = run9(m, kMedinaAfter, false, 40, 44.65f);
  show9("before", ma0);
  Out9 ma1 = run9(m, kMedinaAfter, true, 40, 44.65f);
  show9("after", ma1);
  check("Medina A before: stock creeps back in the pass and locks (< 0.05 m, 665 never clears)",
        ma0.creepInPass > 0.2f && ma0.pairMin < 0.05f && ma0.clearAt < 0);
  check("Medina A after: 712 does not creep while 665 drives the pass (< 0.01 m)", ma1.creepInPass < 0.01f);
  check("Medina A after: 665 clears into 7590, then 712 departs", ma1.clearAt > 0 && ma1.depart712 > ma1.clearAt);
  check("Medina A after: 665/712 keep more than 0.1 m on every substep", ma1.pairMin > 0.1f);
  check("Medina A after: no body overlap, no Cruiser hits", !ma1.overlap && ma1.hits == 0);
  check("Medina A after: hold bounded (<= kPassMax)", ma1.holdMax <= Sim::kPassMax + 0.01f);

  std::printf("Medina B, %s, 60 s:\n", kMedinaBefore.name);
  Out9 mb0 = run9(m, kMedinaBefore, false, 60);
  show9("before", mb0);
  Out9 mb1 = run9(m, kMedinaBefore, true, 60);
  show9("after", mb1);
  check("Medina B before: stock backs 44.65 -> 43.15, creeps back in the pass and locks (< 0.05 m, 665 never clears)",
        mb0.creepInPass > 0.2f && mb0.pairMin < 0.05f && mb0.clearAt < 0);
  check("Medina B after: 712 does not creep while 665 drives the pass (< 0.01 m)", mb1.creepInPass < 0.01f);
  check("Medina B after: no body overlap, no Cruiser hits", !mb1.overlap && mb1.hits == 0);
  check("Medina B after: 665 clears and 712 departs", mb1.clearAt > 0 && mb1.depart712 > 0);
  check("Medina B after: 665/712 keep more than 0.1 m on every substep", mb1.pairMin > 0.1f);

  std::printf(ok ? "passhold: all checks pass\n" : "passhold: FAILED\n");
  return ok ? 0 : 1;
}
