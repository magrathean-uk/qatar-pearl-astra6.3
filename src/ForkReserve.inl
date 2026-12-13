  // Included inside Motion::Impl (docs/ForkReserve.md). Two Ts a few
  // metres apart can leave a link that cannot hold a car and its
  // standstill gap. A driver turning into it is already at its next fork,
  // but its exit is only chosen once it reaches the link. A withdrawal
  // planned against the default exit alone can stop the oncoming car
  // across the turn actually taken. In that case clear every exit.
  bool forkClear(int self, V2 q, float qyaw, float qhl, float qhw, float margin, float step) const {
    const Car& c = cars[self];
    const Path& turn = paths[c.path];
    if (!turn.conn || std::fabs(turn.turn) < 0.5f) return true;
    const Path& link = paths[turn.to];
    if (link.conn || link.ring || link.nexts.size() < 2 || link.len >= 2 * c.hl + kStandstillGap) return true;
    const Obb other = mkObb(q, qyaw, qhl, qhw);
    const float reach = len(q - link.pts.front()) + c.hl + qhl + 2.0f;
    std::vector<FS> fs; float dStop; int stopConn; V2 n; float depth;
    for (int exit : link.nexts) {
      walk(turn.to, 0, exit, c.lat, reach, step, false, 0, 0, fs, dStop, stopConn);
      for (const FS& f : fs)
        if (satObb(mkObb(f.p, yawOf(f.t), c.hl + margin, c.hw + margin), other, n, depth)) return false;
    }
    return true;
  }
