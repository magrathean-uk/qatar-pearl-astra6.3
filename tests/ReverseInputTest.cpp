// S or Down reverse (src/ReverseInput.hpp): the rules on synthetic speeds, then
// the shared drive (ReverseInputScenario.hpp) on the real Motion with road walls
// and fixtures, through the same input glue as Engine::step in src/App.mm.
#include "Map.hpp"
#include "Motion.hpp"
#include "ReverseInput.hpp"
#include "Roads.hpp"
#include "WorldObstacles.hpp"
#include "ReverseInputScenario.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace pearl;
static int failures;
static void check(bool ok, const char *label) {
  if (!ok) {
    std::fprintf(stderr, "FAIL %s\n", label);
    ++failures;
  }
}
constexpr float dt = 1.f / 120.f;

static void rules() {
  using namespace reverseinput;
  bool park = false;
  auto pedals = [](float w, float s, bool hb = false, bool r = false) {
    Controls c;
    c.throttle = w;
    c.brake = s;
    c.handbrake = hb;
    c.reverse = r;
    return c;
  };
  State s;
  Controls c = drive(s, pedals(0, 1), true, 0, 0, 1, dt, park);
  check(c.reverse && c.throttle == 1 && !c.brake, "fresh S at rest reverses");
  c = drive(s, pedals(0, 0), false, 0, -2, 1, dt, park);
  check(park && !c.reverse && !c.throttle && !c.brake, "release after reverse parks once");
  drive(s, pedals(0, 0), false, 0, -1, 1, dt, park);
  check(!park, "park fires once");
  s = {};
  c = drive(s, pedals(0, 1), true, 0, 12, 1, dt, park);
  check(!c.reverse && c.brake == 1 && !c.throttle, "S at speed brakes");
  c = drive(s, pedals(0, 1), true, 0, 3, 1, dt, park);
  int ticks = 0;
  while (!c.reverse && ticks < 400) {
    c = drive(s, pedals(0, 1), true, 0, 0, 1, dt, park);
    ++ticks;
  }
  check(ticks == 108, "reverse after 0.9 s stopped");
  s = {};
  c = drive(s, pedals(0, 1), true, 0, 1.2f, 1, dt, park);
  check(!c.reverse && c.brake == 1, "fresh S while creeping brakes first");
  c = drive(s, pedals(0, 1), true, 0, .02f, 1, dt, park);
  check(c.reverse, "then reverses without the pause");
  s = {};
  c = drive(s, pedals(0, 1), true, 0, -3, 1, dt, park);
  check(c.reverse && c.throttle == 1, "fresh S while rolling back keeps reversing");
  c = drive(s, pedals(1, 0), false, 0, -3, 1, dt, park);
  check(!c.throttle && c.brake == 1 && !c.reverse && !park, "W while rolling back brakes");
  c = drive(s, pedals(.4f, 0), false, 0, -1, 1, dt, park);
  check(!c.throttle && c.brake == .4f, "trigger throttle while rolling back brakes in proportion");
  c = drive(s, pedals(1, 0), false, 0, 0, 1, dt, park);
  check(c.throttle == 1 && !c.brake && !c.reverse, "W from rest drives forwards");
  c = drive(s, pedals(0, 0), false, 0, .5f, 1, dt, park);
  check(!park, "no park after driving forwards");
  s = {};
  c = drive(s, pedals(1, 1), true, 0, 0, 1, dt, park);
  check(!c.reverse && c.throttle == 1 && c.brake == 1, "both pedals never reverse");
  s = {};
  c = drive(s, pedals(0, 1, true), true, 0, 0, 1, dt, park);
  check(!c.reverse && c.handbrake && c.brake == 1, "handbrake with S never reverses");
  s = {};
  c = drive(s, pedals(1, 0, false, true), false, 0, 0, 1, dt, park);
  check(c.reverse && c.throttle == 1 && !c.brake, "R + W unchanged");
  c = drive(s, pedals(1, 0, false, true), false, 0, -3, 1, dt, park);
  check(c.reverse && c.throttle == 1 && !c.brake, "R + W while reversing keeps driving back");
  s = {};
  c = drive(s, pedals(0, 0, false, true), false, 0, 0, 1, dt, park);
  check(c.reverse && !c.throttle && !c.brake, "R alone unchanged");
  s = {};
  c = drive(s, pedals(0, .7f), false, 0, 0, 1, dt, park);
  check(!c.reverse && c.brake == .7f, "left trigger alone stays a brake");
  s = {};
  drive(s, pedals(0, 1), true, 0, 0, 1, dt, park);
  s.release();
  c = drive(s, pedals(0, 1), true, 0, -1, 1, dt, park);
  check(c.reverse && s.backing, "release forgets the key, a new press is fresh");
  s.release();
  c = drive(s, pedals(0, 0), false, 0, -1, 1, dt, park);
  check(park, "release keeps the parking intent");

  // The left trigger (pad, after its dead zone) vetoes S or Down reverse in either order.
  s = {};
  c = drive(s, pedals(0, .75f), false, .75f, 0, 1, dt, park);
  check(!c.reverse && c.brake == .75f && !c.throttle, "three-quarter trigger alone brakes at .75");
  s = {};
  c = drive(s, pedals(0, .75f), false, .75f, 9, 3, dt, park);
  check(!c.reverse && c.brake == .75f && !c.throttle, "three-quarter trigger at speed brakes at .75");
  s = {};
  drive(s, pedals(0, 1), false, 1, 0, 1, dt, park);
  c = drive(s, pedals(0, 1), true, 1, 0, 1, dt, park);
  check(!c.reverse && !c.throttle && c.brake == 1, "S pressed over a held trigger keeps braking");
  for (int i = 0; i < 240; ++i) c = drive(s, pedals(0, 1), true, 1, 0, 1, dt, park);
  check(!c.reverse && !c.throttle && c.brake == 1, "trigger plus S never reverses after the pause");
  s = {};
  c = drive(s, pedals(0, 1), true, .01f, 0, 1, dt, park);
  check(!c.reverse && !c.throttle && c.brake == 1, "a light trigger still vetoes S reverse");
  s = {};
  c = drive(s, pedals(0, 1), true, 0, 0, 1, dt, park);
  check(c.reverse, "S alone at rest reverses before the trigger");
  c = drive(s, pedals(0, 1), true, .4f, -2, -1, dt, park);
  check(!c.reverse && !c.throttle && c.brake == 1 && !park, "trigger squeezed while backing on S brakes");
  c = drive(s, pedals(0, .4f), false, .4f, -1, -1, dt, park);
  check(!c.reverse && c.brake == .4f && !park, "S released, trigger keeps its own strength");
  c = drive(s, pedals(0, 0), false, 0, 0, 1, dt, park);
  check(park, "letting go of the trigger after an accepted reverse parks");
  s = {};
  drive(s, pedals(0, 1), true, 1, 0, 1, dt, park);
  int wait = 0;
  for (c = {}; !c.reverse && wait < 400; ++wait) c = drive(s, pedals(0, 1), true, 0, 0, 1, dt, park);
  check(c.reverse && wait == 108, "trigger let go with S held: reverse after the stationary pause");

  // Parking needs an accepted reverse (gear -1 or rolling back).
  s = {};
  for (int i = 0; i < 6; ++i) c = drive(s, pedals(0, 0, false, true), false, 0, 8, 3, dt, park);
  check(c.reverse && !park, "R at speed passes through");
  c = drive(s, pedals(0, 0), false, 0, 7.9f, 3, dt, park);
  check(!park && !c.brake && !c.handbrake, "R released at speed without reverse gear coasts, no park");
  c = drive(s, pedals(0, 0), false, 0, 2, 2, dt, park);
  check(!park, "and the refused request is forgotten");
  s = {};
  c = drive(s, pedals(0, 0, false, true), false, 0, 0, 1, dt, park);
  c = drive(s, pedals(0, 0), false, 0, 0, -1, dt, park);
  check(park, "R tapped at rest, gear -1 accepted, release parks");
  s = {};
  c = drive(s, pedals(0, 1, false, true), false, 0, 6, 2, dt, park);
  c = drive(s, pedals(0, 1, false, true), false, 0, .01f, -1, dt, park);
  c = drive(s, pedals(0, 1), false, 0, 0, -1, dt, park);
  check(!park, "R released while braking does not park yet");
  c = drive(s, pedals(0, 0), false, 0, 0, 1, dt, park);
  check(park, "R + brake to a stop, gear -1 accepted, full release parks");

  // A stop on the brake parks on release, before the pause that selects reverse.
  for (float pad : {0.f, .6f}) {
    const bool key = !pad;
    s = {};
    c = drive(s, pedals(0, key ? 1 : pad), key, pad, 6, 2, dt, park);
    c = drive(s, pedals(0, 0), false, 0, 5.9f, 2, dt, park);
    check(!park, "brake released while moving coasts, no park");
    c = drive(s, pedals(0, key ? 1 : pad), key, pad, 3, 1, dt, park);
    for (int i = 0; i < 60; ++i) c = drive(s, pedals(0, key ? 1 : pad), key, pad, 0, 1, dt, park);
    check(!park && !c.reverse && c.brake > 0, "the brake still holds the stopped car");
    c = drive(s, pedals(0, 0), false, 0, 0, 1, dt, park);
    check(park && !c.reverse && !c.brake, key ? "S released after a stop parks" : "left trigger released after a stop parks");
    drive(s, pedals(0, 0), false, 0, 0, 1, dt, park);
    check(!park, "a stop parks once");
  }
  s = {};
  drive(s, pedals(0, 1), true, 0, 3, 1, dt, park);
  drive(s, pedals(0, 1), true, 0, 0, 1, dt, park);
  drive(s, pedals(1, 1), true, 0, 0, 1, dt, park);
  drive(s, pedals(1, 0), false, 0, 0, 1, dt, park);
  drive(s, pedals(0, 0), false, 0, 0, 1, dt, park);
  check(!park, "throttle after the stop forgets it");
  s = {};
  drive(s, pedals(0, 0, true), false, 0, 0, 1, dt, park);
  drive(s, pedals(0, 0), false, 0, 0, 1, dt, park);
  check(!park, "the handbrake alone never latches");

  // P switched off: the pilot's lane, at least a gentle brake, no thrust.
  Controls pilot = pedals(.6f, 0);
  pilot.turn = .3f;
  bool done = true;
  c = settle(pilot, 9, done);
  check(!done && !c.throttle && !c.reverse && c.brake == kSettle && c.turn == .3f, "P off brakes gently in the lane");
  c = settle(pedals(0, .8f), 9, done);
  check(!done && c.brake == .8f, "P off keeps harder braking for traffic");
  c = settle(pilot, -2, done);
  check(!done && !c.turn && c.brake == kSettle, "P off stops a car that rolls back");
  settle(pilot, 0, done);
  check(done, "P off is done at rest");
}

