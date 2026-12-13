// The staggered Ts from the V drive (seed 12345, docs/ForkReserve.md),
// replayed on the shipped lane graph. Only this probe sees the private
// traffic state. Coordinates locate the junction, never the rule.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#define main queueRecoveryMain
#include "QueueRecoveryTest.cpp"  // independent full-size rectangles and midpoints
#undef main

namespace {
using Sim = Motion::Impl;
using Car = Sim::Car;
constexpr float radians = PI / 180.f;
int failures = 0;

void check(bool ok, const char* what) {
  if (!ok) { std::printf("FAIL %s\n", what); ++failures; }
}

int connectorAt(const Sim& sim, V2 entry) {
  for (int i = 0; i < int(sim.paths.size()); ++i) {
    const auto& p = sim.paths[i];
    if (p.conn && len(p.pts.front() - entry) < 0.05f) return i;
  }
  return -1;
}

void place(const Sim& sim, Car& c, int path, float s, unsigned style) {
  c.path = path;
  c.s = s;
  c.style = style;
  c.hl = carDims(style).length / 2;
  c.hw = carDims(style).width / 2;
  const auto sample = sampleAt(sim.paths[path], s);
  c.p = sample.p;
  c.h = sample.h;
  c.yaw = yawOf(sample.t);
}

// The sweep of one particular exit from the start of the link.
bool exitHits(const Sim& sim, const Car& a, int link, int exit, const Car& b, float margin) {
  std::vector<Sim::FS> fs; float dStop; int stopConn; V2 n; float depth;
  sim.walk(link, 0, exit, a.lat, len(b.p - sim.paths[link].pts.front()) + a.hl + b.hl + 2, 0.125f,
           false, 0, 0, fs, dStop, stopConn);
  const Obb other = mkObb(b.p, b.yaw, b.hl, b.hw);
  for (const auto& f : fs)
    if (satObb(mkObb(f.p, yawOf(f.t), a.hl + margin, a.hw + margin), other, n, depth)) return true;
  return false;
}

struct Junction { int turn, oncoming, link, approach, exit, straight; };

void scenario(Motion& motion, const Junction& j, unsigned styleA, unsigned styleB) {
  auto& sim = *motion.m;
  Car a, b;
  a.id = 1;
  b.id = 2;
  place(sim, a, j.turn, 3.61f, styleA);  // stopped part way into the first turn
  sim.cars = {a, b};

  // Withdraw the oncoming driver along its approach, as easeBack and
  // backRoom sample it, and record where each rule first accepts.
  const float start = sim.paths[j.approach].len - sim.paths[j.oncoming].inTrim;
  float oldStop = -1, newStop = -1;
  for (float x = 0.25f; x <= 14 && (oldStop < 0 || newStop < 0); x += 0.25f) {
    place(sim, sim.cars[1], j.approach, start - x, styleB);
    const Car& q = sim.cars[1];
    for (float margin : {0.3f, 0.4f}) {
      bool plain = sim.sweepClear(0, q.p, q.yaw, q.hl, q.hw, margin, 0.125f);
      bool fork = sim.forkClear(0, q.p, q.yaw, q.hl, q.hw, margin, 0.125f);
      check(!fork || exitHits(sim, sim.cars[0], j.link, j.exit, q, margin) == false, "fork accepted a blocked exit");
      if (margin == 0.4f && plain && oldStop < 0) oldStop = start - x;
      if (margin == 0.4f && plain && fork && newStop < 0) newStop = start - x;
    }
  }
  std::printf("styles %u/%u: default exit clears at s=%.2f, every exit at s=%.2f\n", styleA, styleB, oldStop, newStop);
  check(oldStop > 0 && newStop > 0, "no withdrawal found on the approach");
  if (oldStop <= 0 || newStop <= 0) return;
  check(newStop <= oldStop, "fork reserve accepted less room than the default exit");
  place(sim, sim.cars[1], j.approach, oldStop, styleB);
  bool defect = exitHits(sim, sim.cars[0], j.link, j.exit, sim.cars[1], 0.4f);
  if (styleA == 0 && styleB == 0) check(defect && newStop < oldStop, "fixture no longer shows the stopped car across the turn taken");

  // Unrelated movements keep the old rule: a lane position, a straight
  // connector into the link and a turn into a long lane.
  const Car& q = sim.cars[1];
  place(sim, sim.cars[0], sim.paths[j.turn].from, sim.paths[sim.paths[j.turn].from].len - 1, styleA);
  check(sim.forkClear(0, q.p, q.yaw, q.hl, q.hw, 0.4f, 0.125f), "lane position took a fork reserve");
  place(sim, sim.cars[0], j.straight, 0.5f, styleA);
  check(sim.forkClear(0, q.p, q.yaw, q.hl, q.hw, 0.4f, 0.125f), "straight connector took a fork reserve");
  place(sim, sim.cars[0], j.exit, 0.5f, styleA);
  check(sim.forkClear(0, q.p, q.yaw, q.hl, q.hw, 0.4f, 0.125f), "turn into a long lane took a fork reserve");

  // Drive both through the real 120 Hz controller from the planned stop.
  // The first driver has reached the link and chosen the turn.
  sim.ap = {};
  sim.ap.goal = 4 * radians;
  sim.resetPlayer(V2{-2499.2f, 195.0f}, sim.ap.goal);  // stationary Cruiser on the far side of the second T
  sim.spawnT = 30;
  Car first = a, second = b;
  place(sim, first, j.link, 0.3f, styleA);
  first.nextConn = j.exit;
  first.prevConn = j.turn;
  first.speed = 2.0f;
  place(sim, second, j.approach, newStop, styleB);
  second.nextConn = j.oncoming;
  second.waitingFor = first.id;
  second.idle = 5;
  sim.cars = {first, second};
  sim.publish();
  bool exited[2]{};
  float gap = 100, decel = 0, step = 0;
  const auto ad = carDims(styleA), bd = carDims(styleB);
  Controls hold;
  hold.brake = 1;
  for (int tick = 0; tick < 25 * 120 && !(exited[0] && exited[1]); ++tick) {
    if (motion.traffic().size() != 2) { check(false, "lost a driver"); return; }
    const Pose before[] = {motion.traffic()[0].pose, motion.traffic()[1].pose};
    motion.step(1.f/120, hold);
    const auto& after = motion.traffic();
    if (after.size() != 2) { check(false, "lost a driver"); return; }
    exited[0] |= sim.cars[0].path == sim.paths[j.exit].to;
    exited[1] |= sim.cars[1].path == j.link + (j.link % 2 ? -1 : 1) || sim.cars[1].path == sim.paths[j.oncoming].to;
    for (int i : {0, 1}) {
      decel = std::max(decel, 120 * (before[i].speed - after[i].pose.speed));
      step = std::max(step, length(after[i].pose.p - before[i].p));
    }
    gap = std::min({gap, separation(after[0].pose, ad, after[1].pose, bd),
                    separation(midpoint(before[0], after[0].pose), ad, midpoint(before[1], after[1].pose), bd)});
  }
  std::printf("  drive: exits %d/%d, gap %.4f m, peak braking %.3f m/s2, largest step %.3f m\n",
              exited[0], exited[1], gap, decel, step);
  check(exited[0] && exited[1], "both drivers must finish their turns");
  check(gap > 0.05f && decel < 9.6f && step < 0.3f && !motion.telemetry().hits, "unsafe movement");
}
}  // namespace

