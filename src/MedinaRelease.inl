// Private to Motion::Impl. A stop bar guards several graph junctions.
// On a link shorter than a standing car, its give-way line cannot be a
// safe waiting place. Follow every possible continuation up to storage.
// The actual next turn beyond the current one is only drawn on arrival.
struct MedinaRoute {
  std::unordered_set<int> inside, conflicts;
  std::unordered_map<int, float> exits;
};
std::unordered_map<int, MedinaRoute> medinaRoutes;

void buildMedinaRoutes() {
  medinaRoutes.clear();
  if (!hasMedina) return;
  float longest = HL;
  for (auto dims : kDims) longest = std::max(longest, dims.length * .5f);
  for (int lane : lanePaths) {
    if (edges[paths[lane].edge].medina < 0) continue;
    for (int first : paths[lane].nexts) {
      MedinaRoute& route = medinaRoutes[first];
      // Measure from the end of the entry to each following stop line.
      // A whole standing space breaks the dependency on the entrance.
      std::vector<std::pair<int, float>> todo{{first, 0}};
      std::unordered_map<int, float> best;
      while (!todo.empty()) {
        auto [turn, travelled] = todo.back();
        todo.pop_back();
        if (best.contains(turn) && best[turn] <= travelled) continue;
        best[turn] = travelled;
        const Path& c = paths[turn];
        route.inside.insert(turn);
        route.conflicts.insert(c.conflicts.begin(), c.conflicts.end());
        const Path& out = paths[c.to];
        float rest = std::max(0.f, out.len - out.stopTrim - c.outTrim);
        if (travelled + rest >= standingRoom(longest)) {
          float& trim = route.exits[c.to];
          trim = std::max(trim, c.outTrim);
        } else {
          route.inside.insert(c.to);
          for (int next : out.nexts) {
            const Path& n = paths[next];
            float laneRun = std::max(0.f, out.len - c.outTrim - n.inTrim);
            todo.emplace_back(next, travelled + laneRun + n.len);
          }
        }
      }
      // Only a returning movement can end up giving way to its own
      // followers. Keep ordinary through lanes on their normal headway.
      if (!route.conflicts.contains(first)) medinaRoutes.erase(first);
    }
  }
}

template<class Driver>
bool medinaOccupied(const Driver& d) const {
  auto it = medinaRoutes.find(d.nextConn);
  if (it == medinaRoutes.end()) return false;
  const MedinaRoute& r = it->second;
  auto blocks = [&](const auto& q) {
    const Path& path = paths[q.path];
    if (r.inside.contains(q.path) || r.conflicts.contains(q.path)) return true;
    // Changing to an exit lane moves the centre past the connector.
    // Its tail still needs to clear. A slow queue also has to leave
    // a whole standing space behind it, as at a normal junction.
    auto exit = r.exits.find(q.path);
    if (exit != r.exits.end()) {
      float space = q.s - exit->second - q.hl;
      return space < 0 || (q.speed < 2 && space < standingRoom(d.hl));
    }
    int turn = path.conn ? q.path : q.nextConn;
    if (turn < 0) return false;
    if (!path.conn) {
      int bar = edges[path.edge].medina;
      if (bar >= 0) {
        // A queue behind its own signal has no claim on the box.
        if (q.path != d.path && !r.conflicts.contains(turn)) return false;
        return medinaPosition(medinaBars[bar], q).gap < 0;
      }
      if (r.inside.contains(turn) || r.conflicts.contains(turn)) return true;
    }
    // The crossing may be fed by another connector with nowhere to
    // wait between the two. Only follow a forced continuation here.
    const Path& c = paths[turn];
    const Path& link = paths[c.to];
    return link.nexts.size() == 1 && r.conflicts.contains(link.nexts.front()) &&
           link.len - c.outTrim - link.stopTrim < standingRoom(q.hl);
  };
  for (const Car& q : cars) if (q.id != d.id && blocks(q)) return true;
  if (d.id == kPlayerPass || pilotSweep.empty() || ap.path < 0) return false;
  return blocks(Drv{-1, P.p, P.yaw, P.u, ap.path, ap.s, ap.next, 0, HL, HW, 1, 1, kPlayerPass});
}