// Engine::step's manual path in src/App.mm, without Cocoa.
struct Driver {
  Motion &m;
  Pose start;
  reverseinput::State s;
  Controls last{};
  bool hold = true, keys[256]{};
  float pad = 0; // left trigger after its dead zone
  int clean = 0, ticks = 0;
  Driver(Motion &motion, Pose at) : m(motion), start(at) {}
  void key(unsigned short k, bool down) { keys[k] = down; }
  void step() {
    Controls manual;
    manual.throttle = keys[13] || keys[126];
    manual.brake = keys[1] || keys[125];
    manual.handbrake = keys[49];
    manual.reverse = keys[15];
    manual.brake = std::max(manual.brake, pad);
    bool park = false;
    Controls c = reverseinput::drive(s, manual, keys[1] || keys[125], pad, m.player().speed,
                                     m.telemetry().gear, dt, park);
    last = c;
    if (park) hold = true;
    if (c.throttle > 0 || c.reverse) hold = false;
    if (hold) c.handbrake = true;
    m.step(dt, c);
    ++ticks;
    if (std::getenv("PEARL_REVERSE_TRACE"))
      std::printf("%d %.3f thr=%.2f brk=%.2f rev=%d hb=%d hold=%d gear=%d keys W%d S%d D%d R%d Sp%d\n", ticks,
                  m.player().speed, c.throttle, c.brake, c.reverse, c.handbrake, hold, m.telemetry().gear, keys[13],
                  keys[1], keys[125], keys[15], keys[49]);
    clean += !m.telemetry().onRoad || m.telemetry().collided;
  }
  Pose pose() const { return m.player(); }
  Controls controls() const { return last; }
  int gear() const { return m.telemetry().gear; }
  bool held() const { return hold; }
  void restart() {
    m.reset(start.p, start.yaw);
    s = {};
    hold = true;
    pad = 0;
  }
  void blur() {
    std::fill(std::begin(keys), std::end(keys), false);
    s.release();
  }
};