int main() {
  pearl::Motion motion;
  motion.init(pearl::loadMap("assets/pearl.map"));
  auto& sim = *motion.m;
  Junction j{};
  j.turn = connectorAt(sim, V2{-2506.21f, 183.60f});      // west arm left into the 3.9 m link
  j.oncoming = connectorAt(sim, V2{-2494.13f, 174.40f});  // east arm left into the opposite link lane
  check(j.turn >= 0 && j.oncoming >= 0, "missing mapped turns");
  if (j.turn < 0 || j.oncoming < 0) return 1;
  j.link = sim.paths[j.turn].to;
  j.approach = sim.paths[j.oncoming].from;
  j.exit = j.straight = -1;
  for (int n : sim.paths[j.link].nexts) {
    if (sim.edges[sim.paths[sim.paths[n].to].edge].rev == sim.paths[j.approach].edge) j.exit = n;
    else j.straight = n;
  }
  const auto& link = sim.paths[j.link];
  check(!link.conn && link.len < 4.0f && link.nexts.size() == 2 && j.exit >= 0 && j.straight >= 0,
        "junction is no longer a short forked link");
  check(std::fabs(sim.paths[j.straight].turn) < 0.5f, "straight exit is a turn");
  if (failures) return 1;
  // How many places the reserve can apply on the shipped graph.
  int forks = 0, turns = 0;
  for (const auto& p : sim.paths) {
    if (!p.conn || std::fabs(p.turn) < 0.5f) continue;
    const auto& l = sim.paths[p.to];
    if (l.conn || l.ring || l.nexts.size() < 2 || l.len >= carDims(2).length + Sim::kStandstillGap) continue;
    ++turns;
    forks += sim.paths[p.from].edge >= 0 && l.len < 4.0f;
  }
  std::printf("turns into a forked link shorter than the longest car plus its standstill gap: %d (%d under 4 m)\n", turns, forks);
  for (auto [sa, sb] : {std::pair{0u, 0u}, {2u, 4u}, {5u, 1u}}) scenario(motion, j, sa, sb);
  return failures ? 1 : 0;
}
