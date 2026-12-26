// Exercise published poses and controls on the shipped graph, including
// matched runs with one signal moved off its road in memory. Traffic
// scenarios place their approaching car through the production spawn
// model, so they do not depend on incidental arrivals.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include "MedinaCycle.hpp"
#include "CaptureOptions.hpp"
#include "DriveStarts.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace pearl;
using medinacycle::lamp;
using medinacycle::present;
using Light = medinacycle::Lamp;
constexpr float dt = 1.f / 120;
constexpr Vec3 origin{110, 0, -137.4f};
const Vec3 east = unit({1, 0, .365f}), south = unit({-.365f, 0, 1});
const Controls hold{0, 1};
#define CHECK(condition) do { if (!(condition)) { \
  std::fprintf(stderr, "MedinaCycleTest.cpp:%d failed: %s\n", __LINE__, #condition); std::exit(1); \
} } while (false)

Vec3 world(float u, float v) { return origin + east * u + south * v; }
float u(Vec3 p) { return dot(p - origin, east); }
float v(Vec3 p) { return dot(p - origin, south); }
float yaw(Vec3 dir) { return std::atan2(dir.x, -dir.z); }
Way& way(MapData& map, int64_t id) {
  auto it = std::find_if(map.ways.begin(), map.ways.end(), [=](const Way& w) { return w.id == id; });
  CHECK(it != map.ways.end());
  return *it;
}
struct Approach {
  int64_t node;
  bool boulevard;
  Vec3 dir;
  float startU, startV;
};
const Approach arms[] = {
  {9568795994, true, east, -69, -.8f}, {9568795995, true, east, -72, -10},
  {9568795996, false, -south, -5, 54}, {9568795997, false, -south, 7, 34},
  {9568795998, false, south, 6, -63},
  {9568795999, true, -east, 69, -14}, {9568796000, true, -east, 70, -17.5f}
};
// Independently measure the leading bumper corner against the mapped point.
float gap(MapData& map, const Approach& a, const Pose& p, CarDims size = {4.95f, 1.98f}) {
  Vec3 nose = p.p + forward(p.yaw) * (.5f * size.length);
  Vec3 edge = right(p.yaw) * (.5f * size.width);
  Vec3 bar = way(map, a.node).pts[0];
  return std::min(dot(bar - nose - edge, a.dir), dot(bar - nose + edge, a.dir));
}
void start(Motion& m, Pose p, float density, int waitTicks = 0, int seed = 12345) {
  m.setTrafficDensity(density);
  m.setSeed(seed);
  m.reset(p.p, p.yaw);
  CHECK(m.medinaSignalTime() == 0 && m.onRoad(p.p));
  CHECK(length(m.player().p - p.p) < .01f);
  for (int i = 0; i < waitTicks; ++i) m.step(dt, hold);
  CHECK(m.telemetry().hits == 0 && length(m.player().p - p.p) < .01f);
  CHECK((density > 0) == !m.traffic().empty());
}
Pose at(Motion& m, const Approach& a) {
  Pose p = m.spawnNear(world(a.startU, a.startV), yaw(a.dir));
  CHECK(length(p.p - world(a.startU, a.startV)) < 2 && dot(forward(p.yaw), a.dir) > .9f);
  return p;
}
void drive(Motion& m) {
  Pose before = m.player();
  m.step(dt, m.autopilot());
  CHECK(m.telemetry().onRoad && !m.telemetry().hits);
  CHECK(length(m.player().p - before.p) < (std::abs(before.speed) + 1) * dt);
}

