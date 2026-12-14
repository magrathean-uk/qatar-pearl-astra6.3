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
// Committed hold (hysteresis). Once a hold has acted for a pair, it stays with that pair while it is refreshed by every
// decision: the other car may pull away up to kMergeGridSlowHold and still count as starting off from the standstill it
// was held for, and a coarser or creeping sweep that would need more than kMergeGridBrake keeps braking at the cap
// instead of dropping the hold. It ends when the turn is clear (no sweep within reach, or the arriving car can pass),
// when the other car leaves the junction, after kMergeGridLive without a refresh, or after kMergeGridMaxHold.
static constexpr float kMergeGridSlowHold = 2.0f;  // m/s: committed pair, other car still pulling away
static constexpr float kMergeGridLive = 0.3f;      // s: a commit not refreshed for this long is stale
static constexpr float kMergeGridMaxHold = 12.0f;  // s: liveness cap of one commit
static constexpr float kMergeGridEdge = 0.05f;     // m: stop this far short of the refined sweep edge
// Convergence (eligibility): only a junction node where approaches from two roads converge, the measured class. Two
// approach lanes of different edges end side by side (end headings within kMergeGridAngle, ends between kMergeGridLand
// and kMergeGridAdjacent lane spacings apart) and the last kMergeGridTail m of their centrelines cross: one route crosses
// the other and lands between adjacent lanes (node 261: 1207 crosses 472 and ends between 471 and 472). At such a node a
// pair of approaches is eligible when they are side by side (same angle and adjacency bounds). Ordinary multi-lane
// junctions of one road, Y merges that meet at one point, and crossing traffic are left alone.
static constexpr float kMergeGridAngle = 0.6f;     // rad between approach end headings
static constexpr float kMergeGridTail = 12.0f;     // m of each approach lane checked for the crossing
static constexpr float kMergeGridLand = 0.25f;     // of the lane spacing: lands beside, not on the same point
static constexpr float kMergeGridAdjacent = 1.2f;  // of the lane spacing: adjacent lanes
bool mergeGridEnabled = true;
mutable int mergeGridHolds = 0;  // decisions where the hold lowered the acceleration of a moving car (diagnostics)
struct MergeGridShape { float angle = 0, ends = 0, spacing = 0; bool crosses = false, beside = false; };
struct MergeGridCommit { uint32_t self = 0, other = 0; int lane = -1, node = -1; float since = 0, last = -1; uint32_t ids = 0; };
mutable std::vector<MergeGridCommit> mergeGridCommits;
mutable std::vector<std::pair<int, bool>> mergeGridNodes;  // cache: node, converges

int mergeGridNode(const Car& c) const {
  if (paths[c.path].conn) return paths[c.path].node;
  return c.nextConn >= 0 ? paths[c.nextConn].node : -1;
}

// Static shape of two approach lanes into one node.
MergeGridShape mergeGridShape(int laneA, int laneB) const {
  MergeGridShape g;
  if (laneA < 0 || laneB < 0 || laneA == laneB || paths[laneA].conn || paths[laneB].conn) return g;
  const Path& A = paths[laneA];
  const Path& B = paths[laneB];
  const Smp ea = sampleAt(A, A.len), eb = sampleAt(B, B.len);
  g.angle = std::fabs(wrap(yawOf(ea.t) - yawOf(eb.t)));
  g.ends = len(ea.p - eb.p);
  g.spacing = laneHalf(A) + laneHalf(B);
  g.beside = g.angle <= kMergeGridAngle && g.ends <= kMergeGridAdjacent * g.spacing;
  auto tail = [&](const Path& P) {
    std::vector<V2> r;
    for (float s = std::max(0.0f, P.len - kMergeGridTail); s < P.len; s += 0.5f) r.push_back(sampleAt(P, s).p);
    r.push_back(sampleAt(P, P.len).p);
    return r;
  };
  const std::vector<V2> ta = tail(A), tb = tail(B);
  for (size_t i = 0; i + 1 < ta.size() && !g.crosses; ++i)
    for (size_t j = 0; j + 1 < tb.size() && !g.crosses; ++j) {
      const V2 r = ta[i + 1] - ta[i], s = tb[j + 1] - tb[j], d = tb[j] - ta[i];
      const float den = cross(r, s);
      if (std::fabs(den) < 1e-9f) continue;
      const float t = cross(d, s) / den, u = cross(d, r) / den;
      g.crosses = t >= 0 && t <= 1 && u >= 0 && u <= 1;
    }
  return g;
}
bool mergeGridConvergent(int node) const {
  for (const auto& [n, v] : mergeGridNodes) if (n == node) return v;
  std::vector<int> lanes;
  for (const Path& p : paths)
    if (p.conn && p.node == node && std::find(lanes.begin(), lanes.end(), p.from) == lanes.end()) lanes.push_back(p.from);
  bool v = false;
  for (size_t i = 0; i < lanes.size() && !v; ++i)
    for (size_t j = i + 1; j < lanes.size() && !v; ++j) {
      if (paths[lanes[i]].edge == paths[lanes[j]].edge) continue;
      const MergeGridShape g = mergeGridShape(lanes[i], lanes[j]);
      v = g.beside && g.crosses && g.ends >= kMergeGridLand * g.spacing;
    }
  mergeGridNodes.emplace_back(node, v);
  return v;
}
bool mergeGridConverges(const Car& c, const Car& q, int node) const {
  if (!mergeGridConvergent(node)) return false;
  const int qLane = paths[q.path].conn ? paths[q.path].from : q.path;
  return mergeGridShape(c.path, qLane).beside;
}

