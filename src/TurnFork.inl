// Turn fork (docs/TurnFork.md), included inside Motion::Impl and asked by
// mustYield before a traffic driver starts a turn.
//
// Where two junction nodes sit closer together than a car, the link between
// them has no room to stand on. A driver who starts the first turn is
// committed to the next one as well. When another turn that the next one
// gives way to sweeps across the first turn itself, the two drivers meet
// with nowhere to wait, and each holds the other in its corridor for good
// (Abraj ring, entries 12135 and 12139). Treat such a pair of turns like
// conflicting turns at one node: do not start ours while the other turn is
// in use or about to be, in either order of arrival. Moving traffic,
// priority, the pair forecasts and every check after entry are unchanged.

static constexpr float kTurnForkClear = 0.15f;  // same margin as a pass sweep

// Free centreline between the end of turn `in` and the start of turn `out`.
float turnForkRoom(int in, int out) const {
  return paths[paths[in].to].len - paths[in].outTrim - paths[out].inTrim;
}

// Where along `turn` car q still sweeps: its place on the turn, 0 when it
// is committed to start it (the evalDrv rule), otherwise -1.
float turnForkFrom(const Car& q, int turn) const {
  if (q.path == turn) return q.s;
  if (q.nextConn != turn || paths[q.path].conn) return -1;
  const float line = paths[q.path].len - std::max(paths[turn].inTrim, paths[q.path].stopTrim) - q.s;
  return q.speed > 2.0f && line - q.hl < sq(q.speed) / (2 * 5.5f) ? 0.0f : -1.0f;
}

// Do bodies driven along turn a (from sa) and turn b (from sb) meet?
bool turnForkMeet(int a, float sa, float ahl, float ahw, int b, float sb, float bhl, float bhw) const {
  const Path& A = paths[a];
  const Path& Bp = paths[b];
  const float reach = sq(ahl + ahw + bhl + bhw);
  for (float x = std::max(0.0f, sa);; x = std::min(A.len, x + 0.25f)) {
    const Smp p = sampleAt(A, x);
    const Obb me = mkObb(p.p, yawOf(p.t), ahl, ahw);
    for (float y = std::max(0.0f, sb);; y = std::min(Bp.len, y + 0.25f)) {
      const Smp q = sampleAt(Bp, y);
      V2 d = q.p - p.p, n; float depth;
      if (dot(d, d) < reach && std::fabs(q.h - p.h) <= 1.3f &&
          satObb(me, mkObb(q.p, yawOf(q.t), bhl, bhw), n, depth)) return true;
      if (y >= Bp.len) break;
    }
    if (x >= A.len) return false;
  }
}

bool turnForkBlocked(const Drv& d, int conn, const std::vector<Body>&) const {
  if (d.self < 0 || d.self >= int(cars.size())) return false;  // traffic only
  const Path& C = paths[conn];
  const float hl = d.hl + kTurnForkClear, hw = d.hw + kTurnForkClear;
  for (int i = 0; i < int(cars.size()); ++i) {
    const Car& q = cars[i];
    if (i == d.self || std::fabs(q.h - cars[d.self].h) > 1.3f || len(q.p - d.p) > 60) continue;
    // Our turn feeds a short link; its next turn gives way to q's turn.
    if (!paths[C.to].conn)
      for (int next : paths[C.to].nexts) {
        if (turnForkRoom(conn, next) >= 2 * d.hl) continue;
        for (int c2 : paths[next].conflicts) {
          const float from = c2 == conn ? -1 : turnForkFrom(q, c2);
          if (from < 0 || waitsOn(i, d.self) || !turnForkMeet(conn, 0, hl, hw, c2, from, q.hl, q.hw)) continue;
          roomDbg = i; whyDbg = 100000 + c2;
          return true;
        }
      }
    // q's turn feeds a short link; its next turn gives way to ours.
    const int turn = paths[q.path].conn ? q.path : q.nextConn;
    if (turn < 0 || turn == conn || paths[paths[turn].to].conn) continue;
    for (int next : paths[paths[turn].to].nexts) {
      if (std::find(C.conflicts.begin(), C.conflicts.end(), next) == C.conflicts.end() ||
          turnForkRoom(turn, next) >= 2 * q.hl) continue;
      const float from = turnForkFrom(q, turn);
      if (from < 0 || waitsOn(i, d.self) || !turnForkMeet(conn, 0, hl, hw, turn, from, q.hl, q.hw)) continue;
      roomDbg = i; whyDbg = 100000 + turn;
      return true;
    }
  }
  return false;
}