void clockTest() {
  constexpr Light r = Light::Red, a = Light::Amber, g = Light::Green;
  struct Phase { int sec; Light boulevard, side; };
  constexpr Phase phases[] = {{0,g,r}, {24,a,r}, {27,r,r}, {29,r,g}, {45,r,a}, {48,r,r}, {50,g,r}};
  for (int period : {0, 1, 38}) for (int i = 0; i < 7; ++i) {
    float t = float(period * 50 + phases[i].sec);
    for (bool boulevard : {false, true}) {
      auto expected = [&](int j) { return boulevard ? phases[j].boulevard : phases[j].side; };
      CHECK(lamp(boulevard, t) == expected(i));
      CHECK(lamp(boulevard, std::nextafter(t, t + 1)) == expected(i));
      if (i) CHECK(lamp(boulevard, std::nextafter(t, t - 1)) == expected(i - 1));
    }
  }
  Motion m;
  m.init({});
  for (int hz : {10, 30, 50, 60, 120}) {
    m.reset({}, 0);
    for (int i = 0; i < hz * 200; ++i) {
      int tick = i % (50 * hz);
      float t = m.medinaSignalTime();
      CHECK(t == float(tick) / hz);
      CHECK(lamp(true, t) == (tick < 24*hz ? g : tick < 27*hz ? a : r));
      CHECK(lamp(false, t) == (tick < 29*hz ? r : tick < 45*hz ? g : tick < 48*hz ? a : r));
      m.step(1.f / hz, hold);
    }
    CHECK(m.medinaSignalTime() == 0);
  }
  m.step(1, hold);
  m.step(-1, hold);
  m.step(0, hold);
  CHECK(m.medinaSignalTime() == .1f);
  m.reset({}, 0);
  CHECK(m.medinaSignalTime() == 0);
  for (int i = 0; i < 499; ++i) m.step(.1f, hold);
  m.step(.1f - 1.f / 360000, hold);
  CHECK(m.medinaSignalTime() < 50 && lamp(true, m.medinaSignalTime()) == r);
  m.step(1.f / 360000, hold);
  CHECK(m.medinaSignalTime() == 0);
  std::puts("Clock passed all boundaries and four cycles each at 10, 30, 50, 60 and 120 Hz");
}

void registration(MapData& map) {
  CHECK(present(map) && !present({}));
  for (const Approach& a : arms) {
    Way& w = way(map, a.node);
    Way original = w;
    w.id = -1;
    CHECK(!present(map));
    w = original;
    w.pts.front().x += .1f;
    CHECK(!present(map));
    w = original;
    w.tags["highway"] = "stop";
    CHECK(!present(map));
    w = original;
    w.pts.clear();
    CHECK(!present(map));
    w = original;
  }
  for (int64_t id : {1034261944, 1028088154, 1028088156, 1028088157, 859076966,
                     1028088160, 1028088162, 1299946895, 859076964, 859076961}) {
    Way& w = way(map, id);
    Way original = w;
    w.tags["oneway"] = "no";
    CHECK(!present(map));
    w = original;
    w.tags["lanes"] = "5";
    CHECK(!present(map));
    w = original;
    w.pts.back().z += 1;
    CHECK(!present(map));
    w = original;
  }
  for (int64_t id : {771845176, 771845177, 771845178, 914329333}) {
    Way& w = way(map, id);
    w.tags["crossing"] = "unmarked";
    CHECK(!present(map));
    w.tags["crossing"] = "marked";
    Vec3& crossing = w.pts[id == 771845176 ? 2 : 1];
    crossing.y = 1;
    CHECK(!present(map));
    crossing.y = 0;
  }
  Way& approach = way(map, 1034261944);
  Vec3 bar = approach.pts[2];
  approach.pts[2].x += .01f;
  CHECK(!present(map)); // intact node, no longer on the approach
  approach.pts[2] = bar;
  approach.tags["bridge"] = "yes";
  CHECK(!present(map));
  approach.tags.erase("bridge");
  map.ways.push_back(way(map, arms[0].node));
  CHECK(!present(map));
  map.ways.pop_back();
  CHECK(present(map));
  std::puts("Registration rejects displaced, missing, duplicate and incompatible controls");
}

