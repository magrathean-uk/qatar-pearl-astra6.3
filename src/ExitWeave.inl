// Exit weave (docs/ExitWeave.md), included inside Motion::Impl after TurnPromise.inl.
// A circulating car draws its exit when it enters the next ring link. Where that link is shorter than a body past the
// end of the ring connector feeding it, the car is already across its exit's line when it learns the exit, so the
// junction give-way (evalDrv, committed above 2 m/s; mustYield's occupied conflicting connector) never runs for it.
// Floresta ring, node 252 (key 2, seed 3201, ~1204,75): exit lane 496 starts between the two ring lanes, so the exits
// 6553 (inner link 448) and 6555 (outer link 450) are tight S-bends that converge 1.2 m apart. 448 is 3.08 m long,
// 6546 lands on it at 1.39 m and 6553 leaves it at 1.69 m: 0.30 m to decide. 1464 took 6555 first and slowed for its
// curve; 1494, drawn 6553 at 7.3 m/s, crossed into it, and both stopped 0.11 m apart, neither turn clear of the other.
// The rule only applies the junction's own test (an occupied conflicting connector, occupiedConn, which already
// discounts a car that waits on us) where the stock check cannot reach: approaching such a short decision link while
// one of its exits has an occupied conflict, slow to a speed at which the give-way can still hold at the draw; on the
// link with that exit drawn, stand before the exit while its conflict stays occupied. No route, pass, sweep or guard
// changes; braking stays within kPairBrake and is skipped when it cannot be met, and an occupant whose tail leaves its
// connector before we reach the draw is not waited for. No ids, coordinates, seeds or timers.
bool exitWeaveOn = true;  // test seam: false gives the stock behaviour exactly
static constexpr float kWeaveDraw = 1.5f;  // speed at the draw: below evalDrv's 2 m/s committed threshold

// True when car c, entering ring link L from ring connector f, would already be past exit x's start when it draws x.
bool weaveShort(const Car& c, int f, int L, int x) const {
  return paths[L].len - paths[x].inTrim - paths[f].outTrim < c.hl + 1.0f;
}
// Index of the car occupying a connector that conflicts with exit x (-2 for a non-traffic body, -1 for none).
int weaveOccupant(int self, int x, const std::vector<Body>& B) const {
  const int keep = roomDbg;
  int who = -1;
  for (int c2 : paths[x].conflicts)
    if (occupiedConn(c2, B, self)) { who = roomDbg >= 0 ? roomDbg : -2; break; }
  roomDbg = keep;
  return who;
}
void exitWeaveHold(int self, DrvOut& o, const std::vector<Body>& B) const {
  const Car& c = cars[self];
  if (!exitWeaveOn || c.backLeft > 0 || o.acc <= -kPairBrake) return;
  const Path& P = paths[c.path];
  if (!P.ring) return;
  int feed = -1, L = -1; float dEntry = 0;
  if (P.conn) { feed = c.path; L = P.to; dEntry = P.len - c.s; }
  else if (c.nextConn >= 0 && paths[c.nextConn].ring) {
    feed = c.nextConn; L = paths[feed].to; dEntry = P.len - paths[feed].inTrim - c.s + paths[feed].len;
  } else if (c.nextConn >= 0 && !paths[c.nextConn].ring && c.prevConn >= 0 && paths[c.prevConn].ring &&
             paths[c.prevConn].to == c.path) {
    // On the link with the exit drawn: stand before the exit while its conflict stays occupied.
    const int x = c.nextConn;
    if (!weaveShort(c, c.prevConn, c.path, x)) return;
    const float dX = P.len - paths[x].inTrim - c.s;
    if (dX < 0) return;
    const int who = weaveOccupant(self, x, B);
    if (who == -1) return;
    const float a = sq(c.speed) / (2 * std::max(dX, 0.05f));
    if (a > kPairBrake) return;  // cannot stop before the exit: the stock checks decide
    o.acc = std::min(o.acc, c.speed > 0.05f ? -a : 0.0f);
    if (o.leader == -99 && who >= 0) { o.leader = who; o.gap = std::max(0.0f, dX); o.leaderV = 0; }
    return;
  }
  if (L < 0 || paths[L].conn || !paths[L].ring || c.speed <= kWeaveDraw || dEntry < 0) return;
  for (int x : paths[L].nexts) {
    if (paths[x].ring || paths[x].conflicts.empty() || !weaveShort(c, feed, L, x)) continue;
    const int who = weaveOccupant(self, x, B);
    if (who == -1) continue;
    if (who >= 0) {  // the occupant's tail leaves its connector before we reach the draw: nothing to give way to
      const Car& q = cars[who];
      if ((paths[q.path].len - q.s + q.hl) / std::max(q.speed, 1.0f) < dEntry / c.speed) continue;
    }
    const float a = (sq(c.speed) - sq(kWeaveDraw)) / (2 * std::max(dEntry, 0.05f));
    if (a > kPairBrake) return;  // too late to slow: the stock checks decide
    o.acc = std::min(o.acc, -a);
    if (o.leader == -99 && who >= 0) { o.leader = who; o.gap = dEntry; o.leaderV = 0; }
    return;
  }
}
