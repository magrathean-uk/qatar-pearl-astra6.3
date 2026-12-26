// A stopped manoeuvre can retain a pass after the pass corridor has closed.
// Included in Motion::Impl. See tests/check-held-turns.sh for the three
// independent real-map replays. Nothing here chooses a route or a new lane.
static constexpr float kStaleTurnDelay = 15;

// A three-way wait on a tight two-way bend. The original passer is now
// waiting on the Cruiser. The other car may use the existing 15 cm traffic
// pass standard only after checking its entire line at 5 cm spacing.
bool returnStoppedPass(int self, const Car& q) const {
  const Car& c = cars[self];
  if (ap.held < kStaleTurnDelay || ap.waitingFor != c.id || c.waitingFor != q.id ||
      q.waitingFor != kPlayerPass || q.passId != c.id || c.passId || c.path == q.path ||
      paths[c.path].conn || paths[q.path].conn || c.lat != c.latTarget || q.lat != q.latTarget ||
      c.stoppedFor < 6 || q.stoppedFor < 6 || c.giveWay > 0 || q.giveWay > 0 ||
      dot(fwd2(c.yaw), fwd2(q.yaw)) > -0.8f || !inPilotWaitCycle(c.id)) return false;
  const Obb other = mkObb(q.p, q.yaw, q.hl, q.hw);
  return obbGap(mkObb(c.p, c.yaw, c.hl, c.hw), other) >= 0.25f &&
         sweepClear(self, q.p, q.yaw, q.hl, q.hw, 0.16f, 0.05f) &&
         sweepClear(self, P.p, P.yaw, HL, HW, 0.4f, 0.05f);
}

// A raw tangent can jump at the join between two straight spans. Follow the
// chord of the last 1.4 m travelled in reverse instead. The centre stays on
// the fitted lane. The chord is the same in planning and at 120 Hz.
std::tuple<V2, float, float> stoppedTurnPose(const Car& c, float s, float origin) const {
  Smp a = sampleAt(paths[c.path], s);
  Smp b = sampleAt(paths[c.path], std::min(origin, s + 1.4f));
  const float yaw = len(b.p - a.p) > 0.025f ? yawOf(b.p - a.p) : c.yaw;
  return {a.p, yaw, a.h};
}

bool stoppedTurnFree(int self, uint32_t partner, const Obb& me, float h, float margin) const {
  if (std::fabs(groundAt(me.c) - h) > 1.3f) return false;
  Obb safe = me; safe.hw += margin; safe.hl += margin;
  V2 n, cp; float d;
  if (partner != kPlayerPass && satObb(safe, mkObb(P.p,P.yaw,HL,HW),n,d)) return false;
  for (int j = 0; j < int(cars.size()); ++j) {
    const Car& q = cars[j];
    if (j == self || q.id == partner || std::fabs(q.h - h) > 1.3f || len(me.c - q.p) > 9) continue;
    if (satObb(safe, mkObb(q.p, q.yaw, q.hl, q.hw), n, d)) return false;
  }
  std::vector<int> ids;
  if (std::fabs(h) < 1.3f) {
    solidGrid.query(me.c, 4.0f, ids);
    for (int i : ids) if (satSeg(safe, solids[i], n, d)) return false;
  }
  parkGrid.query(me.c, 7.0f, ids);
  for (int i : ids)
    if (std::fabs(parkedPub[i].pose.p.y - h) <= 1.3f && satObb(safe, parkedObb[i], n, d)) return false;
  fixtureCandidates(safe, ids);
  for (int i : ids) if (fixtureHit(safe, fixtures[i], n, d, cp)) return false;
  return true;
}

