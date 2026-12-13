// Exercise the real lane graph, driver decisions and 120 Hz physics.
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

void journey(Motion& m, uint32_t seed) {
  m.setSeed(seed);
  m.reset({-2110, 0, -310}, 106 * (PI / 180));
  auto& s = *m.m;
  const V2 centre{-1170, -107};
  bool entered = false, merged = false, exited = false;
  int outside = 0, held = 0, longest = 0;
  float gap = 100, fleetGap = 100, clear = 0, jump = 0;
  for (int tick = 1; tick <= 120 * 260 && !clear; ++tick) {
    const auto before = s.ap;
    const auto prior = m.player();
    auto ctl = m.autopilot();
    if (s.ap.path < 0) { check(false, "lost the lane"); return; }
    if (s.ap.travel.outer >= 0 && before.travel.outer < 0) {
      verifyGap(s, before);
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
      if (length(a.pose.p - p.p) < 8 && std::fabs(a.pose.p.y - p.p.y) <= 1.3f)
        gap = std::min(gap, separation(p, {2 * HL, 2 * HW}, a.pose, carDims(a.style)));
      for (const auto& b : m.traffic())
        if (a.id < b.id && length(a.pose.p - b.pose.p) < 8 && std::fabs(a.pose.p.y - b.pose.p.y) <= 1.3f)
          fleetGap = std::min(fleetGap, separation(a.pose, carDims(a.style), b.pose, carDims(b.style)));
    }
    if (exited && len(s.P.p - centre) > 80) clear = tick / 120.f;
  }
  std::printf("Al Safliya %u, merged %d exited %d clear %.2fs, gaps %.3f/%.3f m, max step %.3f m, "
              "longest hold %.2fs, %d outside, %d hits\n",
              seed, merged, exited, clear, gap, fleetGap, jump, longest / 120.f, outside, m.telemetry().hits);
  check(entered && merged && exited && clear > 0, "failed to leave the isolated ring via a public exit");
  check(gap > 0 && gap < 8 && fleetGap > 0 && jump < 0.25f && !outside &&
        !m.telemetry().hits && longest < 30 * 120, "unsafe or stalled drive");
}
}  // namespace

int main() {
  pearl::Motion m;
  m.init(pearl::loadMap("assets/pearl.map"));
  m.setTrafficDensity(1);
  journey(m, 451);
  journey(m, 3201);
  return failures ? 1 : 0;
}
