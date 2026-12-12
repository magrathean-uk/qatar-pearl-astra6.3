// Junction flow: the Qanat junction right-of-way standstill (docs/JunctionFlow.md). Real map, real Motion, real
// tour::Director at 120 Hz as App.mm composes them. The OLD tour approach (before 146461d: autopilot throttle
// uncapped while approaching the bridge) is reproduced test-side, so the failing drive stays covered whatever the
// active script's timing. Default: a few drives (~20 s). --long: launch delays, start offsets and longer drives.
#include "Map.hpp"
#include "Motion.hpp"
#include "Tour.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
using namespace pearl;
namespace {
constexpr float dt = 1.f / 120.f, deg = 180.f / tour::pi;
int failures = 0;
bool debug = false;
void check(bool ok, const char *what, const char *label) {
  if (!ok) { std::printf("FAIL [%s]: %s\n", label, what); ++failures; }
}
Pose firstSpawn() {
  Pose s; s.p = {tour::startX, 0, tour::startZ}; s.yaw = tour::startYawDeg / deg;
  std::ifstream f("assets/spawns.txt"); std::string line;
  while (std::getline(f, line)) {
    if (auto h = line.find('#'); h != std::string::npos) line.resize(h);
    std::istringstream in(line); float x, z, y;
    if (in >> x >> z >> y) { s.p = {x, 0, z}; s.yaw = y / deg; break; }
  }
  return s;
}
enum class Mode { OldTour, Tour, Pilot };
const char *name(Mode m) { return m == Mode::OldTour ? "old T" : m == Mode::Tour ? "T" : "P"; }
struct Result {
  float metres = 0, playerStill = 0, trafficStill = 0, slam = 0;
  int hits = 0, overlaps = 0, slams = 0; bool pastJunction = false;
};
bool overlap(const Pose &a, CarDims da, const Pose &b, CarDims db) {
  auto axes = [](float yaw, float ax[2][2]) { ax[0][0] = std::sin(yaw); ax[0][1] = -std::cos(yaw); ax[1][0] = std::cos(yaw); ax[1][1] = std::sin(yaw); };
  float A[2][2], B[2][2]; axes(a.yaw, A); axes(b.yaw, B);
  float hA[2] = {da.length * .5f - .2f, da.width * .5f - .1f}, hB[2] = {db.length * .5f - .2f, db.width * .5f - .1f};
  float dx = b.p.x - a.p.x, dz = b.p.z - a.p.z;
  for (int k = 0; k < 4; k++) {
    float *ax = k < 2 ? A[k] : B[k - 2], ra = 0, rb = 0;
    for (int i = 0; i < 2; i++) { ra += hA[i] * std::fabs(A[i][0] * ax[0] + A[i][1] * ax[1]); rb += hB[i] * std::fabs(B[i][0] * ax[0] + B[i][1] * ax[1]); }
    if (std::fabs(dx * ax[0] + dz * ax[1]) > ra + rb) return false;
  }
  return true;
}
// Junction where the gridlock formed (the old tour held the player there after the canal).
constexpr float jx = -300.f, jz = -940.6f;
Result drive(Motion &m, Pose s, Mode mode, float delay, float seconds, const char *label) {
  Result r;
  m.reset(s.p, s.yaw);
  tour::Director d; d.centre();
  bool started = mode == Mode::Pilot;
  if (mode != Mode::Pilot && delay <= 0) { d.start(); started = true; }
  std::map<uint32_t, float> still, lastV;
  float playerRun = 0; int n = int(seconds * 120);
  bool dumped = false;
  for (int i = 0; i < n; ++i) {
    float t = i * dt;
    Controls c;
    if (t < delay) { c.brake = 1; }  // launch delay: the driver holds the brake, traffic flows meanwhile
    else if (mode == Mode::Pilot) c = m.autopilot();
    else {
      if (!started) { d.start(); started = true; }
      Controls pilot = m.autopilot();
      tour::Phase before = d.phase();
      c = d.step(m.player(), pilot, dt);
      if (mode == Mode::OldTour && before == tour::Phase::Approach) c.throttle = pilot.throttle;  // pre-146461d approach
    }
    m.step(dt, c);
    Pose p = m.player();
    bool holding = mode != Mode::Pilot && (d.phase() == tour::Phase::Holding || d.phase() == tour::Phase::Stopping);
    playerRun = (std::fabs(p.speed) < .05f && t > delay + 2 && !holding) ? playerRun + dt : 0;
    r.playerStill = std::max(r.playerStill, playerRun);
    if (std::hypot(p.p.x - jx, p.p.z - jz) > 40 && p.p.z < jz - 10) r.pastJunction = true;
    const auto &tr = m.traffic();
    for (size_t a = 0; a < tr.size(); ++a) {
      const Pose &q = tr[a].pose; uint32_t id = tr[a].id;
      float &st = still[id]; st = q.speed < .05f ? st + dt : 0;
      if (std::hypot(q.p.x - p.p.x, q.p.z - p.p.z) < 90) r.trafficStill = std::max(r.trafficStill, st);
      auto lv = lastV.find(id);
      if (lv != lastV.end()) {
        float dec = (lv->second - q.speed) / dt;
        if (dec > 9.6f) { ++r.slams; r.slam = std::max(r.slam, dec); }
      }
      lastV[id] = q.speed;
      for (size_t b = a + 1; b < tr.size(); ++b)
        if (std::fabs(q.p.y - tr[b].pose.p.y) < 2.5f && overlap(q, carDims(tr[a].style), tr[b].pose, carDims(tr[b].style))) {
          if (debug && !r.overlaps)
            std::printf("[%s] overlap t=%.1f ids %u (%.1f,%.1f yaw %.0f v %.1f) and %u (%.1f,%.1f yaw %.0f v %.1f)\n%s", label, t, id,
                        q.p.x, q.p.z, q.yaw * deg, q.speed, tr[b].id, tr[b].pose.p.x, tr[b].pose.p.z, tr[b].pose.yaw * deg,
                        tr[b].pose.speed, m.debugState().c_str());
          ++r.overlaps;
        }
    }
    if (debug && !dumped && (playerRun > 15 || r.trafficStill > 30)) {
      dumped = true;
      std::printf("[%s] stall at t=%.1f player (%.1f,%.1f)\n%s", label, t, p.p.x, p.p.z, m.debugState().c_str());
    }
  }
  r.hits = m.telemetry().hits; r.metres = m.telemetry().odometer;
  std::printf("%-26s %6.1f m, hits %d, player standstill %4.1f s, traffic standstill near %4.1f s, past junction %d, "
              "traffic overlaps %d, slams %d (peak %.1f m/s2)\n", label, r.metres, r.hits, r.playerStill, r.trafficStill,
              int(r.pastJunction), r.overlaps, r.slams, r.slam);
  return r;
}
void verdict(const Result &r, Mode mode, const char *label) {
  check(r.hits == 0, "player collided", label);
  check(r.playerStill < 20.f, "player held over 20 s (gridlock)", label);
  check(r.trafficStill < 45.f, "traffic car near the player stood over 45 s (gridlock)", label);
  check(r.overlaps == 0, "traffic cars overlapped", label);
  check(r.slams == 0, "traffic braked harder than 9.6 m/s2 between ticks", label);
  if (mode != Mode::Pilot) check(r.pastJunction, "tour never got past the Qanat junction", label);
}
}  // namespace
int main(int argc, char **argv) {
  bool longRun = false;
  for (int i = 1; i < argc; ++i) { if (!std::strcmp(argv[i], "--long")) longRun = true; if (!std::strcmp(argv[i], "--debug")) debug = true; }
  MapData map = loadMap("assets/pearl.map");
  if (map.ways.empty()) { std::printf("FAIL: assets/pearl.map\n"); return 2; }
  Motion m; m.init(map);
  Pose s = firstSpawn();
  char label[96];
  auto run = [&](Mode mode, float delay, float lat, float seconds) {
    Pose q = s; q.p += right(s.yaw) * lat;
    std::snprintf(label, sizeof label, "%s delay %.1f s lat %+.1f m", name(mode), delay, lat);
    Result r = drive(m, q, mode, delay, seconds, label);
    verdict(r, mode, label);
  };
  for (int i = 1; i + 3 < argc; ++i)  // --case <old|T|P> <delay s> <lateral m>: one 120 s drive (diagnostics)
    if (!std::strcmp(argv[i], "--case")) {
      Mode mode = !std::strcmp(argv[i + 1], "old") ? Mode::OldTour : !std::strcmp(argv[i + 1], "T") ? Mode::Tour : Mode::Pilot;
      failures = 0; run(mode, float(std::atof(argv[i + 2])), float(std::atof(argv[i + 3])), 120);
      return failures ? 1 : 0;
    }
  // The exact failing drive (old approach, actual defaults), the active tour, and hands-free P.
  run(Mode::OldTour, 0, 0, 90);
  run(Mode::Tour, 0, 0, 90);
  run(Mode::Pilot, 0, 0, 90);
  run(Mode::OldTour, 0.2f, 0, 90);
  run(Mode::OldTour, 1.2f, 0, 90);
  if (longRun) {
    for (Mode mode : {Mode::OldTour, Mode::Tour, Mode::Pilot})
      for (int k = 0; k <= 10; ++k) run(mode, .2f * k, 0, 120);
    for (Mode mode : {Mode::OldTour, Mode::Tour, Mode::Pilot})
      for (float lat : {-.6f, -.3f, .3f, .6f}) run(mode, 0, lat, 120);
  }
  if (failures) { std::printf("junction flow: %d failures\n", failures); return 1; }
  std::printf("junction flow passed\n");
  return 0;
}