void fragment(MapData& map) {
  // A small custom map can reuse the exact road and signal coordinates.
  // It should drive just like a copy with the signal entirely omitted.
  MapData small{{way(map, 1034261944), way(map, arms[0].node)}};
  CHECK(!present(small));
  Motion marked, plain;
  marked.init(small);
  small.ways.pop_back();
  plain.init(small);
  Pose p = at(marked, arms[0]);
  for (Motion* m : {&marked, &plain}) start(*m, p, 0, 30 * 120);
  for (int i = 0; i < 8 * 120; ++i) {
    drive(marked);
    drive(plain);
    CHECK(length(marked.player().p - plain.player().p) == 0 && marked.player().speed == plain.player().speed);
  }
  CHECK(gap(map, arms[0], marked.player()) < -5);
}

void stopAndGo(MapData& map, Motion& m, const Approach& a, int delay, float density) {
  start(m, at(m, a), density, 120 * delay);
  const int release = a.boulevard ? 50 : 29;
  int held = 0;
  float top = 0, decel = 0;
  for (int i = delay * 120; i < release * 120; ++i) {
    drive(m);
    Pose p = m.player();
    top = std::max(top, p.speed);
    decel = std::max(decel, -9.81f * m.telemetry().longG);
    float remaining = gap(map, a, p);
    CHECK(remaining > .25f);
    if (p.speed < .05f && remaining < 2) ++held;
  }
  CHECK(held >= 3 * 120 && top > 4 && decel > 1 && decel < 4.5f);
  CHECK(lamp(a.boulevard, m.medinaSignalTime()) == Light::Green);
  Pose stopped = m.player();
  CHECK(stopped.speed == 0 && gap(map, a, stopped) < 2);
  for (int i = 0; i < 9 * 120; ++i) drive(m);
  CHECK(length(m.player().p - stopped.p) > 25);
  std::printf("Node %lld held %.2f s, clearance %.2f m, peak braking %.2f m/s^2, moved %.1f m\n",
              (long long)a.node, held * dt, gap(map, a, stopped), decel, length(m.player().p - stopped.p));
}

// With traffic the Cruiser can also hold for red directly behind the
// car queued at the bar, under the same rule as the Street 181 check.
bool behindQueue(MapData& map, const Motion& m, const Approach& a, const Pose& p);
// Traffic shifts the arrival phase. Always require real progress across
// the bar on green and beyond the junction. gatewayQueue separately proves
// a long hold on red behind a placed car, followed by a clean release.
void gateway(MapData& map, Motion& m) {
  start(m, capture::startPose(drivestarts::gateway), 1);
  int held = 0, queue = 0;
  float crossed = -1, nearest = 1e9f;
  const auto& a = arms[0];
  for (int i = 0; i < 165 * 120; ++i) {
    Light before = lamp(true, m.medinaSignalTime());
    drive(m);
    Pose p = m.player();
    if (u(p.p) < -70 || std::abs(v(p.p)) > 4 || crossed >= 0) continue;
    float remaining = gap(map, a, p);
    nearest = std::min(nearest, remaining);
    if (p.speed < .05f && before == Light::Red) {
      if (remaining > .3f && remaining < 2) ++held;
      else if (behindQueue(map, m, a, p)) ++queue;
    }
    if (remaining <= 0) {
      CHECK(before == Light::Green && dot(forward(p.yaw), east) > .95f);
      crossed = (i + 1) * dt;
    }
  }
  CHECK(crossed > 0 && u(m.player().p) > 40 && m.telemetry().odometer > 1550);
  std::printf("Gateway held %.2f s at the bar and %.2f s behind its queue, crossed at %.2f s (nearest %.1f m), drove %.1f m in 165 s\n",
              held * dt, queue * dt, crossed, nearest, m.telemetry().odometer);
}