// Left trigger and S or Down on the real Motion, both orders, at rest and moving.
static void padDrive(Driver &d) {
  using namespace reversecheck;
  Motion &m = d.m;
  auto speed = [&] { return m.player().speed; };
  auto ticks = [&](int n) { for (int i = 0; i < n; ++i) d.step(); };
  auto braked = [&](int n, float min) { // n ticks: brake at least min, no thrust, never reverse
    bool ok = true;
    for (int i = 0; i < n; ++i) {
      d.step();
      ok = ok && !d.last.reverse && !d.last.throttle && d.last.brake >= min && d.gear() >= 1 && speed() >= 0;
    }
    return ok;
  };
  // Trigger first, then S at rest.
  d.restart();
  d.pad = 1;
  ticks(10);
  Pose a = m.player();
  d.key(S, true);
  bool ok = braked(240, 1);
  check(ok && speed() == 0 && length(m.player().p - a.p) < .01f, "trigger held, then S at rest: no reverse");
  d.pad = 0; // let go of the trigger, S still held: backs up after the pause
  int n = 0;
  for (; n < 240 && d.gear() != -1; ++n) d.step();
  ticks(60);
  std::fprintf(stderr, "trigger let go under S: gear -1 after %d ticks, speed %.3f\n", n, speed());
  check(d.gear() == -1 && speed() < -.5f, "trigger let go with S held then backs up");
  d.key(S, false);
  ticks(1);
  check(d.held(), "S released after that reverse parks");
  ticks(240);
  // S first (backing), then the trigger: brakes to rest, no further reverse.
  d.key(S, true);
  ticks(40);
  check(d.gear() == -1 && speed() < -.3f, "S backing before the trigger");
  d.pad = .5f;
  ok = true;
  for (n = 0; n < 240; ++n) {
    d.step();
    ok = ok && !d.last.reverse && !d.last.throttle && d.last.brake == 1;
  }
  a = m.player();
  ok = ok && braked(120, 1);
  check(ok && speed() == 0 && length(m.player().p - a.p) < .01f && d.gear() >= 1,
        "trigger squeezed while backing on S brakes to rest, no reverse throttle");
  d.key(S, false);
  ok = braked(60, .5f);
  check(ok && d.last.brake == .5f && !d.held(), "S released, trigger brakes at its own strength");
  d.pad = 0;
  ticks(1);
  check(d.held(), "letting go after the stopped reverse parks");
  ticks(240);
  // Moving: W to speed, then three-quarter trigger and S in both orders.
  for (int order = 0; order < 2; ++order) {
    d.key(W, true);
    ticks(150);
    d.key(W, false);
    check(speed() > 3, "W drives forwards for the moving trigger check");
    if (order == 0) d.pad = .75f; else d.key(S, true);
    d.step();
    if (order == 0) d.key(S, true); else d.pad = .75f;
    ok = braked(600, .75f);
    check(ok && speed() == 0, order ? "moving S then trigger: stops, never reverses" : "moving trigger then S: stops, never reverses");
    d.key(S, false);
    ok = braked(30, .75f);
    check(ok && d.last.brake == .75f, "three-quarter trigger keeps its own braking");
    d.pad = 0;
    ticks(240);
    check(speed() >= 0 && d.gear() >= 1, "no reverse after the moving trigger check");
  }
  // Pedal-alone reverse still works once the trigger is gone and the car is parked.
  a = m.player();
  d.key(S, true);
  for (n = 0; n < 240 && d.gear() != -1; ++n) d.step();
  ticks(60);
  check(d.gear() == -1 && speed() < -.5f && dot(m.player().p - a.p, forward(a.yaw)) < -.1f,
        "S alone backs up after the trigger checks");
  d.key(S, false);
  ticks(240);
}

