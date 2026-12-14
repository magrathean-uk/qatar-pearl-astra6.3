// Backing peer replay (docs/BackingPeer.md). Real map, recorded states of the V start drive, Linux e72e48d, seed 3201:
// car 1117 backs 10.49 m from lane 5031 down connector 13513 towards the mouth of lane 5018 for the waiting Cruiser while
// 1173 arrives on 5018 at 6.7 m/s. Stock: 1173 runs into the retreat, both stand 0.071 m apart from 891.15 s for 337 s.
// Two snapshots from the 40 Hz trace: 888.525 s (the retreat just planned) and 889.475 s (1117 on 13513, 1173 on 5018).
// Built with -fno-access-control: the scene is placed through Motion's private state.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <cmath>
#include <cstdio>

namespace {
using namespace pearl;
using Sim = Motion::Impl;

// Fields: id, path, next, s, speed, acc, yaw, lat, hl, hw, vScale, T, x, z, decT, waitingFor, idle, passId, stoppedFor,
// giveWay, backLeft, braking.
struct Rec { uint32_t id; int path, next; float s, speed, acc, yaw, lat, hl, hw, vScale, T, x, z, decT; uint32_t wait;
             float idle; uint32_t pass; float stopped, giveWay, back; int brake; };
constexpr Rec kEarly[] = {  // 888.525 s
    {1101u, 2343, 10738, 8.1887f, 2.61540f, 1.987982f, 1.60269f, 0.000000f, 2.600000f, 1.000000f, 0.872608f, 1.71920f, -1994.65222f, 425.864502f, 0.061667f, 1162u, 0.000000f, 0u, 0.000000f, 0.000000f, 0.000000f, 0},
    {1117u, 5031, 10736, 7.2044f, 0.00000f, 0.000000f, 3.06923f, 0.000000f, 2.650000f, 0.975000f, 0.820262f, 1.40524f, -2044.07532f, 429.740417f, 0.080000f, 4294967295u, 5.850004f, 0u, 9.683271f, 4.000000f, 10.491667f, 0},
    {1159u, 2343, 10739, 125.6294f, 4.39356f, -8.236782f, -2.41373f, 0.000000f, 2.475000f, 0.990000f, 1.014381f, 1.28077f, -2017.45691f, 410.023621f, 0.063333f, 1163u, 0.000000f, 0u, 0.000000f, 0.000000f, 0.000000f, 1},
    {1163u, 5020, 10741, 1.3299f, 5.75634f, 0.634857f, 1.56443f, 0.000000f, 1.950000f, 0.850000f, 0.964987f, 1.69220f, -2041.80908f, 423.990387f, 0.040000f, 1164u, 0.000000f, 0u, 0.000000f, 0.000000f, 0.000000f, 0},
    {1077u, 2342, 10744, 120.6067f, 5.00473f, 0.002047f, -1.54467f, 0.000000f, 2.400000f, 0.925000f, 0.893891f, 1.79384f, -1994.07214f, 422.978699f, 0.028333f, 0u, 0.000000f, 0u, 0.000000f, 0.000000f, 0.000000f, 0},
    {1143u, 13509, -1, 1.8205f, 5.18197f, -6.019507f, -1.34183f, 0.000000f, 2.600000f, 1.000000f, 0.953167f, 1.11831f, -2055.77686f, 420.617065f, 0.033333f, 0u, 0.000000f, 0u, 0.000000f, 0.000000f, 0.000000f, 1},
    {1164u, 5236, 10747, 7.1815f, 3.90954f, -0.937603f, 1.66417f, 0.000000f, 1.950000f, 0.850000f, 0.970593f, 1.31803f, -2019.46497f, 424.443298f, 0.018333f, 1077u, 0.000000f, 0u, 0.000000f, 0.000000f, 0.000000f, 1},
    {1173u, 5016, 13506, 33.7116f, 6.06608f, 0.918702f, 1.57052f, 0.000000f, 1.950000f, 0.850000f, 1.017692f, 1.36749f, -2062.64795f, 424.000488f, 0.028333f, 1163u, 0.000000f, 0u, 0.000000f, 0.000000f, 0.000000f, 0},
};
constexpr Rec kLate[] = {  // 889.475 s
    {1101u, 2343, 10738, 11.4550f, 4.10501f, 1.081982f, 1.59695f, 0.000000f, 2.600000f, 1.000000f, 0.872608f, 1.71920f, -1991.38708f, 425.949890f, 0.011667f, 1162u, 0.000000f, 0u, 0.000000f, 0.000000f, 0.000000f, 0},
    {1117u, 13513, -1, 8.1854f, 0.00000f, 0.000000f, 3.00876f, 0.000000f, 2.650000f, 0.975000f, 0.820262f, 1.40524f, -2044.17493f, 428.796082f, 0.046667f, 4294967295u, 6.400006f, 0u, 0.000000f, 4.000000f, 9.541681f, 0},
    {1159u, 2343, 10739, 127.9737f, 1.42071f, -1.416240f, -2.41378f, 0.000000f, 2.475000f, 0.990000f, 1.014381f, 1.28077f, -2019.01648f, 411.773956f, 0.030000f, 1163u, 0.000000f, 0u, 0.000000f, 0.000000f, 0.000000f, 1},
    {1163u, 5020, 10741, 6.9162f, 5.89233f, -0.073730f, 1.56360f, 0.000000f, 1.950000f, 0.850000f, 0.964987f, 1.69220f, -2036.22290f, 423.950195f, 0.006667f, 1164u, 0.000000f, 0u, 0.000000f, 0.000000f, 0.000000f, 0},
    {1077u, 2342, 10744, 125.3617f, 5.00562f, 0.000320f, -1.47539f, 0.000000f, 2.400000f, 0.925000f, 0.893891f, 1.79384f, -1998.81140f, 422.622925f, 0.053333f, 0u, 0.000000f, 0u, 0.000000f, 0.000000f, 0.000000f, 0},
    {1143u, 13509, -1, 3.2959f, 0.00000f, -9.500000f, -1.00122f, 0.000000f, 2.600000f, 1.000000f, 0.953167f, 1.11831f, -2057.10669f, 419.992676f, 0.016667f, 1173u, 0.350000f, 0u, 0.400000f, 0.000000f, 0.000000f, 1},
    {1164u, 5236, 10747, 10.4332f, 2.89278f, -1.194407f, 1.66417f, 0.000000f, 1.950000f, 0.850000f, 0.970593f, 1.31803f, -2016.22754f, 424.746460f, 0.001667f, 1077u, 0.000000f, 0u, 0.000000f, 0.000000f, 0.000000f, 1},
    {1173u, 5018, 13512, 4.3498f, 6.69360f, 0.421342f, 1.57080f, 0.000000f, 1.950000f, 0.850000f, 1.017692f, 1.36749f, -2056.55005f, 424.000000f, 0.053333f, 1163u, 0.000000f, 0u, 0.000000f, 0.000000f, 0.000000f, 0},
};
constexpr Vec3 kCruiser{-2040.39f, 0, 435.09f};
constexpr float kCruiserYaw = -42.37f * 3.14159265f / 180;
constexpr int kPrev1117 = 13513;  // the connector 1117 entered 5031 from (it is on it at 889.45 s)

float gap(const Sim::Car& a, const Sim::Car& b) {
  return Sim::partnerGap(mkObb(a.p, a.yaw, a.hl, a.hw), mkObb(b.p, b.yaw, b.hl, b.hw));
}
int find(const Sim& s, uint32_t id) {
  for (size_t i = 0; i < s.cars.size(); ++i) if (s.cars[i].id == id) return int(i);
  return -1;
}
template <size_t N> void place(Motion& m, const Rec (&recs)[N], float held) {
  Sim& s = *m.m;
  m.reset(kCruiser, kCruiserYaw);
  s.cars.clear();
  for (const Rec& r : recs) {
    Sim::Car c;
    c.id = r.id; c.path = r.path; c.nextConn = r.next; c.s = r.s; c.speed = r.speed; c.acc = r.acc; c.yaw = r.yaw;
    c.lat = c.latTarget = r.lat; c.hl = r.hl; c.hw = r.hw; c.vScale = r.vScale; c.T = r.T; c.p = {r.x, r.z};
    c.decT = r.decT; c.waitingFor = r.wait; c.idle = r.idle; c.passId = r.pass; c.stoppedFor = r.stopped;
    c.giveWay = r.giveWay; c.backLeft = r.back; c.braking = r.brake;
    c.h = sampleAt(s.paths[c.path], c.s).h;
    if (c.id == 1117 && !s.paths[c.path].conn) c.prevConn = kPrev1117;
    for (uint32_t k = 0; k < kCarStyles; ++k)
      if (std::fabs(kDims[k].length * 0.5f - r.hl) < 1e-3f && std::fabs(kDims[k].width * 0.5f - r.hw) < 1e-3f) c.style = k;
    s.cars.push_back(c);
  }
  s.nextId = 5000;
  s.ap.held = held;
  s.backingPeerOn = true;
}

struct Outcome {
  float lock = 0, lockMax = 0, minPair = 100, minGap = 100, peakDecel = 0, moved1117 = 0, back0 = 0, stop1173 = -1;
  float peakMoving = 0;  // m/s2, steps that start above 0.5 m/s
  bool left5018 = false, done1117 = false; int hits = 0; float cruiser = 0, drove1173 = 0, end = 0;
};
template <size_t N> Outcome run(Motion& m, const Rec (&recs)[N], float held, bool on, int seconds, bool trace = false) {
  Sim& s = *m.m;
  place(m, recs, held);
  s.backingPeerOn = on;
  Outcome out;
  out.back0 = s.cars[find(s, 1117)].backLeft;
  const float dt = 1.f / 120;
  for (int i = 1; i <= seconds * 120; ++i) {
    const int a0 = find(s, 1117), b0 = find(s, 1173);
    if (a0 < 0 || b0 < 0) break;  // one of the pair left the traffic window behind the departing Cruiser
    const V2 pa = s.cars[a0].p, pb = s.cars[b0].p, pp = s.P.p; const float backBefore = s.cars[a0].backLeft, vb = s.cars[b0].speed;
    m.step(dt, m.autopilot());
    out.cruiser += len(s.P.p - pp);
    const int a = find(s, 1117), b = find(s, 1173);
    if (a < 0 || b < 0) { out.left5018 |= b < 0; break; }
    out.drove1173 += len(s.cars[b].p - pb);
    out.end = i * dt;
    const Sim::Car &A = s.cars[a], &B = s.cars[b];
    if (backBefore > 0) out.moved1117 += len(A.p - pa);
    if (backBefore > 0 && A.backLeft <= 0) out.done1117 = out.moved1117 >= out.back0 - 0.05f;
    out.peakDecel = std::max(out.peakDecel, (vb - B.speed) / dt);
    if (vb >= 0.5f) out.peakMoving = std::max(out.peakMoving, (vb - B.speed) / dt);
    if (trace && (i % 60 == 0))
      std::printf("    t %5.2f 1117 p%d s%.2f v%.2f back%.2f w%u | 1173 p%d s%.2f v%.2f acc%.2f w%u lead%d | gap %.3f | P %.1f,%.1f u%.2f\n",
                  i * dt, A.path, A.s, A.speed, A.backLeft, A.waitingFor, B.path, B.s, B.speed, B.acc, B.waitingFor, B.leaderDbg,
                  gap(A, B), s.P.p.x, s.P.p.z, s.P.u);
    if (out.stop1173 < 0 && B.speed < 0.05f && vb >= 0.05f) out.stop1173 = i * dt;
    const float g = gap(A, B);
    out.minPair = std::min(out.minPair, g);
    out.lock = A.speed < 0.05f && B.speed < 0.05f && A.backLeft <= 0 && B.backLeft <= 0 && g < 0.5f ? out.lock + dt : 0;
    out.lockMax = std::max(out.lockMax, out.lock);
    if (B.path != 5016 && B.path != 13506 && B.path != 5018) out.left5018 = true;
    for (size_t x = 0; x < s.cars.size(); ++x)
      for (size_t y = x + 1; y < s.cars.size(); ++y) {
        if (len(s.cars[x].p - s.cars[y].p) > 12 || std::fabs(s.cars[x].h - s.cars[y].h) > 1.3f) continue;
        out.minGap = std::min(out.minGap, gap(s.cars[x], s.cars[y]));
      }
  }
  out.hits = m.telemetry().hits;
  return out;
}
void report(const char* name, const Outcome& o) {
  std::printf("%s: 1117 backed %.2f of %.2f m (complete %d), 1173 min gap to 1117 %.3f m, peak decel %.2f m/s2, "
              "(above 0.5 m/s %.2f), longest mutual stand %.1f s, 1173 left 5018 %d drove %.1f m, Cruiser drove %.1f m, min gap all %.3f m, hits %d, tracked %.1f s\n",
              name, o.moved1117, o.back0, int(o.done1117), o.minPair, o.peakDecel, o.peakMoving, o.lockMax, int(o.left5018), o.drove1173, o.cruiser, o.minGap, o.hits, o.end);
}
// Pass pair inside a backing plan (docs/PassHold.md, Scene B): key 2, seed 3201, ARM 31f609d, 213.5 s. 409 on 3212 and
// 446 on 5187 stand nose to nose, each waiting on the other; 409 then backs (easeBack, partner 446) and 446 is meant
// to pass. Fields: id, path, next, s, speed, acc, hl, hw, vScale, T, waitingFor, idle, stoppedFor.
struct PRec { uint32_t id; int path, next; float s, speed, acc, hl, hw, vScale, T; uint32_t wait; float idle, stopped; };
constexpr PRec kPair[] = {
    {304, 3543, 12043, 161.8389f, 0.79338f, -0.024089f, 1.95f, 0.85f, 0.831593f, 1.12623f, 397, 0, 0},
    {397, 12042, -1, 2.8927f, 0, -6.6f, 2.45f, 0.925f, 0.925119f, 1.47255f, 409, 2.05f, 3.750022f},
    {446, 5187, 12030, 3.8956f, 0, -6.6f, 2.6f, 1.0f, 0.865602f, 1.77187f, 409, 1.6f, 2.65834f},
    {409, 3212, 12025, 6.2879f, 0, -6.6f, 2.6f, 1.0f, 1.042684f, 1.14152f, 446, 4.6f, 6.074993f}};
void placePair(Motion& m, bool mergeGrid) {
  Sim& s = *m.m;
  m.reset(Vec3{82.10f, 0, -155.92f}, 112.01f * 3.14159265f / 180);
  s.cars.clear(); s.passHolds.clear();
  for (const PRec& r : kPair) {
    Sim::Car c;
    c.id = r.id; c.path = r.path; c.nextConn = r.next; c.s = r.s; c.speed = r.speed; c.acc = r.acc; c.hl = r.hl;
    c.hw = r.hw; c.vScale = r.vScale; c.T = r.T; c.waitingFor = r.wait; c.idle = r.idle; c.stoppedFor = r.stopped;
    c.braking = r.speed < 0.05f;
    for (uint32_t k = 0; k < kCarStyles; ++k)
      if (std::fabs(kDims[k].length * 0.5f - r.hl) < 1e-3f && std::fabs(kDims[k].width * 0.5f - r.hw) < 1e-3f) c.style = k;
    Smp sm = sampleAt(s.paths[c.path], c.s); c.p = sm.p; c.yaw = yawOf(sm.t); c.h = sm.h;
    s.cars.push_back(c);
  }
  s.ap.held = 2.0f; s.nextId = 500; s.backingPeerOn = true; s.passHoldOn = true; s.mergeGridEnabled = mergeGrid;
}
struct PairOut { float pairMin = 100, cleared = -1, depart = -1, passAt = -1; bool overlap = false; int hits = 0; };
PairOut runPair(Motion& m, bool mergeGrid, bool on, int seconds) {
  Sim& s = *m.m;
  placePair(m, mergeGrid);
  s.backingPeerOn = on;
  PairOut o;
  float start409 = -1;
  for (int i = 1; i <= seconds * 120; ++i) {
    m.step(1.f / 120, m.autopilot());
    const float t = i / 120.f;
    const int c = find(s, 409), q = find(s, 446);
    if (c >= 0 && start409 < 0 && s.cars[c].backLeft <= 0 && s.cars[c].s < 6.0f) start409 = s.cars[c].s;
    if (q >= 0 && o.passAt < 0 && s.cars[q].passId == 409) o.passAt = t;
    if (c >= 0 && q >= 0 && (s.cars[q].path == 5187 || s.cars[q].path == 12030)) {
      const float g = gap(s.cars[c], s.cars[q]); o.pairMin = std::min(o.pairMin, g); o.overlap |= g <= 0;
    }
    if (q >= 0 && o.cleared < 0 && (s.cars[q].path != 5187 && (s.cars[q].path != 12030 || s.cars[q].s > 3.0f))) o.cleared = t;
    if (q < 0 && o.cleared < 0) o.cleared = t;
    if (c >= 0 && o.depart < 0 && start409 >= 0 && (s.cars[c].path != 3212 || s.cars[c].s > start409 + 3.0f)) o.depart = t;
  }
  s.mergeGridEnabled = true;
  o.hits = m.telemetry().hits;
  return o;
}
void reportPair(const char* name, const PairOut& o) {
  std::printf("%s: 409/446 min gap %.3f m, pass@%.2f, 446 clears@%.2f, 409 departs@%.2f, overlap %d, hits %d\n",
              name, o.pairMin, o.passAt, o.cleared, o.depart, int(o.overlap), o.hits);
}
}  // namespace