uint32_t plant(Motion& motion, const Approach& a, Vec3 target);
// The gateway hold and release with a controlled arrival: the Cruiser comes
// to the eastbound bar during red behind a car placed 12 m short of it, with
// default traffic around. It must stand for more than 3 s at the bar or
// directly behind the queue, cross only on green and leave the box.
void gatewayQueue(MapData& map, Motion& m) {
  const auto& a = arms[0];
  start(m, at(m, a), 1, 30 * 120);
  const uint32_t lead = plant(m, a, world(-41, .45f));
  int held = 0, queue = 0;
  float crossed = -1;
  for (int i = 30 * 120; i < 70 * 120; ++i) {
    Light before = lamp(true, m.medinaSignalTime());
    drive(m);
    Pose p = m.player();
    if (crossed >= 0) continue;
    float remaining = gap(map, a, p);
    CHECK(remaining > .25f || before == Light::Green);
    if (p.speed < .05f && before == Light::Red) {
      if (remaining > .3f && remaining < 2) ++held;
      else if (behindQueue(map, m, a, p)) ++queue;
    }
    if (remaining <= 0) {
      CHECK(before == Light::Green && dot(forward(p.yaw), east) > .95f);
      crossed = (i + 1) * dt;
    }
  }
  CHECK(held + queue > 3 * 120 && crossed > 50 && u(m.player().p) > 40);
  std::printf("Gateway queue: held %.2f s at the bar and %.2f s behind AI %u, crossed at %.2f s, u %.1f m\n",
              held * dt, queue * dt, lead, crossed, u(m.player().p));
}

void passing(MapData& map, Motion& m, Motion& disabled) {
  const Approach& a = arms[0];
  Pose p = at(m, a);
  // Same physical lane, moving traffic, one launch on green and one
  // during the would-be red with a displaced signal.
  for (Motion* driveOn : {&m, &disabled}) {
    start(*driveOn, p, 1, driveOn == &m ? 0 : 30 * 120);
    for (int i = 0; i < 10 * 120; ++i) drive(*driveOn);
    CHECK(u(driveOn->player().p) > 16 && driveOn->player().speed > 2);
  }
  // Start close enough to continue on amber, then already beyond the
  // bar at amber onset. Both must make it out of the box after red.
  for (int delay : {20, 19}) {
    start(m, p, 0, delay * 120);
    for (int i = delay*120; i < 24*120; ++i) drive(m);
    float remaining = gap(map, a, m.player());
    CHECK(m.player().speed > 10 && (delay == 20 ? remaining > 0 && remaining < 9 : remaining < 0));
    for (int i = 0; i < 6 * 120; ++i) {
      drive(m);
      CHECK(m.player().speed > 4);
    }
    CHECK(u(m.player().p) > 18);
  }
  // The same red and a manually opened throttle. An identical disabled
  // run catches even a partial brake or steer override.
  for (int density : {0, 1}) {
    start(m, p, density, 30 * 120);
    start(disabled, p, density, 30 * 120);
    for (int i = 0; i < 6 * 120; ++i) {
      m.step(dt, {.throttle = .6f});
      disabled.step(dt, {.throttle = .6f});
      // The previous hold pedal takes 1/9 second to release in playerSub.
      CHECK(m.telemetry().brake == disabled.telemetry().brake && (i < 14 || m.telemetry().brake == 0));
      CHECK(!m.telemetry().hits && m.telemetry().onRoad);
      CHECK(length(m.player().p - disabled.player().p) == 0 && m.player().speed == disabled.player().speed);
    }
    CHECK(gap(map, a, m.player()) < -10 && lamp(true, m.medinaSignalTime()) == Light::Red);
  }
  std::puts("Green, missing control, committed amber, clearing after red and manual throttle passed");
}

void slips(MapData& map, Motion& m, Motion& disabled) {
  for (int id : {256499038, 256499043, 479775799, 251387790}) {
    const auto& points = way(map, id).pts;
    Pose p = m.spawnNear(points[1], yaw(points[2] - points[1]));
    CHECK(length(p.p - points[1]) < 1);
    bool boulevard = id == 256499038 || id == 256499043;
    for (Motion* driver : {&m, &disabled}) start(*driver, p, 0, boulevard ? 30 * 120 : 0);
    for (int i = 0; i < 8 * 120; ++i) {
      CHECK(lamp(boulevard, m.medinaSignalTime()) == Light::Red);
      drive(m);
      drive(disabled);
      CHECK(length(m.player().p - disabled.player().p) == 0 && m.player().speed == disabled.player().speed);
    }
    CHECK(m.telemetry().odometer > 35);
  }
  std::puts("All four free turns match their disabled-control trajectories");
}

