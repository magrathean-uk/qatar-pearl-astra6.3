// Brake and handbrake hold on the St Regis southern fork (wave27r Medium 3).
// The fork's middle section drops 1.09 m in 6.77 m (src/RegisDrive.hpp). The
// tanh brake fade in Motion let a fully braked car creep down it for ever, so S
// never reached the reverse threshold. Real map, real Motion, the App's pedal
// glue (src/App.mm Engine::step) and src/ReverseInput.hpp. Portable lane.
#include "Map.hpp"
#include "Motion.hpp"
#include "ReverseInput.hpp"
#include <cmath>
#include <cstdio>
using namespace pearl;
static int failures;
static void check(bool ok, const char *label) {
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", label);
  if (!ok) ++failures;
}
constexpr float dt = 1.f / 120.f, deg = 3.14159265f / 180;
// The St Regis southern fork pose cited in wave27r Medium 3 (heading downhill).
constexpr float kX = -701.80f, kZ = 82.48f, kDown = 171.51f * deg, kUp = kDown - 180 * deg;
// Venezia drive start (src/DriveStarts.hpp) for flat-road controls.
constexpr float kFlatX = -638.58f, kFlatZ = -730.6f, kFlatYaw = 180 * deg;

struct Drive { // the App's input glue for one 120 Hz tick
  Motion &m;
  reverseinput::State rs;
  bool hold = true; // the App's start hold (handbrake while parked)
  Controls c;
  void step(Controls manual, bool back) {
    bool park = false;
    c = reverseinput::drive(rs, manual, back, 0, m.player().speed, m.telemetry().gear, dt, park);
    if (park) hold = true;
    if (c.throttle > 0 || c.reverse) hold = false;
    if (hold) c.handbrake = true;
    m.step(dt, c);
  }
};
static Controls pedals(float w, float s, bool hb = false) {
  Controls c;
  c.throttle = w;
  c.brake = s;
  c.handbrake = hb;
  return c;
}
static void place(Motion &m, float x, float z, float yaw) {
  m.reset({x, m.groundHeight({x, 0, z}, 3), z}, yaw);
}
static float along(const Motion &m, const Pose &a) { return dot(m.player().p - a.p, forward(a.yaw)); }
static float grade(const Motion &m, float x, float z, float yaw) {
  Vec3 p{x, 0, z}, f = forward(yaw);
  float hf = m.groundHeight(p + f * 1.4f, 3), hr = m.groundHeight(p - f * 1.45f, 3);
  return (hf - hr) / 2.85f;
}
static void trace(const char *tag, int t, const Motion &m, const Controls &c, const Pose &a) {
  const auto &tl = m.telemetry();
  std::printf("  %s t=%3d speed=%+.4f brakeIn=%.2f brake=%.2f hb=%d thr=%.2f rev=%d gear=%2d along=%+.3f\n", tag, t,
              m.player().speed, c.brake, tl.brake, c.handbrake, c.throttle, c.reverse, tl.gear, along(m, a));
}

// W for 'w' ticks from the parked hold, release W, hold S for 360 ticks.
static void sReversal(Motion &m, float yaw, int w, const char *tag) {
  place(m, kX, kZ, yaw);
  Drive d{m, {}, true, {}};
  d.step({}, false);
  for (int i = 0; i < w; ++i) d.step(pedals(1, 0), false);
  const Pose a = m.player();
  std::printf("%s: grade %+.1f%% speed at S %+.3f\n", tag, 100 * grade(m, a.p.x, a.p.z, a.yaw), a.speed);
  int stop = -1, still = 0, back = -1;
  float fwdMax = 0;
  for (int t = 0; t < 360; ++t) {
    d.step(pedals(0, 1), true);
    float s = m.player().speed;
    fwdMax = std::fmax(fwdMax, along(m, a));
    if (s == 0 && stop < 0) stop = t;
    if (s == 0) ++still;
    if (back < 0 && d.c.reverse) back = t;
    if (t % 24 == 0 || t == 359) trace(tag, t, m, d.c, a);
  }
  const float s = m.player().speed, end = along(m, a);
  std::printf("%s: first stop t=%d, stationary ticks %d, reverse at t=%d, forward travel %.3f m, end %+.3f m/s %+.3f m gear %d\n",
              tag, stop, still, back, fwdMax, s, end, m.telemetry().gear);
  char l[160];
  std::snprintf(l, sizeof l, "%s: S brakes to a true stop within 1.5 s", tag);
  check(stop >= 0 && stop < 180, l);
  std::snprintf(l, sizeof l, "%s: S then backs up (gear -1, rolling back, behind the stop point)", tag);
  check(back >= 0 && m.telemetry().gear == -1 && s < -.3f && end < fwdMax - .3f, l);
  std::snprintf(l, sizeof l, "%s: forward travel under the brake stays short", tag);
  check(fwdMax < 1.f, l);
}

