// Partner gap replay (docs/PartnerGap.md). Real map, recorded state of the key 4 stalemate:
// Linux, seed 3201, density 1, 120 Hz, at 312.0 s with BendMeet in place (natural drive, commit 95a6b8b plus its hook).
// Car 303 on 2241 and car 298 on 2242 stood 0.258 m apart from 302 s, nose to nose in the 2241/2242 taper,
// each waiting on the other; 219 and 322 queued behind 303, the Cruiser behind the far queue.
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

// Fields: id, path, next, prev, s, speed, acc, hl, hw, vScale, T, idle, stoppedFor, waitingFor, lat.
struct Rec { uint32_t id; int path, next, prev; float s, speed, acc, hl, hw, vScale, T, idle, stopped; uint32_t wait; float lat; };
constexpr Rec kRecorded[] = {
    {363, 2234, 10504, 10508, 7.3281f, 4.89217f, -1.4750f, 2.600f, 1.000f, 1.052991f, 1.48344f, 0.000f, 0.00f, 298u, 0.000f},
    {219, 2241, 10505, 10527, 10.7143f, 0.00000f, -6.6000f, 2.475f, 0.990f, 0.955606f, 1.67469f, 11.750f, 15.64f, 303u, 0.000f},
    {335, 2234, 10504, 10508, 22.5462f, 0.00000f, -6.6000f, 2.600f, 1.000f, 0.893453f, 1.48433f, 1.850f, 3.03f, 356u, 0.000f},
    {290, 2234, 10504, 10508, 36.6528f, 0.00015f, 0.0000f, 2.600f, 1.000f, 0.924905f, 1.64953f, 7.800f, 13.34f, 298u, 0.000f},
    {298, 2242, 10530, 10504, 9.1693f, 0.00000f, -6.6000f, 2.600f, 1.000f, 0.917983f, 1.48469f, 9.350f, 10.91f, 303u, 0.000f},
    {352, 3326, 12229, 12225, 14.5288f, 0.00007f, -0.0001f, 2.450f, 0.925f, 0.845834f, 1.44899f, 5.450f, 7.42f, 322u, 0.000f},
    {284, 3344, 12231, 6502, 62.0513f, 0.00000f, -0.0073f, 2.100f, 0.900f, 0.855872f, 1.16804f, 21.150f, 24.25f, 322u, 0.000f},
    {364, 12227, -1, -1, 2.5340f, 0.00000f, -6.6000f, 2.450f, 0.925f, 0.920718f, 1.41266f, 1.200f, 2.03f, 277u, 0.000f},
    {277, 3326, 12229, 12225, 7.1217f, 0.00000f, -6.6000f, 2.650f, 0.975f, 1.033404f, 1.49224f, 2.350f, 4.33f, 352u, 0.000f},
    {324, 3344, 12231, 6502, 55.6891f, 0.00000f, -6.6000f, 2.100f, 0.900f, 0.825419f, 1.18627f, 1.550f, 2.02f, 284u, 0.000f},
    {303, 2241, 10505, -1, 17.9044f, 0.00000f, -9.5000f, 2.600f, 1.000f, 0.968810f, 1.17296f, 11.450f, 17.13f, 298u, 0.000f},
    {356, 2234, 10504, 10508, 29.5739f, 0.00000f, -6.6000f, 2.400f, 0.925f, 0.880290f, 1.60913f, 8.600f, 11.44f, 290u, 0.000f},
    {322, 2241, 10505, 10527, 3.5521f, 0.00000f, -6.6000f, 2.450f, 0.925f, 0.906136f, 1.16553f, 11.450f, 15.27f, 219u, 0.000f},
};
constexpr int kCount = int(sizeof kRecorded / sizeof kRecorded[0]);
constexpr Vec3 kCruiser{740.805f, 0, -110.366f};
constexpr float kCruiserYaw = -0.0553f;  // radians

