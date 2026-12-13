// Included inside Motion::Impl (docs/LaneSupply.md). Called by avoidFullSpur when the dead end ahead is full and no
// exit leads into the through network. If the dead end is too short to ever take this car, take another legal exit
// from the same lane; the new connector is then judged like any other (give-way, room, conflicts, a full spur).
int laneSupplyExit(const Car& c) const {
  if (c.nextConn < 0 || mainNet.empty() || paths[c.path].conn) return -1;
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
