// Only the probe sees the private route decisions. Select the crossing
// from the real lane topology, independently of the release calculation.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace {
using namespace pearl;
using Sim = Motion::Impl;
using Car = Sim::Car;
using Lamp = medinacycle::Lamp;
#define CHECK(test) do { if (!(test)) { \
  std::fprintf(stderr, "MedinaReleaseTest.cpp:%d failed: %s\n", __LINE__, #test); std::exit(1); \
} } while (false)

struct Turn {
  int lane, entry, bend, back, crossing, merge;
};

Turn findTurn(const Sim& sim) {
  for (int lane : sim.lanePaths) {
    const Edge& e = sim.edges[sim.paths[lane].edge];
    if (e.medina < 0 || e.nLanes != 1) continue;
    const auto& bar = Sim::medinaBars[e.medina];
    if (!bar.boulevard || bar.sign < 0) continue;
    auto onward = [&](int turn) -> const auto& { return sim.paths[sim.paths[turn].to].nexts; };
    for (int entry : sim.paths[lane].nexts)
      for (int bend : onward(entry))
        for (int back : onward(bend))
          for (int crossing : onward(back)) {
            const auto& conflicts = sim.paths[crossing].conflicts;
            if (std::find(conflicts.begin(), conflicts.end(), entry) == conflicts.end()) continue;
            for (int merge : sim.paths[bend].conflicts)
              if (sim.paths[merge].to == sim.paths[bend].to) return {lane, entry, bend, back, crossing, merge};
          }
  }
  std::fprintf(stderr, "Missing inner bay and returning crossing\n");
  std::exit(1);
}

Car vehicle(const Sim& sim, int path, float s, int next = -1) {
  Car c;
  c.path = path; c.s = s; c.nextConn = next;
  const auto at = sampleAt(sim.paths[path], s);
  c.p = at.p; c.yaw = yawOf(at.t); c.h = at.h;
  return c;
}

// Measure the leading corner independently against the registered plane.
float gap(const Sim::MedinaBar& b, const Car& c) {
  V2 u = norm({1,.365f});
  V2 dir = (b.boulevard ? u : perp(u)) * b.sign;
  V2 nose = c.p + fwd2(c.yaw) * c.hl;
  return b.sign * b.station - dot(nose - V2{110,-137.4f}, dir) - std::abs(dot(rgt2(c.yaw), dir)) * c.hw;
}

Car atBar(const Sim& sim, int lane, int next, float room) {
  const auto& bar = Sim::medinaBars[sim.edges[sim.paths[lane].edge].medina];
  float low = 0, high = sim.paths[lane].len;
  for (int i = 0; i < 24; ++i) {
    float mid = .5f * (low + high);
    if (gap(bar, vehicle(sim, lane, mid)) > room) low = mid;
    else high = mid;
  }
  Car c = vehicle(sim, lane, low, next);
  CHECK(std::abs(gap(bar, c) - room) < .01f);
  return c;
}