int main() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  Sim& s = *m.m;
  bool ok = true;
  auto check = [&](const char* what, bool good) { std::printf("  %-72s %s\n", what, good ? "pass" : "FAIL"); ok &= good; };

  // Scene facts.
  check("map: 13513 is a connector into 5031", s.paths[kPrev1117].conn && s.paths[kPrev1117].to == 5031);
  // Decision on the late snapshot, 1173 as the deciding car.
  auto decide = [&](float acc, auto&& tweak) {
    place(m, kLate, 8.7f); tweak();
    Sim::DrvOut o; o.acc = acc; o.leader = 7; o.gap = 30;
    s.backingPeerHold(find(s, 1173), o);
    return o;
  };
  auto same = [](const Sim::DrvOut& o, float acc) { return o.acc == acc && o.leader == 7 && o.gap == 30; };
  {
    place(m, kLate, 8.7f);
    const Sim::Car& c = s.cars[find(s, 1173)];
    std::vector<Sim::FS> route; float ds; int sc;
    s.walk(c.path, c.s, c.nextConn, c.lat, 40, 0.25f, false, 0, 0, route, ds, sc);
    const float d = s.backingPeerReach(c, s.cars[find(s, 1117)], route);
    std::printf("Late snapshot: 1173 at %.2f m/s, route enters the 1117 retreat envelope at %.2f m (gap now %.3f m)\n",
                c.speed, d, gap(c, s.cars[find(s, 1117)]));
    check("late: 1173 route enters the retreat envelope ahead", d > 0);
  }
  { auto o = decide(0.4f, [] {}); check("late: hold brakes 1173 for 1117 (acc < 0, leader 1117)", o.acc < 0 && o.leader == find(s, 1117));
    std::printf("  hold: acc %.2f m/s2, room %.2f m\n", o.acc, o.gap); }
  { auto o = decide(0.4f, [&] { s.backingPeerOn = false; }); check("refused: seam off gives the stock decision", same(o, 0.4f)); }
  { auto o = decide(0.4f, [&] { s.cars[find(s, 1117)].backLeft = 0; }); check("refused: 1117 not backing", same(o, 0.4f)); }
  { auto o = decide(-9.5f, [] {}); check("refused: stock already at the 9.5 m/s2 limit", o.acc == -9.5f && o.leader == 7); }
  { auto o = decide(0.4f, [&] { s.cars[find(s, 1173)].backLeft = 0.5f; }); check("refused: deciding car itself backing", same(o, 0.4f)); }
  {
    // 1117 backing only 0.25 m: the envelope stays on 13513, off 1173's route.
    auto o = decide(0.4f, [&] { s.cars[find(s, 1117)].backLeft = 0.25f; });
    check("refused: short retreat that never reaches 1173's route", same(o, 0.4f));
  }
  {
    // 1163 drives away on 5020 ahead of the mouth: its route never meets the retreat.
    place(m, kLate, 8.7f);
    Sim::DrvOut o; o.acc = 0.4f; o.leader = 7; o.gap = 30;
    s.backingPeerHold(find(s, 1163), o);
    check("refused: car whose route leaves the retreat behind (1163)", same(o, 0.4f));
  }
  {
    // 1173 moved forward along 5018 until its own body is inside the envelope: stock guards decide.
    float inside = -1;
    for (float ds = 0; ds < 14 && inside < 0; ds += 0.25f) {
      place(m, kLate, 8.7f);
      Sim::Car& c = s.cars[find(s, 1173)];
      c.s += ds; Smp sm = sampleAt(s.paths[c.path], std::min(c.s, s.paths[c.path].len)); c.p = sm.p; c.yaw = yawOf(sm.t);
      std::vector<Sim::FS> route; float dd; int sc;
      s.walk(c.path, c.s, c.nextConn, c.lat, 2, 0.25f, false, 0, 0, route, dd, sc);
      if (s.backingPeerReach(c, s.cars[find(s, 1117)], route) == 0) inside = ds;
    }
    Sim::DrvOut o; o.acc = 0.4f; o.leader = 7; o.gap = 30;
    if (inside >= 0) s.backingPeerHold(find(s, 1173), o);
    std::printf("  1173 inside the envelope after %.2f m\n", inside);
    check("refused: 1173 already inside the envelope", inside >= 0 && same(o, 0.4f));
  }
  {
    // Standing short of the envelope with room under 2 m: no creep forward.
    float room = -1; Sim::DrvOut o;
    for (float ds = 0; ds < 14; ds += 0.25f) {
      place(m, kLate, 8.7f);
      Sim::Car& c = s.cars[find(s, 1173)];
      c.speed = 0; c.s += ds; Smp sm = sampleAt(s.paths[c.path], c.s); c.p = sm.p; c.yaw = yawOf(sm.t);
      o = {}; o.acc = 1.0f; o.leader = 7; o.gap = 30;
      s.backingPeerHold(find(s, 1173), o);
      if (o.leader != 7) { room = o.gap; std::printf("  standing at +%.2f m: room %.2f, acc %.2f\n", ds, o.gap, o.acc); break; }
    }
    check("standing 1173 within 2 m of the stop point does not accelerate", room >= 0 && room <= 2.0f && o.acc <= 0);
  }


  // Qualification: only cars from outside the backing plan are held.
  { auto o = decide(0.4f, [&] { s.cars[find(s, 1117)].waitingFor = 1173; });
    check("refused: the car the retreat waits on (its lock partner)", same(o, 0.4f)); }
  { auto o = decide(0.4f, [&] { s.cars[find(s, 1173)].passId = 1117; });
    check("refused: deciding car already holds the pass over the backing car", same(o, 0.4f)); }

  // Affected production case: 446, 409's lock partner, approaching 409's easeBack retreat (PassHold Scene B).
  {
    placePair(m, true);
    int c = find(s, 409), q = find(s, 446), steps = 0;
    while (s.cars[c].backLeft <= 0 && steps < 120 * 10) { m.step(1.f / 120, m.autopilot()); ++steps; c = find(s, 409); q = find(s, 446); }
    std::printf("Pair: 409 backing %.2f m after %.2f s, waiting on %u; 446 at %.2f m/s waiting on %u\n", s.cars[c].backLeft,
                steps / 120.f, s.cars[c].waitingFor, s.cars[q].speed, s.cars[q].waitingFor);
    check("pair: 409 backs for 446 and waits on it", s.cars[c].backLeft > 0 && s.cars[c].waitingFor == 446);
    Sim::DrvOut o; o.acc = 0.4f; o.leader = 7; o.gap = 30;
    s.backingPeerHold(q, o);
    check("pair: no hold on 446, the partner the retreat makes room for", same(o, 0.4f));
    s.cars[c].waitingFor = 304;  // the same geometry with 446 outside the plan: the hold applies
    o = {}; o.acc = 0.4f; o.leader = 7; o.gap = 30;
    s.backingPeerHold(q, o);
    std::printf("  outside the plan: acc %.2f leader %d room %.2f\n", o.acc, o.leader, o.gap);
    check("pair control: same geometry, 446 not the partner, is held", o.leader == c);
  }
  for (bool grid : {true, false}) {
    const PairOut p0 = runPair(m, grid, false, 60), p = runPair(m, grid, true, 60);
    reportPair(grid ? "Pair 213.5 seam off (MergeGrid on)" : "Pair 213.5 seam off (MergeGrid off)", p0);
    reportPair(grid ? "Pair 213.5 hold (MergeGrid on)" : "Pair 213.5 hold (MergeGrid off)", p);
    check(grid ? "pair replay: hold identical to seam off, 446 clears, 409 departs, > 0.3 m, no overlap"
               : "pair replay at the trace (MergeGrid off): same, identical release",
          p.passAt == p0.passAt && p.cleared == p0.cleared && p.depart == p0.depart && p.pairMin == p0.pairMin &&
          p.cleared > 0 && p.depart > p.cleared && p.pairMin > 0.3f && !p.overlap && p.hits == 0);
  }

  // Replays, 90 s each, 120 Hz, Cruiser on autopilot.
  const Outcome oldLate = run(m, kLate, 8.7f, false, 90);
  report("Stock 889.475", oldLate);
  check("control: stock reproduces the lock (mutual stand >= 60 s, gap < 0.5 m, retreat cut short)",
        oldLate.lockMax >= 60 && oldLate.minPair < 0.5f && !oldLate.done1117);
  const Outcome newLate = run(m, kLate, 8.7f, true, 90);
  report("Hold 889.475", newLate);
  // At 889.475 the retreat envelope already reaches 1173's nose at 6.7 m/s (room 0): too late for any feasible brake.
  // Witness only: the hold keeps every clearance and adds no contact; the lock stays, as it must from this state.
  check("late witness: hold no worse (no contact, hits 0, min gap >= stock)",
        newLate.minGap > 0 && newLate.hits == 0 && newLate.minPair >= oldLate.minPair);
  const Outcome oldEarly = run(m, kEarly, 7.8f, false, 90);
  report("Stock 888.525", oldEarly);
  const Outcome newEarly = run(m, kEarly, 7.8f, true, 90);
  report("Hold 888.525", newEarly);
  check("control: stock from 888.525 locks too (mutual stand >= 60 s, retreat cut short)",
        oldEarly.lockMax >= 60 && !oldEarly.done1117);
  check("hold from 888.525: smooth stop (<= 4 m/s2 above 0.5 m/s), retreat completes, no lock, 1173 and Cruiser drive on",
        newEarly.peakMoving <= 4.0f && newEarly.cruiser > 20 && newEarly.drove1173 > 10 && newEarly.done1117 && newEarly.minPair >= 0.3f && newEarly.lockMax < 10 &&
        newEarly.minGap > 0 && newEarly.hits == 0);

  std::puts(ok ? "BackingPeer: pass" : "BackingPeer: FAIL");
  return ok ? 0 : 1;
}
