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
  const int k = passHoldOn ? passHolder(self) : -1;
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
  c.giveWay = std::max(c.giveWay, 2 * dt);
}