void decisions(Sim& s) {
  const Turn t = findTurn(s);
  const auto& entry = s.paths[t.entry];
  const auto& bend = s.paths[t.bend];
  const auto& back = s.paths[t.back];
  const auto& merge = s.paths[t.merge];
  const auto& crossing = s.paths[t.crossing];
  const Car front = atBar(s, t.lane, t.entry, .9f);
  auto held = [&](Car c, Car q, bool pilot = false) {
    c.id = s.nextId++;
    q.id = s.nextId++;
    s.cars.clear();
    if (!pilot) s.cars.push_back(c);
    s.cars.push_back(q);
    Sim::Drv d{pilot ? int(s.cars.size()) : 0, c.p, c.yaw, c.speed, c.path, c.s, c.nextConn,
               0, c.hl, c.hw, 1, 1.4f, pilot ? Sim::kPlayerPass : c.id};
    Sim::DrvOut o;
    float acc = 2;
    s.brakeForMedina(d, o, acc);
    return o.yielding && acc < 0;
  };
  CHECK(medinacycle::lamp(true, s.medinaTime()) == Lamp::Green);
  const Car behind = atBar(s, t.lane, t.entry, 10);
  CHECK(!held(front, behind));
  Car angled = behind;
  angled.yaw += PI / 2;
  CHECK(!held(front, angled));
  CHECK(held(front, atBar(s, t.lane, t.entry, -12)));
  // A planned follower can cross the bar into the clear approach
  // behind the same moving turn, but cannot join a stopped queue.
  Car departing=atBar(s,t.lane,t.entry,-18);
  departing.speed=3.5f;
  CHECK(held(front,departing,true));
  s.pilotSweep.emplace_back();
  CHECK(!held(front,departing,true));
  departing.speed=0;
  CHECK(held(front,departing,true));
  departing=atBar(s,t.lane,t.entry,-6);
  departing.speed=4;
  CHECK(held(front,departing,true));
  s.pilotSweep.clear();
  CHECK(held(front, vehicle(s, t.entry, entry.len / 2)));
  // The Cruiser also holds its place when it is the one inside.
  // Without a current pilot plan, stale route data has no authority.
  s.ap.path = t.entry;
  s.ap.s = entry.len / 2;
  s.pilotSweep.emplace_back();
  CHECK(held(front, behind));
  s.pilotSweep.clear();
  CHECK(!held(front, behind));
  s.ap.path = -1;
  CHECK(held(front, vehicle(s, entry.to, entry.outTrim, t.bend)));
  CHECK(held(front, vehicle(s, t.merge, merge.len / 2)));
  CHECK(held(front, vehicle(s, merge.from, s.paths[merge.from].len - merge.inTrim, t.merge)));
  int feeder = -1;
  for (const Path& path : s.paths) if (path.conn && path.to == merge.from)
    feeder = int(&path - s.paths.data());
  CHECK(feeder >= 0);
  CHECK(held(front, vehicle(s, feeder, s.paths[feeder].len / 2)));
  CHECK(held(front, vehicle(s, s.paths[feeder].from, 1, feeder)));
  CHECK(held(front, vehicle(s, bend.to, bend.outTrim, t.back)));
  CHECK(held(front, vehicle(s, t.back, back.len / 2), true));
  CHECK(held(front, vehicle(s, back.to, back.outTrim, t.crossing)));
  CHECK(held(front, vehicle(s, t.crossing, crossing.len / 2)));
  CHECK(!held(atBar(s, t.lane, t.entry, -.5f), vehicle(s, t.crossing, 0)));

  // A stopped tail just beyond the turn occupies its receiving space.
  // The same exit is available again as soon as there is room behind it.
  int exit = -1;
  for (int n : s.paths[entry.to].nexts) if (n != t.bend) exit = n;
  CHECK(exit >= 0);
  const Path& out = s.paths[exit];
  Car tail = vehicle(s, out.to, out.outTrim + 3);
  CHECK(held(front, tail));
  CHECK(!held(front, vehicle(s, out.to, s.paths[out.to].len)));
  Car moving = vehicle(s, out.to, out.outTrim + 1);
  moving.speed = 6;
  CHECK(held(front, moving));
  tail.speed = moving.speed;
  CHECK(!held(front, tail));

  // A conflicting approach queued behind its own red has no priority.
  // Its front past the line, including during a change of phase, does.
  int side = -1;
  for (int n : back.conflicts) {
    int bar = s.edges[s.paths[s.paths[n].from].edge].medina;
    if (bar >= 0 && !Sim::medinaBars[bar].boulevard) side = n;
  }
  CHECK(side >= 0);
  CHECK(!held(front, atBar(s, s.paths[side].from, side, 1)));
  CHECK(held(front, atBar(s, s.paths[side].from, side, -1)));
  // A green turning into a late obstruction uses the amber decision
  // limit. Never undo braking for a hold already accepted, or for red.
  Car committed = atBar(s, t.lane, t.entry, 3);
  committed.speed = 8;
  CHECK(!held(committed, vehicle(s, t.crossing, 0)));
  committed.why = Sim::medinaWait;
  CHECK(held(committed, vehicle(s, t.crossing, 0)));
  committed.why = 0;
  s.advanceMedina(24);
  CHECK(held(front, behind));
  s.advanceMedina(5);
  CHECK(held(front, behind));
  CHECK(held(committed, behind));
  s.advanceMedina(21);
  CHECK(held(front, vehicle(s, t.crossing, crossing.len / 2)));
  CHECK(!held(front, behind));
  std::puts("Inner bay, short links, crossing approach, exit queue and phase changes passed");
}

// Check full bodies between the registered bar planes even for a
// low-speed contact that would not register as a Cruiser impact.
void clearance(const Sim& s) {
  std::vector<Obb> bodies;
  auto add = [&](V2 p, float yaw, float hl, float hw) {
    const V2 u = norm({1,.365f});
    for (const auto& b : Sim::medinaBars) {
      V2 axis = b.boulevard ? u : perp(u);
      float radius = hl * std::abs(dot(fwd2(yaw), axis)) + hw * std::abs(dot(rgt2(yaw), axis));
      if (b.sign * (dot(p - V2{110,-137.4f}, axis) - b.station) < -radius) return;
    }
    Obb box = mkObb(p, yaw, hl, hw);
    V2 normal;
    float depth;
    for (const auto& q : bodies) CHECK(!satObb(box, q, normal, depth));
    bodies.push_back(box);
  };
  add(s.P.p, s.P.yaw, HL, HW);
  for (const Car& q : s.cars) add(q.p, q.yaw, q.hl, q.hw);
}

