// Inside brakeForPair's parallel-approach check. A short dogleg can
// put a braking neighbour's rear corner across our nose as its heading
// settles. Check where it would stand, even between corridor samples.
bool lanePinch(const Car& c, const Car& q) const {
  const Path& mine = paths[c.nextConn];
  const Path& other = paths[q.path];
  if (!other.conn || !mine.tight || !other.tight || mine.ring || other.ring ||
      mine.len > 2 * c.hl || other.len > 2 * q.hl || mine.to == other.to ||
      paths[mine.to].edge != paths[other.to].edge || q.waitingFor != c.id ||
      q.acc > -kPairBrake || q.gapDbg > kStandstillGap || c.lat != c.latTarget ||
      q.lat != q.latTarget || dot(q.p - c.p, fwd2(c.yaw)) <= 0) return false;

  // Only a stop on the bend itself can trap this pair. Keep the same
  // 30 cm clearance used when planning a withdrawal.
  const float stop = q.s + sq(q.speed) / (2 * kPairBrake);
  if (stop >= other.len) return false;
  const Smp at = sampleAt(other, stop);
  if (std::fabs(at.h - c.h) > 1.3f) return false;
  const Obb settled{at.p + perp(at.t) * q.lat, at.t, perp(at.t), q.hl, q.hw};
  return exitGap(mkObb(c.p, c.yaw, c.hl, c.hw), settled) < 0.3f;
}

// The look-ahead ghost of a car on a junction connector, placed 0.6 s
// ahead along its connector and exit lane instead of straight along its
// present heading. On a bend the straight projection misses the lane it
// is about to cross, so a faster neighbour behind on that lane saw the
// crossing car only once its body was in the way. Roundabout and tight
// connectors keep the straight projection.
Body pinchGhostBody(const Car& c, int owner) const {
  const float ahead = c.speed * 0.6f;
  Body g{c.p + fwd2(c.yaw) * ahead, fwd2(c.yaw) * c.speed, c.yaw, c.hl, c.hw, owner, true, c.h};
  const Path& turn = paths[c.path];
  if (!turn.conn || turn.ring || turn.tight || turn.to < 0) return g;
  float s = c.s + ahead;
  const Path* p = &turn;
  if (s > turn.len) { s = turn.outTrim + (s - turn.len); p = &paths[turn.to]; }
  const Smp at = sampleAt(*p, s);
  g.p = at.p + perp(at.t) * c.lat;
  g.yaw = yawOf(at.t);
  g.v = fwd2(g.yaw) * c.speed;
  g.h = at.h;
  return g;
}
