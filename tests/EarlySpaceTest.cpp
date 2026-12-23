// EarlySpace trace (docs/EarlySpace.md): start 7 / 3201 on the incident geometry, the first divergence from d7e7a62.
// A diagnostic, not a check: it follows one driver and prints the coarse corridor beside the full evalDrv, and which
// bodies the fine walk meets when the coarse scan sees none. Portable C++23 (Linux). Built with -fno-access-control
// to read Motion::Impl state; changes nothing.
//   earlyspace [<id> <t0> <t1>]  default: car 16 from 8.3 to 9.4 s, its first brake at 8.575 s
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#define EXITRELEASE_LIBRARY
#include "Motion.cpp"
#include "ExitReleaseTest.cpp"
#include <cstdlib>
using namespace pearl;
using Sim = Motion::Impl;

namespace {
int idx(const Sim& s, uint32_t id) { for (int i = 0; i < int(s.cars.size()); ++i) if (s.cars[i].id == id) return i; return -1; }
bool start(Motion& m, int key, uint32_t seed) {
  std::ifstream starts("assets/spawns.txt"); Vec3 at; float yaw = 0; int row = 0;
  for (std::string l; std::getline(starts, l);) if ((std::istringstream(l) >> at.x >> at.z >> yaw) && ++row == key) break;
  if (row != key) return false;
  m.setSeed(seed); m.reset(at, yaw * (3.14159265358979323846f / 180.f));
  return true;
}
// Coarse corridor only (evalDrv's scan without the fine walk): first body and sample.
struct Hit { float gap = 1e9f; int owner = -99; bool ghost = false; float fd = -1; size_t body = 0; };
Hit coarse(const Sim& s, const Sim::Drv& d, const std::vector<Sim::Body>& B) {
  std::vector<Sim::FS> fs; float dStop; int stopConn;
  s.walk(d.path, d.s, d.nextConn, d.lat, 48.0f, 2.0f, false, 0, 0, fs, dStop, stopConn);
  Hit h; size_t limit = fs.size();
  for (size_t bi = 0; bi < B.size(); ++bi) {
    const auto& b = B[bi];
    if (b.owner == d.self || s.sideLock(d, b)) continue;
    for (size_t i = 0; i < limit; ++i) {
      const auto& f = fs[i];
      if (!Sim::brakeWatchHit(f.p, f.t, b.p, b.yaw, b.hl, b.hw, d.hl, d.hw) || std::fabs(b.h - f.h) > 2.5f) continue;
      if (s.playerWakeClear(d, b, f)) continue;
      limit = i; h = {std::max(0.0f, f.d - 1.0f), b.owner, b.ghost, f.d, bi}; break;
    }
  }
  return h;
}
}  // namespace

int main(int argc, char** argv) {
  const uint32_t who = argc > 1 ? uint32_t(std::atoi(argv[1])) : 16;
  const float t0 = argc > 2 ? float(std::atof(argv[2])) : 8.3f, t1 = argc > 3 ? float(std::atof(argv[3])) : 9.4f;
  const auto map = loadMap("assets/pearl.map");
  MapData incident; if (!incidentMap(map, incident)) return 3;
  Motion m; m.init(incident);
  { Scene scene; buildRoads(scene, map); buildLandmarks(scene, map); buildLandscape(scene, map);
    if (!m.setRoadBarriers(scene.barriers)) return 3; }
  if (!applyWorldFixtures(m, map) || m.fixtureStats().invalid) return 3;
  if (!start(m, 7, 3201)) return 3;
  auto& s = *m.m;
  float last = -1;
  for (int i = 1; i <= 120 * 30; ++i) {
    m.step(1.f / 120, m.autopilot());
    if (s.simTime == last) continue;
    last = s.simTime;
    if (s.simTime < t0 - 1e-4f || s.simTime > t1 + 1e-4f) continue;
    const int k = idx(s, who);
    if (k < 0) continue;
    const auto& c = s.cars[size_t(k)];
    std::vector<Sim::Body> B; s.buildBodies(B);
    Sim::Drv d{k, c.p, c.yaw, c.speed, c.path, c.s, c.nextConn, c.lat, c.hl, c.hw, c.vScale, c.T, c.id};
    const auto full = s.evalDrv(d, B, false, 0, 0);
    const Hit h = coarse(s, d, B);
    std::printf("T %.3f car %u path %d next %d s %.2f v %.2f acc %.2f why %d | full gap %.2f leader %d | coarse gap %.2f owner %d ghost %d\n",
                s.simTime, c.id, c.path, c.nextConn, c.s, c.speed, c.acc, c.why, full.gap, full.leader, h.gap, h.owner, int(h.ghost));
    if (!s.paths[size_t(c.path)].conn && c.nextConn >= 0) {
      const auto& P_ = s.paths[size_t(c.path)]; const auto& N = s.paths[size_t(c.nextConn)];
      std::printf("    lane len %.2f stopTrim %.2f, connector inTrim %.2f: past the stop line by %.2f m (junction yield applies up to 0.5 m)\n",
                  P_.len, P_.stopTrim, N.inTrim, c.s - (P_.len - std::max(N.inTrim, P_.stopTrim)));
    }
    for (int o : {full.leader, h.owner}) {
      if (o < 0 || o >= int(s.cars.size())) continue;
      const auto& q = s.cars[size_t(o)];
      std::printf("    owner %d = car %u path %d next %d s %.2f v %.2f p (%.2f, %.2f) yaw %.3f dist %.2f\n", o, q.id, q.path, q.nextConn,
                  q.s, q.speed, q.p.x, q.p.z, q.yaw, len(q.p - c.p));
    }
    for (const auto& b : B) if (b.owner == full.leader && full.leader >= 0)
      std::printf("    body owner %d ghost %d p (%.2f, %.2f) yaw %.3f v %.2f\n", b.owner, int(b.ghost), b.p.x, b.p.z, b.yaw, len(b.v));
    // Which body the fine walk (BrakeWatch) meets when the coarse scan sees none: rerun it on real bodies, then ghosts.
    if (h.owner == -99 && full.leader >= 0) {
      std::vector<Sim::FS> fs; float dStop; int stopConn;
      s.walk(d.path, d.s, d.nextConn, d.lat, 48.0f, 2.0f, false, 0, 0, fs, dStop, stopConn);
      for (int ghost = 0; ghost < 2; ++ghost) {
        std::vector<Sim::Body> only;
        for (const auto& b : B) if (int(b.ghost) == ghost) only.push_back(b);
        float g = 1e9f, vl = 0; int L = -99;
        s.brakeWatch(d, fs, only, false, 0, 0, g, L, vl);
        std::printf("    fine walk on %s bodies only: gap %.2f leader %d\n", ghost ? "ghost" : "real", g, L);
      }
    }
  }
  return 0;
}
