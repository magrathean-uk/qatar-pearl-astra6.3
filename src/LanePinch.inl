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
