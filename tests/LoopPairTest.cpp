// Loop pair replay (docs/LoopPair.md). Real map, recorded state of the key 7 standoff on the closed service loop:
// Mac real map, seed 12345, density 1, 120 Hz at 3ac1426, debugState at 838.242 s (ringStudio35 motion-arm log).
// Car 998 on loop lane 2340 (s 66.36, for exit 10733) and car 911 on the opposite lane 2341 (s 7.04, for 10734)
// stood 0.394 m apart from 772 s to 1520 s, each waiting on the other; 910 and the Cruiser queued behind 998,
// 938, 1003, 891 and 1001 queued on the inbound lane 5031 behind 911.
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

// Recorded debugState columns: id path next s speed acc yaw hl hw vScale T x z waitingFor idle stoppedFor.
struct Rec { uint32_t id; int path, next; float s, speed, acc, yaw, hl, hw, vScale, T, x, z; uint32_t wait; float idle, stopped; };
constexpr Rec kRecorded[] = {
    {966, 10739, -1, 0.3069f, 5.41683f, -2.129566f, -2.46527f, 2.600f, 1.000f, 1.012560f, 1.45153f, -2022.25244f, 415.459412f, 0u, 0.0f, 0.0f},
    {1003, 5031, 10736, 26.6607f, 0.0f, -6.6f, 1.55388f, 2.450f, 0.925f, 0.820045f, 1.32479f, -2033.01794f, 441.315796f, 938u, 28.799847f, 47.944668f},
    {965, 5237, 10743, 5.8098f, 4.45567f, -2.773055f, -1.53680f, 2.600f, 1.000f, 0.900512f, 1.79465f, -2008.48633f, 422.207703f, 966u, 0.0f, 0.0f},
    {918, 2342, 10744, 42.4497f, 4.64701f, 0.000023f, 0.96950f, 1.950f, 0.850f, 0.829825f, 1.37602f, -1995.81787f, 392.995636f, 0u, 0.0f, 0.0f},
    {891, 5031, 10736, 19.6196f, 0.0f, -6.6f, 2.05981f, 2.400f, 0.925f, 0.999397f, 1.43284f, -2039.94165f, 440.706055f, 1003u, 19.999981f, 36.7006f},
    {938, 5031, 10737, 33.5371f, 0.00013f, 0.0f, 1.55388f, 2.400f, 0.925f, 0.972107f, 1.46110f, -2026.14258f, 441.199493f, 911u, 39.349686f, 52.312267f},
    {998, 2340, 10733, 66.3620f, 0.0f, 0.0f, -2.15405f, 2.600f, 1.000f, 0.996281f, 1.36130f, -2010.79907f, 435.022003f, 911u, 50.949509f, 67.772179f},
    {910, 2340, 10732, 58.5691f, 0.0f, -6.6f, -0.81420f, 2.600f, 1.000f, 0.853600f, 1.33322f, -2003.90686f, 436.651184f, 998u, 29.89983f, 54.829472f},
    {911, 2341, 10734, 7.0385f, 0.0f, -9.5f, 1.86121f, 1.950f, 0.850f, 0.878302f, 1.20926f, -2007.93713f, 437.248749f, 998u, 53.949463f, 74.403893f},
    {1001, 5031, 10737, 12.0581f, 0.0f, -6.6f, 3.09203f, 2.600f, 1.000f, 0.947087f, 1.34545f, -2043.73792f, 434.582214f, 891u, 11.250025f, 16.824829f},
};
constexpr int kCount = int(sizeof kRecorded / sizeof kRecorded[0]);

