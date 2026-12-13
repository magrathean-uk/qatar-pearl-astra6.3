// Merge grid (docs/MergeGrid.md). Real map, node 261 where lanes 471/472 (edge 313) and 1207 (edge 969) enter side by
// side and 1207 crosses 472 in its last metres.
// Unit cases: the recorded key 2 seed 2011 arrangement (Linux natural drive, 120 Hz, density 1, 97.25 s: 82 has just
// stopped 0.03 m into 6583 waiting on 110; 110 arrives on 472 at 2.4 m/s) and its negative variants.
// Drives: "drive <key> <seconds> <seed> on|off" runs the natural drive with the hold on or off (same binary, same start),
// tests/check-mergegrid.sh compares them.
// Built with -fno-access-control: scenes are placed through Motion's private state.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include "CaptureOptions.hpp"
#include "DriveStarts.hpp"
#include "World.hpp"
#include "WorldObstacles.hpp"
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace pearl;
using Sim = Motion::Impl;
// Fields: id, path, next, s, speed, acc, hl, hw, vScale, T, idle, stoppedFor, waitingFor, lat.
struct Rec { uint32_t id; int path, next; float s, speed, acc, hl, hw, vScale, T, idle, stopped; uint32_t wait; float lat; };
// key 2 seed 2011: 82 has just stopped 0.03 m into 6583 waiting on 110; 110 arrives on 472 at 2.4 m/s (97.25 s).
constexpr Rec kKey2[] = {
    {82, 6583, -1, 0.0258f, 0.02f, -6.6f, 2.6f, 1.0f, 1.002023f, 1.68987f, 1.5f, 1.5f, 110u, 0},
    {110, 472, 6584, 29.60f, 2.40f, 0.0f, 2.6f, 1.0f, 0.864095f, 1.23521f, 0, 0, 82u, 0},
    {144, 471, 6583, 26.9005f, 0, 0, 2.1f, 0.9f, 0.887846f, 1.53608f, 1.0f, 1.0f, 82u, 0},
    {102, 471, 6583, 20.1252f, 0, -6.6f, 2.6f, 1.0f, 0.862429f, 1.59482f, 1.0f, 1.0f, 144u, 0},
    {180, 472, 6584, 21.00f, 2.0f, 0, 2.475f, 0.99f, 0.930381f, 1.18008f, 0, 0, 110u, 0},
};
constexpr Vec3 kKey2Cruiser{-841.80f, 0, -472.91f};
// key G seed 3201 on this tree (scan at 31.20 s, hold off): 50 on 1207 has its nose over the end of 471 and is just
// stopping (0.44 m/s) for 2, which arrives on 471 at 4.3 m/s; 22 follows on 471, 46 comes up 470 towards 472.
constexpr Rec kG[] = {
    {2, 471, 6583, 26.6693f, 4.289f, 0.86f, 2.4750f, 0.9900f, 0.891642f, 1.44382f, 0, 0, 27u, 0},
    {50, 1207, 6585, 31.3237f, 0.444f, -9.36f, 2.4500f, 0.9250f, 0.991906f, 1.55743f, 0, 0, 2u, 0},
    {22, 471, 6583, 6.0793f, 6.846f, -0.98f, 2.4500f, 0.9250f, 0.988406f, 1.68192f, 0, 0, 2u, 0},
    {27, 1189, 6605, 5.8033f, 4.879f, 2.19f, 2.4000f, 0.9250f, 1.051642f, 1.27647f, 0, 0, 20u, 0},
    {46, 470, 6582, 27.2038f, 9.388f, -0.85f, 2.4000f, 0.9250f, 1.049386f, 1.36688f, 0, 0, 50u, 0},
};
constexpr Vec3 kGCruiser{-860.78f, 0.61f, -454.09f};
constexpr float kGYaw = 64.43f;
constexpr float kKey2Yaw = 69.63f;
constexpr float kDeg = 3.14159265358979323846f / 180;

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
template <size_t N> void place(Motion& m, const Rec (&rs)[N], Vec3 cruiser, float yawDeg, bool enabled) {
  Sim& s = *m.m;
  m.reset(cruiser, yawDeg * kDeg);
  s.cars.clear();
  for (const Rec& r : rs) {
    Sim::Car c;
    c.id = r.id; c.path = r.path; c.nextConn = r.next; c.prevConn = s.paths[r.path].conn ? s.paths[r.path].from : -1;
    c.s = r.s; c.speed = r.speed; c.acc = r.acc; c.hl = r.hl; c.hw = r.hw; c.vScale = r.vScale; c.T = r.T;
    c.idle = r.idle; c.stoppedFor = r.stopped; c.waitingFor = r.wait; c.lat = c.latTarget = r.lat; c.braking = r.acc < 0;
    for (uint32_t k = 0; k < kCarStyles; ++k)
      if (std::fabs(kDims[k].length * 0.5f - r.hl) < 1e-3f && std::fabs(kDims[k].width * 0.5f - r.hw) < 1e-3f) c.style = k;
    setPose(s, c);
    s.cars.push_back(c);
  }
  s.nextId = 400;
  s.mergeGridEnabled = enabled;
}
Sim::DrvOut probe(Sim& s, uint32_t id, bool& held) {
  Sim::DrvOut o; o.acc = 1.0f; o.gap = 1e9f; o.leader = -99;
  held = s.mergeGridHold(find(s, id), o);
  return o;
}