// The car stays where the driver stopped it, whatever stopped it.
static void stays(Driver &d) {
  using namespace reversecheck;
  Motion &m = d.m;
  auto still = [&](const char *label) {
    const Pose a = m.player();
    for (int i = 0; i < 600; ++i) d.step();
    check(d.held() && m.player().speed == 0 && length(m.player().p - a.p) < .01f, label);
  };
  for (bool trigger : {false, true}) {
    d.restart();
    d.key(W, true);
    for (int i = 0; i < 145; ++i) d.step();
    d.key(W, false);
    if (trigger) d.pad = .5f; else d.key(S, true);
    for (int i = 0; i < 900 && m.player().speed != 0; ++i) d.step();
    for (int i = 0; i < 30; ++i) d.step();
    d.key(S, false);
    d.pad = 0;
    d.step();
    still(trigger ? "left trigger stop stays put for 5 s" : "S stop stays put for 5 s");
  }
  // Engine::settle in src/App.mm: P ends a drive that is under way.
  d.restart();
  d.hold = false;
  for (int i = 0; i < 2400 && m.player().speed < 4; ++i) m.step(dt, m.autopilot());
  const float before = m.player().speed;
  const Pose from = m.player();
  bool done = false;
  int n = 0;
  for (; n < 1800 && !done; ++n) {
    Controls c = reverseinput::settle(m.autopilot(), m.player().speed, done);
    if (done) {
      d.hold = true;
      c.handbrake = true;
    }
    m.step(dt, c);
    d.clean += !m.telemetry().onRoad || m.telemetry().collided;
  }
  std::fprintf(stderr, "P off at %.2f m/s: at rest after %d ticks and %.1f m\n", before, n,
               length(m.player().p - from.p));
  check(before >= 4 && done, "P off brings a moving car to rest");
  still("P off stays put for 5 s");
}

