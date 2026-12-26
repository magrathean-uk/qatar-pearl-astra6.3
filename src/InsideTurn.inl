// Inside chooseClearTurn's stopping distance, an exit can cut across
// the Cruiser circulating alongside even if the two curves never meet.
bool insideTurnClash(const Car& c) const {
  if (pilotSweep.empty() || P.u < 0.3f || ap.path < 0 || !paths[c.path].ring ||
      paths[c.nextConn].ring) return false;
  const int through = paths[ap.path].conn ? ap.path : ap.next;
  if (through < 0 || !paths[through].ring) return false;
  const auto& arc = paths[through];
  // On a short link the player can still be on the arc into this
  // pair of lanes when the inside driver has to commit to an exit.
  const bool arriving = arc.node != paths[c.nextConn].node;
  const Path& outer = paths[arriving ? arc.to : arc.from];
  const Path& inner = paths[c.path];
  if (arriving && outer.len - arc.outTrim > 2 * c.hl) return false;
  if (outer.edge != inner.edge || outer.laneIdx <= inner.laneIdx ||
      !sideBy(c.p, c.yaw, c.hl, P.p, false)) return false;

  // The Cruiser may brake when the turning nose reaches its corridor.
  // Compare simultaneous poses from full braking up to held speed,
  // retaining the same 25 cm around the Cruiser as collide().
  BrakingCar b(c);
  const float dt = std::min(0.025f, 0.4f / std::max(c.speed, P.u));
  const float blend = 1 - std::exp(-dt / 0.10f);
  const float end = c.decT + (c.speed + 2.2f * c.decT) / kPairBrake + 0.3f;
  return turnclash::clash(
      P.u, kPairBrake, end, dt, pilotSweep.size(),
      [&](float t, float step) { predictStop(b, c, step, t < c.decT ? c.acc : -kPairBrake, blend); },
      [&](size_t i) { return pilotSweep[i].d; },
      [&](size_t i) {
        const Footprint& a = pilotSweep[i];
        if (std::fabs(a.h - b.h) > 1.3f) return false;
        Obb box = a.box;
        box.hl += 0.25f; box.hw += 0.25f;
        V2 n; float depth;
        return satObb(box, b.box, n, depth);
      });
}