// Place one car on a signal approach as trySpawn would at the lane
// sample nearest target, keeping its 16 m spacing to other traffic.
// The drawn style, speed scale, headway and turn come from the same
// random stream, so identical runs receive identical cars. The lane is
// found by position and heading, also when the signal is disabled.
uint32_t plant(Motion& motion, const Approach& a, Vec3 target) {
  auto& sim = *motion.m;
  const V2 goal{target.x, target.z}, heading{a.dir.x, a.dir.z};
  int path = -1;
  float best = 1e9f, along = 0;
  for (int lane : sim.lanePaths) {
    const Path& P = sim.paths[lane];
    if (P.conn) continue;
    for (float s = 0; s <= P.len; s += .05f) {
      const Smp at = sampleAt(P, s);
      float d = len(at.p - goal);
      if (d < best && dot(at.t, heading) > .95f) best = d, path = lane, along = s;
    }
  }
  CHECK(path >= 0 && best < 1);
  const Path& P = sim.paths[path];
  const Smp at = sampleAt(P, along);
  std::erase_if(sim.cars, [&](const auto& q) { return len(q.p - at.p) < 16; });
  Motion::Impl::Car c;
  c.style = sim.rng.u() % kCarStyles;
  CarDims cd = kDims[c.style];
  c.hl = cd.length * .5f;
  c.hw = cd.width * .5f;
  c.id = sim.nextId++;
  c.path = path;
  c.s = along;
  c.vScale = .82f + .24f * sim.rng.f();
  c.T = 1.1f + .7f * sim.rng.f();
  c.nextConn = sim.chooseTrafficTurn(c);
  c.speed = P.speed * c.vScale * .8f;
  c.p = at.p;
  c.yaw = yawOf(at.t);
  c.h = at.h;
  sim.fitSpawnSpeed(c);
  sim.cars.push_back(c);
  sim.publish();
  return c.id;
}

