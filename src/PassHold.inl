// Pass hold (docs/PassHold.md), included inside Motion::Impl.
// A car that has just withdrawn for its lock partner (easeBack or unlockBack leaves it standing under a short
// giveWay) can see that grace run out while the partner is still driving the pass it was granted over this car.
// Its ordinary checks then let it creep forward into the space it has just made, the partner's turn meets it and
// both stand for good (key 2, seed 3201, 31f609d: car 409 backed 6.29 -> 4.04 on 3212 for 446, 446 was granted the
// pass over 409 at 218.725 s, the 2 s giveWay ran out at 218.75 s, 409 crept to 5.02 and 446 stopped 0.029 m away
// on 12030 at 227.4 s; the Cruiser stood 1018 s behind them).
// passHold keeps that giveWay running, never starts one, only while all of these hold:
//  - the car stands (speed under 0.05 m/s), is not backing, holds no pass of its own and still has giveWay left;
//  - another car holds its pass over this one (q.passId == c.id), is not backing, and this car waits on it;
//  - creeping forward closes on the passer: the real road-plane gap from the pose kPassStep ahead along the car's
//    own path is smaller than the gap now.
// Bounded release for stale intent: the hold ends when the passer has stood still kPassStale s in a row, or after
// kPassMax s of holding in total; the car then proceeds under its ordinary checks. The pass itself, the spacing,
// collision sweeps, signals and braking are untouched: the hold only keeps acc <= 0 at standstill.
static constexpr float kPassStep = 1.0f;    // m of forward creep tested against the passer
static constexpr float kPassStale = 4.0f;   // s the passer may stand still before the hold lapses
static constexpr float kPassMax = 12.0f;    // s total hold per withdrawal
static constexpr float kPassShrink = 0.02f; // m the gap must close over kPassStep to count as closing
struct PassHoldMem { uint32_t id = 0, partner = 0; float held = 0, still = 0; };
std::vector<PassHoldMem> passHolds;
bool passHoldOn = true;  // tests switch the hook off for the stock before case

// Withdrawal guard (key 9, seed 3201, ARM 120 Hz at 57b11b9, Medina): a single-car retreat (unlockBack's backRoom)
// leaves no giveWay. Car 712 on 3818 backed 44.65 -> 43.15 for 665 on the parallel lane 3817; 665 was granted the
// pass over 712 during the retreat and pulled off into 7590 across 712's nose, but 712 drove straight back into the
// space it had made (43.15 -> 43.48), 665's turn met it and both stood 0.017 m apart for good. The instantaneous gap
// between the parallel lanes never shrinks, so the test above cannot see it: the risk is to the passer's sweep.
// passHold also holds such a car at rest (acc <= 0, giveWay untouched), only while all of these hold:
//  - it has just completed a withdrawal (passHold does not run while backing, so the first call after the retreat
//    sees the car standing behind where it was last seen), stands, has no giveWay, pass or backing of its own;
//  - another car holds its pass over this one (q.passId == c.id), is not backing, and this car waits on it;
//  - creeping kPassStep forward closes on the passer's sweep (its body along its own route, kSweepAhead m ahead) by
//    more than kPassShrink and leaves less than kSweepNear: proven risk, not mere proximity.
// It ends for good when the sweep no longer closes (the passer is through), when the car moves, or under the same
// stale bounds (kPassStale, kPassMax) as the giveWay hold; the car then proceeds under its ordinary checks.
static constexpr float kSweepAhead = 8.0f;  // m of the passer's route tested
static constexpr float kSweepNear = 0.6f;   // m: a closing creep counts as risk only below this clearance
static constexpr float kBackSeen = 0.05f;   // m of retreat between two calls that marks a completed withdrawal
struct BackMark { uint32_t id = 0; V2 p{}, f{}; bool withdrawn = false; };
std::vector<BackMark> backMarks;
uint32_t backMarkGen = 0;  // nextId when last seen: a new drive restarts ids, so stale marks are dropped
bool passWithdrawOn = true;  // tests switch only the withdrawal guard off (ablation)

// Clearance of an OBB at (p, yaw) to the passer's body swept along its own route from where it stands.
float passSweepGap(const Car& q, V2 p, float yaw, float hl, float hw) const {
  const Obb me = mkObb(p, yaw, hl, hw);
  float best = passHoldGap(me, mkObb(q.p, q.yaw, q.hl, q.hw));
  int path = q.path; float s = q.s;
  for (float d = 0.25f; d <= kSweepAhead && path >= 0; d += 0.25f) {
    s += 0.25f;
    if (s > paths[path].len) {
      if (path != q.path || q.nextConn < 0) break;
      s -= paths[path].len; path = q.nextConn;
    }
    Smp sm = sampleAt(paths[path], s);
    best = std::min(best, passHoldGap(me, mkObb(sm.p + perp(sm.t) * q.lat, yawOf(sm.t), q.hl, q.hw)));
  }
  return best;
}

