// Included inside Motion::Impl (docs/ExitOverlap.md). Two drivers from
// neighbouring approach lanes can come to rest on adjacent connectors of one
// node, headed the same way, each holding the other as its leader: a slow car
// angles across from its lane while a faster neighbour brakes beside it. If
// they stop closer than every planning cushion (pass 0.15 m, withdrawal plan
// 0.3 m, the reverse step's 0.1 m box, which grows to about 0.14 m at that
// angle), no pass or withdrawal is ever accepted and both queues stand for
// good. Let the one driver whose own path runs past the other go first, but
// only if no sampled pose along that path comes closer to the stationary
// partner than the two already stand (2 cm sampling allowance) or under 5 cm.
// The partner still waits on the passer, and the passer's per-step swept
// check against every body still decides each movement.
static constexpr float kExitFloor = 0.05f;    // nearest sampled pose (m)
static constexpr float kExitCushion = 0.15f;  // the ordinary pass margin (m)
static constexpr float kExitSample = 0.05f;   // sampling step and allowance base (m)

// Signed separation of two rectangles: the largest gap on their four axes.
static float exitGap(const Obb& a, const Obb& b) {
  float best = -1e9f;
  for (V2 axis : {a.f, a.r, b.f, b.r}) {
    float ra = a.hl * std::fabs(dot(a.f, axis)) + a.hw * std::fabs(dot(a.r, axis));
    float rb = b.hl * std::fabs(dot(b.f, axis)) + b.hw * std::fabs(dot(b.r, axis));
    best = std::max(best, std::fabs(dot(b.c - a.c, axis)) - ra - rb);
  }
  return best;
}

// The partner's connector: the one it stands on, or, still on its approach
// lane, the one it has chosen at the end of that lane (-1 for neither).
int exitConnOf(const Car& q) const {
  if (paths[q.path].conn) return q.path;
  const int n = q.nextConn;
  return n >= 0 && n < int(paths.size()) && paths[n].conn && paths[n].from == q.path ? n : -1;
}

// The scope: a settled mutual hold between two connectors of one node
// entered from different lanes, headings within about 45 degrees.
bool exitOverlapPair(int self, int k) const {
  if (k < 0 || k >= int(cars.size()) || self < 0 || self >= int(cars.size()) || k == self) return false;
  const Car& c = cars[self];
  const Car& q = cars[k];
  const Path& mine = paths[c.path];
  const Path& other = paths[q.path];
  if (!mine.conn || !other.conn || mine.ring || other.ring || mine.node != other.node || mine.from == other.from)
    return false;
  return c.leaderDbg == k && q.leaderDbg == self && c.speed < 0.05f && q.speed < 0.05f && c.idle > 4 &&
         q.idle > 4 && !q.passId && q.backLeft <= 0 && c.backLeft <= 0 && c.lat == c.latTarget &&
         q.lat == q.latTarget && std::fabs(c.h - q.h) <= 1.3f && dot(fwd2(c.yaw), fwd2(q.yaw)) > 0.7f;
}

// sideLockCheck, after the ordinary pass rules refused: may c pass k?
bool exitOverlapPass(int self, int k) const {
  if (!exitOverlapPair(self, k)) return false;
  const Car& c = cars[self];
  const Car& q = cars[k];
  const Obb other = mkObb(q.p, q.yaw, q.hl, q.hw);
  const float rest = exitGap(mkObb(c.p, c.yaw, c.hl, c.hw), other);
  if (rest < kExitFloor || rest >= kExitCushion) return false;
  const float floor = std::max(kExitFloor, rest - 0.4f * kExitSample);
  std::vector<FS> fs; float dStop; int stopConn;
  walk(c.path, c.s, c.nextConn, c.lat, len(q.p - c.p) + c.hl + q.hl + 2.0f, kExitSample, false, 0, 0, fs, dStop,
       stopConn);
  for (const FS& f : fs)
    if (exitGap(mkObb(f.p, yawOf(f.t), c.hl, c.hw), other) < floor) return false;
  return true;
}

// The approach case (docs/ExitOverlap.md). A driver on its connector can be
// planned a withdrawal that clears its partner, still on the neighbouring
// approach lane, yet the per-step reverse check's 0.1 m box already meets
// that partner where the two stand. Let a step through only when the partner
// is the one body in the box, the pair hold each other, the partner stands
// still, and the step leaves the bodies apart and no closer than now.
bool exitBackStep(int self, V2 next, float yaw, float h) const {
  const Car& c = cars[self];
  if (!paths[c.path].conn || c.leaderDbg < 0 || c.leaderDbg >= int(cars.size()) || c.leaderDbg == self) return false;
  const int k = c.leaderDbg;
  const Car& q = cars[k];
  const int oc = exitConnOf(q);
  if (paths[q.path].conn || oc < 0 || paths[oc].node != paths[c.path].node || paths[oc].from == paths[c.path].from ||
      q.leaderDbg != self || q.speed > 0.0f || q.backLeft > 0 || std::fabs(q.h - h) > 1.3f)
    return false;
  const Obb box = mkObb(next, yaw, c.hl + 0.1f, c.hw + 0.1f);
  V2 n; float depth;
  for (size_t j = 0; j < cars.size(); ++j)
    if (int(j) != self && int(j) != k && std::fabs(cars[j].h - h) <= 1.3f &&
        satObb(box, mkObb(cars[j].p, cars[j].yaw, cars[j].hl, cars[j].hw), n, depth))
      return false;
  if (satObb(box, mkObb(P.p, P.yaw, HL, HW), n, depth)) return false;
  const Obb other = mkObb(q.p, q.yaw, q.hl, q.hw);
  const float after = exitGap(mkObb(next, yaw, c.hl, c.hw), other);
  return after > 0 && after >= exitGap(mkObb(c.p, c.yaw, c.hl, c.hw), other) - 1e-4f;  // float noise
}