float gap(const Sim::Car& a, const Sim::Car& b) {
  return Sim::partnerGap(mkObb(a.p, a.yaw, a.hl, a.hw), mkObb(b.p, b.yaw, b.hl, b.hw));
}
int find(const Sim& s, uint32_t id) {
  for (size_t i = 0; i < s.cars.size(); ++i) if (s.cars[i].id == id) return int(i);
  return -1;
}
void setPose(Sim& s, Sim::Car& c) {
  Smp sm = sampleAt(s.paths[c.path], c.s);
  c.p = sm.p + perp(sm.t) * c.lat; c.yaw = yawOf(sm.t); c.h = sm.h;
}
// Place the recorded scene. advance moves car 303 forward along its lane (towards 298).
void place(Motion& m, float advance = 0) {
  Sim& s = *m.m;
  m.reset(kCruiser, kCruiserYaw);
  s.cars.clear();
  for (const Rec& r : kRecorded) {
    Sim::Car c;
    c.id = r.id; c.path = r.path; c.nextConn = r.next; c.prevConn = r.prev; c.s = r.s; c.speed = r.speed; c.acc = r.acc;
    c.hl = r.hl; c.hw = r.hw; c.vScale = r.vScale; c.T = r.T; c.idle = r.idle; c.stoppedFor = r.stopped; c.waitingFor = r.wait;
    c.lat = c.latTarget = r.lat; c.braking = true;
    for (uint32_t k = 0; k < kCarStyles; ++k)
      if (std::fabs(kDims[k].length * 0.5f - r.hl) < 1e-3f && std::fabs(kDims[k].width * 0.5f - r.hw) < 1e-3f) c.style = k;
    if (c.id == 303) c.s += advance;
    setPose(s, c);
    s.cars.push_back(c);
  }
  s.nextId = 400;
}
std::vector<int> line(const Sim& s) { return {find(s, 303), find(s, 219), find(s, 322)}; }
bool grant(const Sim& s, float x) { return s.partnerGapClear(find(s, 303), find(s, 298), line(s), x); }
bool stock(const Sim& s, float x) {
  const int j = find(s, 303); const Sim::Car& c = s.cars[j];
  auto [p, yaw, h] = s.backPose(c, x);
  return s.reverseClear(j, mkObb(p, yaw, c.hl + 0.3f, c.hw + 0.3f), h, line(s), x) || s.forkLineClear(j, line(s), x);
}

