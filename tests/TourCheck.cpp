// Tour check: the real Motion + autopilot path driven through tour::Director at fixed 120 Hz ticks,
// exactly as App.mm composes them. Reports the stop, gaze, acceleration, timing, distance and hits.
#include "Map.hpp"
#include "Motion.hpp"
#include "Tour.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
using namespace pearl;
namespace {
constexpr float dt = 1.f / 120.f, deg = 180.f / tour::pi;
int failures = 0;
void check(bool ok, const char *what) {
  if (!ok) {
    std::printf("FAIL: %s\n", what);
    ++failures;
  }
}
Pose firstSpawn() {
  Pose s;
  s.p = {tour::startX, 0, tour::startZ};
  s.yaw = tour::startYawDeg / deg;
  std::ifstream f("assets/spawns.txt");
  std::string line;
  while (std::getline(f, line)) {
    if (auto h = line.find('#'); h != std::string::npos)
      line.resize(h);
    std::istringstream in(line);
    float x, z, y;
    if (in >> x >> z >> y) {
      s.p = {x, 0, z};
      s.yaw = y / deg;
      break;
    }
  }
  return s;
}
struct Run {
  std::vector<Pose> poses;
  std::vector<float> gaze, gazePitch, accel;
  std::vector<tour::Phase> phase;
  int hits = 0;
  float metres = 0, maxJump = 0;
};
Run drive(Motion &m, const Pose &s, float seconds, int takeoverTick = -1) {
  Run r;
  m.reset(s.p, s.yaw);
  tour::Director d;
  d.centre();
  d.start();
  Pose last = m.player();
  for (int i = 0; i < int(seconds * 120); ++i) {
    Controls manual{};
    if (takeoverTick >= 0 && i >= takeoverTick)
      manual.brake = 1;
    if (d.active() && tour::takeover(manual))
      d.cancel();
    Controls pilot = d.active() ? m.autopilot() : manual;
    Controls c = d.step(m.player(), pilot, dt);
    m.step(dt, c);
    Pose p = m.player();
    Vec3 delta = p.p - last.p;
    delta.y = 0;
    r.maxJump = std::max(r.maxJump, length(delta));
    r.accel.push_back((p.speed - last.speed) / dt);
    last = p;
    r.poses.push_back(p);
    r.gaze.push_back(d.yaw());
    r.gazePitch.push_back(d.pitch());
    r.phase.push_back(d.phase());
  }
  r.hits = m.telemetry().hits;
  r.metres = m.telemetry().odometer;
  return r;
}
} // namespace
int main() {
  MapData map = loadMap("assets/pearl.map");
  if (map.ways.empty()) {
    std::printf("FAIL: assets/pearl.map\n");
    return 2;
  }
  Motion m;
  m.init(map);
  Pose s = firstSpawn();
  std::printf("start x=%.2f z=%.2f yaw=%.2f\n", s.p.x, s.p.z, s.yaw * deg);
  Run r = drive(m, s, 75);
  const int n = int(r.poses.size());
  for (int i = 1; i < n; ++i)
    if (r.phase[i] != r.phase[i - 1])
      std::printf("phase %d at t=%.2fs x=%.1f z=%.1f %.1f km/h\n", int(r.phase[i]), i * dt, r.poses[i].p.x,
                  r.poses[i].p.z, r.poses[i].speed * 3.6f);
  // Stop: first tick of the longest stationary run.
  int stopAt = -1, stopLen = 0;
  for (int i = 0, run = 0; i < n; ++i) {
    run = std::abs(r.poses[i].speed) < 1e-3f ? run + 1 : 0;
    if (run > stopLen) {
      stopLen = run;
      stopAt = i - run + 1;
    }
  }
  check(stopAt >= 0, "car never reached zero speed");
  if (stopAt < 0)
    return 1;
  Pose sp = r.poses[stopAt];
  float stopMiss = std::hypot(sp.p.x + 348.9f, sp.p.z + 858.9f);
  std::printf("stop t=%.2fs at x=%.2f z=%.2f y=%.2f yaw=%.1f, %.2f m from crest target, stationary %.2fs\n",
              stopAt * dt, sp.p.x, sp.p.z, sp.p.y, sp.yaw * deg, stopMiss, stopLen * dt);
  float approachSpeed = 0;
  for (int i = 0; i < stopAt; ++i)
    approachSpeed = std::max(approachSpeed, r.poses[i].speed);
  std::printf("crossing approach peak %.1f km/h\n", approachSpeed*3.6f);
  check(approachSpeed*3.6f <= 30.f, "tour crossed 30 km/h approaching the canal");
  check(stopMiss < 2.5f, "stop not at the bridge crest");
  check(sp.p.y > 2.f, "stop not on the high part of the deck");
  check(stopLen * dt > 4.f && stopLen * dt < 5.5f, "stationary time outside 4-5.5 s");
  // Deceleration window: from the brake onset to the stop.
  int brakeAt = stopAt;
  while (brakeAt > 0 && r.phase[brakeAt - 1] == tour::Phase::Stopping)
    --brakeAt;
  float vBrake = r.poses[brakeAt].speed, peakDecel = 0, peakJerk = 0, avg = 0;
  std::vector<float> smooth(n);
  for (int i = 0; i < n; ++i) { // 0.1 s moving average of the sampled acceleration
    float sum = 0;
    int k = 0;
    for (int j = std::max(0, i - 6); j <= std::min(n - 1, i + 6); ++j, ++k)
      sum += r.accel[j];
    smooth[i] = sum / k;
  }
  for (int i = brakeAt; i < stopAt; ++i) {
    peakDecel = std::max(peakDecel, -smooth[i]);
    if (i > brakeAt)
      peakJerk = std::max(peakJerk, std::abs(smooth[i] - smooth[i - 1]) / dt);
  }
  avg = vBrake / std::max((stopAt - brakeAt) * dt, dt);
  float settleJerk = 0;
  for (int i = std::max(1, stopAt - 120); i < std::min(n, stopAt + 60); ++i)
    settleJerk = std::max(settleJerk, std::abs(smooth[i] - smooth[i - 1]) / dt);
  std::printf("settle: last 1 s peak jerk %.1f m/s3 (0.1 s window)\n", settleJerk);
  for (int i = brakeAt; i <= stopAt + 60; i += 60)
    std::printf("  brake t=%.2fs %.1f km/h accel %.2f m/s2 y=%.2f\n", i * dt, r.poses[i].speed * 3.6f, smooth[i], r.poses[i].p.y);
  std::printf("braking from t=%.2fs at %.1f km/h over %.2fs: mean %.2f m/s2, peak %.2f m/s2, peak jerk %.1f m/s3\n",
              brakeAt * dt, vBrake * 3.6f, (stopAt - brakeAt) * dt, avg, peakDecel, peakJerk);
  check(vBrake > 6.f, "no real deceleration from speed");
  check(peakDecel < 3.5f, "braking harsher than 3.5 m/s2");
  // Gaze: left look while stationary, held, then centred before moving off.
  float minGaze = 0;
  int heldTicks = 0;
  for (int i = 0; i < n; ++i) {
    minGaze = std::min(minGaze, r.gaze[i]);
  }
  for (int i = 0; i < n; ++i)
    heldTicks += r.gaze[i] < .9f * minGaze;
  int moveOff = stopAt + stopLen;
  std::printf("gaze peak %.1f deg left, pitch %.1f deg, held >=90%% for %.2fs; gaze at move-off %.1f deg\n",
              -minGaze * deg, *std::min_element(r.gazePitch.begin(), r.gazePitch.end()) * deg, heldTicks * dt,
              r.gaze[std::min(moveOff, n - 1)] * deg);
  check(minGaze < -1.1f, "gaze not far enough left");
  check(heldTicks * dt >= 1.4f, "gaze held under 1.4 s");
  check(std::abs(r.gaze[std::min(moveOff, n - 1)]) < .05f, "gaze not centred when moving off");
  for (int i = 0; i < n; ++i)
    if (r.gaze[i] < -.2f && std::abs(r.poses[i].speed) > .05f) {
      check(false, "deep gaze while moving");
      break;
    }
  // Pull away.
  float peakAccel = 0;
  for (int i = moveOff; i < std::min(n, moveOff + 600); ++i)
    peakAccel = std::max(peakAccel, smooth[i]);
  std::printf("pull away t=%.2fs, peak %.2f m/s2, %.1f km/h after 5 s\n", moveOff * dt, peakAccel,
              r.poses[std::min(n - 1, moveOff + 600)].speed * 3.6f);
  check(r.poses[std::min(n - 1, moveOff + 600)].speed > 4.f, "did not accelerate away");
  // Junction choice: largest heading change after the bridge within 60 s.
  float turnYaw = 0;
  int turnAt = -1;
  for (int i = moveOff; i + 600 < std::min(n, 60 * 120); i += 12) {
    float change = std::remainder(r.poses[i + 600].yaw - r.poses[i].yaw, 2 * tour::pi);
    if (std::abs(change) > std::abs(turnYaw)) {
      turnYaw = change;
      turnAt = i;
    }
  }
  if (turnAt >= 0)
    std::printf("junction t=%.1fs at x=%.1f z=%.1f, heading change %.0f deg (%s)\n", turnAt * dt,
                r.poses[turnAt].p.x, r.poses[turnAt].p.z, turnYaw * deg, turnYaw < 0 ? "left" : "right");
  check(std::abs(turnYaw) > 1.f, "no junction turn within 60 s");
  for (int t : {10, 20, 30, 40, 50, 60, 75}) {
    const Pose &p = r.poses[std::min(n - 1, t * 120 - 1)];
    std::printf("t=%2ds x=%7.1f z=%7.1f yaw=%6.1f %5.1f km/h gaze=%5.1f\n", t, p.p.x, p.p.z, p.yaw * deg, p.speed * 3.6f,
                r.gaze[std::min(n - 1, t * 120 - 1)] * deg);
  }
  std::printf("distance %.1f m, hits %d, largest tick step %.3f m (%.1f m/s), ticks %d at 120 Hz\n", r.metres, r.hits,
              r.maxJump, r.maxJump * 120, n);
  check(r.hits == 0, "player collided");
  check(r.maxJump < 60.f * dt, "teleport-size step");
  check(r.poses[n - 1].speed > 1.f || r.metres > 500, "hands-free drive did not continue after 60 s");
  // Determinism.
  Run again = drive(m, s, 75);
  check(std::abs(again.poses.back().p.x - r.poses.back().p.x) < 1e-4f &&
            std::abs(again.poses.back().p.z - r.poses.back().p.z) < 1e-4f,
        "tour not repeatable after reset");
  // Manual takeover at 9 s (mid-approach): the tour stops steering at once, gaze returns to centre.
  Run manual = drive(m, s, 14, 9 * 120);
  check(manual.phase[9 * 120] == tour::Phase::Off, "braking did not take over");
  check(manual.poses.back().speed < .05f && manual.hits == 0, "manual brake after takeover");
  check(std::abs(manual.gaze.back()) < .01f, "gaze did not return after takeover");
  std::printf("takeover at 9 s: phase off, gaze %.3f deg after 5 s, hits %d\n", manual.gaze.back() * deg, manual.hits);
  // Controller helpers.
  float x = .1f, y = .1f;
  tour::deadZone(x, y, .18f);
  check(x == 0 && y == 0, "stick drift passes the dead zone");
  x = 1, y = 0;
  tour::deadZone(x, y, .18f);
  check(std::abs(x - 1) < 1e-6f, "stick full scale lost");
  check(tour::deadZone(.05f, .08f) == 0 && tour::deadZone(-1.f, .08f) == -1, "axis dead zone");
  float look = 1;
  for (int i = 0; i < 120; ++i)
    look = tour::spring(look, 0, 8, dt);
  check(std::abs(look) < .001f, "look spring does not return");
  if (failures)
    return 1;
  std::printf("Tour check passed\n");
  return 0;
}