// Approach cars standing inside the sweep of a slow car at the same junction node (the incident the hold prevents):
// arriving car a on an approach lane, standing, with the slow car k's sweep blocked by a at the 0.15 m pass margin.
bool insideSweep(const Sim& s, int k, int a) {
  const Sim::Car& q = s.cars[k];
  const Sim::Car& c = s.cars[a];
  if (k == a || q.speed >= Sim::kMergeGridSlow || q.backLeft > 0 || s.paths[c.path].conn || c.nextConn < 0) return false;
  if (q.path == c.path || q.path == c.nextConn || s.mergeGridNode(q) != s.mergeGridNode(c)) return false;
  if (len(q.p - c.p) > 14 || std::fabs(q.h - c.h) > 1.3f) return false;
  return !s.sweepClear(k, c.p, c.yaw, c.hl, c.hw, Sim::kMergeGridMargin, s.meetingStep(q, c));
}
int node261(const Sim& s) { return s.paths[6583].node; }
bool atNode(const Sim& s, const Sim::Car& c, V2 node) { return s.mergeGridNode(c) == node261(s) && len(c.p - node) < 30; }
void printRec(const Sim::Car& c) {
  std::printf("    {%u, %d, %d, %.4ff, %.3ff, %.2ff, %.4ff, %.4ff, %.6ff, %.5ff, %.2ff, %.2ff, %uu, %.3ff},\n", c.id, c.path,
              c.nextConn, c.s, c.speed, c.acc, c.hl, c.hw, c.vScale, c.T, c.idle, c.stoppedFor, c.waitingFor, c.lat);
}
struct Drive { const char* key; uint32_t seed; int seconds; float metres; };
// Natural drive (same start, seed and density as the Linux gate drives) with the hold on or off. Reports the
// Cruiser's longest standstill, its end, distance, Cruiser hits, hold decisions, the smallest gap between any two
// traffic bodies within 15 m of node 261, the smallest gap between any two close traffic bodies anywhere (fleet), and
// the time some arriving car stood inside a slow neighbour's sweep at node 261 (sampled every 0.1 s).
// "scan" runs with the hold off and prints the first arrangements at node 261 where the hold would act.
int drive(const char* key, int seconds, uint32_t seed, int mode) {
  Vec3 x{}; float heading = 0;
  const drivestarts::Start* preset = nullptr;
  for (const auto& st : drivestarts::all) if (key[0] == st.name[0] && !key[1]) preset = &st;
  if (preset) { const Pose at = capture::startPose(*preset); x = at.p; heading = at.yaw; }
  else {
    std::ifstream starts("assets/spawns.txt"); int row = 0; const int want = std::atoi(key); float yaw = 0;
    for (std::string line; std::getline(starts, line);) {
      if (line.empty() || line.front() == '#') continue;
      if (++row == want) { std::istringstream(line) >> x.x >> x.z >> yaw; break; }
    }
    heading = yaw * kDeg;
  }
  const bool enabled = mode == 1, scan = mode == 2;
  auto map = loadMap("assets/pearl.map");
  Motion m; m.setSeed(seed); m.init(map);
  { Scene scene; buildRoads(scene, map); buildLandmarks(scene, map); buildLandscape(scene, map); m.setRoadBarriers(scene.barriers); }
  if (!applyWorldFixtures(m, map)) return 4;
  m.setTrafficDensity(1);
  m.reset(x, heading);
  Sim& s = *m.m;
  s.mergeGridEnabled = enabled;
  const V2 node = sampleAt(s.paths[6583], 0).p;
  int held = 0, longest = 0, endAt = 0, inside = 0, scans = 0;
  float minGap = 100, fleetGap = 100;
  uint64_t lastPair = 0;
  for (int i = 1; i <= seconds * 120; ++i) {
    m.step(1.f / 120, m.autopilot());
    held = std::fabs(m.player().speed) < .3f ? held + 1 : 0;
    if (held > longest) { longest = held; endAt = i; }
    for (size_t a = 0; a < s.cars.size(); ++a) {
      const bool near = len(s.cars[a].p - node) <= 15;
      for (size_t b = a + 1; b < s.cars.size(); ++b)
        if (len(s.cars[a].p - s.cars[b].p) < 12 && std::fabs(s.cars[a].h - s.cars[b].h) <= 1.3f) {
          const float g = gap(s.cars[a], s.cars[b]);
          fleetGap = std::min(fleetGap, g);
          if (near) minGap = std::min(minGap, g);
        }
    }
    if (i % 12) continue;
    bool any = false;
    for (int a = 0; a < int(s.cars.size()); ++a) {
      if (!atNode(s, s.cars[a], node)) continue;
      for (int k = 0; k < int(s.cars.size()); ++k)
        if (atNode(s, s.cars[k], node) && s.cars[a].speed < 0.1f && insideSweep(s, k, a)) any = true;
      if (!scan || scans >= 3 || s.cars[a].speed <= 0) continue;
      Sim::DrvOut o; o.acc = 1.0f; o.gap = 1e9f; o.leader = -99; bool would = false;
      s.mergeGridEnabled = true; s.mergeGridApply(a, o, would); s.mergeGridEnabled = false;
      const uint64_t pair = uint64_t(s.cars[a].id) << 32 | uint32_t(o.leader >= 0 ? s.cars[o.leader].id : 0);
      if (!would || pair == lastPair) continue;
      lastPair = pair; ++scans;
      const Pose pl = m.player();
      std::printf("scan %s %.2f s: car %u would hold for %u (acc %.2f); cruiser {%.2ff, %.2ff, %.2ff} yaw %.2f\n", key, i / 120.f,
                  s.cars[a].id, o.leader >= 0 ? s.cars[o.leader].id : 0, o.acc, pl.p.x, pl.p.y, pl.p.z, pl.yaw / kDeg);
      for (const Sim::Car& c : s.cars) if (len(c.p - node) < 40) printRec(c);
    }
    inside += any;
  }
  std::printf("drive %s %s %ds longest %.1f s ending %.1f s odometer %.1f m hits %d holds %d node-min-gap %.3f m fleet-gap %.3f m"
              " node-incursion %.1f s\n", key, scan ? "scan" : enabled ? "on" : "off", seconds, longest / 120.f, endAt / 120.f,
              m.telemetry().odometer, m.telemetry().hits, s.mergeGridHolds, minGap, fleetGap, inside / 10.f);
  return 0;
}

