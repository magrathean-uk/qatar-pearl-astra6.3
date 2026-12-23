// Included inside Motion::Impl (src/Motion.cpp). See docs/CrossWait.md.
//
// Where two opposing lanes pass through a junction closer together than two
// bodies, only one direction can use the narrow part at a time. A driver
// already standing at the narrow part, nose towards us, waits there for the
// car now crossing our connector. If each following car of our stream enters
// behind that car, the waiting driver never sees a clear corridor and its own
// queue starves (docs/CrossWait.md). Before entering the connector, hold at
// our line for such a waiting oncoming driver, exactly as a driver would at a
// single-file section that the other side reached first.
//
// Never hold for a driver that is itself giving way, waiting on us, backing,
// passing or stunned; ordinary priority, conflict and room rules decide those.

static constexpr float kCrossWaitFacing = 2.0f;  // rad, nose within about 65 degrees of straight at us
static constexpr float kCrossWaitIdle = 2.0f;    // s standing before the narrow part counts as reached
static constexpr float kCrossWaitAhead = 4.0f;   // m of the joined lane checked past the connector
static constexpr float kCrossWaitRoll = 6.0f;    // m/s, above this an oncoming car is ordinary traffic

// Pure body test: does a car at qp facing qyaw stand inside the corridor
// sample (at, unit tangent t) of a car with half sizes hl, hw, nose towards
// it? Same envelope as the evalDrv corridor scan.
static bool crossWaitFacing(V2 at, V2 t, float atH, V2 qp, float qyaw, float qhl, float qhw, float qh,
                            float hl, float hw) {
  if (std::fabs(qh - atH) > 2.5f) return false;
  float dl = wrap(qyaw - yawOf(t));
  if (std::fabs(dl) < kCrossWaitFacing) return false;
  float cs = std::fabs(std::cos(dl)), sn = std::fabs(std::sin(dl));
  float extLat = qhw * cs + qhl * sn, extLon = qhw * sn + qhl * cs;
  V2 rel = qp - at;
  return std::fabs(rel.x * -t.z + rel.z * t.x) < hw + extLat + 0.25f &&
         std::fabs(rel.x * t.x + rel.z * t.z) < hl + extLon + 0.1f;
}

#ifndef PEARL_CROSSWAIT_PURE
bool crossWaitBody(const Drv& d, const Path& C, const Car& q) const {
  for (float s = 0; s <= C.len + 0.5f; s += 1.0f) {
    Smp a = sampleAt(C, s);
    if (crossWaitFacing(a.p, a.t, a.h, q.p, q.yaw, q.hl, q.hw, q.h, d.hl, d.hw)) return true;
  }
  if (C.to < 0) return false;
  const Path& next = paths[C.to];
  for (float s = 1.0f; s <= std::min(kCrossWaitAhead, next.len); s += 1.0f) {
    Smp a = sampleAt(next, s);
    if (crossWaitFacing(a.p, a.t, a.h, q.p, q.yaw, q.hl, q.hw, q.h, d.hl, d.hw)) return true;
  }
  return false;
}

// Called from mustYield for the connector a driver is about to enter.
bool crossWaitHold(const Drv& d, int conn) const {
  const Path& C = paths[conn];
  if (!C.conn || C.ring || (C.from >= 0 && paths[C.from].ring) || (C.to >= 0 && paths[C.to].ring)) return false;
  const int n = int(cars.size());
  const int me = d.self < n ? d.self : -1;  // how the fleet names us as a leader (-1 the Cruiser)
  const float stood = d.self < n ? cars[d.self].stood : 0.0f;
  for (int j = 0; j < n; ++j) {
    if (j == d.self) continue;
    const Car& q = cars[j];
    if (q.dead || q.yielding || q.leaderDbg == me || q.backLeft > 0 || q.passId || q.stun > 0) continue;
    if (q.path == conn || q.path == C.from || q.path == C.to) continue;
    if (q.speed > kCrossWaitRoll) continue;
    if (q.speed < 0.3f) {
      // Standing: it reached the narrow part first and waits only for
      // the car crossing our connector now (or for nothing any more).
      if (q.idle < kCrossWaitIdle || q.stood < stood || (q.stood == stood && q.id > d.id)) continue;
      if (q.leaderDbg == -1) continue;
      if (q.leaderDbg >= 0 && (q.leaderDbg >= n || cars[q.leaderDbg].path != conn)) continue;
    }
    if (len(q.p - C.pts.front()) > C.len + kCrossWaitAhead + q.hl + d.hl + 4.0f) continue;
    if (crossWaitBody(d, C, q)) return true;
  }
  return false;
}
#endif
