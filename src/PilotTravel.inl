// Inside Motion::Impl. A diversion has to stay public as well as drivable.
  bool travelExit(int c) const {
    const Path& turn = paths[c];
    return !turn.tight && mainNet[turn.to] && gentleNet[turn.to] &&
           minorAhead(turn.to, 90.0f, 4) == 0;
  }

  int travelChoice(int lane, int usual) const {
    const Path& L = paths[lane];
    const Edge& road = edges[L.edge];
    const auto& t = ap.travel;
    if (L.nexts.size() < 2 || road.minor || (!road.oneway && road.from == road.to) ||
        !t.count || mainNet.empty() || gentleNet.empty()) return usual;

    // Returning to a roundabout we have already left successfully, keep
    // looking if this exit leads out of the gentle public network.
    if (L.ring) {
      if (!t.detour || paths[usual].ring || travelExit(usual)) return usual;
      for (int i = 0; i < t.count; ++i) {
        const auto& prev = paths[t.turns[i]];
        if (!prev.ring && ringOf(prev.from) == ringOf(lane) && travelExit(t.turns[i])) {
          for (int c : L.nexts) if (paths[c].ring && travelExit(c)) return c;
        }
      }
      return usual;
    }

    // Completing a split turning circle can lead back onto the very lane
    // we entered, via a different connector at the same junction.
    if (road.loopSlots) {
      if (!staysOnLoop(paths[usual])) return usual;
      for (int i = 0; i < t.count; ++i) if (paths[t.turns[i]].to == paths[usual].to) {
        for (int c : L.nexts) if (!staysOnLoop(paths[c]) && travelExit(c)) return c;
        break;
      }
      return usual;
    }

    // Back at the junction where we turned off, in the reverse lane.
    // Resume the through road in the original direction when possible.
    // At a T, the only turn onto that street may head back the other way.
    int age = t.age(usual);
    if (t.detour && age == PilotTravel::capacity) for (int i = 0; i < t.count; ++i) {
      const Path& prev = paths[t.turns[i]];
      if (prev.node != road.to || edges[paths[prev.to].edge].rev != L.edge) continue;
      const Edge& approach = edges[paths[prev.from].edge];
      int back = usual;
      for (int c : L.nexts) {
        int e = paths[paths[c].to].edge;
        if (edges[e].way == approach.way && t.age(c) == PilotTravel::capacity && travelExit(c)) {
          if (e != approach.rev) return c;
          back = c;
        }
      }
      return back;
    }
    // On a larger lap, leave a repeated choice by the least recently
    // used safe branch. Retain the heading score on the first approach.
    if (age == PilotTravel::capacity) return usual;
    int best = usual;
    for (int c : L.nexts) {
      int other = t.age(c);
      if (other > age && travelExit(c)) { best = c; age = other; }
    }
    return best;
  }

  void travelArrive(Loc& loc) {
    auto& t = ap.travel;
    t.inner = t.outer = -1;
    if (!paths[loc.path].ring) ap.circleLane = -1;
    if (ap.lastPath < 0 || mainNet.empty() || gentleNet.empty()) return;
    const Path& prev = paths[ap.lastPath];
    // A short connector can fall entirely between two lane matches.
    // Ignore forced straight links and driveway forks on long streets.
    if (!prev.conn && ap.next >= 0 && (loc.path == ap.next || loc.path == paths[ap.next].to)) {
      if (prev.ring || edges[paths[paths[ap.next].to].edge].loopSlots ||
          (!edges[prev.edge].minor && prev.nexts.size() > 1 &&
           std::count_if(prev.nexts.begin(), prev.nexts.end(), [&](int c) { return travelExit(c); }) > 1))
        t.took(ap.next);
    }

    // forceExit cannot see an exit from an isolated inside track. Require
    // a repeated arc and a whole lap without a fork before moving out.
    const Path& L = paths[loc.path];
    if (L.conn || !L.ring || ap.ringCount < 4 || L.nexts.size() != 1 || !paths[L.nexts.front()].ring) return;
    int incoming = prev.conn ? ap.lastPath : ap.next;
    if (incoming < 0 || paths[incoming].to != loc.path || !paths[incoming].ring) return;
    int back = t.age(L.nexts.front());
    if (back == PilotTravel::capacity) return;
    for (int i = 0; i <= back; ++i) {
      const Path& arc = paths[t.turns[i]];
      if (!arc.ring || paths[arc.from].nexts.size() != 1) return;
    }
    const Edge& road = edges[L.edge];
    if (road.minor || L.laneIdx + 1 >= road.nLanes) return;
    int outer = road.lane[L.laneIdx + 1];
    const Path& parallel = paths[outer];
    if (parallel.nexts.size() != 1 || ringOf(outer) == ringOf(loc.path)) return;
    const Path& join = paths[parallel.nexts.front()];
    Loc target = onPath(outer, P.p);
    if (!join.ring || join.tight || parallel.len - join.inTrim - target.s < 3 * road.lw) return;
    int exit = pickNext(join.to, true, ap.goal, ap.ringCount);
    if (exit < 0 || paths[exit].ring || !travelExit(exit)) return;
    // Leave two seconds for approaching traffic on the adjacent section.
    // Cars confined to our own track cannot enter that lane.
    for (const Car& q : cars) {
      float gap = HL + q.hl + kStandstillGap + 2 * q.speed;
      if (len(q.p - P.p) > parallel.len + gap + road.lw || std::fabs(q.h - P.y) > 2.5f) continue;
      if (q.path >= 0 && paths[q.path].ring && ringOf(q.path) == ringOf(loc.path)) continue;
      if (onPath(outer, q.p).dist < gap) { circleMiss(outer); return; }
    }
    t.diverted();
    t.inner = loc.path;
    t.outer = outer;
    loc = target;
  }

  // Interpolate the two fitted centrelines, matching both end tangents.
  // Steering and the body sweep share these samples. The pose never moves here.
  void travelSample(Smp& sm, float s) const {
    const Path& inner = paths[ap.travel.inner];
    const Path& outer = paths[ap.travel.outer];
    float span = outer.len - paths[outer.nexts.front()].inTrim;
    float u = clampf(s / span, 0, 1), blend = u * u * (3 - 2 * u);
    float scale = inner.len / outer.len;
    Smp start = sampleAt(inner, s * scale);
    V2 across = sm.p - start.p;
    sm.p = start.p + across * blend;
    sm.t = norm(start.t * ((1 - blend) * scale) + sm.t * blend + across * (6 * u * (1 - u) / span));
  }