// From rest on the grade with fixed pedals: how far does it move in 'n' ticks?
static float held(Motion &m, float yaw, Controls c, int n, const char *tag, float *endSpeed = nullptr) {
  place(m, kX, kZ, yaw);
  const Pose a = m.player();
  float most = 0;
  for (int t = 0; t < n; ++t) {
    m.step(dt, c);
    most = std::fmax(most, std::fabs(along(m, a)));
    if (t % 120 == 0 || t == n - 1) trace(tag, t, m, c, a);
  }
  if (endSpeed) *endSpeed = m.player().speed;
  return most;
}

int main() {
  MapData map = loadMap("assets/pearl.map");
  Motion m;
  m.setTrafficDensity(0);
  m.init(map);
  const float g = grade(m, kX, kZ, kDown);
  std::printf("St Regis fork grade at (%.2f, %.2f) heading %.2f deg: %+.1f%%\n", kX, kZ, kDown / deg, 100 * g);
  check(g < -.12f, "reference pose is on the steep fork section, facing downhill");

  // S-initiated reversal from forward motion, both directions on the grade.
  sReversal(m, kDown, 24, "downhill S");
  sReversal(m, kUp, 72, "uphill S");

  // Static holds: full service brake and the locked handbrake, both facings.
  float e = 0;
  float d1 = held(m, kDown, pedals(0, 1), 600, "brake down", &e);
  check(d1 < .02f && e == 0, "full brake holds the car facing downhill");
  float d2 = held(m, kUp, pedals(0, 1), 600, "brake up", &e);
  check(d2 < .02f && e == 0, "full brake holds the car facing uphill");
  float d3 = held(m, kDown, pedals(0, 0, true), 600, "handbrake down", &e);
  check(d3 < .01f && e == 0, "locked handbrake holds facing downhill");
  float d4 = held(m, kUp, pedals(0, 0, true), 600, "handbrake up", &e);
  check(d4 < .01f && e == 0, "locked handbrake holds facing uphill");
  // Capacity, not a clamp: 29.5 kN x 0.1 is below the ~3.9 kN net pull here.
  float d5 = held(m, kDown, pedals(0, .1f), 360, "light brake", &e);
  check(d5 > .3f && e > .1f, "a 10% brake cannot hold this grade and rolls");
  float d6 = held(m, kDown, pedals(0, .3f), 600, "30% brake", &e);
  check(d6 < .02f && e == 0, "a 30% brake holds it");

  // Roll off a released brake, both facings (gravity beats the idle creep).
  for (float yaw : {kDown, kUp}) {
    place(m, kX, kZ, yaw);
    const Pose a = m.player();
    for (int t = 0; t < 240; ++t) m.step(dt, pedals(0, 1));
    const float before = along(m, a);
    for (int t = 0; t < 240; ++t) {
      m.step(dt, {});
      if (t % 48 == 0 || t == 239) trace(yaw == kDown ? "release down" : "release up", t, m, {}, a);
    }
    const float moved = along(m, a) - before, s = m.player().speed;
    check(yaw == kDown ? moved > .3f && s > .1f : moved < -.3f && s < -.1f,
          yaw == kDown ? "released brake rolls forward downhill" : "released brake rolls back downhill");
  }

  // Flat road: idle creep and gentle throttle keep moving, braking unchanged.
  const float gf = grade(m, kFlatX, kFlatZ, kFlatYaw);
  std::printf("flat control grade %+.2f%%\n", 100 * gf);
  check(std::fabs(gf) < .01f, "control pose is flat");
  place(m, kFlatX, kFlatZ, kFlatYaw);
  for (int t = 0; t < 600; ++t) m.step(dt, {});
  const float creep = m.player().speed;
  place(m, kFlatX, kFlatZ, kFlatYaw);
  for (int t = 0; t < 240; ++t) m.step(dt, pedals(.05f, 0));
  const float gentle = m.player().speed;
  place(m, kFlatX, kFlatZ, kFlatYaw);
  for (int t = 0; t < 480 && m.player().speed < 10; ++t) m.step(dt, pedals(1, 0));
  Pose a = m.player();
  int t = 0;
  for (; t < 600 && m.player().speed != 0; ++t) m.step(dt, pedals(0, 1));
  const float stopDist = along(m, a), stopTime = t * dt;
  for (int i = 0; i < 240; ++i) m.step(dt, pedals(0, 1));
  std::printf("flat: idle creep %.3f m/s, 5%% throttle %.3f m/s, full brake from %.2f m/s: %.3f m in %.3f s, then %.3f m/s\n",
              creep, gentle, a.speed, stopDist, stopTime, m.player().speed);
  // Stock 05a70c8: creep 0.500 m/s (engine braking caps it), 5% throttle 0.310 m/s, 6.758 m in 1.325 s.
  check(creep > .45f, "flat idle creep unchanged (no deadzone)");
  check(gentle > .25f, "gentle throttle from rest still moves");
  check(std::fabs(stopDist - 6.758f) < .1f && m.player().speed == 0, "flat full-brake stop within 0.1 m of stock, then still");
  std::printf("Brake grade %d failures\n", failures);
  return failures != 0;
}
