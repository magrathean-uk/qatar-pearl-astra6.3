// Included inside Motion::Impl. A has a pass on B, B on C, yet A is
// blocked by C. The ordinary transfer never runs while B keeps its
// existing pass. Let B finish first if its turn clears both neighbours.
bool transferTriplePass(int self, int leader, const Car& tail) {
  Car& c = cars[self];
  if (leader < 0 || leader >= int(cars.size()) || c.idle < 4 || c.giveWay > 0) return false;
  Car& q = cars[leader];
  if (q.passId != c.id || c.waitingFor != q.id || q.waitingFor != tail.id ||
      tail.waitingFor != c.id || tail.passId || q.giveWay > 0 || tail.yieldTo) return false;

  const int node = paths[c.path].node;
  auto settled = [this, node](const Car& car) {
    const Path& p = paths[car.path];
    return p.conn && p.node == node && !car.yielding && car.speed == 0 && car.acc <= 0 &&
           car.backLeft <= 0 && car.lat == car.latTarget;
  };
  if (!settled(c) || !settled(q) || !settled(tail) || c.path == q.path || c.path == tail.path ||
      q.path == tail.path || cycleLength(c.id) != 3 || !sideBy(c.p, c.yaw, c.hl, q.p, false)) return false;

  // Require a physical obstruction for the current passer. The new
  // passer keeps the corridor's 25 cm cushion and relinquishes its old
  // pass entirely. Car following, pair braking and step sweeps still run.
  if (sweepClear(leader, tail, 0) || !clearPass(self, tail) || !sweepClear(self, q, 0.25f) ||
      !forkClear(self, q.p, q.yaw, q.hl, q.hw, 0.25f, 0.125f)) return false;
  q.passId = 0;
  q.giveWay = 4;
  c.passId = q.id;
  return true;
}
