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

// Natural drive (same start, seed and density as the Linux gate drives) with the hold on or off. Reports the
// Cruiser's longest standstill, its end, distance, Cruiser hits, hold decisions and the smallest gap between any two
// traffic bodies within 15 m of node 261.
int drive(const char* key, int seconds, uint32_t seed, bool enabled) {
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
  auto map = loadMap("assets/pearl.map");
  Motion m; m.setSeed(seed); m.init(map);
  { Scene scene; buildRoads(scene, map); buildLandmarks(scene, map); buildLandscape(scene, map); m.setRoadBarriers(scene.barriers); }
  if (!applyWorldFixtures(m, map)) return 4;
  m.setTrafficDensity(1);
  m.reset(x, heading);
  Sim& s = *m.m;
  s.mergeGridEnabled = enabled;
  const V2 node = sampleAt(s.paths[6583], 0).p;
  int held = 0, longest = 0, endAt = 0;
  float minGap = 100;
  for (int i = 1; i <= seconds * 120; ++i) {
    m.step(1.f / 120, m.autopilot());
    held = std::fabs(m.player().speed) < .3f ? held + 1 : 0;
    if (held > longest) { longest = held; endAt = i; }
    for (size_t a = 0; a < s.cars.size(); ++a) {
      if (len(s.cars[a].p - node) > 15) continue;
      for (size_t b = a + 1; b < s.cars.size(); ++b)
        if (len(s.cars[a].p - s.cars[b].p) < 12 && std::fabs(s.cars[a].h - s.cars[b].h) <= 1.3f)
          minGap = std::min(minGap, gap(s.cars[a], s.cars[b]));
    }
  }
  std::printf("drive %s %s %ds longest %.1f s ending %.1f s odometer %.1f m hits %d holds %d node-min-gap %.3f m\n",
              key, enabled ? "on" : "off", seconds, longest / 120.f, endAt / 120.f, m.telemetry().odometer,
              m.telemetry().hits, s.mergeGridHolds, minGap);
  return 0;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc == 6 && std::string(argv[1]) == "drive")
    return drive(argv[2], std::atoi(argv[3]), uint32_t(std::strtoul(argv[4], nullptr, 10)), std::string(argv[5]) == "on");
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

  std::printf(ok ? "MergeGrid: PASS\n" : "MergeGrid: FAIL\n");
  return ok ? 0 : 1;
}