// Passer whose sweep a forward creep of car self would close on, or -1 (memory of the withdrawal is checked apart).
int withdrawPasser(int self, float* nowOut = nullptr, float* aheadOut = nullptr) const {
  const Car& c = cars[self];
  if (c.giveWay > 0 || c.backLeft > 0 || c.passId || c.speed >= 0.05f || c.path < 0) return -1;
  for (size_t i = 0; i < cars.size(); ++i) {
    const Car& q = cars[i];
    if (int(i) == self || q.passId != c.id || q.backLeft > 0 || c.waitingFor != q.id || len(q.p - c.p) > 14 ||
        std::fabs(q.h - c.h) > 1.3f)
      continue;
    const Path& P_ = paths[c.path];
    if (c.s + kPassStep > P_.len) return -1;
    Smp sm = sampleAt(P_, c.s + kPassStep);
    const float now = passSweepGap(q, c.p, c.yaw, c.hl, c.hw);
    const float ahead = passSweepGap(q, sm.p + perp(sm.t) * c.lat, yawOf(sm.t), c.hl, c.hw);
    if (nowOut) *nowOut = now;
    if (aheadOut) *aheadOut = ahead;
    return ahead < now - kPassShrink && ahead < kSweepNear ? int(i) : -1;
  }
  return -1;
}

// Updates the withdrawal memory of car self; true while it stands just withdrawn with the guard still armed.
// disarm: a pass is held over it and the sweep does not close (no risk, or the passer is through).
bool backMarkWithdrawn(int self, bool disarm = false) {
  const Car& c = cars[self];
  if (nextId < backMarkGen) backMarks.clear();
  backMarkGen = nextId;
  if (self == 0 && backMarks.size() > cars.size() + 32)
    std::erase_if(backMarks, [&](const BackMark& m) {
      return std::none_of(cars.begin(), cars.end(), [&](const Car& q) { return q.id == m.id; });
    });
  auto it = std::find_if(backMarks.begin(), backMarks.end(), [&](const BackMark& m) { return m.id == c.id; });
  if (it == backMarks.end()) { backMarks.push_back({c.id, c.p, fwd2(c.yaw), false}); return false; }
  const float moved = dot(c.p - it->p, it->f);
  if (moved < -kBackSeen && moved > -15 && dot(it->f, fwd2(c.yaw)) > 0.9f) it->withdrawn = true;
  else if (c.speed > 0.3f || moved > 0.1f || disarm) it->withdrawn = false;  // moved on, or the sweep is clear
  it->p = c.p; it->f = fwd2(c.yaw);
  return it->withdrawn;
}

static float passHoldGap(const Obb& a, const Obb& b) {
  float best = -1e9f;
  for (V2 axis : {a.f, a.r, b.f, b.r}) {
    float ra = a.hl * std::fabs(dot(a.f, axis)) + a.hw * std::fabs(dot(a.r, axis));
    float rb = b.hl * std::fabs(dot(b.f, axis)) + b.hw * std::fabs(dot(b.r, axis));
    best = std::max(best, std::fabs(dot(a.c - b.c, axis)) - ra - rb);
  }
  return best;
}

// Passer holding a pass over car self, or -1 when the hold does not apply.
int passHolder(int self) const {
  const Car& c = cars[self];
  if (c.giveWay <= 0 || c.backLeft > 0 || c.passId || c.speed >= 0.05f || c.path < 0) return -1;
  for (size_t i = 0; i < cars.size(); ++i) {
    const Car& q = cars[i];
    if (int(i) == self || q.passId != c.id || q.backLeft > 0 || c.waitingFor != q.id || len(q.p - c.p) > 14 ||
        std::fabs(q.h - c.h) > 1.3f)
      continue;
    const Path& P_ = paths[c.path];
    if (c.s + kPassStep > P_.len) return -1;  // the creep would leave this lane: not the arrangement measured
    Smp sm = sampleAt(P_, c.s + kPassStep);
    const Obb other = mkObb(q.p, q.yaw, q.hl, q.hw);
    const float now = passHoldGap(mkObb(c.p, c.yaw, c.hl, c.hw), other);
    const float ahead = passHoldGap(mkObb(sm.p + perp(sm.t) * c.lat, yawOf(sm.t), c.hl, c.hw), other);
    return ahead < now - kPassShrink ? int(i) : -1;
  }
  return -1;
}

// Called once per traffic step, just before the giveWay countdown. Extends a running giveWay by this step only.
void passHold(int self, float dt) {
  Car& c = cars[self];
  auto it = std::find_if(passHolds.begin(), passHolds.end(), [&](const PassHoldMem& m) { return m.id == c.id; });
  int k = passHoldOn ? passHolder(self) : -1;
  bool direct = false;
  if (k < 0 && passHoldOn && passWithdrawOn && backMarkWithdrawn(self)) {
    const int w = withdrawPasser(self);
    if (w >= 0) { k = w; direct = true; }
    else {  // a pass held over this car with no closing sweep disarms the guard: no risk, or the passer is through
      bool passOn = false;
      for (const Car& q : cars) passOn |= q.passId == c.id && c.waitingFor == q.id && q.backLeft <= 0;
      if (passOn) backMarkWithdrawn(self, true);
    }
  }
  if (k < 0) { if (it != passHolds.end()) passHolds.erase(it); return; }
  const Car& q = cars[k];
  if (it == passHolds.end() || it->partner != q.id) {
    if (it != passHolds.end()) passHolds.erase(it);
    passHolds.push_back({c.id, q.id, 0, 0});
    it = passHolds.end() - 1;
  }
  it->held += dt;
  it->still = q.speed < 0.05f ? it->still + dt : 0;
  if (it->held > kPassMax || it->still > kPassStale) return;  // stale: let the grace run out as before
  if (direct) { c.acc = std::min(c.acc, 0.0f); c.braking = true; }
  else c.giveWay = std::max(c.giveWay, 2 * dt);
}
