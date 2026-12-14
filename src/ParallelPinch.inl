// Parallel pinch: an advance warning before a short link whose turn merges beside a slower car (docs/ParallelPinch.md),
// included inside Motion::Impl and called from stepTraffic right after brakeForPair.
// Two connectors from different approaches can join the same exit lane. A car on the short lane before such a node
// draws its turn only on entering that lane, which can leave less road than its stopping distance (key 8, seed
// 12345, 494.8 s: 666 entered its 11.9 m left turn at 10.5 m/s, 5.3 m after the draw, braked fully and stood 3 mm
// from 667, which had stopped on the joining right turn; both then waited on each other for good).
// parallelPinch looks one link ahead. It acts only when all of these hold:
//  - the car is on a connector into lane L, or on a lane about to enter one, and is not reversing or passing;
//  - one of L's connectors X joins a conflicting connector Y with the same exit lane (Y does not start on L);
//  - a car q stands or moves forward on Y, on the same deck, and the footprint where q would stop under the pair
//    brake (speed squared over twice kPairBrake, as LanePinch projects it) lies within 0.3 m of some pose along X;
//  - after the draw on L and one decision reserve, kPairBrake could not stop the car short of that pose at the speed
//    it will carry onto L, and holding that entry speed needs at least kComfortBrake now.
// Then the car brakes just enough to enter L at the speed from which it can still stop for q: the deceleration is
// (v^2 - vAllow^2) / (2 d), never above kPairBrake, so it starts at the comfort rate and stays progressive. Nothing
// else changes: no route, draw, priority, pass, withdrawal, release check or collision sweep.
static constexpr float kPinchClear = 0.3f;     // m, the withdrawal planning cushion LanePinch also keeps
static constexpr float kPinchReserve = 0.11f;  // s, longest decision interval plus sampling (forecastOverlap)
static constexpr float kPinchStep = 0.25f;     // m between checked poses along X

void parallelPinch(int self, DrvOut& o) const {
#ifdef PP_BASELINE
  (void)self; (void)o; return;
#else
  const Car& c = cars[self];
  if (c.backLeft > 0 || c.passId || c.speed < 1.0f || o.acc <= -kPairBrake) return;
  // The connector into L: the one the car is on, or the one it enters at the end of its lane.
  const Path& here = paths[c.path];
  const bool on = here.conn;
  if (!on && c.nextConn < 0) return;
  const Path& k = on ? here : paths[c.nextConn];
  if (here.ring || !k.conn || k.ring || k.to < 0) return;
  const Path& lane = paths[k.to];
  if (lane.conn || lane.ring) return;
  // Distance to the start of L, where the turn is drawn.
  const float d = on ? k.len - c.s : here.len - k.inTrim - c.s + k.len;
  if (d <= 0.05f) return;
  float need = 0;
  for (int xi : lane.nexts) {
    const Path& x = paths[xi];
    if (!x.conn || x.ring || x.to < 0) continue;
    const float onLane = lane.len - x.inTrim - k.outTrim;  // road on L between the draw and X
    if (onLane < 0) continue;
    for (int yi : x.conflicts) {
      const Path& y = paths[yi];
      if (!y.conn || y.ring || y.to != x.to || y.from == k.to) continue;
      for (const Car& q : cars) {
        if (q.id == c.id || q.path != yi || q.backLeft > 0 || std::fabs(q.h - c.h) > 1.3f) continue;
        const float stop = std::min(y.len, q.s + sq(q.speed) / (2 * kPairBrake));
        const Smp at = sampleAt(y, stop);
        const Obb settled{at.p + perp(at.t) * q.lat, at.t, perp(at.t), q.hl, q.hw};
        float pinch = -1;
        for (float s = 0; s <= x.len; s += kPinchStep) {
          const Smp m = sampleAt(x, s);
          if (std::fabs(m.h - c.h) > 1.3f) break;
          if (partnerGap(Obb{m.p + perp(m.t) * c.lat, m.t, perp(m.t), c.hl, c.hw}, settled) < kPinchClear) { pinch = s; break; }
        }
        if (pinch < 0) continue;
        // Highest entry speed onto L from which a reserve plus kPairBrake still stops short of the pinch.
        const float br = kPairBrake * kPinchReserve;
        const float room = onLane + pinch;
        const float vAllow = std::max(0.0f, -br + std::sqrt(br * br + 2 * kPairBrake * room));
        if (c.speed <= vAllow) continue;
        need = std::max(need, (sq(c.speed) - sq(vAllow)) / (2 * d));
      }
    }
  }
  if (need < kComfortBrake) return;
  o.acc = std::min(o.acc, -std::min(need, kPairBrake));
#endif
}