float gap(const Sim::Car& a, const Sim::Car& b) {
  return Sim::partnerGap(mkObb(a.p, a.yaw, a.hl, a.hw), mkObb(b.p, b.yaw, b.hl, b.hw));
}
int find(const Sim& s, uint32_t id) {
  for (size_t i = 0; i < s.cars.size(); ++i) if (s.cars[i].id == id) return int(i);
  return -1;
}
// Connector this lane was entered from: the one off the inbound lane 5031 the queue came along, else -1.
int entry(const Sim& s, int path) {
  if (s.paths[path].conn) return -1;
  for (size_t k = 0; k < s.paths.size(); ++k)
    if (s.paths[k].conn && s.paths[k].to == path && s.paths[k].from == 5031) return int(k);
  return -1;
}
void place(Motion& m) {
  Sim& s = *m.m;
  Smp pl = sampleAt(s.paths[2340], 50.9f);
  m.reset({pl.p.x, 0, pl.p.z}, yawOf(pl.t));
  s.cars.clear();
  for (const Rec& r : kRecorded) {
    Sim::Car c;
    c.id = r.id; c.path = r.path; c.nextConn = r.next; c.prevConn = entry(s, r.path); c.s = r.s; c.speed = r.speed;
    c.acc = r.acc; c.hl = r.hl; c.hw = r.hw; c.vScale = r.vScale; c.T = r.T; c.idle = r.idle; c.stoppedFor = r.stopped;
    c.waitingFor = r.wait; c.braking = r.acc < -0.7f;
    for (uint32_t k = 0; k < kCarStyles; ++k)
      if (std::fabs(kDims[k].length * 0.5f - r.hl) < 1e-3f && std::fabs(kDims[k].width * 0.5f - r.hw) < 1e-3f) c.style = k;
    c.p = {r.x, r.z}; c.yaw = r.yaw; c.h = sampleAt(s.paths[r.path], r.s).h;
    s.cars.push_back(c);
  }
  // The recorded leaders (car[] leader= in debugState) are the cars waited on.
  for (Sim::Car& c : s.cars) c.leaderDbg = c.waitingFor ? find(s, c.waitingFor) : -99;
  s.nextId = 1100;
}

bool grant(const Sim& s, uint32_t a, uint32_t b) { Sim::DrvOut o; return s.loopPairPass(find(s, a), find(s, b), o); }

struct Outcome {
  int hits = 0;
  float minGap = 100, pairMin = 100, moved998 = 0, moved911 = 0, openMin = 100;
  bool left998 = false, pairShrank = false, passed = false;
};
Outcome run(Motion& m, bool on, int seconds) {
  Sim& s = *m.m;
  place(m);
  s.loopPairOn = on;
  Outcome out;
  const float s998 = s.cars[find(s, 998)].s, s911 = s.cars[find(s, 911)].s;
  float pairLast = gap(s.cars[find(s, 998)], s.cars[find(s, 911)]);
  for (int i = 1; i <= seconds * 120; ++i) {
    m.step(1.f / 120, m.autopilot());
    // Physical clearance every substep: every pair of traffic bodies, and every body against the Cruiser.
    for (size_t a = 0; a < s.cars.size(); ++a) {
      const Sim::Car& A = s.cars[a];
      if (len(A.p - s.P.p) < 12) out.minGap = std::min(out.minGap, Sim::partnerGap(mkObb(A.p, A.yaw, A.hl, A.hw), mkObb(s.P.p, s.P.yaw, HL, HW)));
      for (size_t b = a + 1; b < s.cars.size(); ++b) {
        if (len(A.p - s.cars[b].p) > 12 || std::fabs(A.h - s.cars[b].h) > 1.3f) continue;
        out.minGap = std::min(out.minGap, gap(A, s.cars[b]));
      }
    }
    const int q = find(s, 998), r = find(s, 911);
    if (std::getenv("LOOPPAIR_TRACE") && on && i % 30 == 0 && r >= 0 && q >= 0)
      std::printf("    t %.2f 911 s %.3f v %.2f acc %.2f pass %u leader %d gap %.2f why %d yield %d wait %u | 998 pass %u leader %d wait %u acc %.2f\n",
                  i / 120.f, s.cars[r].s, s.cars[r].speed, s.cars[r].acc, s.cars[r].passId, s.cars[r].leaderDbg, s.cars[r].gapDbg,
                  s.cars[r].why, int(s.cars[r].yielding), s.cars[r].waitingFor, s.cars[q].passId, s.cars[q].leaderDbg,
                  s.cars[q].waitingFor, s.cars[q].acc);
    if ((q >= 0 && s.cars[q].passId == 911) || (r >= 0 && s.cars[r].passId == 998)) out.passed = true;
    if (q < 0 || s.cars[q].path != 2340) out.left998 = true;
    if (q >= 0 && !out.left998) out.moved998 = std::max(out.moved998, s.cars[q].s - s998);
    if (r >= 0 && s.cars[r].path == 2341) out.moved911 = std::max(out.moved911, s.cars[r].s - s911);
    if (q >= 0 && r >= 0 && len(s.cars[q].p - s.cars[r].p) < 12) {
      const float g = gap(s.cars[q], s.cars[r]);
      out.pairMin = std::min(out.pairMin, g);
      // While 998 drives on its loop pair pass and 911 stands, the pair's gap may only open until it reaches the
      // 0.4 m pass margin, and stays outside that margin after.
      if (s.cars[q].passId == 911 && s.cars[r].speed < 0.05f) {
        if (pairLast < 0.4f && g < pairLast - 1e-4f) out.pairShrank = true;
        if (pairLast >= 0.4f) out.openMin = std::min(out.openMin, g);
      }
      pairLast = g;
    }
  }
  out.hits = m.telemetry().hits;
  return out;
}
}  // namespace