const TrafficCar& car(const Motion& m, uint32_t id) {
  for (const auto& c : m.traffic()) if (c.id == id) return c;
  std::fprintf(stderr, "Lost AI vehicle %u\n", id);
  std::exit(1);
}
bool atBar(MapData& map, const TrafficCar& c, const Approach& a) {
  Vec3 offset = c.pose.p - way(map, a.node).pts[0];
  if (!c.braking || c.pose.speed > .05f || length(offset) > 5 || dot(forward(c.pose.yaw), a.dir) < .94f)
    return false;
  float distance = gap(map, a, c.pose, carDims(c.style));
  return distance > .3f && distance < 2;
}
uint32_t queued(MapData& map, const Motion& m, const Approach& a) {
  for (const auto& c : m.traffic()) if (atBar(map, c, a)) return c.id;
  return 0;
}
void traffic(MapData& map, Motion& m, Motion& disabled) {
  // Observe from a different street with the Cruiser held on the brake.
  Pose observer{world(50, 38)};
  start(m, observer, 1);
  start(disabled, observer, 1);
  const auto& a = arms[2];
  const uint32_t placed = plant(m, a, world(-6.5f, 38.4f));
  CHECK(plant(disabled, a, world(-6.5f, 38.4f)) == placed);
  uint32_t id = 0;
  for (const auto& c : m.traffic())
    if (length(c.pose.p - world(-6.5f, 38.4f)) < 2 && dot(forward(c.pose.yaw), a.dir) > .95f) id = c.id;
  CHECK(id == placed);
  auto first = car(m, id);
  CHECK(first.pose.speed > 7 && length(first.pose.p - car(disabled, id).pose.p) == 0);
  float before = -1, after = -1, clearance = 0;
  uint32_t eastId = 0, westId = 0;
  for (int i = 0; i < 56 * 120; ++i) {
    m.step(dt, hold);
    if (i < 4 * 120) {
      disabled.step(dt, hold);
      const auto& other = car(disabled, id);
      if (before < 0 && gap(map, a, other.pose, carDims(other.style)) <= 0) before = (i + 1) * dt;
    }
    if (i < 34 * 120) {
      const auto& c = car(m, id);
      float distance = gap(map, a, c.pose, carDims(c.style));
      CHECK(c.style == first.style && m.onRoad(c.pose.p));
      if (i < 29 * 120) {
        CHECK(distance > .3f);
        if (i >= 6 * 120) {
          CHECK(distance < 2 && c.pose.speed < .05f && c.braking);
          clearance = distance;
        }
      }
      if (after < 0 && distance <= 0) after = (i + 1) * dt;
    }
    if (i == 30 * 120) {
      // Red for the boulevard: one car 45 m back on each through lane.
      // It forms the queue unless traffic already stands at the bar.
      for (int bar : {0,6}) {
        // The west approach bends. Extending the bar's normal 45 m in
        // a straight line selects the adjacent left-turn bay, whose
        // signal is 1.142 m further into the junction. Walk along the
        // actual through lane and assert the planted car's identity.
        auto& g=*m.m;
        auto through=std::find_if(g.lanePaths.begin(),g.lanePaths.end(),[&](int lane) {
          const auto& p=g.paths[lane];
          return g.edges[p.edge].medina==bar && p.len>45;
        });
        CHECK(through!=g.lanePaths.end());
        const auto& p=g.paths[*through];
        V2 light=xz(way(map,arms[bar].node).pts[0]);
        float station=g.onPath(*through,light).s;
        CHECK(station>=45);
        auto q=sampleAt(p,station-45);
        plant(m,arms[bar],{q.p.x,q.h,q.p.z});
        CHECK(g.edges[g.paths[g.cars.back().path].edge].medina==bar);
      }
    }
    if (i == 42 * 120) {
      eastId = queued(map, m, arms[0]);
      westId = queued(map, m, arms[6]);
      CHECK(eastId && westId && eastId != westId);
    }
    if (i >= 42 * 120 && i < 50 * 120) {
      CHECK(car(m, eastId).pose.speed < .05f && car(m, westId).pose.speed < .05f);
    }
  }
  CHECK(before > 0 && before < 4 && after > 29 && after < 33);
  CHECK(u(car(m, eastId).pose.p) > -12 && u(car(m, westId).pose.p) < 20);
  CHECK(m.telemetry().hits == 0 && m.telemetry().odometer < .01f);
  std::printf("AI %u crossed at %.2f s disabled, %.2f s active, clearance %.2f m. U cars %u and %u released\n",
              id, before, after, clearance, eastId, westId);
}

void amberTraffic(MapData& map, Motion& m) {
  // A newly populated through car late in amber and a fast left turn
  // at amber onset. Each is placed one tick earlier in moving traffic.
  // Select by position and heading, then follow by ID.
  struct Arrival { int seed, second, arm; Vec3 point; };
  for (auto arrival : {Arrival{7, 76, 0, world(-59, -.3f)}, Arrival{13, 24, 5, world(69, -13.8f)}}) {
    const auto& a = arms[arrival.arm];
    start(m, {world(50, 38)}, 1, arrival.second * 120 - 1, arrival.seed);
    const uint32_t placed = plant(m, a, arrival.point);
    m.step(dt, hold);
    CHECK(lamp(true, m.medinaSignalTime()) == Light::Amber);
    uint32_t id = 0;
    for (const auto& c : m.traffic())
      if (length(c.pose.p - arrival.point) < 2 && dot(forward(c.pose.yaw), a.dir) > .95f) id = c.id;
    CHECK(id == placed);
    const auto first = car(m, id);
    CHECK(first.pose.speed > 10 && first.braking == (arrival.second == 76));
    float clearance = 0;
    int held = 0;
    int remaining = (50 - arrival.second % 50) * 120;
    for (int i = 0; i < remaining; ++i) {
      m.step(dt, hold);
      const auto& c = car(m, id);
      clearance = gap(map, a, c.pose, carDims(c.style));
      CHECK(clearance > .25f && m.onRoad(c.pose.p));
      if (clearance < 2 && c.pose.speed < .05f && c.braking) ++held;
    }
    CHECK(held > 10 * 120 && clearance < 2 && lamp(true, m.medinaSignalTime()) == Light::Green);
    for (int i = 0; i < 6 * 120; ++i) m.step(dt, hold);
    CHECK(gap(map, a, car(m, id).pose, carDims(first.style)) < -5 && !m.telemetry().hits);
    std::printf("Amber AI %u approached at %.2f m/s, held %.2f m short and cleared on green\n",
                id, first.pose.speed, clearance);
  }
}