void journey(Motion& m, unsigned seed) {
  std::ifstream starts("assets/spawns.txt");
  Vec3 at;
  float degrees = 0;
  int row = 0;
  for (std::string line; std::getline(starts, line);)
    if ((std::istringstream(line) >> at.x >> at.z >> degrees) && ++row == 9) break;
  CHECK(row == 9);
  m.setTrafficDensity(1);
  m.setSeed(seed);
  m.reset(at, degrees * (PI / 180));
  Sim& s = *m.m;
  int held = 0, longest = 0, green = 0, amber = 0;
  float crossed = -1;
  std::vector<Car> previous;
  for (int i = 0; i < 160 * 120; ++i) {
    Controls ctl = m.autopilot();
    float t = m.medinaSignalTime();
    previous.clear();
    for (const Car& q : s.cars)
      if (!s.paths[q.path].conn && s.edges[s.paths[q.path].edge].medina >= 0) previous.push_back(q);
    int lane = s.ap.path;
    Car p;
    p.p = s.P.p; p.yaw = s.P.yaw; p.hl = HL; p.hw = HW;
    m.step(1.f/120, ctl);
    clearance(s);
    CHECK(m.telemetry().onRoad && !m.telemetry().hits && !s.cars.empty());
    held = std::abs(m.player().speed) < .3f ? held + 1 : 0;
    longest = std::max(longest, held);
    auto entered = [&](int path, const Car& a, const Car& b) {
      if (path < 0 || s.paths[path].conn) return false;
      int bar = s.edges[s.paths[path].edge].medina;
      if (bar < 0) return false;
      const auto& line = Sim::medinaBars[bar];
      if (gap(line, a) < 0 || gap(line, b) >= 0) return false;
      Lamp lamp = medinacycle::lamp(line.boulevard, t);
      CHECK(lamp != Lamp::Red);
      if (lamp == Lamp::Green) ++green;
      else ++amber;
      return true;
    };
    Car after = p;
    after.p = s.P.p; after.yaw = s.P.yaw;
    if (entered(lane, p, after)) crossed = (i + 1) / 120.f;
    for (const Car& q : previous) {
      auto next = std::find_if(s.cars.begin(), s.cars.end(), [&](const Car& c) { return c.id == q.id; });
      if (next != s.cars.end()) entered(q.path, q, *next);
    }
  }
  std::printf("Seed %u, %.1f m, %.1f s longest stop, %d green and %d amber entries, player crossed at %.3f s\n",
              seed, m.telemetry().odometer, longest / 120.f, green, amber, crossed);
  CHECK(crossed > 0 && green && longest < 50 * 120 && m.telemetry().odometer > 900);
}
} // namespace

// Follow the marked approaches across the common pavement. OSM nodes where
// two turn paths intersect are not opportunities to change turn mid-box.
static void movements(Sim& sim, const MapData& map) {
  auto way = [&](int p) { return map.ways[sim.edges[sim.paths[p].edge].way].id; };
  int checked=0;
  for (int lane : sim.lanePaths) {
    if (sim.paths[lane].nexts.size()<2) continue;
    for (int k=0;k<32;++k) {
      const int next=sim.chooseRandom(lane);
      CHECK(next>=0);
      auto out=way(sim.paths[next].to);
      switch(way(lane)) {
        case 1302828875: CHECK(out==1083260461); break;
        case 1302828877: CHECK(out==1302828876); break;
        case 859076961: CHECK(out==859076961 || out==1028088161); break;
        case 1028088149: CHECK(out==1028088149 || out==1028088153); break;
        case 1028088156: CHECK(out==859076961); break;
        default: continue;
      }
      ++checked;
    }
  }
  CHECK(checked>=8*32);
}

int main(int argc, char** argv) {
  Motion m;
  auto map=loadMap("assets/pearl.map");
  m.init(map);
  CHECK(m.m->hasMedina);
  decisions(*m.m);
  movements(*m.m,map);
  for (int i = 1; i < argc; ++i) journey(m, unsigned(std::strtoul(argv[i], nullptr, 10)));
}
