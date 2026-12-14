// Bend meet replay (docs/BendMeet.md). Real map, recorded state of the key 4 jam:
// Linux, seed 3201, density 1, 120 Hz, at 253.5 s (pearl-drive.LFNtRIUf/4-1-3201.log).
// Car 285 on 2242 and car 303 on 2241 stood nose to nose in the taper where the
// one-way pair 2241/2242 meets at 682.5,-106.2; car 147 stood beside 303 at the
// head of 285's queue and the Cruiser waited behind for good.
// Built with -fno-access-control: the scene is placed through Motion's private state.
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

// Fields: id, path, next, prev, s, speed, acc, hl, hw, vScale, T, idle, stoppedFor, waitingFor.
struct Rec { uint32_t id; int path, next, prev; float s, speed, acc, hl, hw, vScale, T, idle, stopped; uint32_t wait; };
constexpr Rec kRecorded[] = {
    {147, 2242, 10530, 10504, 11.6597f, 0, -9.5f, 2.4f, 0.925f, 0.991683f, 1.42975f, 3.775f, 2.85f, 303},
    {219, 2241, 10505, 10527, 11.1925f, 0, -6.6f, 2.475f, 0.99f, 0.955606f, 1.67469f, 1.567f, 1.2f, 303},
    {285, 2242, 10530, 10504, 3.8957f, 0, -6.6f, 2.475f, 0.99f, 1.01067f, 1.36377f, 2.558f, 1.55f, 303},
    {298, 2234, 10504, 10510, 20.3446f, 0.84273f, -0.6185f, 2.6f, 1.0f, 0.917983f, 1.48469f, 0, 0, 147},
    {277, 2234, 10504, 10508, 36.5614f, 0.03811f, -0.0338f, 2.65f, 0.975f, 1.033404f, 1.49224f, 1.058f, 1.0f, 147},
    {303, 2241, 10505, 10527, 18.4109f, 0.01019f, 1.2222f, 2.6f, 1.0f, 0.96881f, 1.17296f, 2.033f, 1.4f, 285},
};
// The same taper with the fix in place: the natural drive then stood the Cruiser in 285's place
// at 281-330 s, car 277 beside 303 at the head of its queue (Linux, seed 3201, density 1, at 286.0 s).
constexpr Rec kCruiserMeet[] = {
    {277, 2242, 10530, 10504, 12.3328f, 0, -9.5f, 2.65f, 0.975f, 1.033404f, 1.49224f, 5.142f, 2.8f, 303},
    {303, 2241, 10505, 10527, 18.0118f, 0, -6.6f, 2.6f, 1.0f, 0.96881f, 1.17296f, 4.167f, 2.8f, 0xFFFFFFFFu},
    {219, 2241, 10505, 10527, 11.2357f, 0, -6.6f, 2.475f, 0.99f, 0.955606f, 1.67469f, 31.958f, 23.95f, 277},
    {322, 2241, 10505, 10527, 4.0938f, 0, -6.6f, 2.45f, 0.925f, 0.906136f, 1.16553f, 14.675f, 11.05f, 219},
    {298, 2234, 10504, 10510, 36.6489f, 0.00387f, -0.0036f, 2.6f, 1.0f, 0.917983f, 1.48469f, 3.5f, 3.65f, 277},
    {290, 2234, 10504, 10508, 29.3702f, 0, -6.6f, 2.6f, 1.0f, 0.924905f, 1.64953f, 1.233f, 0.65f, 298},
    {356, 2234, 10504, 10508, 16.9335f, 3.36613f, -2.3298f, 2.4f, 0.925f, 0.88029f, 1.60913f, 0, 0, 277},
};
struct Scene { const Rec* cars; int n; Vec3 cruiser; float yawDeg; uint32_t beside, partner; };
const Scene kJam{kRecorded, 6, {669.48f, 0, -102.40f}, 80.17f, 147, 285};
const Scene kCruiserJam{kCruiserMeet, 7, {687.16f, 0, -105.77f}, 84.35f, 277, 0};

float gap(const Sim::Car& a, const Sim::Car& b) {
  Obb A = mkObb(a.p, a.yaw, a.hl, a.hw), C = mkObb(b.p, b.yaw, b.hl, b.hw);
  float g = -100;
  for (V2 ax : {A.f, A.r, C.f, C.r})
    g = std::max(g, std::fabs(dot(A.c - C.c, ax)) - a.hl * std::fabs(dot(A.f, ax)) - a.hw * std::fabs(dot(A.r, ax)) -
                        b.hl * std::fabs(dot(C.f, ax)) - b.hw * std::fabs(dot(C.r, ax)));
  return g;
}

