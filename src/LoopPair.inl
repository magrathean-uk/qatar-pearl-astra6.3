// Loop pair: two opposing cars halted on the two lanes of a closed service loop (docs/LoopPair.md), included inside
// Motion::Impl after PlayerInterlock.inl. Called from sideLockCheck after the existing passes refused.
//
// Key 7, seed 12345, density 1, 120 Hz at 3ac1426: car 998 stood at the end of loop lane 2340 for its exit and car 911
// stood 7 m into the opposite lane 2341, 0.394 m apart, each the other's wait (cycle 2), from 772 s to the end.
// 998's exit turns away from 911, so driving on only opens their gap, but every pass test sweeps the current pose
// too: sweepClear(self, q, 0.4) failed on the first footprint because the bodies already stood 0.394 m apart.
// easeBack could not help: 911's sweep runs along 2341 past 998 at every withdrawal 910 and the Cruiser behind
// left room for, and 911 had no partner because 998's own sweep was clear of it.
//
// loopPairPass grants car self the pass over its partner k only when all of these hold:
//  - they wait on each other in a two-car cycle; both stand (speed <= 0.05) with no pass, withdrawal or give-way,
//    self is not yielding, self has stood more than 4 s and k more than 3 s (the skew-queue pass timings);
//  - they are on different lanes, within 8 m, and the real bodies are apart by more than 0.1 m (the per-step box);
//  - along self's own swept path (0.125 m steps) the real gap to k never shrinks while it is under the 0.4 m pass
//    margin, and once it reaches 0.4 m every later footprint stays outside k by 0.4 m;
//  - if k's sweep would open the gap in the same way, k goes instead when it holds no pass and has the lower id
//    (in the replay 911 stood holding a pass over 910 behind 998, so 998 takes its exit first).
// Every other body, the Cruiser and the per-step contact stop still apply to the passer: passId only ignores k.
// Hook (src/Motion.cpp, sideLockCheck): the grant after exitOverlapPass, and loopPairKeep in the pass-keeping loop.
bool loopPairOn = true;  // tests switch the rule off (ablation)

bool loopPairOpens(int self, const Car& q) const {
  const Car& c = cars[self];
  const Obb other = mkObb(q.p, q.yaw, q.hl, q.hw);
  float last = partnerGap(mkObb(c.p, c.yaw, c.hl, c.hw), other);
  if (last <= 0.1f) return false;
  std::vector<FS> fs; float dStop; int stopConn;
  walk(c.path, c.s, c.nextConn, c.lat, len(q.p - c.p) + c.hl + q.hl + 2.0f, 0.125f, false, 0, 0, fs, dStop, stopConn);
  if (fs.size() < 2) return false;
  bool opened = false;
  for (const FS& f : fs) {
    const float g = partnerGap(mkObb(f.p, yawOf(f.t), c.hl, c.hw), other);
    if (opened ? g < 0.4f : g < last - 1e-4f) return false;
    if (g >= 0.4f) opened = true;
    last = std::max(last, g);
  }
  return opened;
}

// Keeps a granted loop pair pass (sideLockCheck drops a pass once the cars are no longer side by side or head on,
// which these two never were) while the partner still stands within 8 m and the rest of the passer's sweep still
// only opens the gap.
bool loopPairKeep(int self, const Car& q) const {
  return loopPairOn && q.speed <= 0.05f && q.backLeft <= 0 && q.waitingFor == cars[self].id &&
         len(q.p - cars[self].p) < 8 && loopPairOpens(self, q);
}

bool loopPairPass(int self, int k, const DrvOut& o) const {
  if (!loopPairOn || k < 0 || k >= int(cars.size()) || k == self) return false;
  const Car& c = cars[self]; const Car& q = cars[k];
  if (o.yielding || c.waitingFor != q.id || q.waitingFor != c.id || cycleLength(c.id) != 2) return false;
  if (c.speed > 0.05f || q.speed > 0.05f || c.idle <= 4 || q.idle <= 3 || c.passId || q.passId == c.id || c.backLeft > 0 ||
      q.backLeft > 0 || c.giveWay > 0 || q.giveWay > 0 || c.path == q.path || len(q.p - c.p) >= 8) return false;
  // One driver in charge: the one whose sweep opens the gap; if both do, a partner already holding a pass over a third
  // car (and standing) leaves the gap to self, otherwise the lower id goes.
  return loopPairOpens(self, q) && (q.passId || c.id < q.id || !loopPairOpens(k, c));
}
