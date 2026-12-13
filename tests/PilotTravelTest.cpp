// Exercise the same private selector, lookahead and lane matcher as the real drives.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <cstdio>

namespace {
using namespace pearl;
int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) { std::printf("FAIL %s\n", what); ++failures; }
}

// Find the public mouth of Street 178 on the shipped graph. The entry and
// circulating connectors converge at the same junction onto the same arc.
void decisions(Motion& motion, const MapData& map) {
  auto& sim = *motion.m;
  auto& paths = sim.paths;
  auto& t = sim.ap.travel;
  int stay = -1, exit = -1, entry = -1;
  for (int lane : sim.lanePaths) {
    const auto& road = sim.edges[paths[lane].edge];
    if (map.ways[road.way].id != 320747539) continue;
    for (int c : paths[lane].nexts) if (!sim.staysOnLoop(paths[c]) && sim.travelExit(c)) exit = c;
  }
  check(exit >= 0, "missing mapped public exit");
  if (exit < 0) return;
  int lane = paths[exit].from;
  for (int c : paths[lane].nexts) if (sim.staysOnLoop(paths[c])) stay = c;
  if (stay >= 0) for (int p : sim.lanePaths) for (int c : paths[p].nexts)
    if (paths[c].to == paths[stay].to && !sim.staysOnLoop(paths[c])) entry = c;
  check(stay >= 0 && entry >= 0, "missing mapped circulation or approach");
  if (stay < 0 || entry < 0) return;
  float goal = yawOf(sampleAt(paths[stay], paths[stay].len).t);
  auto pick = [&] { return sim.pickNext(lane, true, goal, 0); };
  int traffic = sim.pickNext(lane, false, goal, 0);
  check(pick() == stay && t.count == 0, "untried direction changed");
  sim.ap.lastPath = paths[entry].from;
  sim.ap.next = entry;
  Motion::Impl::Loc landed{paths[entry].to};
  sim.travelArrive(landed);  // short connector skipped by the nearest-path match
  check(t.count == 1 && t.age(entry) == 0 && pick() == exit, "missed first return to the same arc");
  check(sim.pickNext(lane, false, goal, 0) == traffic, "traffic prediction changed");

  int incoming = -1;
  for (int p : sim.lanePaths) for (int c : paths[p].nexts) if (paths[c].to == lane) incoming = c;
  check(incoming >= 0, "missing approach for forecast");
  if (incoming >= 0) {
    std::vector<Motion::Impl::FS> route;
    float distance; int stop;
    sim.walk(incoming, 0, -1, 0, 35, 0.5f, true, goal, 0, route, distance, stop);
    auto traverses = [&](int c) { return std::any_of(route.begin(), route.end(), [&](auto f) { return f.path == c; }); };
    check(traverses(exit) && !traverses(stay) && pick() == exit, "forecast disagrees with turn");
    check(t.count == 1 && !t.detour, "forecast wrote pilot state");
  }

  // With no usable public exit, retain the ordinary turn even on a repeat.
  int dest = paths[exit].to;
  auto& road = sim.edges[paths[dest].edge];
  for (int blocked : {1, 2}) {
    road.minor = blocked;
    check(pick() == stay, "diverted into service access or driveway");
  }
  road.minor = 0;
  sim.mainNet[dest] = 0; check(pick() == stay, "disconnected escape"); sim.mainNet[dest] = 1;
  sim.gentleNet[dest] = 0; check(pick() == stay, "escape needs a tight bend"); sim.gentleNet[dest] = 1;
  paths[exit].tight = true; check(pick() == stay, "tight escape"); paths[exit].tight = false;
  t.diverted();
  for (int i = 0; i < PilotTravel::capacity; ++i) t.took(exit);
  check(t.count == PilotTravel::capacity && !t.detour && pick() == stay, "old decision did not expire");
}

// Replay the actual instant of a merge with a car occupying the outer lane.
// No blocked-lane probe advances the simulation or updates the real plan.
void occupiedLane(Motion::Impl& sim, const Motion::Impl::Ap& before) {
  auto chosen = sim.ap;
  int inner = chosen.travel.inner, outer = chosen.travel.outer;
  auto loc = sim.onPath(inner, sim.P.p);
  Motion::Impl::Car other;
  other.path = outer;
  other.p = sampleAt(sim.paths[outer], sim.paths[outer].len / 2).p;
  other.h = sim.P.y;
  sim.cars.push_back(other);
  sim.ap = before;
  sim.travelArrive(loc);
  check(loc.path == inner && sim.ap.travel.outer == -1, "merged into an occupied lane");
  sim.cars.pop_back();
  int outerRing = sim.ringOf(outer);
  sim.ringComp[outer] = sim.ringOf(inner);
  sim.ap = before;
  sim.travelArrive(loc);
  check(loc.path == inner && sim.ap.travel.outer == -1, "merged without an isolated inside track");
  sim.ringComp[outer] = outerRing;
  sim.ap = before;
  sim.travelArrive(loc);
  check(loc.path == outer, "replay missed the clear lane");
  sim.ap = chosen;
}

struct Approach { const char* street; float x, z, heading, cx, cz, distance; int seconds; };
bool drive(Motion& motion, const Approach& test) {
  motion.reset({test.x, 0, test.z}, test.heading * (PI / 180));
  const auto& t = motion.m->ap.travel;
  check(!t.count && !t.detour && t.outer == -1 && t.inner == -1, "reset retained a choice");
  bool entered = false, left = false, merged = false;
  int outside = 0;
  float jump = 0;
  for (int i = 0; i < 120 * test.seconds && !left; ++i) {
    Vec3 before = motion.player().p;
    auto previous = motion.m->ap;
    auto controls = motion.autopilot();
    if (t.outer >= 0 && previous.travel.outer < 0) {
      occupiedLane(*motion.m, previous);
      merged = true;
    }
    motion.step(1.f / 120, controls);
    Vec3 p = motion.player().p;
    jump = std::max(jump, length(p - before));
    if (!motion.onRoad(p)) ++outside;
    float distance = std::hypot(p.x - test.cx, p.z - test.cz);
    if (distance < 25 && !t.detour) entered = true;
    left = entered && t.detour && distance > test.distance;
  }
  std::printf("%s entered %d diverted %d cleared %d, %.1f m, %.3f m max step, %d outside, %d hits\n",
              test.street, entered, bool(t.detour), left, motion.telemetry().odometer, jump, outside, motion.telemetry().hits);
  check(left && jump < .25f && outside == 0 && motion.telemetry().hits == 0, test.street);
  return merged;
}
}  // namespace

int main() {
  const auto map = pearl::loadMap("assets/pearl.map");
  pearl::Motion motion;
  motion.init(map);
  motion.setTrafficDensity(0);
  decisions(motion, map);
  const Approach cases[] = {
    {"Al Safliya", -1233.88f, -123.64f, 108.93f, -1168, -108, 100, 70},
    {"Ras Umm Abda", 1527.41f, 996.8f, -134.05f, 1473, 1053, 100, 65},
    {"Street 178", 749.03f, -641.82f, 1.93f, 750, -694, 100, 60},
    {"Neewat Adam", 291.36f, 754.10f, 171.98f, 292, 818, 100, 75},
    {"Medina Centrale", 108.12f, 130.61f, 207, 94, 264, 240, 215},
  };
  bool merged = false;
  for (auto test : cases) merged |= drive(motion, test);
  check(merged, "missing inner track merge");
  return failures ? 1 : 0;
}
