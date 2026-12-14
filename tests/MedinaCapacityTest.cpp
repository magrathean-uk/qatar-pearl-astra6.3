// Medina box capacity: which vehicle claims the inner bay box (docs/MedinaCapacity.md).
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include "World.hpp"
#include "WorldObstacles.hpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

namespace {
using namespace pearl;
using Sim = Motion::Impl;
using Car = Sim::Car;

bool start(Motion& m, int key, uint32_t seed) {
  std::ifstream starts("assets/spawns.txt");
  Vec3 at; float yaw = 0; int row = 0;
  for (std::string line; std::getline(starts, line);)
    if ((std::istringstream(line) >> at.x >> at.z >> yaw) && ++row == key) break;
  if (row != key) return false;
  m.setSeed(seed);
  m.reset(at, yaw * (3.14159265358979323846f / 180.f));
  return true;
}

void world(Motion& m) {
  auto map = loadMap("assets/pearl.map");
  m.init(map);
  Scene scene;
  buildRoads(scene, map); buildLandmarks(scene, map); buildLandscape(scene, map);
  m.setRoadBarriers(scene.barriers);
  if (!applyWorldFixtures(m, map)) std::exit(3);
}

Sim::Drv pilot(const Sim& s) {
  return Sim::Drv{int(s.cars.size()), s.P.p, s.P.yaw, s.P.u, s.ap.path, s.ap.s, s.ap.next, 0.f, HL, HW, .95f, 1.2f, 0xFFFFFFFFu};
}

// Each car alone against the pilot's check.
void claims(Sim& s, float t) {
  auto d = pilot(s);
  auto it = s.medinaRoutes.find(d.nextConn);
  std::printf("t %.2f pilot path %d s %.2f next %d v %.2f why %d light %d route %d occupied %d\n", t, d.path, d.s, d.nextConn, d.speed,
              s.ap.why, int(medinacycle::lamp(true, s.medinaTime())), it != s.medinaRoutes.end(), int(s.medinaOccupied(d)));
  if (it == s.medinaRoutes.end()) return;
  // Claims below are against the full reservation (the sweep is cleared after a step); the plan is what the Cruiser uses.
  const auto& r = it->second;
  const auto plan = s.medinaPlan(d.nextConn);
  std::printf("  plan inside");
  for (int p : plan.inside) std::printf(" %d", p);
  std::printf(" exits");
  for (auto [p, trim] : plan.exits) std::printf(" %d", p);
  std::printf("\n");
  std::vector<Car> all = s.cars;
  for (const Car& q : all) {
    s.cars = {q};
    if (!s.medinaOccupied(d)) continue;
    const auto& path = s.paths[q.path];
    int bar = path.conn ? -1 : s.edges[path.edge].medina;
    std::printf("  full claim id %u path %d %s s %.2f/%.2f next %d v %.2f why %d bar %d gap %.2f | in %d cf %d ex %d nextIn %d nextCf %d nextTo %d\n",
                q.id, q.path, path.conn ? "conn" : "lane", q.s, path.len, q.nextConn, q.speed, q.why, bar,
                bar >= 0 ? Sim::medinaPosition(Sim::medinaBars[bar], q).gap : 0.f, int(r.inside.contains(q.path)),
                int(r.conflicts.contains(q.path)), int(r.exits.contains(q.path)), q.nextConn >= 0 && r.inside.contains(q.nextConn),
                q.nextConn >= 0 && r.conflicts.contains(q.nextConn), q.nextConn >= 0 ? s.paths[q.nextConn].to : -1);
  }
  s.cars = std::move(all);
}


#define CHECK(test) do { if (!(test)) { \
  std::fprintf(stderr, "MedinaCapacityTest.cpp:%d failed: %s\n", __LINE__, #test); std::exit(1); \
} } while (false)

Car vehicle(const Sim& s, int path, float at, int next = -1) {
  Car c;
  c.path = path; c.s = at; c.nextConn = next;
  const auto p = sampleAt(s.paths[path], at);
  c.p = p.p; c.yaw = yawOf(p.t); c.h = p.h;
  return c;
}