// Controlled witness through real traffic updates: the recorded arrangement is placed (with the nearby fleet as
// recorded and the Cruiser at its recorded pose on autopilot), spawning is off, and Motion::step runs the full traffic
// update for a fixed window. Arriving car a, standing car q. Measured over the window:
//  inside  - time q stood (slower than kMergeGridSlow) with a inside its 0.15 m sweep;
//  lock    - the same with a standing too (the two-car lock);
//  release - time until q reached the lane after its connector (q got out);
//  hold    - hold decisions for a and the hardest acceleration a got while held.
struct Witness { float inside = 0, lock = 0, release = -1, minAcc = 0, minGap = 100, clearAtStop = -1; int holds = 0, hits = 0; };
template <size_t N> Witness witness(Motion& m, const Rec (&rs)[N], Vec3 cruiser, float yawDeg, uint32_t aId, uint32_t qId,
                                    bool enabled, float window, bool trace) {
  place(m, rs, cruiser, yawDeg, enabled);
  Sim& s = *m.m;
  s.density = 0; s.spawnT = 1e9f; s.mergeGridHolds = 0;
  const int a0 = find(s, aId), q0 = find(s, qId);
  const Sim::Car& q = s.cars[q0];
  const int exit = s.paths[q.path].conn ? s.paths[q.path].to : s.paths[q.nextConn].to;
  Witness w;
  for (int i = 1; i <= int(window * 120); ++i) {
    const int before = s.mergeGridHolds;
    m.step(1.f / 120, m.autopilot());
    const int a = find(s, aId), k = find(s, qId);
    if (a < 0 || k < 0) break;
    const Sim::Car& ca = s.cars[a];
    const Sim::Car& ck = s.cars[k];
    if (s.mergeGridHolds > before) { w.holds += s.mergeGridHolds - before; w.minAcc = std::min(w.minAcc, ca.acc); }
    const bool qWaits = ck.path != exit && ck.speed < Sim::kMergeGridSlow && ck.backLeft <= 0;
    const bool in = qWaits && !s.sweepClear(k, ca.p, ca.yaw, ca.hl, ca.hw, Sim::kMergeGridMargin, s.meetingStep(ck, ca));
    if (in) { w.inside += 1.f / 120; if (ca.speed < 0.1f) w.lock += 1.f / 120; }
    if (w.clearAtStop < 0 && ca.speed < 0.05f && qWaits && !in) w.clearAtStop = gap(ca, ck);
    if (w.release < 0 && ck.path == exit) w.release = i / 120.f;
    for (size_t x = 0; x < s.cars.size(); ++x)
      for (size_t y = x + 1; y < s.cars.size(); ++y)
        if (len(s.cars[x].p - s.cars[y].p) < 12 && std::fabs(s.cars[x].h - s.cars[y].h) <= 1.3f)
          w.minGap = std::min(w.minGap, gap(s.cars[x], s.cars[y]));
    if (trace && (i % 60 == 0 || (i <= 180 && i % 6 == 0))) {
      // What the hold sees for a against q: the distance to q's sweep within reach and the braking it would need.
      const float reach = ca.speed * ca.speed / (2 * Sim::kComfortBrake) + 1.0f, limit = s.mergeGridLimit(a, k, reach);
      const float room = std::max(limit - Sim::kMergeGridSample, 0.0f);
      std::printf("    t %5.2f  a %u p%d s %.2f v %.2f acc %5.2f wait %3u | q %u p%d s %.2f v %.2f wait %3u back %.2f | inside %d"
                  " gap %.3f | limit %5.2f need %5.2f canPass %d\n", i / 120.f, ca.id, ca.path, ca.s, ca.speed, ca.acc,
                  ca.waitingFor, ck.id, ck.path, ck.s, ck.speed, ck.waitingFor, ck.backLeft, int(in), gap(ca, ck), limit,
                  limit < 0 ? 0.f : room > 1e-3f ? ca.speed * ca.speed / (2 * room) : 99.f, int(s.sweepClear(a, ck, Sim::kMergeGridPass)));
    }
  }
  (void)a0;
  w.hits = m.telemetry().hits;
  return w;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc == 6 && std::string(argv[1]) == "drive") {
    const std::string mode = argv[5];
    return drive(argv[2], std::atoi(argv[3]), uint32_t(std::strtoul(argv[4], nullptr, 10)), mode == "on" ? 1 : mode == "scan" ? 2 : 0);
  }
  if (argc >= 3 && std::string(argv[1]) == "witness") {
    Motion m;
    m.init(loadMap("assets/pearl.map"));
    const bool g = argc > 3 && std::string(argv[3]) == "G", on = std::string(argv[2]) == "on", trace = argc > 4;
    Witness w = g ? witness(m, kG, kGCruiser, kGYaw, 2, 50, on, 30, trace) : witness(m, kKey2, kKey2Cruiser, kKey2Yaw, 110, 82, on, 30, trace);
    std::printf("witness %s %s inside %.2f lock %.2f release %.2f holds %d minAcc %.2f clearAtStop %.3f minGap %.3f hits %d\n",
                g ? "G" : "key2", on ? "on" : "off", w.inside, w.lock, w.release, w.holds, w.minAcc, w.clearAtStop, w.minGap, w.hits);
    return 0;
  }
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  Sim& s = *m.m;
  bool ok = true;
  auto check = [&](const char* what, bool good) { std::printf("  %-72s %s\n", what, good ? "pass" : "FAIL"); ok &= good; };

  // Geometry of the node.
  for (int p : {471, 472, 1207, 6583, 6584, 6585})
    std::printf("path %d node %d conn %d len %.2f to %d\n", p, s.paths[p].node, int(s.paths[p].conn), s.paths[p].len, s.paths[p].to);
  check("node 261: 471/472/1207 enter one node, 6584 and 6585 share exit 1190",
        s.paths[6583].node == s.paths[6584].node && s.paths[6584].node == s.paths[6585].node &&
        s.paths[6584].to == s.paths[6585].to && s.paths[6583].to != s.paths[6584].to);

  // Unit cases on the key 2 arrangement.
  bool held = false;
  place(m, kKey2, kKey2Cruiser, kKey2Yaw, true);
  {
    const int a = find(s, 82), b = find(s, 110);
    std::printf("key 2 scene: 110 at 472 s %.2f v %.2f, 82 sweep clears 110 %d, 110 sweep clears 82 (0.4 m) %d, limit %.2f m\n",
                s.cars[b].s, s.cars[b].speed, int(s.sweepClear(a, s.cars[b])), int(s.sweepClear(b, s.cars[a], 0.4f)),
                s.mergeGridLimit(b, a, s.cars[b].speed * s.cars[b].speed / (2 * Sim::kComfortBrake) + 1.0f));
    Sim::DrvOut o = probe(s, 110, held);
    std::printf("  hold: acc %.2f leader %d gap %.2f\n", o.acc, o.leader, o.gap);
    check("hold: 110 brakes for 82's exit, gently, and names 82", held && o.acc < 0 && o.acc >= -Sim::kMergeGridBrake && o.leader == a);
  }
  { place(m, kKey2, kKey2Cruiser, kKey2Yaw, false); probe(s, 110, held); check("refused: switched off", !held); }
  { place(m, kKey2, kKey2Cruiser, kKey2Yaw, true); s.cars[find(s, 82)].speed = 1.0f; probe(s, 110, held); check("refused: other car moving (1.0 m/s)", !held); }
  { place(m, kKey2, kKey2Cruiser, kKey2Yaw, true); Sim::Car& c = s.cars[find(s, 110)]; c.s = 31.5f; setPose(s, c);
    probe(s, 110, held); check("refused: arriving car already inside the other sweep", !held); }
  { place(m, kKey2, kKey2Cruiser, kKey2Yaw, true); s.cars[find(s, 110)].speed = 6.0f; probe(s, 110, held);
    check("refused: too fast to stop short at 4.5 m/s^2 (6 m/s)", !held); }
  { place(m, kKey2, kKey2Cruiser, kKey2Yaw, true); s.cars[find(s, 110)].speed = 0; probe(s, 110, held); check("refused: arriving car standing", !held); }
  { place(m, kKey2, kKey2Cruiser, kKey2Yaw, true); Sim::Car& c = s.cars[find(s, 110)]; c.path = 6584; c.nextConn = -1; c.s = 0.3f; setPose(s, c);
    probe(s, 110, held); check("refused: arriving car on a connector", !held); }
  { place(m, kKey2, kKey2Cruiser, kKey2Yaw, true); Sim::Car& q = s.cars[find(s, 82)]; q.path = 471; q.nextConn = 6583; q.s = 15.0f; setPose(s, q);
    s.cars.erase(s.cars.begin() + find(s, 102)); s.cars.erase(s.cars.begin() + find(s, 144));
    probe(s, 110, held); check("refused: arriving car can pass the other body (82 back on 471)", !held); }
  { place(m, kKey2, kKey2Cruiser, kKey2Yaw, true); s.cars[find(s, 82)].backLeft = 0.5f; probe(s, 110, held); check("refused: other car backing", !held); }

  // Controlled witnesses through real traffic updates (30 s window, spawning off, recorded fleet and Cruiser pose).
  // Off must show the incident: the arriving car stands inside the standing car's sweep for at least 5 s (the lock),
  // with no hold decision. On must brake for it (at no more than kMergeGridBrake), never enter that sweep while the
  // other car waits, let the other car out at least 5 s sooner than off, and both must keep bodies apart with no
  // Cruiser hits. The 5 s release gain only counts when off actually locked for 5 s, so it measures this incident.
  auto witnessCase = [&](const char* name, const Witness& off, const Witness& on) {
    std::printf("witness %s off: inside %.2f s lock %.2f s release %.2f s holds %d min gap %.3f m hits %d\n", name, off.inside,
                off.lock, off.release, off.holds, off.minGap, off.hits);
    std::printf("witness %s on:  inside %.2f s lock %.2f s release %.2f s holds %d hardest %.2f m/s^2 min gap %.3f m hits %d\n",
                name, on.inside, on.lock, on.release, on.holds, on.minAcc, on.minGap, on.hits);
    const float offRel = off.release < 0 ? 30.f : off.release, onRel = on.release < 0 ? 30.f : on.release;
    std::printf("witness %s off-on: inside %+.2f s lock %+.2f s release %+.2f s\n", name, off.inside - on.inside, off.lock - on.lock,
                offRel - onRel);
    std::string w = std::string("witness ") + name;
    check((w + " off: incursion and lock of at least 5 s, no hold").c_str(), off.holds == 0 && off.inside >= 5 && off.lock >= 5);
    check((w + " off: bodies apart, no Cruiser hit").c_str(), off.minGap > 0 && off.hits == 0);
    check((w + " on: brakes for the standing car, gently").c_str(), on.holds > 0 && on.minAcc < 0 && on.minAcc >= -Sim::kMergeGridBrake);
    check((w + " on: never enters the waiting car's sweep (clear room)").c_str(), on.inside == 0 && on.lock == 0);
    check((w + " on: waiting car out at least 5 s sooner than off").c_str(), on.release >= 0 && offRel - onRel >= 5);
    check((w + " on: bodies apart, no Cruiser hit").c_str(), on.minGap > 0 && on.hits == 0);
  };
  witnessCase("key2 110/82", witness(m, kKey2, kKey2Cruiser, kKey2Yaw, 110, 82, false, 30, false),
              witness(m, kKey2, kKey2Cruiser, kKey2Yaw, 110, 82, true, 30, false));
  witnessCase("G 2/50", witness(m, kG, kGCruiser, kGYaw, 2, 50, false, 30, false), witness(m, kG, kGCruiser, kGYaw, 2, 50, true, 30, false));

  std::printf(ok ? "MergeGrid: PASS\n" : "MergeGrid: FAIL\n");
  return ok ? 0 : 1;
}
