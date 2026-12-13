// Partner gap: the first withdrawal step of a two-car stalemate (docs/PartnerGap.md), included inside Motion::Impl.
// Two traffic cars can stand nose to nose in a lane taper, each waiting on the other (key 4, seed 3201, 321 s:
// car 303 on 2241 s 17.9 and car 298 on 2242 s 9.2, 0.258 m apart, queue backed onto the Cruiser's route).
// easeBack plans the head's withdrawal (303 with 219 and 322 behind it) with every reverse pose inflated by the
// 0.3 m planning cushion. A head already standing inside that cushion of its partner is refused at the first 0.25 m
// pose even when backing away only opens the real gap. reverseClear already allows exactly that for the Cruiser
// (first 0.5 m while the gap grows). This extends the same allowance to the head's one stationary cycle partner.
// Called only after reverseClear and forkLineClear refused a pose. It passes the pose only when all of these hold:
//  - j is the head of the withdrawal (line[0]) and the pose lies within the first 0.5 m of its reverse path;
//  - head and partner hold each other in a two-car wait cycle, both stand still, neither backs, passes or is
//    accelerating, and the partner has stood at least 1 s;
//  - the real bodies are apart now by more than the per-step reverse box (0.1 m), and the real gap to the partner
//    grows at every 0.05 m sample of the reverse path up to this pose (never level, never shrinking);
//  - every other car (line members at their own reverse pose) and the Cruiser stay outside the full 0.3 m cushion,
//    and the pose's ground matches the car's height.
// Nothing else changes: the per-step 0.1 m reverse check, sweptBlocker and the 0.3 m cushion of every other body
// stay in force, and poses past 0.5 m need the full cushion as before.
static constexpr float kPartnerOpening = 0.5f;   // m of reverse path where the partner's cushion may be entered
static constexpr float kPartnerSample = 0.05f;   // m between checked poses along that path
static constexpr float kPartnerTouch = 0.1f;     // m: real gap needed now, the per-step reverse box
static constexpr float kPartnerGrow = 1e-4f;     // m the gap must gain per sample, above float noise

// Separating distance of two boxes (at most 0 when they overlap).
static float partnerGap(const Obb& a, const Obb& b) {
  float best = -1e9f;
  for (V2 axis : {a.f, a.r, b.f, b.r}) {
    float ra = a.hl * std::fabs(dot(a.f, axis)) + a.hw * std::fabs(dot(a.r, axis));
    float rb = b.hl * std::fabs(dot(b.f, axis)) + b.hw * std::fabs(dot(b.r, axis));
    best = std::max(best, std::fabs(dot(a.c - b.c, axis)) - ra - rb);
  }
  return best;
}

bool partnerGapClear(int j, int partner, const std::vector<int>& line, float x) const {
  if (line.empty() || j != line.front() || partner < 0 || partner >= int(cars.size()) || partner == j ||
      x <= 0 || x > kPartnerOpening + 1e-4f ||
      std::find(line.begin(), line.end(), partner) != line.end())
    return false;
  const Car& c = cars[j];
  const Car& q = cars[partner];
  if (c.waitingFor != q.id || q.waitingFor != c.id || cycleLength(c.id) != 2) return false;
  if (c.speed > 0.05f || c.backLeft > 0 || c.passId || q.speed > 0.05f || q.acc > 0 || q.backLeft > 0 || q.passId ||
      q.idle < 1 || std::fabs(q.h - c.h) > 1.3f)
    return false;
  auto [p, yaw, h] = backPose(c, x);
  if (std::fabs(groundAt(p) - h) > 1.3f) return false;
  // Everyone but the partner keeps the whole cushion, exactly as reverseClear judges them.
  const Obb me = mkObb(p, yaw, c.hl + 0.3f, c.hw + 0.3f);
  V2 n; float depth;
  for (size_t i = 0; i < cars.size(); ++i) {
    if (int(i) == j || int(i) == partner) continue;
    const Car& o = cars[i];
    V2 op = o.p; float oyaw = o.yaw, oh = o.h;
    if (std::find(line.begin(), line.end(), int(i)) != line.end()) std::tie(op, oyaw, oh) = backPose(o, x);
    if (std::fabs(op.x - me.c.x) > 9 || std::fabs(op.z - me.c.z) > 9 || std::fabs(oh - h) > 1.3f) continue;
    if (satObb(me, mkObb(op, oyaw, o.hl, o.hw), n, depth)) return false;
  }
  if (satObb(me, mkObb(P.p, P.yaw, HL, HW), n, depth)) return false;
  // The real gap to the partner must open from the start and keep opening up to this pose.
  const Obb other = mkObb(q.p, q.yaw, q.hl, q.hw);
  float last = partnerGap(mkObb(c.p, c.yaw, c.hl, c.hw), other);
  if (last <= kPartnerTouch) return false;
  for (float t = kPartnerSample; t < x + kPartnerSample - 1e-4f; t += kPartnerSample) {
    auto [sp, syaw, sh] = backPose(c, std::min(t, x));
    (void)sh;
    const float g = partnerGap(mkObb(sp, syaw, c.hl, c.hw), other);
    if (g <= last + kPartnerGrow) return false;
    last = g;
  }
  return true;
}
