// Inside Motion::Impl. A short feeder with one exit cannot queue for
// its terminal lane without blocking the junction behind it. Check the
// last bay while a through turn is still available (docs/FinalBay.md).
void avoidFinalBay(Car& c) const {
  if (c.nextConn < 0 || mainNet.empty() || !mainNet[c.path] || mainNet[paths[c.nextConn].to]) return;
  const Path& lane = paths[c.path];
  if (lane.conn || lane.ring || lane.nexts.size() < 2 || c.passId || c.backLeft > 0 || c.bypass) return;
  const Path& entry = paths[c.nextConn];
  const Path& target = paths[entry.to];
  const float need = standingRoom(c.hl);
  // Recheck on approach. A distant car's draw does not reserve a bay.
  if (lane.len - lane.stopTrim - c.s > need + sq(c.speed) / (2 * kComfortBrake)) return;

  // Only a feeder too short even before subtracting its entry trim.
  // This gives the same answer from either side of the second junction.
  auto shortFeeder = [need](const Path& p) {
    return p.nexts.size() == 1 && p.len - p.stopTrim < need;
  };
  int last = c.nextConn;
  if (!target.nexts.empty()) {
    if (!shortFeeder(target)) return;
    last = target.nexts.front();
    if (!paths[paths[last].to].nexts.empty()) return;
  }
  const Path& turn = paths[last];
  const float room = paths[turn.to].len - turn.outTrim;
  if (room < need) return;  // intrinsically short stubs belong to LaneSupply

  // Count a car on a forced feeder or already turning onto it once.
  // A direct entrance at the second junction must honour that same
  // commitment. Never count tentative choices on other approaches.
  int self = int(&c - cars.data());
  float reserved = last == c.nextConn ? 0 : spurLoad(entry.to, self, false).metres;
  for (int n : turn.conflicts) {
    const Path& other = paths[n];
    if (other.to != turn.to) continue;
    const Path& feeder = paths[other.from];
    if (shortFeeder(feeder))
      reserved += spurLoad(other.from, self, false).metres;
  }
  if (last == c.nextConn && reserved == 0) return;  // ordinary direct entrance
  if (reserved + spurLoad(turn.to, self, false).metres + need <= room) return;

  int best = -1;
  for (int n : lane.nexts) {
    const Path& option = paths[n];
    if (!mainNet[option.to] || option.tight || option.to == c.path || lane.len - option.inTrim - c.s < 0.25f) continue;
    if (best < 0 || std::fabs(option.turn) < std::fabs(paths[best].turn)) best = n;
  }
  if (best >= 0) {
    c.nextConn = best;
    c.follow = -1;
  }
}