struct Outcome {
  int hits = 0;
  float minGap = 100, pairMin = 100, firstBack = -1, cruiserX = 0;
  bool back303 = false, back219 = false, back322 = false, left298 = false, pairShrank = false, moved303 = false;
};
Outcome run(Motion& m, float advance, int seconds) {
  Sim& s = *m.m;
  place(m, advance);
  Outcome out;
  const float start303 = s.cars[find(s, 303)].s;
  float pairLast = gap(s.cars[find(s, 303)], s.cars[find(s, 298)]);
  for (int i = 1; i <= seconds * 120; ++i) {
    m.step(1.f / 120, m.autopilot());
    for (size_t a = 0; a < s.cars.size(); ++a)
      for (size_t b = a + 1; b < s.cars.size(); ++b) {
        if (len(s.cars[a].p - s.cars[b].p) > 12 || std::fabs(s.cars[a].h - s.cars[b].h) > 1.3f) continue;
        out.minGap = std::min(out.minGap, gap(s.cars[a], s.cars[b]));
      }
    const int q = find(s, 303), r = find(s, 298), u = find(s, 219), w = find(s, 322);
    if (q >= 0 && s.cars[q].backLeft > 0) { out.back303 = true; if (out.firstBack < 0) out.firstBack = i / 120.f; }
    if (u >= 0 && s.cars[u].backLeft > 0) out.back219 = true;
    if (w >= 0 && s.cars[w].backLeft > 0) out.back322 = true;
    if (q >= 0 && std::fabs(s.cars[q].s - start303) > 0.05f) out.moved303 = true;
    if (r < 0 || s.cars[r].path != 2242) out.left298 = true;
    if (q >= 0 && r >= 0 && !out.left298) {
      const float g = gap(s.cars[q], s.cars[r]);
      out.pairMin = std::min(out.pairMin, g);
      // While 298 still stands, 303's withdrawal may only open the pair's gap.
      if (s.cars[q].backLeft > 0 && s.cars[r].speed < 0.05f && g < pairLast - 1e-4f) out.pairShrank = true;
      pairLast = g;
    }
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
  auto check = [&](const char* what, bool good) { std::printf("  %-64s %s\n", what, good ? "pass" : "FAIL"); ok &= good; };

  // The recorded stalemate as placed.
  place(m);
  const int c = find(s, 303), q = find(s, 298);
  const float now = gap(s.cars[c], s.cars[q]);
  std::printf("Recorded scene: 303/298 gap %.3f m, cycle %d, 298 sweep clears 303 %d\n", now, s.cycleLength(303),
              int(s.sweepClear(q, s.cars[c], 0.4f)));
  for (float x = 0.05f; x <= 0.501f; x += 0.05f) {
    auto [p, yaw, h] = s.backPose(s.cars[c], x); (void)h;
    std::printf("  reverse %.2f m: gap %.3f m\n", x, Sim::partnerGap(mkObb(p, yaw, s.cars[c].hl, s.cars[c].hw),
                                                                    mkObb(s.cars[q].p, s.cars[q].yaw, s.cars[q].hl, s.cars[q].hw)));
  }
  check("scene: pair apart by 0.1-0.3 m and in a two-car cycle", now > 0.1f && now < 0.3f && s.cycleLength(303) == 2);
  check("stock planning refuses the first 0.25 m pose", !stock(s, 0.25f));
  check("partner gap passes 0.25 m and 0.5 m", grant(s, 0.25f) && grant(s, 0.5f));
  check("partner gap refuses 0.75 m (past the first half metre)", !grant(s, 0.75f));
  check("partner gap refuses a follower (219) as the judged car", !s.partnerGapClear(find(s, 219), q, line(s), 0.25f));

  // Negative unit cases on the same scene.
  { place(m); s.cars[find(s, 298)].speed = 0.4f; check("refused: partner rolling (0.4 m/s)", !grant(s, 0.25f)); }
  { place(m); s.cars[find(s, 298)].acc = 0.5f; check("refused: partner accelerating", !grant(s, 0.25f)); }
  { place(m); s.cars[find(s, 298)].backLeft = 0.5f; check("refused: partner backing", !grant(s, 0.25f)); }
  { place(m); s.cars[find(s, 298)].waitingFor = 0; check("refused: no two-car cycle", !grant(s, 0.25f)); }
  { place(m); s.cars[find(s, 303)].speed = 0.2f; check("refused: head still moving", !grant(s, 0.25f)); }
  {
    // A third car standing in the cushion of 303's reverse pose (beside it, 0.2 m off its body).
    place(m);
    Sim::Car t = s.cars[find(s, 219)];
    const Sim::Car& h = s.cars[find(s, 303)];
    auto [p, yaw, hh] = s.backPose(h, 0.25f);
    t.id = 999; t.waitingFor = 0; t.p = p + rgt2(yaw) * (h.hw + t.hw + 0.2f); t.yaw = yaw; t.h = hh;
    s.cars.push_back(t);
    check("refused: third car inside the 0.3 m cushion", !grant(s, 0.25f));
  }
  {
    place(m);
    const Sim::Car& h = s.cars[find(s, 303)];
    auto [p, yaw, hh] = s.backPose(h, 0.25f); (void)hh;
    s.P.p = p - fwd2(yaw) * (h.hl + HL + 0.2f); s.P.yaw = yaw;
    check("refused: Cruiser inside the 0.3 m cushion", !grant(s, 0.25f));
  }
  {
    // Near touching: 303 placed forward until the real gap is under the per-step box.
    float adv = 0;
    for (; adv < 1.0f; adv += 0.01f) { place(m, adv); if (gap(s.cars[find(s, 303)], s.cars[find(s, 298)]) <= 0.08f) break; }
    std::printf("  near-touch scene: 303 forward %.2f m, gap %.3f m\n", adv, gap(s.cars[find(s, 303)], s.cars[find(s, 298)]));
    check("refused: real gap under the 0.1 m per-step box", !grant(s, 0.25f));
  }
  {
    // Closing: the partner stands behind the head, so reversing would shrink the gap.
    place(m);
    Sim::Car& h = s.cars[find(s, 303)];
    Sim::Car& b = s.cars[find(s, 298)];
    Sim::Car& f = s.cars[find(s, 219)];
    b.path = h.path; b.nextConn = h.nextConn; b.prevConn = h.prevConn; b.lat = b.latTarget = 0;
    b.s = h.s - h.hl - b.hl - 0.25f; setPose(s, b);
    f.s = b.s - 10; setPose(s, f);
    s.cars[find(s, 322)].s = f.s - 7; setPose(s, s.cars[find(s, 322)]);
    std::printf("  closing scene: gap %.3f m\n", gap(h, b));
    check("refused: partner behind, reversing closes the gap", !grant(s, 0.25f));
  }

  // Replay: the withdrawal runs, only opens the pair gap while 298 stands, no contact.
  Outcome pos = run(m, 0, 90);
  bool posOk = pos.back303 && pos.back219 && pos.back322 && pos.left298 && pos.cruiserX > 760 && !pos.pairShrank && pos.hits == 0 &&
               pos.minGap > 0 && pos.pairMin > 0.1f;
  std::printf("Replay: 303/219/322 back %d/%d/%d from %.2f s, 298 off 2242 %d, pair gap only opened %d, min pair %.3f m, "
              "hits %d, minimum gap %.3f m, Cruiser x %.1f: %s\n",
              int(pos.back303), int(pos.back219), int(pos.back322), pos.firstBack, int(pos.left298), int(!pos.pairShrank),
              pos.pairMin, pos.hits, pos.minGap, pos.cruiserX, posOk ? "pass" : "FAIL");
  ok &= posOk;

  // Danger control: 303 nearly touching 298. No withdrawal through the cushion, no contact.
  float adv = 0;
  for (; adv < 1.0f; adv += 0.01f) { place(m, adv); if (gap(s.cars[find(s, 303)], s.cars[find(s, 298)]) <= 0.08f) break; }
  Outcome neg = run(m, adv, 30);
  bool negOk = !neg.back303 && !neg.moved303 && neg.hits == 0 && neg.minGap > 0;
  std::printf("Near-touch replay: 303 back %d, moved %d, hits %d, minimum gap %.3f m: %s\n", int(neg.back303),
              int(neg.moved303), neg.hits, neg.minGap, negOk ? "pass" : "FAIL");
  ok &= negOk;

  std::puts(ok ? "PartnerGap: pass" : "PartnerGap: FAIL");
  return ok ? 0 : 1;
}
