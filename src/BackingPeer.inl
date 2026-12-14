// Backing peer: hold an approaching car short of a reversing car's remaining retreat (docs/BackingPeer.md), included
// inside Motion::Impl. A car backing out of a lock (backLeft > 0, planned by unlockBack or easeBack against the cars
// where they stood at planning time) drives its own path backwards at 1 m/s. brakeForPair skips backing cars and the
// lane leader search sees only bodies in the corridor, so a car arriving later on the lane the retreat runs into is
// stopped only by sweptBlocker, at contact range. The retreat then halts on it and the two stand locked
// (V start, seed 3201, 891 s: 1117 backing down connector 13513 into the mouth of lane 5018, 1173 arriving on 5018 at
// 6.7 m/s, 0.071 m apart, neither moves again).
// backingPeerHold runs after the stock brakes and only ever lowers acc. For each backing car near the decision car's
// route it takes the retreat envelope: every remaining reverse pose of the committed plan (backPose, 0.25 m apart, up to
// backLeft), inflated by the 0.3 m planning cushion, at matching ground height. The first route sample (walk, 0.25 m)
// whose real body enters that envelope sets the stop point, 0.5 m short. The car brakes at the constant rate that stops
// it there (aimed one 0.1 s decision short) once that rate reaches 1 m/s2 (capped at the stock 9.5 m/s2 limit), and a car already within 2 m of the stop
// point does not accelerate. A car whose current body already lies in the envelope, or whose route never enters it,
// keeps the stock decision. Nothing else changes: the backing car, the per-step reverse check and every other guard.
// Only a car from outside the backing plan is held: not the car the retreat waits on (q.waitingFor == c.id, its lock
// partner, for which the plan was cleared and which is meant to pass), nor either side of a granted pass. Holding that
// partner delayed its pass past the retreat's giveWay and overwrote its waitingFor (key 2, seed 3201: 446 held short of
// 409's easeBack, pass granted only at 5.56 s with 409's grace spent, so PassHold could not engage; 0.022 m lock).
static constexpr float kPeerCushion = 0.3f;  // m: the planning cushion every reverse pose is judged with
static constexpr float kPeerMargin = 0.5f;   // m short of the envelope where the approach stops
static constexpr float kPeerEngage = 1.0f;   // m/s2: start braking once the stop needs this rate
static constexpr float kPeerHold = 2.0f;     // m of room under which a slow car does not accelerate
static constexpr float kPeerStep = 0.25f;    // m between envelope poses and between route samples
bool backingPeerOn = true;                   // test seam: false gives the stock decision exactly

// Route distance at which c's body first enters q's retreat envelope; -1 when the route stays clear.
float backingPeerReach(const Car& c, const Car& q, const std::vector<FS>& route) const {
  std::vector<std::pair<Obb, float>> env;
  for (float x = 0;; x = std::min(x + kPeerStep, q.backLeft)) {
    auto [p, yaw, h] = backPose(q, x);
    env.push_back({mkObb(p, yaw, q.hl + kPeerCushion, q.hw + kPeerCushion), h});
    if (x >= q.backLeft) break;
  }
  const float reach = c.hl + c.hw + q.hl + q.hw + 2 * kPeerCushion;
  V2 n; float depth;
  for (const FS& f : route) {
    const Obb me = mkObb(f.p, yawOf(f.t), c.hl, c.hw);
    for (const auto& [box, h] : env)
      if (std::fabs(f.h - h) <= 1.3f && len(f.p - box.c) < reach && satObb(me, box, n, depth)) return f.d;
  }
  return -1;
}

void backingPeerHold(int self, DrvOut& o) const {
  if (!backingPeerOn) return;
  const Car& c = cars[self];
  if (c.backLeft > 0 || o.acc <= -kPairBrake) return;
  const float v = c.speed, look = v * v / (2 * kPeerEngage) + kPeerMargin + kPeerHold + 2 * c.hl;
  std::vector<FS> route;
  int who = -1; float best = 1e9f;
  for (int j = 0; j < int(cars.size()); ++j) {
    const Car& q = cars[j];
    if (j == self || q.backLeft <= 0 || len(q.p - c.p) > look + q.backLeft + q.hl + c.hl + 2) continue;
    if (q.waitingFor == c.id || c.passId == q.id || q.passId == c.id) continue;  // inside the plan: stock decides
    if (route.empty()) { float dStop; int stopConn; walk(c.path, c.s, c.nextConn, c.lat, look, kPeerStep, false, 0, 0, route, dStop, stopConn); }
    const float d = backingPeerReach(c, q, route);
    if (d > 0 && d < best) { best = d; who = j; }  // d == 0: already inside, the stock guards decide
  }
  if (who < 0) return;
  // Aim one decision (0.1 m/s of travel per m/s) short so the held rate does not carry the car past the stop point.
  const float room = best - kPeerMargin, aim = room - 0.1f * v;
  const float need = v < 0.05f ? 0 : aim > 0.05f ? v * v / (2 * aim) : kPairBrake;
  if (need < kPeerEngage && room > kPeerHold) return;
  o.acc = std::min(o.acc, -std::min(need, kPairBrake));
  o.leader = who; o.gap = std::max(0.0f, room); o.leaderV = 0;
}
