// Merge pocket (docs/MergePocket.md), included inside Motion's Impl.
// A pass is kept while the passed car stays within 8 m and is not ahead
// (sideBy with passing set), so it outlives the manoeuvre: once the passer
// has gone by it still holds a pass on a car that is now behind it. While
// any pass is held the passer skips every other lock rule in sideLockCheck,
// and unlockBack and easeBack stand aside for it and for its partner. Seen
// on the Venezia junction at -2366,184 (V drive, seed 12345): car 1825 kept
// its pass on 1973, five metres behind it, and stood head-on with 1994,
// each the other's leader, for good.
// Drop such a pass only when the passed car's centre is behind the passer's
// tail and a different, stationary car holds the passer in a confirmed
// stopped wait (reciprocal leader or a wait cycle). The ordinary rules then
// pick who passes or withdraws, with all their sweeps unchanged.
bool stalePassBehind(int self, const Car& q, int k) const {
  const Car& c = cars[self];
  if (k < 0 || k >= int(cars.size()) || k == self || c.speed > 0.05f || c.idle < 4 || c.backLeft > 0) return false;
  const Car& o = cars[k];
  if (o.id == q.id || o.speed > 0.05f || o.idle < 4 || o.backLeft > 0 || o.passId == c.id) return false;
  if (dot(q.p - c.p, fwd2(c.yaw)) > -c.hl) return false;
  return o.leaderDbg == self || cycleLength(c.id) >= 2;
}
