// S or Down reverse (src/ReverseInput.hpp): the rules on synthetic speeds, then
// the shared drive (ReverseInputScenario.hpp) on the real Motion with road walls
// and fixtures, through the same input glue as Engine::step in src/App.mm.
#include "Map.hpp"
#include "Motion.hpp"
#include "ReverseInput.hpp"
#include "Roads.hpp"
#include "WorldObstacles.hpp"
#include "ReverseInputScenario.hpp"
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
  Controls c = drive(s, pedals(0, 1), true, 0, dt, park);
  check(c.reverse && c.throttle == 1 && !c.brake, "fresh S at rest reverses");
  c = drive(s, pedals(0, 0), false, -2, dt, park);
  check(park && !c.reverse && !c.throttle && !c.brake, "release after reverse parks once");
  drive(s, pedals(0, 0), false, -1, dt, park);
  check(!park, "park fires once");
  s = {};
  c = drive(s, pedals(0, 1), true, 12, dt, park);
  check(!c.reverse && c.brake == 1 && !c.throttle, "S at speed brakes");
  c = drive(s, pedals(0, 1), true, 3, dt, park);
  int ticks = 0;
  while (!c.reverse && ticks < 400) {
    c = drive(s, pedals(0, 1), true, 0, dt, park);
    ++ticks;
  }
  check(ticks == 108, "reverse after 0.9 s stopped");
  s = {};
  c = drive(s, pedals(0, 1), true, 1.2f, dt, park);
  check(!c.reverse && c.brake == 1, "fresh S while creeping brakes first");
  c = drive(s, pedals(0, 1), true, .02f, dt, park);
  check(c.reverse, "then reverses without the pause");
  s = {};
  c = drive(s, pedals(0, 1), true, -3, dt, park);
  check(c.reverse && c.throttle == 1, "fresh S while rolling back keeps reversing");
  c = drive(s, pedals(1, 0), false, -3, dt, park);
  check(!c.throttle && c.brake == 1 && !c.reverse && !park, "W while rolling back brakes");
  c = drive(s, pedals(.4f, 0), false, -1, dt, park);
  check(!c.throttle && c.brake == .4f, "trigger throttle while rolling back brakes in proportion");
  c = drive(s, pedals(1, 0), false, 0, dt, park);
  check(c.throttle == 1 && !c.brake && !c.reverse, "W from rest drives forwards");
  c = drive(s, pedals(0, 0), false, .5f, dt, park);
  check(!park, "no park after driving forwards");
  s = {};
  c = drive(s, pedals(1, 1), true, 0, dt, park);
  check(!c.reverse && c.throttle == 1 && c.brake == 1, "both pedals never reverse");
  s = {};
  c = drive(s, pedals(0, 1, true), true, 0, dt, park);
  check(!c.reverse && c.handbrake && c.brake == 1, "handbrake with S never reverses");
  s = {};
  c = drive(s, pedals(1, 0, false, true), false, 0, dt, park);
  check(c.reverse && c.throttle == 1 && !c.brake, "R + W unchanged");
  c = drive(s, pedals(1, 0, false, true), false, -3, dt, park);
  check(c.reverse && c.throttle == 1 && !c.brake, "R + W while reversing keeps driving back");
  s = {};
  c = drive(s, pedals(0, 0, false, true), false, 0, dt, park);
  check(c.reverse && !c.throttle && !c.brake, "R alone unchanged");
  s = {};
  c = drive(s, pedals(0, .7f), false, 0, dt, park);
  check(!c.reverse && c.brake == .7f, "left trigger alone stays a brake");
  s = {};
  drive(s, pedals(0, 1), true, 0, dt, park);
  s.release();
  c = drive(s, pedals(0, 1), true, -1, dt, park);
  check(c.reverse && s.backing, "release forgets the key, a new press is fresh");
  s.release();
  c = drive(s, pedals(0, 0), false, -1, dt, park);
  check(park, "release keeps the parking intent");
}

// Engine::step's manual path in src/App.mm, without Cocoa.
struct Driver {
  Motion &m;
  Pose start;
  reverseinput::State s;
  Controls last{};
  bool hold = true, keys[256]{};
  int clean = 0, ticks = 0;
  Driver(Motion &motion, Pose at) : m(motion), start(at) {}
  void key(unsigned short k, bool down) { keys[k] = down; }
  void step() {
    Controls manual;
    manual.throttle = keys[13] || keys[126];
    manual.brake = keys[1] || keys[125];
    manual.handbrake = keys[49];
    manual.reverse = keys[15];
    bool park = false;
    Controls c = reverseinput::drive(s, manual, keys[1] || keys[125], m.player().speed, dt, park);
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
  }
  void blur() {
    std::fill(std::begin(keys), std::end(keys), false);
    s.release();
  }
};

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
  std::fprintf(stderr, "Reverse input failures %d\n", failures);
  return failures ? 1 : 0;
}