// The original 0.30 m planning cushion cannot fit between two already
// stopped bodies. Keep it for everyone else. For the partner require a
// sustained opening, then the normal clearance for the rest of the path.
void stoppedTurnPlan(int self) {
  Car& c = cars[self];
  if (c.backLeft > 0 || c.creepLeft > 0 || c.passId || c.giveWay > 0 || c.stoppedFor < 6 ||
      c.speed > 0.05f || c.idle < 6 || !c.waitingFor || c.lat != 0 || c.latTarget != 0 ||
      ap.held < kStaleTurnDelay || std::fabs(P.u) > 0.05f || len(c.p-P.p) > 20) return;
  const bool pilot = c.waitingFor == kPlayerPass;
  int k = -1;
  Obb other = mkObb(P.p, P.yaw, HL, HW);
  if (pilot) {
    if (!paths[c.path].conn || ap.waitingFor != c.id || ap.passId || pilotSweep.empty() ||
        c.leaderDbg != -1 || ap.path < 0 || !paths[ap.path].conn) return;
  } else {
    if (paths[c.path].conn) return;
    for (int j=0; j<int(cars.size()); ++j) if (cars[j].id == c.waitingFor) k = j;
    if (k < 0) return;
    const Car& q = cars[k];
    if (!paths[q.path].conn || q.passId != c.id || q.waitingFor != c.id || q.idle < 6 ||
        q.stoppedFor < 6 || q.speed > 0.05f || q.backLeft > 0 || std::fabs(q.h-c.h) > 1.3f) return;
    other = mkObb(q.p, q.yaw, q.hl, q.hw);
  }
  const float initial = obbGap(mkObb(c.p, c.yaw, c.hl, c.hw), other);
  if (initial < (pilot ? 0.15f : 0.002f) || initial > 0.30f) return;
  float gap = initial, prevYaw = c.yaw;
  for (int i = 1; i <= (pilot ? 240 : 60); ++i) {
    const float x = i * 0.025f, s = c.s - x;
    if (s < 0.3f || (!pilot && c.prevConn>=0 && s < paths[c.prevConn].outTrim)) return;
    auto [p, yaw, h] = stoppedTurnPose(c, s, c.s);
    if (std::fabs(wrap(yaw-prevYaw)) > .025f) return;
    prevYaw = yaw;
    const Obb box = mkObb(p, yaw, c.hl, c.hw);
    const float g = obbGap(box, other);
    if (g < std::min(.30f, gap) - .0006f || g < initial - .0006f ||
        (i >= 8 && g < initial + .025f) || !stoppedTurnFree(self, c.waitingFor, box, h, .30f)) return;
    gap = g;
    if (i % 10 || gap < .45f) continue;
    if (pilot) {
      // Hold the final chord angle while stationary. The normal pilot
      // clearance check still runs as the driver approaches the gap.
      if (pilotContact(box,h,.4f) < 1e8f) continue;
    } else if (!sweepClear(k,p,yaw,c.hl,c.hw,.40f,.05f) || !forkClear(k,p,yaw,c.hl,c.hw,.40f,.05f)) continue;
    c.turnOrigin = c.s;
    c.backLeft = x; c.giveWay = 4; c.yieldTo = c.waitingFor;
    return;
  }
}

bool stoppedTurnStep(int self, const Obb& next, float h) const {
  const Car& c = cars[self];
  if (c.turnOrigin < 0 || !c.yieldTo) return false;
  const Obb here = mkObb(c.p,c.yaw,c.hl,c.hw);
  if (c.yieldTo == kPlayerPass) {
    const Obb player = mkObb(P.p,P.yaw,HL,HW);
    if (obbGap(next,player) < .14f || (std::fabs(P.u) > .05f && obbGap(next,player) < .3f)) return false;
  } else {
    for (const Car& q : cars) if (q.id == c.yieldTo) {
      const Obb body = mkObb(q.p,q.yaw,q.hl,q.hw);
      const float g = obbGap(next,body);
      if (g < .0015f || g < std::min(.10f,obbGap(here,body))-.0006f) return false;
    }
  }
  return stoppedTurnFree(self,c.yieldTo,next,h,.10f);
}
