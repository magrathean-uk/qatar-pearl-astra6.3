// Plain P taking over a rolling reverse (src/App.mm Engine::step guard): full
// brake, zero thrust every tick, a bounded pedal transient, a true stop (signed
// speed 0) before the pilot's thrust, then forwards. Plain P from rest is untouched.
#include "Map.hpp"
#include "Motion.hpp"
#include "ReverseInput.hpp"
#include "Roads.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
using namespace pearl;
static int failures;
static void check(bool ok, const char *label) {
  if (!ok) {
    std::fprintf(stderr, "FAIL %s\n", label);
    ++failures;
  }
}
constexpr float dt = 1.f / 120.f;
// The guard as written in Engine::step (plain P: not tour, arrival or causeway).
static bool guard(bool &latch, bool plainP, float speed) {
  if (!plainP || speed >= 0)
    latch = false;
  else if (speed < -reverseinput::kStill)
    latch = true;
  return latch;
}

int main() {
  auto map = loadMap("assets/pearl.map");
  Motion m;
  m.init(map);
  {
    Scene scene;
    buildRoads(scene, map);
    m.setRoadBarriers(scene.barriers);
  }
  applyWorldFixtures(m, map);
  const Vec3 at{989.72f, 0, -227.30f};
  const float yaw = -67.41f * 3.14159265f / 180;
  auto fwd = [](float y) { return Vec3{std::sin(y), 0, -std::cos(y)}; };
  (void)fwd;
  for (int route = 0; route < 2; ++route) {
    const char *how = route ? "R+W" : "S";
    m.reset(at, yaw);
    reverseinput::State rs;
    bool park = false, latch = false;
    int ticks = 0;
    while (ticks < 900 && !(m.telemetry().gear == -1 && m.player().speed < -3)) {
      Controls manual;
      if (route) { manual.throttle = 1; manual.reverse = true; }
      else manual.brake = 1;
      Controls c = reverseinput::drive(rs, manual, !route, 0, m.player().speed, m.telemetry().gear, dt, park);
      m.step(dt, c);
      ++ticks;
    }
    const float rolling = m.player().speed;
    check(m.telemetry().gear == -1 && rolling < -3, how);
    const Pose from = m.player();
    bool braked = true, faster = false;
    float last = rolling, lowest = rolling;
    int stop = 0, drained = -1;
    while (stop < 600 && m.player().speed < 0) {
      Controls c = m.autopilot();
      if (guard(latch, true, m.player().speed)) { c = {}; c.brake = 1; }
      braked &= c.brake == 1 && c.throttle == 0 && !c.reverse && !c.handbrake;
      m.step(dt, c);
      ++stop;
      if (drained < 0 && m.telemetry().throttle == 0 && m.telemetry().brake == 1) drained = stop;
      const float s = m.player().speed;
      if (drained >= 0) faster |= s < last - 1e-4f;
      lowest = std::min(lowest, s);
      last = s;
    }
    const Pose rest = m.player();
    const float dx = rest.p.x - from.p.x, dz = rest.p.z - from.p.z;
    const float back = std::sqrt(dx * dx + dz * dz);
    std::fprintf(stderr, "%s: %.3f m/s after %d ticks, pedals applied after %d, lowest %.3f, stopped after %d ticks, %.2f m back, speed %.6f\n",
                 how, rolling, ticks, drained, lowest, stop, back, rest.speed);
    check(braked, "full brake, zero throttle every tick");
    check(drained > 0 && drained <= 24, "pedals applied within 0.2 s");
    check(!faster, "never faster backwards once applied");
    check(lowest > rolling - .5f, "overshoot under 0.5 m/s");
    check(stop <= 300, "stop within 2.5 s");
    check(rest.speed == 0, "true stop");
    Controls first = m.autopilot();
    check(!guard(latch, true, m.player().speed) && first.throttle > 0, "pilot thrust resumes only after the true stop");
    for (int i = 0; i < 360; ++i) {
      Controls c = m.autopilot();
      if (guard(latch, true, m.player().speed)) { c = {}; c.brake = 1; }
      m.step(dt, c);
    }
    const Pose off = m.player();
    std::fprintf(stderr, "%s then P: gear=%d speed=%.3f\n", how, m.telemetry().gear, off.speed);
    check(m.telemetry().gear > 0 && off.speed > .5f, "P drives forwards after the stop");
  }
  // Plain P rollout from rest on the flat lane: the guard never engages, speeds identical.
  float a[1200], b[1200];
  for (int pass = 0; pass < 2; ++pass) {
    m.reset(at, yaw);
    bool latch = false;
    int engaged = 0;
    for (int i = 0; i < 1200; ++i) {
      Controls c = m.autopilot();
      if (pass && guard(latch, true, m.player().speed)) { c = {}; c.brake = 1; ++engaged; }
      m.step(dt, c);
      (pass ? b : a)[i] = m.player().speed;
    }
    if (pass) check(!engaged, "plain P from rest never engages the guard");
  }
  check(std::equal(a, a + 1200, b), "plain P rollout speeds unchanged by the guard");
  std::fprintf(stderr, "P rollout 10 s: %.3f m/s\n", b[1199]);
  bool latch = true;
  check(!guard(latch, false, -3), "tour or scripted drives never engage");
  std::fprintf(stderr, "Braking pause failures %d\n", failures);
  return failures ? 1 : 0;
}