// Leading corner 0.9 m short of the registered bar, measured independently.
Car atBar(const Sim& s, int lane, int next) {
  const auto& b = Sim::medinaBars[s.edges[s.paths[lane].edge].medina];
  auto gap = [&](const Car& c) {
    V2 u = norm({1, .365f}), dir = (b.boulevard ? u : perp(u)) * b.sign;
    V2 nose = c.p + fwd2(c.yaw) * c.hl;
    return b.sign * b.station - dot(nose - V2{110, -137.4f}, dir) - std::abs(dot(rgt2(c.yaw), dir)) * c.hw;
  };
  float low = 0, high = s.paths[lane].len;
  for (int i = 0; i < 24; ++i) {
    float mid = .5f * (low + high);
    (gap(vehicle(s, lane, mid)) > .9f ? low : high) = mid;
  }
  Car c = vehicle(s, lane, low, next);
  CHECK(std::abs(gap(c) - .9f) < .01f);
  return c;
}

// The Cruiser at the inner bay bar against one other car, through the real braking decision.
bool held(Sim& s, const Car& pilot, Car q, bool planned) {
  q.id = s.nextId++;
  s.cars = {q};
  s.pilotSweep.clear();
  if (planned) s.pilotSweep.emplace_back();
  Sim::Drv d{int(s.cars.size()), pilot.p, pilot.yaw, 0, pilot.path, pilot.s, pilot.nextConn, 0, HL, HW, .95f, 1.2f, Sim::kPlayerPass};
  Sim::DrvOut o;
  float acc = 2;
  s.brakeForMedina(d, o, acc);
  s.pilotSweep.clear();
  return o.yielding && acc < 0;
}

int controlled() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  Sim& s = *m.m;
  CHECK(s.hasMedina && s.medinaRoutes.size() == 1);
  CHECK(medinacycle::lamp(true, s.medinaTime()) == medinacycle::Lamp::Green);
  const int entry = s.medinaRoutes.begin()->first;
  const auto& full = s.medinaRoutes.begin()->second;
  const Car pilot = atBar(s, s.paths[entry].from, entry);
  // Aim the Cruiser at each continuation after the entry in turn.
  int cases = 0, kept = 0;
  for (int branch : s.paths[s.paths[entry].to].nexts) {
    const Path& b = s.paths[branch];
    s.ap.goal = yawOf(sampleAt(b, b.len).t);
    if (s.pickNext(b.from, true, s.ap.goal, s.ap.ringCount) != branch) continue;
    const auto plan = s.medinaPlan(entry);
    CHECK(plan.inside.contains(entry) && plan.inside.contains(branch));
    for (int p : plan.inside) CHECK(full.inside.contains(p));
    for (int p : plan.conflicts) CHECK(full.conflicts.contains(p));
    for (int k : full.conflicts) {
      const Path& c = s.paths[k];
      if (s.paths[c.from].conn || s.edges[s.paths[c.from].edge].medina >= 0) continue;
      // A standing car at the start of the lane before that turn.
      const Car q = vehicle(s, c.from, 1, k);
      CHECK(held(s, pilot, q, false));  // traffic keeps every continuation
      const bool mine = plan.conflicts.contains(k) || plan.inside.contains(k) || plan.inside.contains(c.to);
      if (mine) { CHECK(held(s, pilot, q, true)); ++kept; continue; }
      if (held(s, pilot, q, true)) { ++kept; continue; }  // a forced continuation into the plan
      std::printf("branch %d: car on %d turning %d no longer claims the box\n", branch, c.from, k);
      ++cases;
      // On the plan itself the same car still holds the Cruiser.
      CHECK(held(s, pilot, vehicle(s, entry, s.paths[entry].len / 2), true));
      Car tail = vehicle(s, branch, s.paths[branch].len / 2);
      CHECK(held(s, pilot, tail, true));
    }
  }
  std::printf("controlled: %d released claims, %d kept\n", cases, kept);
  CHECK(cases > 0 && kept > 0);
  // A car turning through the interior of the box off the plan (the return turn) has not drawn its way out yet.
  // It holds the planned Cruiser as well as traffic until it reaches a link (exit pair replay, docs/MedinaCapacity.md).
  int interior = 0;
  for (int branch : s.paths[s.paths[entry].to].nexts) {
    const Path& b = s.paths[branch];
    s.ap.goal = yawOf(sampleAt(b, b.len).t);
    if (s.pickNext(b.from, true, s.ap.goal, s.ap.ringCount) != branch) continue;
    const auto plan = s.medinaPlan(entry);
    for (int k : full.inside) {
      if (!s.paths[k].conn || plan.inside.contains(k) || plan.conflicts.contains(k)) continue;
      for (float f : {.1f, .5f, .9f}) {
        Car q = vehicle(s, k, s.paths[k].len * f);
        q.speed = 6;
        CHECK(held(s, pilot, q, false));
        CHECK(held(s, pilot, q, true));
        q.speed = 0;
        CHECK(held(s, pilot, q, true));
      }
      std::printf("branch %d: car turning on %d inside the box keeps its claim\n", branch, k);
      ++interior;
    }
  }
  std::printf("controlled: %d interior turns off the plan keep the box\n", interior);
  CHECK(interior > 0);
  return 0;
}

