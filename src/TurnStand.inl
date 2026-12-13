// Turn stand handover (docs/TurnStand.md), included inside Motion's Impl.
// A car standing on a tight turning connector cannot finish its turn past the
// standing hands-free Cruiser (its swept turn meets the Cruiser's body), and
// the Cruiser yields to that connector because the car occupies it. The car's
// withdrawal (unlockBack) leaves it clear of the Cruiser's whole sweep and
// gives way for 4 s, but nothing tells the Cruiser it may use that gap, so the
// car rolls forward into the same stop again, for good. Hand the gap to the
// standing Cruiser only in that lock, only while the car stands clear of the
// Cruiser's whole predicted sweep by 0.4 m, and only while the car keeps
// giving way. The Cruiser's sweep, corridor and contact checks all still run.
uint32_t turnStandCar = 0;  // car that handed its connector to the standing Cruiser
bool turnStandClear(const Car& q) const {
  return !pilotSweep.empty() && pilotContact(mkObb(q.p, q.yaw, q.hl, q.hw), q.h, turnstand::kMargin) > 1e8f;
}
// The car still gives way to the Cruiser that the handover named.
bool turnStandHeld(const Car& q) const {
  return turnStandCar && q.id == turnStandCar &&
         turnstand::keep(!pilotSweep.empty(), q.yieldTo == kPlayerPass, q.giveWay, q.speed, q.backLeft > 0, turnStandClear(q));
}
// occupiedConn: the Cruiser does not count a car that handed it the gap.
bool turnStandYields(int i, int selfOwner) const { return selfOwner == int(cars.size()) && turnStandHeld(cars[i]); }
// autopilot, after the existing pass and handover rules: grant when the
// latest evaluation yields to the car's own occupied connector. True when o
// must be evaluated again.
bool turnStandPilot(const DrvOut& o) {
  if (turnStandCar) {
    bool live = false;
    for (const Car& q : cars) if (q.id == turnStandCar && turnStandHeld(q)) live = true;
    if (!live) turnStandCar = 0;
  }
  if (turnStandCar || !o.yielding || whyDbg < 100000 || whyDbg >= 200000) return false;
  const int k = roomDbg;
  if (k < 0 || k >= int(cars.size())) return false;
  Car& q = cars[k];
  if (q.path != whyDbg - 100000) return false;
  turnstand::Facts f;
  f.sweep = !pilotSweep.empty();
  f.speed = std::fabs(P.u);
  f.held = ap.held;
  f.waitsOnCar = ap.waitingFor == q.id;
  f.yieldsToCarConn = true;
  f.onConn = paths[q.path].conn;
  f.carSpeed = q.speed;
  f.backing = q.backLeft > 0;
  f.passing = q.passId != 0;
  f.waitsOnCruiser = q.waitingFor == kPlayerPass;
  f.settled = q.lat == q.latTarget && q.acc <= 0;
  f.stoodFor = q.stoppedFor;
  turnstand::Facts cheap = f;  // the two sweep tests last, only when all else holds
  cheap.turnBlocked = cheap.clearOfSweep = true;
  if (!turnstand::grant(cheap)) return false;
  f.turnBlocked = !sweepClear(k, P.p, P.yaw, HL, HW, 0.35f);
  f.clearOfSweep = turnStandClear(q);
  if (!turnstand::grant(f)) return false;
  turnStandCar = q.id;
  q.yieldTo = kPlayerPass;
  q.giveWay = std::max(q.giveWay, turnstand::kGiveWay);
  return true;
}