int find(const Sim& s, uint32_t id) {
  for (size_t i = 0; i < s.cars.size(); ++i) if (s.cars[i].id == id) return int(i);
  return -1;
}

// Place a recorded scene. shift moves car 303 sideways towards the car beside it on its own lane (lat).
void place(Motion& m, const Scene& sc, float shift) {
  Sim& s = *m.m;
  m.reset(sc.cruiser, sc.yawDeg * 3.14159265f / 180.f);
  s.cars.clear();
  for (int k = 0; k < sc.n; ++k) {
    const Rec& r = sc.cars[k];
    Sim::Car c;
    c.id = r.id; c.path = r.path; c.nextConn = r.next; c.prevConn = r.prev; c.s = r.s; c.speed = r.speed; c.acc = r.acc;
    c.hl = r.hl; c.hw = r.hw; c.vScale = r.vScale; c.T = r.T; c.idle = r.idle; c.stoppedFor = r.stopped; c.waitingFor = r.wait;
    c.braking = true;
    for (uint32_t k = 0; k < kCarStyles; ++k)
      if (std::fabs(kDims[k].length * 0.5f - r.hl) < 1e-3f && std::fabs(kDims[k].width * 0.5f - r.hw) < 1e-3f) c.style = k;
    Smp sm = sampleAt(s.paths[r.path], r.s);
    c.p = sm.p; c.yaw = yawOf(sm.t); c.h = sm.h;
    s.cars.push_back(c);
  }
  if (shift != 0) {
    Sim::Car& q = s.cars[find(s, 303)];
    const Sim::Car& c = s.cars[find(s, sc.beside)];
    Smp sm = sampleAt(s.paths[q.path], q.s);
    float side = dot(c.p - sm.p, perp(sm.t)) > 0 ? 1.f : -1.f;
    q.lat = q.latTarget = side * shift;
    q.p = sm.p + perp(sm.t) * q.lat;
  }
  s.nextId = 400;
}

struct Outcome {
  int hits = 0;
  float minGap = 100, passAt = -1, longestHold = 0, cruiserX = 0;
  bool passGranted = false, moved147 = false, left285 = false, left303 = false, stayed147 = true;
};

Outcome run(Motion& m, const Scene& sc, float shift, int seconds) {
  Sim& s = *m.m;
  place(m, sc, shift);
  Outcome out;
  const float s147 = sc.cars[0].s;
  float hold = 0;
  for (int i = 1; i <= seconds * 120; ++i) {
    m.step(1.f / 120, m.autopilot());
    for (size_t a = 0; a < s.cars.size(); ++a)
      for (size_t b = a + 1; b < s.cars.size(); ++b) {
        if (len(s.cars[a].p - s.cars[b].p) > 12 || std::fabs(s.cars[a].h - s.cars[b].h) > 1.3f) continue;
        out.minGap = std::min(out.minGap, gap(s.cars[a], s.cars[b]));
      }
    int c = find(s, sc.beside), q = find(s, 303), r = sc.partner ? find(s, sc.partner) : -1;
    if (c >= 0 && q >= 0 && s.cars[c].passId == 303 && !out.passGranted) {
      out.passGranted = true; out.passAt = i / 120.f;
      std::printf("  car %u takes the pass of 303 at %.2f s after %.2f s and %.2f s standing\n", sc.beside, out.passAt,
                  s.cars[c].stoppedFor, s.cars[q].stoppedFor);
    }
    if (c >= 0 && std::fabs(s.cars[c].s - s147) > 0.3f) out.stayed147 = false;
    if (c < 0 || s.cars[c].path != 2242) out.moved147 = true;
    if (r < 0 || s.cars[r].path != 2242) out.left285 = true;
    if (!sc.partner && s.P.p.x > 700) out.left285 = true;
    if (q < 0 || s.cars[q].path != 2241) out.left303 = true;
    hold = std::fabs(s.P.u) < 0.3f ? hold + 1.f / 120 : 0;
    out.longestHold = std::max(out.longestHold, hold);
  }
  out.hits = m.telemetry().hits;
  out.cruiserX = s.P.p.x;
  return out;
}
}  // namespace

