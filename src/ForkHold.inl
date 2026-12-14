// Fork hold line withdrawal (docs/ForkHold.md), included inside Motion's Impl.
// A car crossing a fork met the hands-free Cruiser in the throat and withdrew,
// but the car queued behind it had rolled up while the plan ran, so the
// per-step reverse check (0.1 m box) ended the withdrawal 0.16 m from it,
// still inside the Cruiser's pass margin (key 4, seed 2026, 537 s). easeBack
// then plans for the whole queue, yet judges the follower's backed pose with
// the 0.3 m planning box: the pair back by the same distance, their spacing
// never grows, and every distance is refused at 0.25 m, for good. Called
// only after reverseClear refused: a line member standing closer than the
// planning box is judged by its real spacing (forkhold::memberClear); every
// other car and the Cruiser keep the 0.3 m box exactly as in reverseClear.
bool forkLineClear(int self, const std::vector<int>& line, float x) const {
  if (line.size() < 2) return false;
  const Car& c = cars[self];
  auto [p, yaw, h] = backPose(c, x);
  const Obb me = mkObb(p, yaw, c.hl + forkhold::kPlanBox, c.hw + forkhold::kPlanBox);
  const shoulderlock::Box now = shoulderBox(mkObb(c.p, c.yaw, c.hl, c.hw)), after = shoulderBox(mkObb(p, yaw, c.hl, c.hw));
  V2 n; float depth;
  for (size_t j = 0; j < cars.size(); j++) {
    if (int(j) == self) continue;
    const Car& q = cars[j];
    const bool member = std::find(line.begin(), line.end(), int(j)) != line.end();
    V2 qp = q.p; float qyaw = q.yaw, qh = q.h;
    if (member) std::tie(qp, qyaw, qh) = backPose(q, x);
    if (std::fabs(qp.x - me.c.x) > 9 || std::fabs(qp.z - me.c.z) > 9 || std::fabs(qh - h) > 1.3f) continue;
    const Obb body = mkObb(qp, qyaw, q.hl, q.hw);
    const float gapNow = member ? shoulderlock::gap(now, shoulderBox(mkObb(q.p, q.yaw, q.hl, q.hw))) : 1e9f;
    if (!member || !forkhold::tight(gapNow)) {
      if (satObb(me, body, n, depth)) return false;
    } else if (!forkhold::memberClear(gapNow, shoulderlock::gap(after, shoulderBox(body)))) return false;
  }
  return std::fabs(groundAt(me.c) - h) > 1.3f || !satObb(me, mkObb(P.p, P.yaw, HL, HW), n, depth);
}
