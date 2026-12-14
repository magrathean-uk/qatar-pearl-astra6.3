// Exit weave replay probe (docs/ExitWeave.md).
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
using namespace pearl;
using Sim = Motion::Impl;
struct Rec { uint32_t id; int path, next; float s, speed, acc, yaw, lat, latTarget, hl, hw, vScale, T, h, x, z, decT;
             uint32_t wait; float idle; uint32_t pass; float stopped, giveWay, back, stun; };
struct Scene { const char* name; float t, px, pz, pyaw; int n; Rec cars[16]; };
constexpr float kDeg = 3.14159265f / 180;
constexpr Scene kApproach{"1147.500 s, both still on their ring lanes", 1147.5f, 1154.65f, 6.89f, 131.09f * kDeg, 8, {
    {1343, 1560, 9082, 5.112500f, 5.181520f, 1.604110f, -2.293330f, 0.000000f, 0.000000f, 2.400000f, 0.925000f, 1.038207f, 1.656810f, 0.000000f, 1162.521850f, 93.472038f, 0.036667f, 1497, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.000000f},
    {1449, 6539, -1, 1.812200f, 3.608160f, -2.308258f, -3.023780f, 0.000000f, 0.000000f, 2.600000f, 1.000000f, 0.853807f, 1.395590f, 0.000000f, 1175.137940f, 36.745064f, 0.033333f, 1453, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.000000f},
    {1453, 444, 6542, 18.497700f, 7.535260f, 0.611203f, 2.878480f, 0.000000f, 0.000000f, 2.100000f, 0.900000f, 0.821949f, 1.106160f, 0.000000f, 1174.517460f, 55.581768f, 0.033333f, 1464, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.000000f},
    {1464, 447, 6548, 21.836600f, 8.688590f, 0.018173f, 2.053730f, 0.000000f, 0.000000f, 2.400000f, 0.925000f, 0.988740f, 1.380870f, 0.000000f, 1191.444090f, 75.580223f, 0.006667f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.000000f},
    {1491, 458, 6567, 3.204800f, 8.163370f, 0.143147f, -0.748700f, 0.000000f, 0.000000f, 2.600000f, 1.000000f, 0.909528f, 1.466160f, 0.000000f, 1226.922610f, 25.777807f, 0.060000f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.000000f},
    {1493, 6568, -1, 1.769900f, 7.948600f, 0.056254f, -1.701140f, 0.000000f, 0.000000f, 2.400000f, 0.925000f, 0.936704f, 1.372590f, 0.000000f, 1200.675290f, 14.077205f, 0.061667f, 1449, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.000000f},
    {1494, 445, 6546, 12.373400f, 7.611980f, 0.249044f, 2.258310f, 0.000000f, 0.000000f, 2.100000f, 0.900000f, 1.010346f, 1.775090f, 0.000000f, 1189.941160f, 66.650620f, 0.061667f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.000000f},
    {1501, 6557, -1, 0.580000f, 7.745350f, -0.593330f, 0.418380f, 0.000000f, 0.000000f, 2.100000f, 0.900000f, 1.022810f, 1.470570f, 0.000000f, 1233.159420f, 57.473255f, 0.036667f, 1491, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.000000f}
}};
constexpr Scene kLock{"1152.000 s, both standing", 1152.0f, 1174.24f, 32.44f, 161.72f * kDeg, 7, {
    {1343, 1571, 9087, 6.381200f, 5.197710f, 1.993467f, -1.835910f, 0.000000f, 0.000000f, 2.400000f, 0.925000f, 1.038207f, 1.656810f, 0.000000f, 1142.161380f, 109.750885f, 0.036667f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.000000f},
    {1449, 6545, -1, 3.325800f, 4.235520f, 0.245832f, 2.270670f, 0.000000f, 0.000000f, 2.600000f, 1.000000f, 0.853807f, 1.395590f, 0.000000f, 1176.895870f, 59.080700f, 0.025000f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.000000f},
    {1453, 447, 6548, 24.722300f, 3.626320f, -1.228400f, 1.959830f, 0.000000f, 0.000000f, 2.100000f, 0.900000f, 0.821949f, 1.106160f, 0.000000f, 1194.085210f, 76.741302f, 0.025000f, 1464, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.000000f},
    {1464, 6555, -1, 4.614900f, 0.000000f, -9.500000f, 1.768150f, 0.000000f, 0.000000f, 2.400000f, 0.925000f, 0.988740f, 1.380870f, 0.000000f, 1205.076170f, 77.203583f, 0.090000f, 1494, 1.250000f, 0, 2.241668f, 0.000000f, 0.000000f, 0.000000f},
    {1491, 6439, -1, 2.153500f, 6.534230f, -1.403862f, -1.981730f, 0.000000f, 0.000000f, 2.600000f, 1.000000f, 0.909528f, 1.466160f, 0.000000f, 1194.011720f, 19.587774f, 0.026667f, 4294967295, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.000000f},
    {1494, 6553, -1, 2.652200f, 0.000000f, -9.500000f, 2.767070f, 0.000000f, 0.000000f, 2.100000f, 0.900000f, 1.010346f, 1.775090f, 0.000000f, 1203.712280f, 73.576393f, 0.061667f, 1464, 1.400000f, 0, 2.024999f, 0.000000f, 0.000000f, 0.000000f},
    {1501, 1555, 9073, 4.681900f, 8.022910f, 0.897139f, -0.390560f, 0.000000f, 0.000000f, 2.100000f, 0.900000f, 1.022810f, 1.470570f, 0.000000f, 1227.334590f, 23.787720f, 0.036667f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.000000f}
}};
struct Arrival { float t; Rec r; };
constexpr Arrival kArrivals[] = {{0.f, {}}};
int find(const Sim& s, uint32_t id) {
  for (size_t i = 0; i < s.cars.size(); ++i) if (s.cars[i].id == id) return int(i);
  return -1;
}
float gap(const Sim::Car& a, const Sim::Car& b) {
  return Sim::passHoldGap(mkObb(a.p, a.yaw, a.hl, a.hw), mkObb(b.p, b.yaw, b.hl, b.hw));
}
// Least road-plane clearance between car self's body swept along its whole remaining route (0.125 m poses, to 6 m past
// the end of its turn) and a standing body: < 0 means the turn cannot pass that body at all.
float turnClearance(const Sim& s, int self, V2 p, float yaw, float hl, float hw) {
  const Sim::Car& c = s.cars[self];
  float reach = 6.0f;
  if (s.paths[c.path].conn) reach += s.paths[c.path].len - c.s;
  else reach += s.paths[c.path].len - c.s + (c.nextConn >= 0 ? s.paths[c.nextConn].len : 0);
  std::vector<Sim::FS> fs; float dStop; int stopConn;
  s.walk(c.path, c.s, c.nextConn, c.lat, reach, 0.125f, false, 0, 0, fs, dStop, stopConn);
  const Obb other = mkObb(p, yaw, hl, hw);
  float g = 1e9f;
  for (const auto& f : fs) g = std::min(g, Sim::passHoldGap(mkObb(f.p, yawOf(f.t), c.hl, c.hw), other));
  return g;
}
float poseError = 0;
decltype(Sim::rng) rng0; bool rngSet = false;  // traffic random state right after init: every replay starts from the same draws
Sim::Car makeCar(const Sim& s, const Rec& r);
void place(Motion& m, const Scene& sc) {
  Sim& s = *m.m;
  m.reset(Vec3{sc.px, 0, sc.pz}, sc.pyaw);
  s.cars.clear();
  if (!rngSet) { rng0 = s.rng; rngSet = true; }
  s.rng = rng0;
  s.passHolds.clear();
  poseError = 0;
  for (int i = 0; i < sc.n; ++i) s.cars.push_back(makeCar(s, sc.cars[i]));
  s.density = 0;  // no random spawns: the logged arrivals supply the traffic
  s.nextId = 600;
}
Sim::Car makeCar(const Sim& s, const Rec& r) {
  {
    Sim::Car c;
    c.id = r.id; c.path = r.path; c.nextConn = r.next; c.s = r.s; c.speed = r.speed; c.acc = r.acc;
    c.lat = r.lat; c.latTarget = r.latTarget; c.hl = r.hl; c.hw = r.hw; c.vScale = r.vScale; c.T = r.T; c.decT = r.decT;
    c.idle = r.idle; c.stoppedFor = r.stopped; c.waitingFor = r.wait; c.passId = r.pass; c.giveWay = r.giveWay;
    c.backLeft = r.back; c.stun = r.stun; c.braking = r.speed < 0.05f;
    for (uint32_t k = 0; k < kCarStyles; ++k)
      if (std::fabs(kDims[k].length * 0.5f - r.hl) < 1e-3f && std::fabs(kDims[k].width * 0.5f - r.hw) < 1e-3f) c.style = k;
    Smp sm = sampleAt(s.paths[c.path], c.s);
    c.p = sm.p + perp(sm.t) * c.lat; c.yaw = r.yaw; c.h = sm.h;
    poseError = std::max(poseError, len(c.p - V2{r.x, r.z}));
    return c;
  }
}




