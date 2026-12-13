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
static constexpr float kScopeAxis = 0.20f;   // rad, most a paired dogleg's entry, exit or neighbour axis may differ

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
// Scope of the turned-box confirmation below (docs/WatchBend.md, Scope).
// The connector a car is on, or the one its lane leads it into; else -1.
int watchConn(int path, int nextConn) const {
  if (path < 0) return -1;
  if (paths[path].conn) return path;
  return nextConn >= 0 && paths[nextConn].conn && paths[nextConn].from == path ? nextConn : -1;
}
// Two short tight doglegs side by side: lanePinch's connector data (tight,
// non-ring, each no longer than its car, distinct exit lanes of one edge)
// plus neighbouring entry lanes of one edge at one node, entry, exit and
// neighbour axes within kScopeAxis, and neither crossing the other's
// trajectory (lateral order kept at both ends, no centreline crossing).
bool doglegPair(int a, float ahl, int b, float bhl) const {
  if (a < 0 || b < 0 || a == b) return false;
  const Path &A = paths[a], &C = paths[b];
  if (!A.conn || !C.conn || !A.tight || !C.tight || A.ring || C.ring || A.len > 2 * ahl || C.len > 2 * bhl ||
      A.node != C.node || A.from < 0 || C.from < 0 || A.to < 0 || C.to < 0 || A.to == C.to ||
      paths[A.from].edge != paths[C.from].edge || std::abs(paths[A.from].laneIdx - paths[C.from].laneIdx) != 1 ||
      paths[A.to].edge != paths[C.to].edge)
    return false;
  const V2 ai = sampleAt(A, 0).t, ao = sampleAt(A, A.len).t, ci = sampleAt(C, 0).t, co = sampleAt(C, C.len).t;
  for (float x : {wrap(yawOf(ao) - yawOf(ai)), wrap(yawOf(co) - yawOf(ci)), wrap(yawOf(ci) - yawOf(ai)), wrap(yawOf(co) - yawOf(ao))})
    if (std::fabs(x) > kScopeAxis) return false;
  if (dot(C.pts.front() - A.pts.front(), perp(ai)) * dot(C.pts.back() - A.pts.back(), perp(ao)) <= 0) return false;
  for (size_t i = 0; i + 1 < A.pts.size(); ++i)
    for (size_t j = 0; j + 1 < C.pts.size(); ++j)
      if (segIntersect(A.pts[i], A.pts[i + 1], C.pts[j], C.pts[j + 1])) return false;
  return true;
}
// Traffic driver beside a traffic car, each on or entering its own half of a
// dogleg pair, neither shifting lane nor backing off, the neighbour beside or
// behind (its centre not ahead of the driver's along the pair's entry axis):
// only the driver's swinging side can reach it, which the turned box models.
// A neighbour ahead, whose rear the driver's nose can meet (car 641 behind
// car 578), the player, pedestrians, look-ahead ghosts and every other
// geometry keep the envelope alone.
bool watchScope(const Drv& d, const Body& b) const {
  const int n = int(cars.size());
  if (d.self < 0 || d.self >= n || b.ghost || b.owner < 0 || b.owner >= n) return false;
  const Car &c = cars[d.self], &q = cars[b.owner];
  if (d.lat != c.lat || c.lat != c.latTarget || q.lat != q.latTarget || c.backLeft > 0 || q.backLeft > 0) return false;
  const int a = watchConn(d.path, d.nextConn);
  return doglegPair(a, d.hl, watchConn(q.path, q.nextConn), q.hl) && dot(b.p - d.p, sampleAt(paths[a], 0).t) <= 0;
}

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
  // Within the scope below, a fine hit stands only if the full box test agrees at the same margins,
  // with the heading the body really has there: the traffic heading filter
  // run along the fine walk from the present heading at the present speed.
  // A slowing driver lags less, so the box turns with the corridor; at a
  // crawl it is the corridor heading itself.
  thread_local std::vector<float> yaws;
  yaws.assign(fine.size(), d.yaw);
  const float follow = 1 - std::exp(-kWatchStep / (kWatchYawLag * std::max(u, 1e-3f)));
  for (size_t j = 1; j < fine.size(); ++j) yaws[j] = wrap(yaws[j - 1] + wrap(yawOf(fine[j].t) - yaws[j - 1]) * follow);
  // Only inside the dogleg-pair scope, and only on samples of the driver's own
  // half of the pair; elsewhere the envelope alone stands, as before.
  const int mine = watchConn(d.path, d.nextConn);
  auto onMine = [&](float fd) {
    size_t i = size_t(fd / kWatchCoarse);
    return i + 1 < fs.size() && (fs[i].path == mine || fs[i + 1].path == mine);
  };
  bool scoped = false;
  auto boxMeets = [&](size_t k, const Body& b) {
    if (!scoped || !onMine(fine[k].d)) return true;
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
    scoped = watchScope(d, b);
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