int main() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  Sim& s = *m.m;
  bool ok = true;
  auto check = [&](const char* what, bool good) { std::printf("  %-66s %s\n", what, good ? "pass" : "FAIL"); ok &= good; };

  place(m);
  const int c = find(s, 998), q = find(s, 911);
  const float now = gap(s.cars[c], s.cars[q]);
  std::printf("Recorded scene: 998/911 gap %.3f m, cycle %d, prevConn 998 %d 911 %d\n", now, s.cycleLength(998),
              s.cars[c].prevConn, s.cars[q].prevConn);
  check("scene: pair 0.394 m apart in a two-car cycle", std::fabs(now - 0.394f) < 0.002f && s.cycleLength(998) == 2);
  check("stock skew pass refuses (998 sweep at 0.4 m meets 911 now)", !s.sweepClear(c, s.cars[q], 0.4f));
  std::printf("  sweepClear 998 over 911 at 0.15/0.35 %d/%d, 911 over 998 %d/%d\n", int(s.sweepClear(c, s.cars[q], 0.15f)),
              int(s.sweepClear(c, s.cars[q], 0.35f)), int(s.sweepClear(q, s.cars[c], 0.15f)), int(s.sweepClear(q, s.cars[c], 0.35f)));
  check("998's exit opens the gap to 911", s.loopPairOpens(c, s.cars[q]));
  check("911's lane opens it as well", s.loopPairOpens(q, s.cars[c]));
  check("loop pair grants the lower id, 911, the pass over 998", grant(s, 911, 998));
  check("loop pair refuses 998 over 911 (one driver in charge)", !grant(s, 998, 911));
  { place(m); s.cars[find(s, 998)].passId = 911; check("refused: partner already passing self", !grant(s, 911, 998)); }

  {
    place(m); s.cars[find(s, 911)].passId = 910;
    check("911 standing with a pass over 910: 998 takes the gap instead", grant(s, 998, 911) && !grant(s, 911, 998));
  }
  { place(m); s.cars[find(s, 998)].speed = 0.4f; check("refused: partner rolling (0.4 m/s)", !grant(s, 911, 998)); }
  { place(m); s.cars[find(s, 998)].waitingFor = 0; check("refused: no two-car cycle", !grant(s, 911, 998)); }
  { place(m); s.cars[find(s, 911)].idle = 3.0f; check("refused: passer standing under 4 s", !grant(s, 911, 998)); }
  { place(m); s.cars[find(s, 998)].backLeft = 0.5f; check("refused: partner backing", !grant(s, 911, 998)); }
  { place(m); s.loopPairOn = false; check("refused: rule off (ablation)", !grant(s, 911, 998)); }
  {
    // Near touching: 911 moved straight towards 998 until the real gap is under the per-step box.
    place(m);
    Sim::Car& b = s.cars[find(s, 911)]; const Sim::Car& h = s.cars[find(s, 998)];
    const V2 dir = (h.p - b.p) * (1.0f / len(h.p - b.p));
    while (gap(h, b) > 0.08f) b.p = b.p + dir * 0.005f;
    std::printf("  near-touch scene: gap %.3f m\n", gap(h, b));
    check("refused: real gap under the 0.1 m per-step box", !grant(s, 911, 998) && !grant(s, 998, 911));
  }
  {
    // Closing: 911 standing ahead on 998's exit, facing it, 0.394 m off its nose. Driving on would close the gap.
    place(m);
    Sim::Car& b = s.cars[find(s, 911)]; const Sim::Car& h = s.cars[find(s, 998)];
    b.yaw = h.yaw + 3.14159265f; b.p = h.p + fwd2(h.yaw) * (h.hl + b.hl + 0.394f); b.lat = 0;
    std::printf("  closing scene: gap %.3f m\n", gap(h, b));
    check("refused: partner ahead, driving on closes the gap", !s.loopPairOpens(find(s, 998), b));
  }

  // Geometry scope (additive): the recorded bodies and timings, only the lanes changed. The grant and the keep hold
  // only for the two opposing lanes of one self-returning service way, or the passer's exit connector off it.
  {
    place(m);
    const int a = find(s, 998), b = find(s, 911);
    check("scope: 998 on 2340 and 911 on 2341 are one loop's opposing return lanes",
          s.loopPairLanes(a, s.cars[b], false) && s.loopPairLanes(b, s.cars[a], false));
    // An ordinary two-way road: opposing lanes of a way whose ends differ.
    int road = -1, roadRev = -1, loopOther = -1;
    for (size_t e = 0; e < s.edges.size(); ++e) {
      const auto& E = s.edges[e];
      if (road < 0 && !E.ring && E.from != E.to && E.rev >= 0 && !E.lane.empty() && !s.edges[E.rev].lane.empty()) {
        road = E.lane[0]; roadRev = s.edges[E.rev].lane[0];
      }
      if (loopOther < 0 && !E.ring && E.from == E.to && !E.lane.empty() && E.lane[0] != 2340 && E.lane[0] != 2341 &&
          int(e) != s.paths[2340].edge && int(e) != s.paths[2341].edge)
        loopOther = E.lane[0];
    }
    std::printf("  scope lanes: road %d/%d, other loop lane %d\n", road, roadRev, loopOther);
    check("scope: an ordinary road and another loop exist on the map", road >= 0 && roadRev >= 0 && loopOther >= 0);
    s.cars[a].path = road; s.cars[b].path = roadRev;
    check("refused: same scene on an ordinary road's opposing lanes", road >= 0 && !grant(s, 911, 998) && !grant(s, 998, 911));
    s.cars[a].passId = 911;
    check("not kept: a pass on an ordinary road", road >= 0 && !s.loopPairKeep(a, s.cars[b]));
    place(m);
    s.cars[find(s, 911)].path = loopOther;
    check("refused: partner on a different loop's return lane", loopOther >= 0 && !grant(s, 911, 998) && !grant(s, 998, 911));
    s.cars[find(s, 998)].passId = 911;
    check("not kept: partner on a different loop's return lane", !s.loopPairKeep(find(s, 998), s.cars[find(s, 911)]));
    place(m);
    s.cars[find(s, 911)].path = 2340;
    check("refused: both on the same loop lane (same direction)", !grant(s, 911, 998) && !grant(s, 998, 911));
    place(m);
    s.cars[find(s, 998)].path = 10733;  // 998's exit connector off 2340
    check("departure: 998 on its exit connector off 2340 keeps the scope for 911 on 2341",
          s.paths[10733].conn && s.paths[10733].from == 2340 && s.loopPairLanes(find(s, 998), s.cars[find(s, 911)], true));
    check("refused: a fresh grant from a connector", !grant(s, 998, 911));
    s.cars[find(s, 911)].path = loopOther;
    check("departure: not kept when the partner is on another loop", !s.loopPairLanes(find(s, 998), s.cars[find(s, 911)], true));
  }

  // Ablation: the recorded standoff stays exactly as it was.
  Outcome off = run(m, false, 60);
  bool offOk = off.moved998 < 0.01f && off.moved911 < 0.01f && !off.left998 && off.hits == 0 && off.minGap > 0;
  std::printf("Ablation 60 s: 998 moved %.3f m, 911 moved %.3f m, hits %d, minimum gap %.3f m: %s\n", off.moved998,
              off.moved911, off.hits, off.minGap, offOk ? "pass (standoff reproduced)" : "FAIL");
  ok &= offOk;

  // Remedy: 998 takes its exit, 911 then goes on round, no contact at any substep.
  Outcome on = run(m, true, 60);
  bool onOk = on.passed && on.left998 && on.moved911 > 5 && on.hits == 0 && on.minGap > 0 && !on.pairShrank &&
              on.pairMin >= 0.393f && on.openMin >= 0.4f;
  std::printf("Remedy 60 s: 998 pass %d, left 2340 %d, 911 moved %.1f m, pair gap only opened %d, min pair %.3f m, min once open %.3f m, hits %d, "
              "minimum gap %.3f m: %s\n", int(on.passed), int(on.left998), on.moved911, int(!on.pairShrank), on.pairMin, on.openMin, on.hits,
              on.minGap, onOk ? "pass" : "FAIL");
  ok &= onOk;

  std::puts(ok ? "LoopPair: pass" : "LoopPair: FAIL");
  return ok ? 0 : 1;
}
