// Connector pair: the opening reverse step of a two-car lock at a connector (docs/ConnectorPair.md), included inside
// Motion::Impl after ExitWeave.inl. Key 1, seed 3201, ~1371 s, node 1412 (~-1680,-200): 1616 turning off lane 2641 on
// connector 11058 towards side road 2521 swings its rear across the end of lane 2640, where 1569 stands 1.3 m short of
// its own straight connector 11060. Each holds the other as leader (0.001 m apart); queues on both lanes, the Cruiser
// included, stand behind them for good. unlockBack picks 1569 to back (its lane is empty behind it), but backRoom
// refuses the first 0.25 m pose: every reverse pose is inflated by the 0.3 m planning cushion and 1616 already stands
// inside it, even though backing only opens the real gap. The per-step 0.1 m reverse box refuses the same way.
// reverseClear already allows exactly this for the Cruiser (first 0.5 m while the gap grows); PartnerGap allows it for
// easeBack's head when the real gap already exceeds 0.1 m. This extends it to unlockBack's own retreat, only when:
//  - self and its partner wait on each other (two-car cycle), both stand, neither backs or passes, both idle >= 4 s,
//    and exactly one of them is on a connector (lane-to-lane belongs elsewhere; connector-to-connector, as at the
//    Floresta exit weave, keeps its stock behaviour, which check-exitweave pins);
//  - the real gap to the partner grows at every 0.05 m sample of the reverse path up to the pose (never level);
//  - for a planned pose, it lies within the first 0.5 m;
//  - every other car and the Cruiser stay outside the full cushion of the check, and the pose's ground matches.
// Nothing else changes: sweptBlocker, every other body's cushion, poses past 0.5 m and the rest of backRoom stay.
bool connectorPairOn = true;  // test seam: false gives the stock behaviour exactly
static constexpr float kPairOpening = 0.5f;  // m of planned reverse path where the partner's cushion may be entered
static constexpr float kPairSample = 0.05f;  // m between checked poses
static constexpr float kPairGrow = 1e-4f;    // m the gap must gain per sample, above float noise

int connectorPartner(int self) const {
  const Car& c = cars[self];
  if (c.speed > 0.05f || c.passId || c.idle < 4.0f || !c.waitingFor) return -1;
  for (int k = 0; k < int(cars.size()); ++k) {
    const Car& q = cars[k];
    if (k == self || q.id != c.waitingFor) continue;
    if (q.waitingFor != c.id || q.speed > 0.05f || q.idle < 4.0f || q.passId || q.backLeft > 0) return -1;
    if (paths[c.path].conn == paths[q.path].conn) return -1;  // exactly one on a connector
    return k;
  }
  return -1;
}
// True when self's reverse pose x (from where it stands now) only opens the gap to its lock partner and keeps every
// other body outside the given cushion. planned: a backRoom pose (bounded to the first 0.5 m).
bool connectorPairStep(int self, float x, float cushion, bool planned) const {
  if (!connectorPairOn || x <= 0 || (planned && x > kPairOpening + 1e-4f)) return false;
  const int k = connectorPartner(self);
  if (k < 0) return false;
  const Car& c = cars[self];
  const Car& q = cars[k];
  const Obb qb = mkObb(q.p, q.yaw, q.hl, q.hw);
  float prev = partnerGap(mkObb(c.p, c.yaw, c.hl, c.hw), qb);
  for (float d = std::min(kPairSample, x);; d = std::min(d + kPairSample, x)) {
    auto [p, yaw, h] = backPose(c, d);
    const float g = partnerGap(mkObb(p, yaw, c.hl, c.hw), qb);
    if (g < prev + kPairGrow * std::min(1.0f, d / kPairSample)) return false;
    prev = g;
    if (d >= x) break;
  }
  auto [p, yaw, h] = backPose(c, x);
  const Obb me = mkObb(p, yaw, c.hl + cushion, c.hw + cushion);
  V2 n; float depth;
  if (std::fabs(groundAt(me.c) - h) > 1.3f) return false;
  for (int j = 0; j < int(cars.size()); ++j) {
    if (j == self || j == k) continue;
    const Car& o = cars[j];
    if (std::fabs(o.p.x - me.c.x) > 9 || std::fabs(o.p.z - me.c.z) > 9 || std::fabs(o.h - h) > 1.3f) continue;
    if (satObb(me, mkObb(o.p, o.yaw, o.hl, o.hw), n, depth)) return false;
  }
  return !satObb(me, mkObb(P.p, P.yaw, HL, HW), n, depth);
}
