// Included inside Motion::Impl (src/Motion.cpp). See docs/BrakeWatch.md.
//
// evalDrv finds its leader by testing each body against corridor samples
// 2 m apart. On a straight or a gentle bend the sample envelopes (half
// length hl + 0.1 m or more) overlap, so nothing fits between two samples.
// On a tight junction connector the envelopes rotate apart and a whole car
// standing on the inside of the bend can sit between two samples, seen by
// none (car 641 behind car 578 on connector 13369, about 55 degrees in 1.5 m).
// The driver then rolls on until its own-position sample hits (gap 0) and is
// stopped in one tick by the swept-body guard.
//
// Narrow rule, so ordinary traffic keeps its decisions:
// - only coarse intervals turning more than kWatchTurn (radius under about
//   17 m): on gentler bends a body no coarse sample sees can graze the
//   driver's body by under 0.1 m at most, inside the envelope's own margins
//   (tests/BrakeWatchTest.cpp measures it);
// - only within comfortable braking distance + standstill gap + one step,
//   and before the coarse leader;
// - only bodies no coarse sample sees at all. A body the coarse scan already
//   meets anywhere on the corridor is a known hazard; its gap is not
//   shortened by the fine step.
// The fine walk reuses one buffer per thread, and runs only when a sharp
// interval lies in the near stretch.

static constexpr float kWatchTurn = 0.12f;   // rad of corridor heading change between two coarse samples (radius under ~17 m)
static constexpr float kWatchStep = 0.25f;   // m, fine step across such a stretch
static constexpr float kWatchCoarse = 2.0f;  // m, the evalDrv corridor step
static constexpr float kWatchYawLag = 0.10f; // s, traffic heading filter time constant (Motion step)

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
  // Last sharp coarse interval in the near stretch, before the coarse hit.
  const float u = std::max(d.speed, 0.0f), near = u * u / (2 * kComfortBrake) + kStandstillGap + kWatchCoarse;
  // Sharp: a junction connector sample turning more than kWatchTurn over one coarse step.
  auto turn = [&](size_t i) {
    return (paths[fs[i].path].conn || paths[fs[i + 1].path].conn) &&
           std::fabs(wrap(yawOf(fs[i + 1].t) - yawOf(fs[i].t))) > kWatchTurn;
  };
  float until = -1;
  for (size_t i = 0; i + 1 < fs.size(); ++i) {
    if (fs[i].d - 1.0f >= gap || fs[i].d >= near) break;
    if (turn(i)) until = fs[i + 1].d;
  }
  if (until < 0) return;
  thread_local std::vector<FS> fine;  // reused: no allocation per call once grown
  float dStop; int stopConn;
  walk(d.path, d.s, d.nextConn, d.lat, until, kWatchStep, goalMode, goal, ringCount, fine, dStop, stopConn);
  // Fine samples strictly inside a sharp coarse interval.
  auto sharp = [&](float fd) {
    size_t i = size_t(fd / kWatchCoarse);
    return i + 1 < fs.size() && fd > fs[i].d && fd < fs[i + 1].d && turn(i);
  };
  bool any = false;
  V2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
  for (const FS& f : fine) {
    if (!sharp(f.d)) continue;
    any = true;
    lo = {std::min(lo.x, f.p.x), std::min(lo.z, f.p.z)};
    hi = {std::max(hi.x, f.p.x), std::max(hi.z, f.p.z)};
  }
  if (!any) return;
  auto meets = [&](const FS& f, const Body& b) {
    return brakeWatchHit(f.p, f.t, b.p, b.yaw, b.hl, b.hw, d.hl, d.hw) && std::fabs(b.h - f.h) <= 2.5f;
  };
  // The envelope tests only the corridor's own two axes. Where the corridor
  // has swung well across a neighbour still facing the old heading (a short
  // dogleg beside a parallel one), its corner region reports a body the
  // driver's box, turned with the corridor, never touches (docs/WatchBend.md).
  // A fine hit stands only if the full box test agrees at the same margins,
  // with the heading the body really has there: the traffic heading filter
  // run along the fine walk from the present heading at the present speed.
  // A slowing driver lags less, so the box turns with the corridor; at a
  // crawl it is the corridor heading itself.
  thread_local std::vector<float> yaws;
  yaws.assign(fine.size(), d.yaw);
  const float follow = 1 - std::exp(-kWatchStep / (kWatchYawLag * std::max(u, 1e-3f)));
  for (size_t j = 1; j < fine.size(); ++j) yaws[j] = wrap(yaws[j - 1] + wrap(yawOf(fine[j].t) - yaws[j - 1]) * follow);
  auto boxMeets = [&](size_t k, const Body& b) {
    if (d.self >= int(cars.size())) return true;  // the player steers by its own model: envelope alone
    V2 n; float depth;
    return satObb(mkObb(fine[k].p, yaws[k], d.hl + 0.1f, d.hw + 0.25f), mkObb(b.p, b.yaw, b.hl, b.hw), n, depth);
  };
  // IDM halts about kStandstillGap short of the coarse leader: a hidden body
  // beyond that point is never reached, so it is left alone.
  const float reach = gap - kStandstillGap;
  for (const Body& b : B) {
    if (b.owner == d.self || b.owner == leader || b.p.x < lo.x - 9 || b.p.x > hi.x + 9 || b.p.z < lo.z - 9 || b.p.z > hi.z + 9 ||
        sideLock(d, b))
      continue;
    for (size_t k = 0; k < fine.size(); ++k) {
      const FS& f = fine[k];
      if (std::max(0.0f, f.d - 1.0f) >= std::min(gap, reach)) break;
      if (!sharp(f.d) || !meets(f, b) || !boxMeets(k, b)) continue;
      // Genuinely unseen: no coarse sample on the corridor meets it.
      if (std::any_of(fs.begin(), fs.end(), [&](const FS& c) { return meets(c, b); })) break;
      gap = std::max(0.0f, f.d - 1.0f);
      leader = b.owner;
      vl = (!b.ghost && std::fabs(wrap(b.yaw - yawOf(f.t))) < 1.2f) ? std::max(0.0f, dot(b.v, f.t)) : 0.0f;
      break;
    }
  }
}
#endif
