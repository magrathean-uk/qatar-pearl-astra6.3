// Included inside Motion::Impl (src/Motion.cpp). See docs/BrakeWatch.md.
//
// evalDrv finds its leader by testing each body against corridor samples
// 2 m apart. On a straight the sample envelopes (half length hl + 0.1 m
// or more) overlap, so nothing fits between two samples. On a bend the
// envelopes rotate apart, and the tighter the bend the larger the hole: on
// a tight junction connector a whole car standing on the inside of the bend
// can sit between two samples, seen by neither (tests/BrakeWatchTest.cpp
// finds touching bodies hidden on radii up to 25 m, none on a straight). The driver then rolls
// on until the body falls inside the sample at its own position, reads a
// gap of 0 and can only be stopped by the swept-body guard, which zeroes
// its speed in one tick.
//
// A hidden body is found at the latest one coarse step later, so only the
// near stretch matters: comfortable braking distance from the present speed
// plus the standstill gap plus one coarse step. Re-check the curved coarse
// intervals in that stretch, before the coarse leader, at a fine step along
// the same walk, with the same envelope, deck and side-lock rules and the
// same gap and leader-speed formulas. Straight stretches, anything further
// ahead and every body the coarse scan already sees are untouched.

static constexpr float kWatchTurn = 0.02f;  // rad of corridor heading change between two coarse samples (radius under 100 m)
static constexpr float kWatchStep = 0.25f;  // m, fine step across such a stretch
static constexpr float kWatchCoarse = 2.0f; // m, the evalDrv corridor step

// The evalDrv corridor envelope for one sample (f at fp, unit tangent ft)
// and one body (centre bp, yaw byaw, half sizes bhl, bhw) of a driver with
// half sizes hl, hw. Deck height is checked by the caller.
static bool brakeWatchHit(V2 fp, V2 ft, V2 bp, float byaw, float bhl, float bhw, float hl, float hw) {
  V2 rg = perp(ft), rel = bp - fp;
  if (std::fabs(rel.x) > 9 || std::fabs(rel.z) > 9) return false;
  float dl = wrap(byaw - yawOf(ft)), cs_ = std::fabs(std::cos(dl)), sn = std::fabs(std::sin(dl));
  float extLat = bhw * cs_ + bhl * sn, extLon = bhw * sn + bhl * cs_;
  return std::fabs(dot(rel, rg)) < hw + extLat + 0.25f && std::fabs(dot(rel, ft)) < hl + extLon + 0.1f;
}

#ifndef PEARL_BRAKEWATCH_PURE
void brakeWatch(const Drv& d, const std::vector<FS>& fs, const std::vector<Body>& B, bool goalMode, float goal,
                int ringCount, float& gap, int& leader, float& vl) const {
  // Last coarse interval worth refining: curved, near, and starting before the coarse hit.
  const float u = std::max(d.speed, 0.0f), near = u * u / (2 * kComfortBrake) + kStandstillGap + kWatchCoarse;
  float until = -1;
  for (size_t i = 0; i + 1 < fs.size(); ++i) {
    if (fs[i].d - 1.0f >= gap || fs[i].d >= near) break;
    if (std::fabs(wrap(yawOf(fs[i + 1].t) - yawOf(fs[i].t))) > kWatchTurn) until = fs[i + 1].d;
  }
  if (until < 0) return;
  std::vector<FS> fine; float dStop; int stopConn;
  walk(d.path, d.s, d.nextConn, d.lat, until, kWatchStep, goalMode, goal, ringCount, fine, dStop, stopConn);
  // Fine samples that fall strictly inside a curved coarse interval.
  auto sharp = [&](float fd) {
    size_t i = size_t(fd / kWatchCoarse);
    if (i + 1 >= fs.size() || fd <= fs[i].d || fd >= fs[i + 1].d) return false;
    return std::fabs(wrap(yawOf(fs[i + 1].t) - yawOf(fs[i].t))) > kWatchTurn;
  };
  V2 lo = fine.front().p, hi = lo;
  for (const FS& f : fine) {
    lo = {std::min(lo.x, f.p.x), std::min(lo.z, f.p.z)};
    hi = {std::max(hi.x, f.p.x), std::max(hi.z, f.p.z)};
  }
  for (const Body& b : B) {
    if (b.owner == d.self || b.p.x < lo.x - 9 || b.p.x > hi.x + 9 || b.p.z < lo.z - 9 || b.p.z > hi.z + 9 ||
        sideLock(d, b))
      continue;
    for (const FS& f : fine) {
      if (std::max(0.0f, f.d - 1.0f) >= gap) break;
      if (!sharp(f.d)) continue;
      if (!brakeWatchHit(f.p, f.t, b.p, b.yaw, b.hl, b.hw, d.hl, d.hw) || std::fabs(b.h - f.h) > 2.5f) continue;
      gap = std::max(0.0f, f.d - 1.0f);
      leader = b.owner;
      vl = (!b.ghost && std::fabs(wrap(b.yaw - yawOf(f.t))) < 1.2f) ? std::max(0.0f, dot(b.v, f.t)) : 0.0f;
      break;
    }
  }
}
#endif
