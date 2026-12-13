// Merge grid: keep the exit of a slow car at the same junction open (docs/MergeGrid.md), included inside Motion::Impl.
// Lanes 471 and 472 (edge 313) and 1207 (edge 969) enter node 261 side by side; 1207 crosses 472 in its last metres
// and ends between 471 and 472, and the connector 6583 off 471 swings 9 degrees right towards 472. A car arriving on one
// approach kept rolling up to its 2 m standstill gap behind a car standing on the neighbouring approach and stopped
// inside that car's swept path. The standing car could then not go, the arriving car could not pass it either, and each
// waited on the other (key G seed 3201: 50 on 1207 against 2, 22, 14, 18, 104 on 471 in turn, the Cruiser held 44.6 s
// behind 46; key 2 seed 2011: 110 on 472 stopped in the sweep of 82 on 6583, 42.1 s).
// The arriving car gains nothing from those last metres: its own sweep is blocked by the standing body, so it has to
// stop before it anyway. mergeGridHold makes it stop where the other car's sweep still clears it, braking at no more
// than kMergeGridBrake. It applies only when all of these hold:
//  - the arriving car is on an approach lane (not a connector) and moves forward, is not backing, passing or giving way;
//  - the other car is slower than kMergeGridSlow, not backing, on a different lane or connector whose junction node is
//    the arriving car's next junction node, and not on the arriving car's own connector;
//  - the arriving car cannot pass the other body with the 0.4 m skew pass margin (sweepClear at kMergeGridPass fails;
//    the standing car often creeps back and forth by a few tenths, so the narrow 0.15 m test flips too late);
//  - the other car's sweep clears the arriving car where it is now by the standard 0.15 m pass margin, and would stop
//    clearing it within the arriving car's comfortable stopping reach along its own lane, early enough to stop short of
//    that pose at no more than kMergeGridBrake.
// mergeGridEnabled exists for the before/after replay in tests/MergeGridTest.cpp; it is always true in the app.
// It only lowers the acceleration (and names the other car as the leader when nothing else is), so every existing
// check (spacing, sweeps, red lights, pair braking, the per-step collision sweep) still applies on top. No ids, lanes,
// places or seeds appear in the rule; the comment above names the measured case only.
static constexpr float kMergeGridMargin = 0.15f;  // m: the standard pass margin of sweepClear
static constexpr float kMergeGridPass = 0.4f;    // m: the skew pass margin (sideLockCheck, clearPass)
static constexpr float kMergeGridSlow = 0.5f;     // m/s: the other car stands or is only starting off
static constexpr float kMergeGridBrake = 4.5f;    // m/s^2: never brake harder than this for the hold
static constexpr float kMergeGridSample = 0.1f;   // m between checked poses along the lane
bool mergeGridEnabled = true;
mutable int mergeGridHolds = 0;  // decisions where the hold lowered the acceleration (diagnostics)

int mergeGridNode(const Car& c) const {
  if (paths[c.path].conn) return paths[c.path].node;
  return c.nextConn >= 0 ? paths[c.nextConn].node : -1;
}

// Distance along the arriving car's own lane to the first pose inside the other car's sweep, -1 when none within reach.
float mergeGridLimit(int self, int k, float reach) const {
  const Car& c = cars[self];
  const Car& q = cars[k];
  const Path& lane = paths[c.path];
  const float step = meetingStep(q, c);
  if (!sweepClear(k, c.p, c.yaw, c.hl, c.hw, kMergeGridMargin, step)) return -1;  // already inside: leave it to the rest
  for (float d = kMergeGridSample; d <= reach + 1e-4f && c.s + d <= lane.len; d += kMergeGridSample) {
    Smp sm = sampleAt(lane, c.s + d);
    if (!sweepClear(k, sm.p + perp(sm.t) * c.lat, yawOf(sm.t), c.hl, c.hw, kMergeGridMargin, step)) return d;
  }
  return -1;
}

bool mergeGridHold(int self, DrvOut& o) const {
  bool held = false;
  if (mergeGridApply(self, o, held)) ++mergeGridHolds;
  return held;
}
bool mergeGridApply(int self, DrvOut& o, bool& held) const {
  const Car& c = cars[self];
  if (!mergeGridEnabled || paths[c.path].conn || c.nextConn < 0 || c.backLeft > 0 || c.passId || c.giveWay > 0 || c.speed <= 0) return false;
  const int node = mergeGridNode(c);
  const float reach = sq(c.speed) / (2 * kComfortBrake) + 1.0f;
  for (int k = 0; k < int(cars.size()); ++k) {
    const Car& q = cars[k];
    if (k == self || q.speed >= kMergeGridSlow || q.backLeft > 0 || q.path == c.path || q.path == c.nextConn ||
        mergeGridNode(q) != node || len(q.p - c.p) > 14 || std::fabs(q.h - c.h) > 1.3f || sweepClear(self, q, kMergeGridPass))
      continue;
    const float limit = mergeGridLimit(self, k, reach);
    if (limit < 0) continue;
    const float room = std::max(limit - kMergeGridSample, 0.0f);
    const float need = room > 1e-3f ? sq(c.speed) / (2 * room) : kPairBrake;
    if (need > kMergeGridBrake) continue;  // too late to stop smoothly short of it: unchanged behaviour
    if (-need < o.acc) {
      o.acc = -need;
      if (!o.yielding) { o.leader = k; o.gap = std::min(o.gap, room); o.leaderV = q.speed; }
    }
    held = true;
  }
  return held;
}