int main() {
  rules();
  auto map = loadMap("assets/pearl.map");
  Motion m;
  m.init(map);
  {
    Scene scene;
    buildRoads(scene, map);
    m.setRoadBarriers(scene.barriers);
  }
  applyWorldFixtures(m, map);
  Pose start;
  start.p = {989.72f, 0, -227.30f};
  start.yaw = -67.41f * 3.14159265f / 180;
  Driver d(m, start);
  // The original straight native drive: is the car still braked at tick 1230?
  d.restart();
  d.key(13, true);
  while (d.ticks < 145) d.step();
  d.key(13, false);
  while (d.ticks < 1080) d.step();
  d.key(125, true);
  int stopTick = 0;
  while (d.ticks < 1230) {
    d.step();
    if (!stopTick && m.player().speed == 0) stopTick = d.ticks;
  }
  check(m.player().speed == 0 && d.last.brake == 1 && !d.last.reverse, "straight drive braked at tick 1230");
  while (d.ticks < 1500 && !d.last.reverse) d.step();
  std::fprintf(stderr, "straight drive: stopped at tick %d, Down reverses at tick %d\n", stopTick, d.ticks);
  check(stopTick && d.ticks > 1230 && d.last.reverse, "held Down reverses after the 1230 still");
  d.key(125, false);
  d.clean = 0;
  reversecheck::run(d, check);
  std::fprintf(stderr, "scenario: %d ticks, %d off-road or contact ticks, hits %d\n", d.ticks, d.clean,
               m.telemetry().hits);
  check(!d.clean, "scenario stays on the road without contact");
  d.clean = 0;
  padDrive(d);
  std::fprintf(stderr, "trigger drive: %d off-road or contact ticks\n", d.clean);
  check(!d.clean, "trigger drive stays on the road without contact");
  d.clean = 0;
  stays(d);
  check(!d.clean, "stops stay on the road without contact");
  std::fprintf(stderr, "Reverse input failures %d\n", failures);
  return failures ? 1 : 0;
}
