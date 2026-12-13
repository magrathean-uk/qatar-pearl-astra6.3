// Turn fork (docs/TurnFork.md), included inside Motion::Impl and asked by
// mustYield before a traffic driver starts a turn.
//
// Two entries onto the same roundabout can sit closer together than a car,
// with only a short ring lane between their nodes. A driver who starts the
// first entry is committed to the ring turn at the next node as well, and
// that ring turn gives way to the second entry. When the second entry's sweep
// crosses the first entry itself, the two drivers meet with nowhere to wait
// and each holds the other in its corridor for good (Abraj ring, entries
// 12135 and 12139). Treat that pair of entries like conflicting turns at one
// node: do not start ours while the other is in use or about to be, in either
// order of arrival.
//
// Only that shape qualifies: both turns enter the ring from outside it, the
// link between them is the ring lane they share, and the ring turn after it
// merges onto the ring lane the other entry joins. Ordinary junctions, ring
// exits and turns a driver might only take later keep the usual right of way.

static constexpr float kTurnForkClear = 0.15f;  // same margin as a pass sweep

// Free centreline between the end of turn `in` and the start of turn `out`.
float turnForkRoom(int in, int out) const {
  return paths[paths[in].to].len - paths[in].outTrim - paths[out].inTrim;
}

bool turnForkEntry(int c) const {
  return c >= 0 && paths[c].conn && !paths[paths[c].from].ring && paths[paths[c].to].ring;
}

// Entry `first` joins a ring lane too short to stand on (for half length
// hl), whose ring turn `next` gives way to entry `second` onto the lane
// that `next` feeds: the two entries must cross straight after each other.
bool turnForkPair(int first, int next, int second, float hl) const {
  if (first == second || !turnForkEntry(first) || !turnForkEntry(second)) return false;
  const Path& N = paths[next];
  if (!N.conn || N.from != paths[first].to || !paths[N.to].ring || paths[second].to != N.to) return false;
  if (std::find(N.conflicts.begin(), N.conflicts.end(), second) == N.conflicts.end()) return false;
  return turnForkRoom(first, next) < 2 * hl;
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

bool turnForkHold(const Drv& d, int conn, int i, int turn, float from, int order) const {
#ifdef PEARL_TURNFORK_TRACE
  std::fprintf(stderr, "turnfork t=%.2f car %u conn %d holds for car %u turn %d from %.2f order %d\n",
               simTime, d.id, conn, cars[i].id, turn, from, order);
#else
  (void)d; (void)conn; (void)from; (void)order;
#endif
  roomDbg = i; whyDbg = 100000 + turn;
  return true;
}

bool turnForkBlocked(const Drv& d, int conn, const std::vector<Body>&) const {
  if (d.self < 0 || d.self >= int(cars.size())) return false;  // traffic only
  if (!turnForkEntry(conn)) return false;
  const Path& C = paths[conn];
  const float hl = d.hl + kTurnForkClear, hw = d.hw + kTurnForkClear;
  for (int i = 0; i < int(cars.size()); ++i) {
    const Car& q = cars[i];
    if (i == d.self || std::fabs(q.h - cars[d.self].h) > 1.3f || len(q.p - d.p) > 60) continue;
    const int turn = paths[q.path].conn ? q.path : q.nextConn;
    if (!turnForkEntry(turn) || turn == conn) continue;
    // 1. We enter first; our ring turn gives way to q's entry.
    for (int next : paths[C.to].nexts) {
      if (!turnForkPair(conn, next, turn, d.hl)) continue;
      const float from = turnForkFrom(q, turn);
      if (from < 0 || waitsOn(i, d.self) || !turnForkMeet(conn, 0, hl, hw, turn, from, q.hl, q.hw)) continue;
      return turnForkHold(d, conn, i, turn, from, 1);
    }
    // 2. q enters first; its ring turn gives way to our entry.
    for (int next : paths[paths[turn].to].nexts) {
      if (!turnForkPair(turn, next, conn, q.hl)) continue;
      const float from = turnForkFrom(q, turn);
      if (from < 0 || waitsOn(i, d.self) || !turnForkMeet(conn, 0, hl, hw, turn, from, q.hl, q.hw)) continue;
      return turnForkHold(d, conn, i, turn, from, 2);
    }
  }
  return false;
}