struct Outcome {
  int hits = 0, holds = 0;
  float minGap = 100, pairMin = 100, minAcc = 0, cleared = -1, cruiserMoved = 0, entered6553 = -1, entered6555 = -1;
  bool overlap = false, locked = true;
  int exit1494 = -1;
  float left6555 = -1, holdBrake = 0;
};
Outcome run(Motion& m, const Scene& sc, bool hook, float seconds, bool trace, bool draw6553 = false) {
  Sim& s = *m.m;
  place(m, sc);
  s.exitWeaveOn = hook;
  Outcome out;
  const V2 cruiser0 = s.P.p;
  for (int i = 1; i <= int(seconds * 120); ++i) {
    if (draw6553) {  // test only: hand 1494 the exit it drew in the recording, at the instant it draws (link entry)
      const int j = find(s, 1494);
      if (j >= 0 && s.cars[j].path == 448 && s.cars[j].nextConn >= 0 && s.cars[j].nextConn != 6553) s.cars[j].nextConn = 6553;
    }
    m.step(1.f / 120, m.autopilot());
    const float t = sc.t + i / 120.f;
    if (const int j = find(s, 1494); j >= 0 && s.cars[j].waitingFor == 1464 && s.paths[s.cars[j].path].ring)
      out.holdBrake = std::min(out.holdBrake, s.cars[j].acc);
    if (const int j = find(s, 1464); out.left6555 < 0 && out.entered6555 > 0 && (j < 0 || s.cars[j].path != 6555)) out.left6555 = t;
    for (size_t a = 0; a < s.cars.size(); ++a) {
      const Sim::Car& v = s.cars[a];
      out.minAcc = std::min(out.minAcc, v.acc);
      for (size_t b = a + 1; b < s.cars.size(); ++b) {
        if (len(v.p - s.cars[b].p) > 12 || std::fabs(v.h - s.cars[b].h) > 1.3f) continue;
        const float g = gap(v, s.cars[b]);
        out.minGap = std::min(out.minGap, g);
        if (g <= 0) out.overlap = true;
      }
    }
    const int a = find(s, 1464), b = find(s, 1494);
    if (a >= 0 && b >= 0) out.pairMin = std::min(out.pairMin, gap(s.cars[a], s.cars[b]));
    if (b >= 0 && s.cars[b].nextConn >= 0 && !s.paths[s.cars[b].nextConn].ring && s.paths[s.cars[b].path].ring) out.exit1494 = s.cars[b].nextConn;
    if (b >= 0 && s.cars[b].path == 6553 && out.entered6553 < 0) out.entered6553 = t;
    if (a >= 0 && s.cars[a].path == 6555 && out.entered6555 < 0) out.entered6555 = t;
    if (b >= 0 && s.cars[b].leaderDbg >= 0 && s.cars[b].path != 6553 && s.paths[s.cars[b].path].ring &&
        s.cars[b].waitingFor == 1464) ++out.holds;
    auto gone = [&](int j, int conn) { return j < 0 || (s.cars[j].path != conn && !s.paths[s.cars[j].path].ring); };
    if (out.cleared < 0 && gone(a, 6555) && gone(b, 6553)) out.cleared = t;
    if (trace && i % 6 == 0 && t < sc.t + 6) {
      std::printf("    %.3f", t);
      for (int j : {a, b}) {
        if (j < 0) { std::printf(" | -"); continue; }
        const Sim::Car& v = s.cars[j];
        std::printf(" | %u p%d/%d s%.2f v%.2f a%.2f w%u", v.id, v.path, v.nextConn, v.s, v.speed, v.acc, v.waitingFor);
      }
      std::printf(" gap %.2f\n", a >= 0 && b >= 0 ? gap(s.cars[a], s.cars[b]) : -1.f);
    }
  }
  out.locked = out.cleared < 0;
  out.hits = m.telemetry().hits;
  out.cruiserMoved = len(s.P.p - cruiser0);
  return out;
}
void show(const char* tag, const Outcome& o) {
  std::printf("  %-10s hits %d overlap %d minGap(all pairs, every 120 Hz step) %.3f pair1464/1494 %.3f hardest brake %.2f "
              "1464 on 6555 %.3f..%.3f, 1494 exit %d, on 6553 @%.3f, hold steps %d (hardest hold brake %.2f), cleared@%.2f, Cruiser moved %.1f m\n",
              tag, o.hits, o.overlap, o.minGap, o.pairMin, o.minAcc, o.entered6555, o.left6555, o.exit1494, o.entered6553, o.holds, o.holdBrake, o.cleared,
              o.cruiserMoved);
}
}  // namespace