int main() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  Sim& s = *m.m;
  bool ok = true;

  // Geometry: the two one-way lanes share the node and diverge 0.25 m per metre. Where 285 stands
  // the centrelines are about 1 m apart, so no two cars fit side by side there.
  {
    Smp at = sampleAt(s.paths[2242], kRecorded[2].s);
    float apart = s.onPath(2241, at.p).dist;
    bool node = len(s.paths[2242].pts.front() - s.paths[2241].pts.back()) < 0.01f;
    std::printf("Taper: shared node %d, centrelines %.2f m apart at car 285\n", int(node), apart);
    ok &= node && apart < 1.2f;
  }

  // The recorded lock as placed: 285 and 303 hold each other, no swept path is clear.
  place(m, kJam, 0);
  {
    int c = find(s, 147), q = find(s, 303), r = find(s, 285);
    bool locked = !s.sweepClear(r, s.cars[q]) && !s.sweepClear(q, s.cars[r]);
    bool beside = s.sweepClear(c, s.cars[q]) && Sim::sideBy(s.cars[c].p, s.cars[c].yaw, s.cars[c].hl, s.cars[q].p, false);
    std::printf("Recorded scene: 285/303 swept paths blocked %d, 147 beside 303 with a clear 0.15 m sweep %d\n", int(locked), int(beside));
    ok &= locked && beside;
  }

  auto margin = [&]() {
    int c = find(s, 147), q = find(s, 303); float best = -1;
    for (float mg = 0; mg <= 0.5f; mg += 0.01f) if (s.sweepClear(c, s.cars[q].p, s.cars[q].yaw, s.cars[q].hl, s.cars[q].hw, mg, 0.125f)) best = mg;
    return best; };
  std::printf("Recorded scene: 147 sweep clears 303 by %.2f m\n", margin());
  // Positive replay: the jam resolves through 147's pass and the existing withdrawal, without contact.
  Outcome pos = run(m, kJam, 0, 90);
  bool posOk = pos.passGranted && pos.passAt > 2 && pos.moved147 && pos.left285 && pos.left303 && pos.hits == 0 &&
               pos.minGap > 0 && pos.cruiserX > 720 && pos.longestHold < 40;
  std::printf("Positive replay: pass %d at %.2f s, 147 on %d, 285 off %d, 303 off %d, hits %d, minimum pair gap %.3f m, "
              "Cruiser x %.1f, longest Cruiser stop %.1f s: %s\n",
              int(pos.passGranted), pos.passAt, int(pos.moved147), int(pos.left285), int(pos.left303), pos.hits, pos.minGap,
              pos.cruiserX, pos.longestHold, posOk ? "pass" : "FAIL");
  ok &= posOk;

  // Danger control: the same scene with 303 0.25 m nearer 147 on its own lane. 147's swept body would
  // now come inside the 0.15 m pass margin. No pass may be granted, 147 must not move, no contact.
  place(m, kJam, 0.25f);
  std::printf("Danger scene: 147 sweep clears 303 by %.2f m\n", margin());
  bool tight = !s.sweepClear(find(s, 147), s.cars[find(s, 303)]) && gap(s.cars[find(s, 147)], s.cars[find(s, 303)]) > 0;
  Outcome neg = run(m, kJam, 0.25f, 40);
  bool negOk = tight && !neg.passGranted && neg.stayed147 && neg.hits == 0 && neg.minGap > 0;
  std::printf("Danger control: 147 sweep inside the margin %d, pass %d, 147 stayed %d, hits %d, minimum pair gap %.3f m: %s\n",
              int(tight), int(neg.passGranted), int(neg.stayed147), neg.hits, neg.minGap, negOk ? "pass" : "FAIL");
  ok &= negOk;

  // Cruiser replay: the same taper with the Cruiser nose to nose with 303 and 277 beside it.
  place(m, kCruiserJam, 0);
  std::printf("Cruiser scene: 277 sweep clears 303 by %.2f m\n", [&]() {
    int c = find(s, 277), q = find(s, 303); float best = -1;
    for (float mg = 0; mg <= 0.5f; mg += 0.01f) if (s.sweepClear(c, s.cars[q].p, s.cars[q].yaw, s.cars[q].hl, s.cars[q].hw, mg, 0.125f)) best = mg;
    return best; }());
  Outcome cru = run(m, kCruiserJam, 0, 90);
  bool cruOk = cru.passGranted && cru.moved147 && cru.left285 && cru.left303 && cru.hits == 0 && cru.minGap > 0 && cru.cruiserX > 720;
  std::printf("Cruiser replay: pass %d at %.2f s, 277 on %d, Cruiser past %d, 303 off %d, hits %d, minimum pair gap %.3f m, "
              "Cruiser x %.1f, longest Cruiser stop %.1f s: %s\n",
              int(cru.passGranted), cru.passAt, int(cru.moved147), int(cru.left285), int(cru.left303), cru.hits, cru.minGap,
              cru.cruiserX, cru.longestHold, cruOk ? "pass" : "FAIL");
  ok &= cruOk;

  std::puts(ok ? "BendMeet: pass" : "BendMeet: FAIL");
  return ok ? 0 : 1;
}