int natural(int key, uint32_t seed, int seconds, float metres, float stop) {
  Motion m; world(m);
  if (!start(m, key, seed)) return 2;
  int held = 0, longest = 0, endAt = 0;
  for (int i = 1; i <= seconds * 120; ++i) {
    m.step(1.f / 120, m.autopilot());
    held = std::fabs(m.player().speed) < .3f ? held + 1 : 0;
    if (held > longest) { longest = held; endAt = i; }
  }
  const float odo = m.telemetry().odometer, worst = longest / 120.f;
  const int hits = m.telemetry().hits;
  std::printf("natural key %d seed %u %d s: %.1f m, longest stop %.2f s ending %.2f s, hits %d\n", key, seed, seconds, odo, worst,
              endAt / 120.f, hits);
  CHECK(odo >= metres && worst <= stop && hits == 0);
  return 0;
}

int probe(int key, uint32_t seed, float from, float to) {
  Motion m; world(m);
  if (!start(m, key, seed)) return 2;
  Sim& s = *m.m;
  for (auto& [first, r] : s.medinaRoutes) {
    std::printf("route %d inside", first);
    for (int p : r.inside) std::printf(" %d", p);
    std::printf(" conflicts");
    for (int p : r.conflicts) std::printf(" %d", p);
    std::printf(" exits");
    for (auto [p, trim] : r.exits) std::printf(" %d@%.2f", p, trim);
    std::printf("\n");
  }
  int held = 0, longest = 0, endAt = 0;
  for (int i = 1; i <= int(to * 120); ++i) {
    m.step(1.f / 120, m.autopilot());
    held = std::fabs(m.player().speed) < .3f ? held + 1 : 0;
    if (held > longest) { longest = held; endAt = i; }
    float t = i / 120.f;
    if (t >= from && i % 60 == 0 && s.ap.why == Sim::medinaWait) claims(s, t);
  }
  std::printf("odometer %.1f m longest stop %.2f s ending %.2f s hits %d\n", m.telemetry().odometer, longest / 120.f, endAt / 120.f, m.telemetry().hits);
  return 0;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc == 1) return controlled();
  if (argc == 3 && std::string(argv[1]) == "natural" && std::string(argv[2]) == "2")
    return natural(2, 2011, 285, 2800, 30);  // check-waitrecovery case 3
  if (argc == 6 && std::string(argv[1]) == "probe")
    return probe(std::atoi(argv[2]), uint32_t(std::strtoul(argv[3], nullptr, 10)), std::atof(argv[4]), std::atof(argv[5]));
  return 2;
}
