// Bend relief: close-up of a queued car whose tail stands in an opposing driver's turn (docs/BendRelief.md).
// Included inside Motion::Impl. Key V, seed 3201 at 3ac1426 (t898..1520): 1162 waits on 5032 for its bend while
// 1173 and then 1161 on the opposite lane 5031 sit in its swept body. easeBack backs 1173 alone 11 m; 1162 then
// waits on 1161, whose body its real sweep passes at 0.26 m. Backing 1161 only makes that worse (0.21 m at 2 m
// back), so 1173 rolls forward again and the queue reforms every 28 s. 1161 stands 2.02 m behind its own leader;
// 1.0 m forward its gap to 1162's sweep is 0.62 m.
// bendReliefPlan gives such a car a short checked crawl forward along its own lane, the smallest 0.25 m multiple
// (at most 1.5 m) that takes it out of the waiting driver's sweep. It is planned only when all of these hold:
//  - the car stands (<= 0.05 m/s) for 4 s, is not backing, creeping, passing or giving way, and is on a lane;
//  - another standing driver (idle >= 1 s, not on this lane or entering or leaving it) waits on it inside a
//    standing wait cycle, and that driver's sweep is blocked by the car now (the 0.35 m test easeBack uses);
//  - at the end pose that driver's sweep clears the car with the 0.4 m withdrawal margin;
//  - every pose up to the end keeps the full 0.3 m planning cushion from every other car and the Cruiser, stays
//    at the car's height and its nose short of the give-way line (the lane's end without a turn ahead).
// bendReliefStep moves it at 1 m/s like a withdrawal, with the same per-step 0.1 m box and sweptBlocker check; any
// refusal ends the crawl where it is. No ids, places or seeds appear in the rule.
static constexpr float kReliefMax = 1.5f;    // m: longest crawl forward
static constexpr float kReliefStep = 0.25f;  // m between planned poses

std::tuple<V2, float, float> reliefPose(const Car& c, float x) const {
  Smp sm = sampleAt(paths[c.path], c.s + x);
  return {sm.p + perp(sm.t) * c.lat, yawOf(sm.t), sm.h};
}

// Furthest place of the car's centre. outTrim belongs to connectors, so the lane's line comes from the turn ahead: the
// nose stays behind the give-way line and the centre short of the turn. On a link shorter than a car the nose is past
// the line already. There it may use the whole link, because that crawl is what opens the junction it stands in.
float reliefLimit(const Car& c) const {
  const Path& lane = paths[c.path];
  if (c.nextConn < 0) return lane.len - c.hl;
  const float line = lane.len - lane.stopTrim - c.hl;
  return c.s < line + 0.05f ? std::min(line, lane.len - paths[c.nextConn].inTrim) : lane.len;
}

void bendReliefPlan(int self) {
#ifdef PEARL_BENDRELIEF_ABLATE
  (void)self; return;
#else
  Car& c = cars[self];
  const Path& lane = paths[c.path];
  if (lane.conn || c.speed > 0.05f || c.idle < 4 || c.backLeft > 0 || c.creepLeft > 0 || c.passId || c.giveWay > 0) return;
  int partner = -1;
  for (int i = 0; i < int(cars.size()); ++i) {
    const Car& q = cars[i];
    if (i == self || q.waitingFor != c.id || q.speed > 0.1f || q.idle < 1 || q.backLeft > 0 || q.passId ||
        cycleLength(q.id) < 2 || q.path == c.path || q.nextConn == c.path || q.path == c.prevConn) continue;
    if (!sweepClear(i, c, 0.35f)) { partner = i; break; }
  }
  if (partner < 0) return;
  const float step = meetingStep(cars[partner], c);
  for (float x = kReliefStep; x <= kReliefMax + 1e-4f; x += kReliefStep) {
    if (c.s + x > reliefLimit(c)) return;
    auto [p, yaw, h] = reliefPose(c, x);
    if (std::fabs(groundAt(p) - h) > 1.3f || std::fabs(h - c.h) > 1.3f) return;
    if (!reverseClear(self, mkObb(p, yaw, c.hl + 0.3f, c.hw + 0.3f), h)) return;
    if (!sweepClear(partner, p, yaw, c.hl, c.hw, 0.4f, step)) continue;
    c.creepLeft = x; c.giveWay = 2;
    return;
  }
#endif
}

// One step of the crawl. Returns true while this car's motion for the step is handled here.
template <class Grid> bool bendReliefStep(int self, float dt, const std::vector<Body>& B, Grid& grid) {
  Car& c = cars[self];
  if (c.creepLeft <= 0) return false;
  c.speed = 0; c.acc = 0; c.braking = false;
  const float mv = std::min(c.creepLeft, 1.0f * dt);
  auto [next, yaw, h] = reliefPose(c, mv);
  if (c.s + mv > reliefLimit(c) ||
      !reverseClear(self, mkObb(next, yaw, c.hl + 0.1f, c.hw + 0.1f), h) || sweptBlocker(self, next, yaw, h, B, grid) >= 0) {
    c.creepLeft = 0; c.braking = true; c.decT = 0;
    return true;
  }
  c.creepLeft -= mv; c.s += mv;
  if (c.creepLeft <= 1e-4f) c.creepLeft = 0;
  c.spin = std::fmod(c.spin + mv / wheelRadius(c.style), 2 * PI);
  c.p = next; c.h = h; c.yaw = yaw;
  return true;
}
