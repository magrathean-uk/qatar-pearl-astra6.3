// Included inside Motion::Impl next to turnClipsPlayer (docs/TurnClash.md).
// turnClipsPlayer compares the braking car with the Cruiser holding its
// speed. The Cruiser brakes for a car closing on its corridor (brakeForTraffic)
// and can then stand in the turn it would have cleared at speed (G 3201 at
// 1384,379: car on short link 782 turned left over 7313 and hit the stopped
// Cruiser three times). Here the Cruiser may be anywhere between braking
// at once and holding speed, so the turn is refused when either can meet it.
bool turnClashPlayer(const Car& c) const {
  if (pilotSweep.empty() || P.u < 0.3f || c.nextConn < 0 || dot(fwd2(c.yaw), fwd2(P.yaw)) > -0.5f) return false;
  const float end = c.decT + (c.speed + 2.2f * c.decT) / kPairBrake + 0.3f;
  if (len(c.p - P.p) > 6 + (c.speed + P.u + 2.2f * c.decT) * end) return false;
  BrakingCar b(c);
  b.box.hl += 0.15f;
  b.box.hw += 0.15f;
  const float dt = std::min(0.025f, 0.4f / std::max(c.speed, P.u));
  const float blend = 1 - std::exp(-dt / 0.10f);
  return turnclash::clash(
      P.u, kPairBrake, end, dt, pilotSweep.size(),
      [&](float t, float step) { predictStop(b, c, step, t < c.decT ? c.acc : -kPairBrake, blend); },
      [&](std::size_t i) { return pilotSweep[i].d; },
      [&](std::size_t i) {
        const Footprint& a = pilotSweep[i];
        const V2 rel = a.box.c - b.box.c;
        if (dot(rel, rel) > 36.0f || std::fabs(a.h - b.h) > 1.3f) return false;
        V2 normal; float depth;
        return satObb(a.box, b.box, normal, depth);
      });
}
