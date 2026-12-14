// Included inside Motion::Impl (from ThirdWait.inl). See docs/BridgeWait.md.
//
// chooseClearTurn re-picks a traffic car's turn on arrival when the chosen
// turn is blocked, but its test only rolls out an emergency stop: a turn
// whose arc a standing, waiting car already crosses beyond that braking
// envelope still counts as clear. Seed 2011, key 4, by the Floresta water
// bridge (1290,200): the bridge lanes 772 and 773 are 4.9 m, shorter than a
// car, so their junctions overlap. Car 759 stood on 772 waiting to turn
// left across the bridge (its rear across the far end). Car 738 arrived on
// 773 at 6.4 m/s and kept its left turn 7278 through that rear corner,
// stopped 1.0 m short of 759 inside the box, and the hands-free Cruiser
// following 738 off 775 came to rest in 759's arc: three standing waits,
// each on a real body, for good.
//
// Only at that choice, and only for this kind of obstacle: a turn counts as
// blocked when its swept path from the stop line through the connector plus
// its own length and 3 m beyond (the exitBlocked reach, 0.15 m margin, 2.5 m
// grade separation) meets the body of a traffic car that stands (under
// 0.3 m/s for 1.5 s), waits at a give-way (yielding, not backing) and stands
// across that arc (heading more than 60 deg off it). A car lined up with the
// arc is a queue and stays with car-following. chooseClearTurn then takes
// the least-turning alternative that is clear on all of its tests, or keeps
// the original turn when none is. No other check changes.
bool bridgeWaitStands(const Car& q) const {
  return q.speed < 0.3f && q.idle >= 1.5f && q.yielding && q.backLeft <= 0;
}
bool bridgeWaitArcHeld(const Car& c) const {
  if (c.nextConn < 0 || c.path < 0 || paths[c.path].conn) return false;
  const Path& C = paths[c.nextConn];
  const float line = std::max(0.0f, paths[c.path].len - std::max(C.inTrim, paths[c.path].stopTrim) - c.s);
  const float reach = line + C.len + 2 * c.hl + 3.0f;
  const V2 at = sampleAt(paths[c.path], c.s).p;
  bool near = false;
  for (const Car& q : cars)
    if (q.id != c.id && bridgeWaitStands(q) && len(q.p - at) < reach + q.hl + c.hl + 1.0f) { near = true; break; }
  if (!near) return false;
  std::vector<FS> fs; float dStop; int stopConn;
  walk(c.path, c.s, c.nextConn, c.lat, reach, 0.5f, false, 0, 0, fs, dStop, stopConn);
  for (const Car& q : cars) {
    if (q.id == c.id || !bridgeWaitStands(q)) continue;
    const Obb body = mkObb(q.p, q.yaw, q.hl, q.hw);
    for (const FS& f : fs) {
      if (f.d < line - 0.5f || std::fabs(f.h - q.h) > 2.5f) continue;
      if (std::fabs(f.p.x - q.p.x) > 9 || std::fabs(f.p.z - q.p.z) > 9) continue;
      if (dot(fwd2(q.yaw), f.t) >= 0.5f) continue;  // lined up with the arc: a queue, car-following
      V2 n; float depth;
      if (satObb(mkObb(f.p, yawOf(f.t), c.hl + 0.15f, c.hw + 0.15f), body, n, depth)) return true;
    }
  }
  return false;
}
