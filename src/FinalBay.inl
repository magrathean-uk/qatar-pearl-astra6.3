// Inside Motion::Impl. A straight feeder entrance can start several
// metres beyond the last through turn (docs/FinalBay.md).
int finalBayExit(const Car& c, float travel) const {
  const Path& lane = paths[c.path];
  int best = -1;
  for (int n : lane.nexts) {
    const Path& option = paths[n];
    if (!mainNet[option.to] || option.tight || option.to == c.path || lane.len - option.inTrim - c.s - travel < 0.25f) continue;
    if (best < 0 || std::fabs(option.turn) < std::fabs(paths[best].turn)) best = n;
  }
  return best;
}

static bool nearFinalBay(const Car& c, const Path& lane) {
  // Brake before the line or leave a standing space at low speed.
  // Adding the two distances reroutes drivers while still far upstream.
  float reach = std::max(standingRoom(c.hl), c.hl + sq(c.speed) / (2 * kComfortBrake));
  return lane.len - lane.stopTrim - c.s <= reach;
}

float finalBayLoad(int lane, int self) const {
  float load = spurLoad(lane, self, false).metres;
  // Count a through-road arrival that will lose its last alternative
  // or enter the turn before the next decision. Exclude the forced
  // feeder itself, which already counts against its own lane.
  constexpr float interval = 0.11f;  // as in forecastOverlap
  for (int i = 0; i < int(cars.size()); ++i) {
    const Car& q = cars[i];
    if (i == self || q.nextConn < 0 || paths[q.nextConn].to != lane || !mainNet[q.path]) continue;
    const Path& approach = paths[q.path];
    if (approach.conn || !nearFinalBay(q, approach)) continue;
    const float travel = q.speed * interval + 0.5f * 2.2f * sq(interval);
    if (approach.len - paths[q.nextConn].inTrim - q.s > travel && finalBayExit(q, travel) >= 0) continue;
    load += standingRoom(q.hl);
  }
  return load;
}

// The feeder must be too short even before subtracting its entry trim.
static bool shortFeeder(const Path& p, float need) {
  return p.nexts.size() == 1 && p.len - p.stopTrim < need;
}

bool finalBayFull(int last, bool viaFeeder, int self, float need) const {
  const Path& turn = paths[last];
  const float room = paths[turn.to].len - turn.outTrim;
  if (!paths[turn.to].nexts.empty() || room < need) return false;  // short stubs belong to LaneSupply

  // Multiple entries to the first junction alone do not share a bay.
  // Require a second independent entrance at the terminal itself.
  bool shared = false;
  float reserved = 0;
  for (int n : turn.conflicts) {
    const Path& other = paths[n];
    if (other.to != turn.to || other.from == turn.from) continue;
    shared = true;
    if (shortFeeder(paths[other.from], need)) reserved += finalBayLoad(other.from, self);
  }
  if (!shared) return false;
  if (viaFeeder) reserved += finalBayLoad(turn.from, self);
  if (!viaFeeder && reserved == 0) return false;  // ordinary direct entrance
  return reserved + finalBayLoad(turn.to, self) + need > room;
}

// A terminal spawn can be beyond the physical spawn clearance while a
// driver has already lost the last through turn. Inspect only the fleet
// for a feeder to this terminal, without a reverse search of the graph.
bool finalBaySpawnFull(int lane, float hl) const {
  if (mainNet.empty() || mainNet[lane]) return false;
  const Path& target = paths[lane];
  const float need = standingRoom(hl);
  if (!target.nexts.empty())
    return shortFeeder(target, need) && finalBayFull(target.nexts.front(), true, -1, need);
  for (const Car& q : cars) {
    int feeder = q.path;
    if (paths[q.path].conn) feeder = paths[q.path].to;
    else if (mainNet[q.path] && q.nextConn >= 0) feeder = paths[q.nextConn].to;
    const Path& link = paths[feeder];
    if (!shortFeeder(link, standingRoom(q.hl))) continue;
    int last = link.nexts.front();
    if (paths[last].to == lane && finalBayLoad(feeder, -1) > 0 && finalBayFull(last, true, -1, need)) return true;
  }
  return false;
}

void avoidFinalBay(Car& c) const {
  if (c.nextConn < 0 || mainNet.empty() || !mainNet[c.path] || mainNet[paths[c.nextConn].to]) return;
  const Path& lane = paths[c.path];
  if (lane.conn || lane.ring || lane.nexts.size() < 2 || c.passId || c.backLeft > 0 || c.bypass || !nearFinalBay(c, lane)) return;
  const Path& target = paths[paths[c.nextConn].to];
  const float need = standingRoom(c.hl);
  const bool viaFeeder = !target.nexts.empty();
  if (viaFeeder && !shortFeeder(target, need)) return;
  int last = viaFeeder ? target.nexts.front() : c.nextConn;
  if (!finalBayFull(last, viaFeeder, int(&c - cars.data()), need)) return;

  int best = finalBayExit(c, 0);
  if (best >= 0) {
    c.nextConn = best;
    c.follow = -1;
  }
}