int main(int argc, char** argv) {
  const bool trace = argc > 1;
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  Sim& s = *m.m;
  bool ok = true;
  auto check = [&](const char* what, bool good) { std::printf("  %-96s %s\n", what, good ? "pass" : "FAIL"); ok &= good; };
  (void)argv;

  place(m, kApproach);
  float e1 = poseError;
  place(m, kLock);
  std::printf("replayed pose error vs logged x,z: approach %.3f m, lock %.3f m\n", e1, poseError);
  check("recorded poses land on the logged road positions (< 0.15 m)", e1 < 0.15f && poseError < 0.15f);

  // Geometry of the weave (real map).
  {
    const Path &L = s.paths[448], &x = s.paths[6553], &f = s.paths[6546], &y = s.paths[6555];
    const float room = L.len - x.inTrim - f.outTrim;
    float closest = 1e9f;
    for (V2 p : x.pts) for (V2 q : y.pts) closest = std::min(closest, len(p - q));
    float kx = 0, ky = 0; for (float k : x.kap) kx = std::max(kx, k); for (float k : y.kap) ky = std::max(ky, k);
    std::printf("geometry: link 448 %.2f m, 6546 lands at %.2f m, exit 6553 leaves at %.2f m: %.2f m to decide; "
                "6553/6555 centrelines %.2f m apart at closest; peak curvature 6553 %.2f, 6555 %.2f /m; exit lane 496 starts "
                "%.2f m from 448 and %.2f m from 450\n", L.len, f.outTrim, L.len - x.inTrim, room, closest, kx, ky,
                std::fabs(cross(norm(L.pts.back() - L.pts.front()), s.paths[496].pts.front() - L.pts.front())),
                std::fabs(cross(norm(s.paths[450].pts.back() - s.paths[450].pts.front()), s.paths[496].pts.front() - s.paths[450].pts.front())));
    check("448's exit 6553 starts within a body length of where the ring connector lands (decision link too short)", room < 1.0f);
    check("6553 and 6555 conflict (listed both ways)",
          std::count(x.conflicts.begin(), x.conflicts.end(), 6555) && std::count(y.conflicts.begin(), y.conflicts.end(), 6553));
    // Scope: how many (ring connector, ring link, exit) triples on the whole map the rule can touch.
    int all = 0, shortOnes = 0;
    Sim::Car probe; probe.hl = 2.4f;
    for (int f2 = 0; f2 < int(s.paths.size()); ++f2) {
      const Path& F = s.paths[f2];
      if (!F.conn || !F.ring || F.to < 0 || s.paths[F.to].conn || !s.paths[F.to].ring) continue;
      for (int x2 : s.paths[F.to].nexts) {
        if (s.paths[x2].ring || s.paths[x2].conflicts.empty()) continue;
        ++all;
        if (s.weaveShort(probe, f2, F.to, x2)) ++shortOnes;
      }
    }
    std::printf("map scope: %d ring-link exits with conflicts, %d drawn too late to give way (2.4 m half-length)\n", all, shortOnes);
    check("scope: the Floresta weave is one of the short decision links found by the same test", shortOnes > 0 && s.weaveShort(probe, 6546, 448, 6553));
  }
  // Lock geometry: neither remaining route can pass the other's standing body.
  {
    place(m, kLock);
    const int a = find(s, 1464), b = find(s, 1494);
    const Sim::Car A = s.cars[a], Bc = s.cars[b];
    const float ga = turnClearance(s, a, Bc.p, Bc.yaw, Bc.hl, Bc.hw), gb = turnClearance(s, b, A.p, A.yaw, A.hl, A.hw);
    std::printf("lock at %.3f s: 1464's remaining route vs 1494 standing %.3f m; 1494's route vs 1464 standing %.3f m; "
                "pair gap %.3f m\n", kLock.t, ga, gb, gap(A, Bc));
    check("at the lock neither car can pass with its actual sweep (both < 0)", ga < 0 && gb < 0);
  }
  // Unit cases on the logged approach arrangement.
  {
    place(m, kApproach);
    std::vector<Sim::Body> B;
    const int a = find(s, 1464), b = find(s, 1494);
    Sim::DrvOut o; o.acc = 0.5f;
    s.buildBodies(B);
    s.exitWeaveHold(b, o, B);
    check("negative: 6555 empty: no hold (acc unchanged)", o.acc == 0.5f);
    // 1464 on 6555 (as at 1148.65 s), 1494 on the ring approach at its logged pose.
    s.cars[a].path = 6555; s.cars[a].s = 0.4f; s.cars[a].nextConn = -1; s.cars[a].speed = 8.24f;
    s.cars[b].s = 21.55f; s.cars[b].speed = 7.64f;  // 1494's replayed state at 1148.70 s, 3.7 m before 6546 lands on 448
    { Smp sm = sampleAt(s.paths[445], 21.55f); s.cars[b].p = sm.p; s.cars[b].yaw = yawOf(sm.t); }
    { Smp sm = sampleAt(s.paths[6555], 0.4f); s.cars[a].p = sm.p; s.cars[a].yaw = yawOf(sm.t); }
    s.buildBodies(B);
    s.exitWeaveOn = false; o = {}; o.acc = 0.5f; s.exitWeaveHold(b, o, B);
    check("seam off: acc unchanged", o.acc == 0.5f);
    s.exitWeaveOn = true; o = {}; o.acc = 0.5f; s.exitWeaveHold(b, o, B);
    std::printf("    hold on 1494 at s %.2f v %.2f: acc %.2f leader %d\n", s.cars[b].s, s.cars[b].speed, o.acc, o.leader);
    check("seam on: 1494 slows (within kPairBrake) and waits on 1464", o.acc < 0 && o.acc >= -9.5f && o.leader == a);
    s.cars[a].s = 4.6f; s.buildBodies(B); o = {}; o.acc = 0.5f; s.exitWeaveHold(b, o, B);
    check("negative: the occupant's tail leaves 6555 before 1494 reaches the draw: no hold", o.acc == 0.5f);
    s.cars[a].s = 0.4f; s.cars[a].path = 6552; s.buildBodies(B); o = {}; o.acc = 0.5f; s.exitWeaveHold(b, o, B);
    check("negative: the other car keeps to the ring (6552, no conflict with 6553): no hold", o.acc == 0.5f);
    s.cars[a].path = 6555; s.buildBodies(B); s.cars[b].speed = 1.2f; o = {}; o.acc = 0.5f; s.exitWeaveHold(b, o, B);
    check("negative: already at draw speed: no hold", o.acc == 0.5f);
    s.cars[b].speed = 20.f; o = {}; o.acc = 0.5f; s.exitWeaveHold(b, o, B);
    check("negative: cannot slow within kPairBrake: left to the stock checks", o.acc == 0.5f);
  }

  std::printf("Approach, %s, 40 s, every logged car, no random spawns:\n", kApproach.name);
  const Outcome off = run(m, kApproach, false, 40, trace);
  show("off", off);
  const Outcome on = run(m, kApproach, true, 40, trace);
  show("on", on);
  check("off: stock runs 1494 into 6553 behind 1464 and the pair closes to < 0.5 m", off.entered6553 > 0 && off.pairMin < 0.5f);
  check("on: 1494 weaves in behind 1464 with more room (pair gap > 1 m)", on.pairMin > 1.0f);
  check("on: both exits clear, no lock", !on.locked);
  check("on: no body overlap, no hits, braking within kPairBrake", !on.overlap && on.hits == 0 && on.minAcc >= -9.5f);

  const Outcome drawn = run(m, kApproach, true, 40, false, true);
  show("on, 6553", drawn);
  check("on: the hold brakes 1494 within kPairBrake", on.holdBrake < 0 && on.holdBrake >= -9.5f && drawn.holdBrake >= -9.5f);
  check("on, 6553 drawn at link entry: 1494 stands before 6553 until 1464 has left 6555", drawn.exit1494 == 6553 &&
        drawn.left6555 > 0 && drawn.entered6553 > drawn.left6555);
  check("on, 6553 drawn: no lock, no overlap, no hits, pair gap > 1 m", !drawn.locked && !drawn.overlap && drawn.hits == 0 &&
        drawn.pairMin > 1.0f);

  std::printf("Lock, %s, 60 s:\n", kLock.name);
  const Outcome lockOff = run(m, kLock, false, 60, false);
  show("off", lockOff);
  const Outcome lockOn = run(m, kLock, true, 60, false);
  show("on", lockOn);
  check("off: the logged lock holds for the whole run (as recorded, 355+ s)", lockOff.locked);
  check("negative: the rule forces nothing at an existing lock (still locked, no overlap)", lockOn.locked && !lockOn.overlap);
  std::printf(ok ? "exitweave: all checks pass\n" : "exitweave: FAILED\n");
  return ok ? 0 : 1;
}
