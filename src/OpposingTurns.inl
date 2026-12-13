  // Included inside Motion::Impl. Where two one-way arms meet a two-way
  // street, opposing right turns can share space without their centrelines
  // crossing. A driver waiting on the approach (or backing onto it) still
  // has a chosen turn. Use it for both braking and the finer pass sweep.
  bool opposingTurns(const Car& a, const Car& b) const {
    const Path& p = paths[a.path];
    const Path& q = paths[b.path];
    if (!p.conn && !q.conn) return false;
    if ((!p.conn && a.nextConn < 0) || (!q.conn && b.nextConn < 0)) return false;
    const Path& x = p.conn ? p : paths[a.nextConn];
    const Path& y = q.conn ? q : paths[b.nextConn];
    if (x.node != y.node || x.turn <= 0 || y.turn <= 0) return false;

    const Edge& in = edges[paths[x.from].edge];
    const Edge& out = edges[paths[x.to].edge];
    const Edge& otherIn = edges[paths[y.from].edge];
    const Edge& otherOut = edges[paths[y.to].edge];
    if (in.ring || out.ring || otherIn.ring || otherOut.ring) return false;
    return (in.rev == paths[y.to].edge && out.oneway && otherIn.oneway) ||
           (out.rev == paths[y.from].edge && in.oneway && otherOut.oneway);
  }

  // The ordinary exit queue must have settled. In a head-on turn the
  // next decision can already be too late to leave room to withdraw.
  // The caller still requires the wait edge, heading and turn forecast.
  bool stoppedForTurn(const Car& c, const Car& q) const {
    return (q.why == 2 && q.speed < 0.05f && q.idle > 1.5f) ||
           (q.speed == 0 && opposingTurns(c, q));
  }
