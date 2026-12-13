// Exercise the real lane graph, driver decisions and 120 Hz physics.
// Each seed drives once as found, then again with one car placed on the
// adjacent lane at the moment of its first transfer, so the close pass is
// witnessed in the simulation rather than left to incidental traffic.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#define main queueRecoveryMain
#include "QueueRecoveryTest.cpp"  // independent oriented body separation
#undef main

namespace {
using Sim = Motion::Impl;
int failures = 0;
void check(bool ok, const char* why) {
  if (!ok) { std::printf("FAIL %s\n", why); ++failures; }
}

// Re-evaluate exactly the choice just made, without advancing either car.
void verifyGap(Sim& s, const Sim::Ap& before) {
  const auto chosen = s.ap;
  const int inner = chosen.travel.inner, outer = chosen.travel.outer;
  const Path& lane = s.paths[outer];
  for (const auto& q : s.cars) {
    if (std::fabs(q.h - s.P.y) > 2.5f ||
        (q.path >= 0 && s.paths[q.path].ring && s.ringOf(q.path) == s.ringOf(inner))) continue;
    check(s.onPath(outer, q.p).dist >= HL + q.hl + Sim::kStandstillGap + 2 * q.speed,
          "transfer without the complete two-second gap");
  }
  auto replay = [&] {
    s.ap = before;
    auto loc = s.onPath(inner, s.P.p);
    s.travelArrive(loc);
    return loc.path;
  };
  Sim::Car other;
  other.path = outer;
  other.p = sampleAt(lane, lane.len / 2).p;
  other.h = s.P.y;
  s.cars.push_back(other);
  check(replay() == inner && s.ap.travel.outer < 0, "merged into a standing car");
  s.cars.pop_back();

  // Find an incoming lane at the downstream end, outside the static
  // buffer but within two seconds of the merge at approach speed.
  bool approach = false;
  for (int i : s.lanePaths) {
    const Path& in = s.paths[i];
    if (in.ring || in.node != lane.node || in.nexts.empty()) continue;
    other.path = i;
    other.nextConn = in.nexts.front();
    other.p = sampleAt(in, in.len - in.stopTrim - 7).p;
    other.speed = 4;
    float gap = HL + other.hl + Sim::kStandstillGap, dist = s.onPath(outer, other.p).dist;
    if (dist <= gap || dist >= gap + 2 * other.speed) continue;
    s.cars.push_back(other);
    check(replay() == inner && s.ap.travel.outer < 0, "ignored approaching traffic");
    s.cars.pop_back();
    approach = true;
  }
  check(approach && replay() == outer, "missing approach or lost the clear transfer");
  s.ap = chosen;
}

// The first transfer of a drive: its tick and adjacent lane.
struct Transfer { int tick = 0, outer = -1; };

// Place a lead on that lane as trySpawn would, with its draws and fitted
// speed, at its nearest legal start 3 m in. Cars within trySpawn's 16 m
// spacing are removed first, as in MedinaCycleTest's plant.
uint32_t plant(Sim& s, int path) {
  const Path& P = s.paths[path];
  const Smp at = sampleAt(P, 3);
  std::erase_if(s.cars, [&](const auto& q) { return len(q.p - at.p) < 16; });
  Sim::Car c;
  c.style = s.rng.u() % kCarStyles;
  c.hl = kDims[c.style].length * .5f;
  c.hw = kDims[c.style].width * .5f;
  c.id = s.nextId++;
  c.path = path;
  c.s = 3;
  c.vScale = .82f + .24f * s.rng.f();
  c.T = 1.1f + .7f * s.rng.f();
  c.nextConn = s.chooseTrafficTurn(c);
  c.speed = P.speed * c.vScale * .8f;
  c.p = at.p;
  c.yaw = yawOf(at.t);
  c.h = at.h;
  s.fitSpawnSpeed(c);
  s.cars.push_back(c);
  s.publish();
  return c.id;
}

Transfer journey(Motion& m, uint32_t seed, Transfer lead = {}) {
  m.setSeed(seed);
  m.reset({-2110, 0, -310}, 106 * (PI / 180));
  auto& s = *m.m;
  const V2 centre{-1170, -107};
  bool entered = false, merged = false, exited = false;
  int outside = 0, held = 0, longest = 0, met = 0, seen = 0;
  float gap = 100, fleetGap = 100, clear = 0, jump = 0, witness = 100;
  Transfer first;
  uint32_t placed = 0;
  for (int tick = 1; tick <= 120 * 260 && !clear; ++tick) {
    if (tick == lead.tick) placed = plant(s, lead.outer);
    const auto before = s.ap;
    const auto prior = m.player();
    auto ctl = m.autopilot();
    if (s.ap.path < 0) { check(false, "lost the lane"); return first; }
    if (tick == lead.tick) check(s.ap.travel.outer < 0, "transferred beside the placed lead");
    if (s.ap.travel.outer >= 0 && before.travel.outer < 0) {
      verifyGap(s, before);
      if (!merged) first = {tick, s.ap.travel.outer};
      merged = true;
    }
    const Path& path = s.paths[s.ap.path];
    if (path.ring && len(s.P.p - centre) < 20) entered = true;
    if (entered && merged && path.conn && !path.ring && s.paths[path.from].ring && s.travelExit(s.ap.path))
      exited = true;
    m.step(1.f / 120, ctl);
    const auto p = m.player();
    if (!m.onRoad(p.p)) ++outside;
    jump = std::max(jump, length(p.p - prior.p));
    held = std::fabs(p.speed) < 0.3f ? held + 1 : 0;
    longest = std::max(longest, held);
    for (const auto& a : m.traffic()) {
      if (a.id == placed) {
        // The placed lead is measured on every tick it exists, near or far.
        ++seen;
        witness = std::min(witness, separation(p, {2 * HL, 2 * HW}, a.pose, carDims(a.style)));
      }
      if (length(a.pose.p - p.p) < 8 && std::fabs(a.pose.p.y - p.p.y) <= 1.3f) {
        ++met;
        gap = std::min(gap, separation(p, {2 * HL, 2 * HW}, a.pose, carDims(a.style)));
      }
      for (const auto& b : m.traffic())
        if (a.id < b.id && length(a.pose.p - b.pose.p) < 8 && std::fabs(a.pose.p.y - b.pose.p.y) <= 1.3f)
          fleetGap = std::min(fleetGap, separation(a.pose, carDims(a.style), b.pose, carDims(b.style)));
    }
    if (exited && len(s.P.p - centre) > 80) clear = tick / 120.f;
  }
  std::printf("Al Safliya %u%s, transfer at %.2fs, merged %d exited %d clear %.2fs, %d close ticks, "
              "gaps %.3f/%.3f m, max step %.3f m, longest hold %.2fs, %d outside, %d hits\n",
              seed, lead.tick ? " with lead" : "", first.tick / 120.f, merged, exited, clear, met,
              met ? gap : NAN, fleetGap, jump, longest / 120.f, outside, m.telemetry().hits);
  check(entered && merged && exited && clear > 0, "failed to leave the isolated ring via a public exit");
  check((!met || gap > 0) && fleetGap > 0 && jump < 0.25f && !outside &&
        !m.telemetry().hits && longest < 30 * 120, "unsafe or stalled drive");
  if (lead.tick) {
    std::printf("  lead %u placed at %.2fs on lane %d, tracked %.2fs, closest %.3f m, transfer %.2fs later\n",
                placed, lead.tick / 120.f, lead.outer, seen / 120.f, witness, (first.tick - lead.tick) / 120.f);
    check(placed && seen && witness > 0 && witness < 8, "no positive close pass with the placed lead");
    check(first.tick > lead.tick, "transfer did not wait for the lead and then proceed");
  }
  return first;
}
}  // namespace

int main() {
  pearl::Motion m;
  m.init(pearl::loadMap("assets/pearl.map"));
  m.setTrafficDensity(1);
  for (uint32_t seed : {451u, 3201u}) {
    const Transfer seen = journey(m, seed);
    check(seen.tick > 0 && seen.outer >= 0, "uninjected drive made no transfer");
    if (seen.tick > 0) journey(m, seed, seen);
  }
  return failures ? 1 : 0;
}
