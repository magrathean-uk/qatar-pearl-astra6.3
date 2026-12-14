// Included inside Motion::Impl (src/Motion.cpp). See docs/PlayerInterlock.md.
//
// Two-party stand-off between the standing Cruiser and one traffic car (key 6, seed 12345: a car finishing a kinked
// turn came to rest with its rear corner 0.246 m from the Cruiser's nose; the Cruiser waited on it as leader and the
// car waited on the Cruiser for good). The car's checked withdrawal (backRoom) inflates every reverse pose by the
// 0.3 m planning cushion, so a car that already stands inside that cushion was refused at the first 0.25 m step even
// when backing away opens the real gap. Here a reverse step may overlap the cushion around the Cruiser only while:
//  - the Cruiser stands and waits on this car, and this car waits on the Cruiser (the two-party lock),
//  - the real bodies are apart now (more than 0.05 m), and
//  - over the first half metre of the reverse path, sampled every 0.125 m along the car's own lane, the real gap
//    to the Cruiser never shrinks below the present gap.
// Every other car keeps the full 0.3 m cushion, and the per-step reverse check, the swept blocker check and the
// Cruiser's own contact stop stay in force. No body is moved except by the car's own 1 m/s reverse creep.

  // Separating distance between a body and the Cruiser where it stands (metres; at most 0 when they overlap).
  float cruiserGap(V2 p, float yaw, float hl, float hw) const {
    Obb a = mkObb(p, yaw, hl, hw), b = mkObb(P.p, P.yaw, HL, HW);
    float best = -1e9f;
    for (V2 axis : {a.f, a.r, b.f, b.r}) {
      float ra = a.hl * std::fabs(dot(a.f, axis)) + a.hw * std::fabs(dot(a.r, axis));
      float rb = b.hl * std::fabs(dot(b.f, axis)) + b.hw * std::fabs(dot(b.r, axis));
      best = std::max(best, std::fabs(dot(a.c - b.c, axis)) - ra - rb);
    }
    return best;
  }
  // x: reverse distance of the candidate pose (p, yaw, h) along the car's own path.
  bool openingBackStep(int self, float x, V2 p, float yaw, float h) const {
    static constexpr float kOpening = 0.5f, kSample = 0.125f;
    if (self < 0 || self >= int(cars.size()) || x <= 0 || x > kOpening + 1e-4f) return false;
    const Car& c = cars[self];
    if (std::fabs(P.u) > 0.05f || ap.waitingFor != c.id || c.waitingFor != kPlayerPass || c.speed > 0.05f) return false;
    if (std::fabs(groundAt(p) - h) > 1.3f) return false;
    // Other cars keep the whole cushion.
    Obb me = mkObb(p, yaw, c.hl + 0.3f, c.hw + 0.3f); V2 n; float depth;
    for (size_t j = 0; j < cars.size(); j++) {
      if (int(j) == self) continue;
      const Car& q = cars[j];
      if (std::fabs(q.p.x - me.c.x) > 9 || std::fabs(q.p.z - me.c.z) > 9 || std::fabs(q.h - h) > 1.3f) continue;
      if (satObb(me, mkObb(q.p, q.yaw, q.hl, q.hw), n, depth)) return false;
    }
    float now = cruiserGap(c.p, c.yaw, c.hl, c.hw);
    if (now <= 0.05f) return false;
    for (float t = kSample; t <= x + 1e-4f; t += kSample) {
      auto [q, qyaw, qh] = backPose(c, t);
      (void)qh;
      if (cruiserGap(q, qyaw, c.hl, c.hw) < now - 1e-3f) return false;
    }
    return cruiserGap(p, yaw, c.hl, c.hw) >= now - 1e-3f;
  }

  // A withdrawal that began inside the cushion goes on until the car also clears the Cruiser's planned path by the
  // lateral allowance its pure pursuit needs; with only the 0.3 m test the Cruiser crept forward 1.9 m and closed on
  // the car's swung rear corner again (key 6, seed 12345). pf: the Cruiser's planned samples from backRoom.
  // Any other withdrawal (real gap already 0.3 m or more) is unchanged.
  bool openedEnough(int self, V2 p, float yaw, float h, const std::vector<FS>& pf) const {
    static constexpr float kLateral = 0.8f;
    const Car& c = cars[self];
    if (cruiserGap(c.p, c.yaw, c.hl, c.hw) >= 0.3f) return true;
    Obb stop = mkObb(p, yaw, c.hl, c.hw); V2 n; float depth;
    for (const FS& f : pf)
      if (std::fabs(h - f.h) <= 1.3f && satObb(mkObb(f.p, yawOf(f.t), HL + 0.3f, HW + kLateral), stop, n, depth)) return false;
    return true;
  }

  // The car that withdrew from the cushion lock then holds for the Cruiser, as the existing withdrawal does when it
  // ends with the car still waiting on the Cruiser. Here the car's wait edge can drop while it reverses, so the hold
  // is armed when the withdrawal is planned. yieldTo lets the Cruiser go past the standing car only while the
  // Cruiser's own sweep clears that car by 0.4 m (sideLock); the giveWay timer runs only once the car stands again.
  void holdForCruiser(Car& c, int k) const {
    if (k != -1 || c.backLeft <= 0 || cruiserGap(c.p, c.yaw, c.hl, c.hw) >= 0.3f) return;
    c.yieldTo = kPlayerPass;
    c.giveWay = 4;
  }

  // Second stopped two-party case (key 6, seed 3201, t748): a car turning across the Cruiser's front stopped with its
  // body 0.305 m from the Cruiser, just outside the 0.3 m cushion; the car waits on the Cruiser (gap 0 in its
  // corridor) and the Cruiser on the car (pass needs 0.35/0.4 m). The car cannot withdraw: its own reverse path swings
  // its body to 0.032 m of the Cruiser within 0.33 m. The Cruiser's forward sweep instead clears the car by 0.304 m at
  // worst and opens past 0.4 m after 1 m. openingPass grants the Cruiser the pass only while:
  //  - both stand in the two-party wait (Cruiser held 3 s, car idle 2 s, the Cruiser's cycle is exactly 2),
  //  - the real bodies are already at least the 0.3 m cushion apart, and
  //  - over the Cruiser's whole planned sweep, sampled every 0.05 m between its footprints, the real gap to the
  //    standing car never drops below 0.3 m and from 1 m on never below 0.4 m (the normal pass margin).
  // kSlack: the 0.3 m opening margin (present gap and sweep before 1 m) only, 2 mm. The unrounded capture (seed 3201,
  // t753) stands 0.29999995 m apart, 0.299067 m at +0.5 m and 0.455 m at +1 m: float noise on a gap that opens, which
  // the strict 0.3 test refused for 482 s. The 0.4 m margin from 1 m on, the body checks and the cushion elsewhere
  // are unchanged; a car 3.5 mm closer, or a sweep dipping more than 2 mm under 0.3 m, is still refused.
  // passOpens repeats only the geometry from the Cruiser's present pose while the pass runs, so brakeForTraffic does
  // not stop the Cruiser on the 0.55 m corner allowance for a car whose corner never comes closer.
  static float obbGap(const Obb& a, const Obb& b) {
    float best = -1e9f;
    for (V2 axis : {a.f, a.r, b.f, b.r}) {
      float ra = a.hl * std::fabs(dot(a.f, axis)) + a.hw * std::fabs(dot(a.r, axis));
      float rb = b.hl * std::fabs(dot(b.f, axis)) + b.hw * std::fabs(dot(b.r, axis));
      best = std::max(best, std::fabs(dot(a.c - b.c, axis)) - ra - rb);
    }
    return best;
  }
  bool passOpens(int k) const {
    static constexpr float kCushion = 0.3f, kSlack = 0.002f, kPass = 0.4f, kOpening = 1.0f, kSample = 0.05f;
    if (k < 0 || k >= int(cars.size()) || pilotSweep.size() < 2) return false;
    const Car& q = cars[k];
    if (q.speed > 0.05f || q.backLeft > 0) return false;
    const Obb qb = mkObb(q.p, q.yaw, q.hl, q.hw);
    if (cruiserGap(q.p, q.yaw, q.hl, q.hw) < kCushion - kSlack) return false;
    bool opened = false;
    for (size_t i = 0; i + 1 < pilotSweep.size(); ++i) {
      const Footprint& a = pilotSweep[i]; const Footprint& b = pilotSweep[i + 1];
      if (std::fabs(a.h - q.h) > 1.3f && std::fabs(b.h - q.h) > 1.3f) continue;
      int n = std::max(1, int(std::ceil(len(b.box.c - a.box.c) / kSample)));
      for (int j = 0; j <= n; ++j) {
        float t = float(j) / n, d = a.d + t * (b.d - a.d);
        V2 f = a.box.f * (1 - t) + b.box.f * t; f = f * (1.0f / std::max(1e-4f, len(f)));
        Obb o = a.box; o.c = a.box.c * (1 - t) + b.box.c * t; o.f = f; o.r = perp(f);
        float g = obbGap(o, qb);
        if (g < kCushion - kSlack || (d >= kOpening && g < kPass)) return false;
        if (d >= kOpening) opened = true;
      }
    }
    return opened;
  }
  bool openingPass(int k) const {
    if (k < 0 || k >= int(cars.size())) return false;
    const Car& q = cars[k];
    if (std::fabs(P.u) > 0.05f || ap.held < 3 || ap.passId || ap.waitingFor != q.id || q.waitingFor != kPlayerPass ||
        q.leaderDbg != -1 || q.idle < 2 || q.passId || q.giveWay > 0 || cycleLength(kPlayerPass) != 2) return false;
    return passOpens(k);
  }
