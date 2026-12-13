// Shoulder lock reverse step (docs/ShoulderLock.md), included inside Motion's Impl.
// unlockBack can plan a withdrawal for a car stopped on its connector beside
// the standing hands-free Cruiser (the end pose clears the Cruiser's sweep by
// 0.4 m), yet the per-step reverse check's 0.1 m box already meets the
// Cruiser where the two stand, so the first step is refused and the plan is
// remade and refused for good (key 5, seed 3201, 1491 s). Let a step through
// only when the Cruiser is the one body in the box, the pair hold each other,
// the Cruiser stands, and the step leaves the bodies apart and no closer than
// now. The per-step swept check against every car still runs after this.
static shoulderlock::Box shoulderBox(const Obb& o) { return {o.c.x, o.c.z, o.f.x, o.f.z, o.r.x, o.r.z, o.hl, o.hw}; }
bool shoulderBackStep(int self, V2 next, float yaw, float h) const {
  const Car& c = cars[self];
  shoulderlock::Facts f;
  f.sweep = !pilotSweep.empty();
  f.speed = std::fabs(P.u);
  f.waitsOnCar = ap.waitingFor == c.id;
  f.onConn = paths[c.path].conn;
  f.waitsOnCruiser = c.waitingFor == kPlayerPass;
  if (!shoulderlock::candidate(f)) return false;
  f.alongside = sideBy(c.p, c.yaw, c.hl, P.p, false) || headOn(c.p, c.yaw, c.hl, P.p, P.yaw, false);
  const Obb box = mkObb(next, yaw, c.hl + 0.1f, c.hw + 0.1f);
  V2 n; float depth;
  for (size_t j = 0; j < cars.size() && !f.otherInBox; ++j)
    if (int(j) != self && std::fabs(cars[j].h - h) <= 1.3f &&
        satObb(box, mkObb(cars[j].p, cars[j].yaw, cars[j].hl, cars[j].hw), n, depth))
      f.otherInBox = true;
  const shoulderlock::Box pilot = shoulderBox(mkObb(P.p, P.yaw, HL, HW));
  f.gapNow = shoulderlock::gap(shoulderBox(mkObb(c.p, c.yaw, c.hl, c.hw)), pilot);
  f.gapAfter = shoulderlock::gap(shoulderBox(mkObb(next, yaw, c.hl, c.hw)), pilot);
  return shoulderlock::step(f);
}