// Distance along the arriving car's own lane to the first pose inside the other car's sweep, -1 when none within reach.
// The first blocked sample is refined by bisection, so the edge is known to about 1 cm instead of one sample.
float mergeGridLimit(int self, int k, float reach) const { return mergeGridEdge(self, k, reach, kMergeGridMargin); }
// The same at any margin; -1 also when already inside at that margin.
float mergeGridEdge(int self, int k, float reach, float margin) const {
  const Car& c = cars[self];
  const Car& q = cars[k];
  const float step = meetingStep(q, c), end = paths[c.path].len;
  auto clear = [&](float d) {
    Smp sm = sampleAt(paths[c.path], c.s + d);
    return sweepClear(k, sm.p + perp(sm.t) * c.lat, yawOf(sm.t), c.hl, c.hw, margin, step);
  };
  if (!sweepClear(k, c.p, c.yaw, c.hl, c.hw, margin, step)) return -1;  // already inside: leave it to the rest
  for (float d = kMergeGridSample; d <= reach + 1e-4f && c.s + d <= end; d += kMergeGridSample) {
    if (clear(d)) continue;
    float lo = d - kMergeGridSample, hi = d;
    for (int i = 0; i < 3; ++i) { const float mid = 0.5f * (lo + hi); (clear(mid) ? lo : hi) = mid; }
    return hi;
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
  // Commits: drop stale ones (not refreshed, too old, a clock behind, or ids restarted by a reset), find this car's.
  std::erase_if(mergeGridCommits, [&](const MergeGridCommit& r) {
    return r.last > simTime || simTime - r.last > kMergeGridLive || simTime - r.since > kMergeGridMaxHold || nextId < r.ids;
  });
  if (!mergeGridEnabled || paths[c.path].conn || c.nextConn < 0 || c.backLeft > 0 || c.passId || c.giveWay > 0 || c.speed < 0) return false;
  const int node = mergeGridNode(c);
  MergeGridCommit* mine = nullptr;
  for (MergeGridCommit& r : mergeGridCommits)
    if (r.self == c.id && r.lane == c.path && r.node == node && r.last < simTime) mine = &r;
  if (c.speed <= 0 && !mine) return false;
  const float reach = sq(c.speed) / (2 * kComfortBrake) + 1.0f;
  int chosen = -1;
  bool lowered = false;
  for (int k = 0; k < int(cars.size()); ++k) {
    const Car& q = cars[k];
    const bool committed = mine && q.id == mine->other;
    if (k == self || q.speed >= (committed ? kMergeGridSlowHold : kMergeGridSlow) || q.backLeft > 0 || q.path == c.path ||
        q.path == c.nextConn || mergeGridNode(q) != node || len(q.p - c.p) > 14 || std::fabs(q.h - c.h) > 1.3f ||
        !mergeGridConverges(c, q, node) || sweepClear(self, q, kMergeGridPass))
      continue;
    const float limit = mergeGridLimit(self, k, reach);
    if (limit < 0) continue;
    const float room = std::max(limit - kMergeGridEdge, 0.0f);
    auto brake = [&](float r) { return r > 1e-3f ? sq(c.speed) / (2 * r) : (c.speed > 0 ? kPairBrake : 0.0f); };
    float need = brake(room);
    if (need > kMergeGridBrake && !committed) continue;  // too late to stop smoothly short of it: unchanged behaviour
    // Aim for the skew pass edge (0.4 m) where the cap allows: the waiting car's sweep moves towards the arriving lane
    // as it pulls away along a connector that swings across, and stopping on the 0.15 m edge made it yield again.
    // Only for a waiting car already on its connector (its turn under way); one still on its approach lane keeps the 0.15 m edge.
    if (paths[q.path].conn) {
      const float wide = mergeGridEdge(self, k, reach, kMergeGridPass);
      need = std::max(need, std::min(wide < 0 ? kMergeGridBrake : brake(std::max(wide - kMergeGridEdge, 0.0f)), kMergeGridBrake));
    }
    // Committed: keep braking at the cap rather than release towards the sweep when the sampled edge steps closer.
    need = std::min(need, kMergeGridBrake);
    if (-need < o.acc) {
      o.acc = -need;
      lowered = c.speed > 0;  // a standing car held still is not braking
      if (!o.yielding) { o.leader = k; o.gap = std::min(o.gap, room); o.leaderV = q.speed; }
    }
    if (chosen < 0 || committed) chosen = k;
    held = true;
  }
  if (held) {
    const uint32_t other = cars[chosen].id;
    if (mine && mine->other == other) mine->last = simTime;
    else {
      std::erase_if(mergeGridCommits, [&](const MergeGridCommit& r) { return r.self == c.id; });
      mergeGridCommits.push_back({c.id, other, c.path, node, simTime, simTime, nextId});
    }
  }
  return lowered;
}
