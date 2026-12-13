// Included inside Motion::Impl (docs/LaneSupply.md). Called by avoidFullSpur when the dead end ahead is full and no
// exit leads into the through network. If the dead end is too short to ever take this car, take another legal exit
// from the same lane; the new connector is then judged like any other (give-way, room, conflicts, a full spur).
int laneSupplyExit(const Car& c) const {
  if (c.nextConn < 0 || mainNet.empty() || paths[c.path].conn) return -1;
  // An unparkable stub matters when it actually blocks this drive. A
  // speculative diversion of a distant vehicle changes unrelated turns.
  if (!c.yielding || c.why != 4 || c.speed > 0.1f || c.idle < 1.5f) return -1;
  if (!pilotSweep.empty()) {
    if (ap.held < 3 || std::fabs(P.u) > 0.1f) return -1;
    uint32_t w = ap.waitingFor;
    for (size_t hops = 0; w && w != c.id && hops < cars.size(); ++hops) {
      auto q = std::find_if(cars.begin(), cars.end(), [w](const Car& next) { return next.id == w; });
      if (q == cars.end() || q->speed > 0.1f || q->stoppedFor < 1.0f) return -1;
      w = q->waitingFor;
    }
    if (w != c.id) return -1;
  } else if (std::fabs(P.u) > 0.25f || len(P.p - c.p) > 32.0f) return -1;
  const Path& lane = paths[c.path];
  std::vector<lanesupply::Exit> exits;
  exits.reserve(lane.nexts.size());
  for (int n : lane.nexts) {
    const Path& C = paths[n];
    const Path& T_ = paths[C.to];
    exits.push_back({n, C.tight, C.to == c.path, C.turn, lane.len - C.inTrim - c.s, !mainNet[C.to] && T_.nexts.empty(),
                     T_.len - C.outTrim});
  }
  return lanesupply::replace(exits, c.nextConn, standingRoom(c.hl));
}