// Any car standing at the bar counts, not only the first found: on the
// two-lane approach that one can be in the other lane (06ad519 gateway).
bool behindQueue(MapData& map, const Motion& m, const Approach& a, const Pose& p) {
  for (const auto& q : m.traffic()) {
    if (!atBar(map, q, a)) continue;
    Vec3 offset = q.pose.p - p.p;
    float space = dot(offset, forward(p.yaw)) - (4.95f + carDims(q.style).length) * .5f;
    if (std::abs(dot(offset, right(p.yaw))) < 1 && space > .5f && space < 5) return true;
  }
  return false;
}
// Street 181 queue. planted = false is the real seed 7 drive: its leader
// may meet a turning car in the box after green (with BrakeWatch, AI 42
// brakes for AI 64 at 33.5 s), so it must cross on green and pass v = 4 m
// before the crossing red at 48 s. planted = true places the leader 15 m
// short of the bar with no other traffic: it must clear by 39 s as before.
void follow(MapData& map, Motion& m, bool planted) {
  const auto& a = arms[4];
  start(m, m.spawnNear(world(9, -73), yaw(south)), planted ? 0 : 1, 0, 7);
  if (planted) plant(m, a, world(2.46f, -45.7f));
  uint32_t leader = 0;
  float space = 0, crossed = -1, cleared = -1;
  for (int i = 0; i < (planted ? 39 : 48) * 120; ++i) {
    Light before = lamp(false, m.medinaSignalTime());
    drive(m);
    if (crossed < 0 && gap(map, a, m.player()) <= 0) {
      CHECK(before == Light::Green);
      crossed = (i + 1) * dt;
    }
    if (cleared < 0 && v(m.player().p) > 4) cleared = (i + 1) * dt;
    if (i == 15 * 120) {
      leader = queued(map, m, a);
      CHECK(leader);
    }
    if (i >= 15 * 120 && i < 29 * 120) {
      const auto& q = car(m, leader);
      Pose p = m.player();
      CHECK(p.speed < .05f && q.pose.speed < .05f && m.telemetry().brake > .1f);
      Vec3 offset = q.pose.p - p.p;
      CHECK(std::abs(dot(offset, right(p.yaw))) < 1);
      space = dot(offset, forward(p.yaw)) - (4.95f + carDims(q.style).length) * .5f;
      CHECK(space > .5f && space < 5);
    }
  }
  CHECK(crossed > 29 && cleared > crossed && v(m.player().p) > 4);
  std::printf("Street 181 Cruiser%s held %.2f m behind AI %u, crossed at %.2f s and passed v = 4 m at %.2f s on green\n",
              planted ? " (placed leader)" : "", space, leader, crossed, cleared);
}
} // namespace

int main() {
  clockTest();
  auto map = pearl::loadMap("assets/pearl.map");
  registration(map);
  fragment(map);
  pearl::Motion m, disabled;
  m.init(map);
  Way& w = way(map, arms[0].node);
  Vec3 saved = w.pts[0];
  w.pts[0].x += 1;
  disabled.init(map);
  w.pts[0] = saved;
  for (const auto& a : arms) stopAndGo(map, m, a, a.boulevard ? 30 : 0, a.node == arms[0].node ? 1 : 0);
  stopAndGo(map, m, arms[0], 22, 0); // enough room when green changes to amber
  passing(map, m, disabled);
  slips(map, m, disabled);
  traffic(map, m, disabled);
  amberTraffic(map, m);
  follow(map, m, false);
  follow(map, m, true);
  gatewayQueue(map, m);
  gateway(map, m);
  std::puts("Medina cycle checks passed");
}
