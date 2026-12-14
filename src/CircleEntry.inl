// Inside Motion::Impl. Roundabout entries whose turn sweeps across the
// end of a circulating lane (docs/CircleEntry.md). Hooks: mustYield
// asks circleEntryBlocked before a traffic driver starts a ring entry,
// evalDrv uses circleEntryMustStop and lets circleEntryHold move a
// yielding driver's stop back, and fitSpawnSpeed calls circleEntrySpawn
// (docs/EntryRace.md).
static constexpr float kEntryClear = 0.15f;  // entrant sweep against a standing body (pass margin)
static constexpr float kHoldClear = 0.3f;    // waiting body against an occupant's remaining sweep

// Does car i, directly or through the drivers it waits on, wait on id?
bool circleEntryWaits(int i, uint32_t id) const {
  for (int hop = 0; hop < 6 && i >= 0 && i < int(cars.size()); ++hop) {
    const Car& q = cars[i];
    if (q.waitingFor == id || q.passId == id || q.yieldTo == id) return true;
    if (!q.waitingFor || q.waitingFor == kPlayerPass) return false;
    const uint32_t next = q.waitingFor;
    i = -1;
    for (int j = 0; j < int(cars.size()); ++j) if (cars[j].id == next) { i = j; break; }
  }
  return false;
}

// A standing car whose body lies in the swept path of our entry turn
// cannot be passed, only waited for. Starting the turn anyway leaves us
// stopped across its way while it gives way to the turn we occupy.
bool circleEntryBlocked(const Drv& d, int conn) const {
  if (d.self < 0 || d.self >= int(cars.size())) return false;  // traffic only
  const Path& C = paths[conn];
  if (paths[d.path].ring || paths[d.path].conn || !paths[C.to].ring) return false;
  const Car& c = cars[d.self];
  if (c.nextConn != conn) return false;
  for (int i = 0; i < int(cars.size()); ++i) {
    const Car& q = cars[i];
    if (i == d.self || q.speed >= 0.3f || q.backLeft > 0) continue;
    if (q.path == d.path || q.path == conn || q.path == C.to) continue;  // ordinary following
    if (len(q.p - d.p) > 25 || std::fabs(q.h - c.h) > 1.3f) continue;
    if (waitsOn(i, d.self) || circleEntryWaits(i, d.id)) continue;
    // Only our own turn and the ring lane it joins: sweep to its end.
    std::vector<FS> fs; float ds; int sc;
    const float to = (paths[d.path].len - d.s) + C.len + d.hl;
    walk(d.path, d.s, d.nextConn, d.lat, to, 0.25f, false, 0, 0, fs, ds, sc);
    const Obb other = mkObb(q.p, q.yaw, q.hl, q.hw);
    for (const FS& f : fs) {
      V2 n; float depth;
      if (satObb(mkObb(f.p, yawOf(f.t), d.hl + kEntryClear, d.hw + kEntryClear), other, n, depth)) {
        roomDbg = i;
        whyDbg = 100000 + q.path;
        return true;
      }
    }
  }
  return false;
}

// A driver inside comfortable braking distance of its line counts as
// committed and skips the give-way. At a ring merge that is wrong when a
// driver still on a conflicting turn will sweep across our path: we must
// stop for its body anyway, and stopping deep in the mouth leaves us in
// that driver's corridor. Give way at the line while a firm stop is
// still possible.
bool circleEntryMustStop(const Drv& d, int conn, float stop) const {
  if (d.self < 0 || d.self >= int(cars.size()) || stop < 0) return false;
  const Path& C = paths[conn];
  if (!paths[C.to].ring || paths[d.path].conn) return false;
  const float u = std::max(d.speed, 0.0f);
  if (stop - d.hl - 0.3f < u * u / (2 * 8.0f)) return false;  // too late: keep the existing rules
  std::vector<FS> mine; float ds; int sc;
  walk(d.path, d.s, d.nextConn, d.lat, stop + C.len, 0.25f, false, 0, 0, mine, ds, sc);
  for (int c2 : C.conflicts) {
    if (paths[c2].to != C.to) continue;
    for (int i = 0; i < int(cars.size()); ++i) {
      const Car& q = cars[i];
      if (i == d.self || q.path != c2 || std::fabs(q.h - cars[d.self].h) > 1.3f || circleEntryWaits(i, d.id)) continue;
      std::vector<FS> fs;
      walk(q.path, q.s, q.nextConn, q.lat, paths[c2].len - q.s + q.hl, 0.25f, false, 0, 0, fs, ds, sc);
      for (const FS& a : mine) {
        if (a.d < stop - d.hl) continue;  // only beyond our line
        const Obb body = mkObb(a.p, yawOf(a.t), d.hl, d.hw);
        for (const FS& f : fs) {
          V2 n; float depth;
          if (len(f.p - a.p) < d.hl + q.hl + 1 && satObb(body, mkObb(f.p, yawOf(f.t), q.hl, q.hw), n, depth)) {
            roomDbg = i;
            whyDbg = 100000 + c2;
            return true;
          }
        }
      }
    }
  }
  return false;
}

// Our body standing x metres ahead, widened by the hold margin, against
// a set of swept bodies.
bool circleEntryStandClear(const Drv& d, const std::vector<FS>& fs, const std::vector<Obb>& sweep, float x) const {
  size_t k = 0;
  while (k + 1 < fs.size() && fs[k + 1].d <= x) ++k;
  const Obb body = mkObb(fs[k].p, yawOf(fs[k].t), d.hl + kHoldClear, d.hw + kHoldClear);
  V2 n; float depth;
  for (const Obb& o : sweep) if (satObb(body, o, n, depth)) return false;
  return true;
}

// We give way at a ring merge to a driver still on a conflicting turn.
// Stand where our body clears the rest of that driver's sweep, so it
// can complete the turn and we never stand in its corridor.
void circleEntryHold(const Drv& d, int conn, float brake, float& stop) const {
  if (d.self < 0 || d.self >= int(cars.size()) || stop < 0) return;
  const Path& C = paths[conn];
  if (!paths[C.to].ring || paths[d.path].conn) return;
  std::vector<Obb> sweep;
  for (int c2 : C.conflicts) {
    if (paths[c2].to != C.to && !paths[paths[c2].to].ring) continue;
    for (int i = 0; i < int(cars.size()); ++i) {
      const Car& q = cars[i];
      if (i == d.self || q.path != c2 || std::fabs(q.h - cars[d.self].h) > 1.3f) continue;
      std::vector<FS> fs; float ds; int sc;
      walk(q.path, q.s, q.nextConn, q.lat, paths[c2].len - q.s + q.hl, 0.25f, false, 0, 0, fs, ds, sc);
      for (const FS& f : fs) sweep.push_back(mkObb(f.p, yawOf(f.t), q.hl, q.hw));
    }
  }
  if (sweep.empty()) return;
  // IDM brings the centre to rest about this far ahead (gap = s0).
  const float rest = stop - d.hl - 0.8f;
  if (rest <= 0) return;
  std::vector<FS> fs; float ds; int sc;
  walk(d.path, d.s, d.nextConn, d.lat, rest + 0.5f, 0.25f, false, 0, 0, fs, ds, sc);
  if (circleEntryStandClear(d, fs, sweep, rest)) return;
  for (float x = rest - 0.25f; x >= std::max(0.0f, rest - 6.0f); x -= 0.25f) {
    if (!circleEntryStandClear(d, fs, sweep, x)) continue;
    // Keep the normal rules for a driver too close to stop there.
    if (x < brake) return;
    stop -= rest - x;
    return;
  }
}

// A car is spawned at lane speed wherever the spawner finds room. Just
// short of a ring merge that can leave it unable to give way at its line
// to a driver already in, or committed to, the conflicting turn into the
// same ring lane. It then stops past its line in that driver's sweep and
// the two hold each other for good (docs/EntryRace.md: car 885 appeared
// 18 m short of its line at 16.7 m/s, 0.4 s before 873 entered 6448).
// Spawn it no faster than it can stop at its give-way at comfortable
// braking. Called from fitSpawnSpeed only; driving cars are unchanged.
void circleEntrySpawn(Car& c) const {
  if (c.nextConn < 0) return;
  std::vector<FS> fs; float stop; int conn;
  walk(c.path, c.s, c.nextConn, c.lat, 48.0f, 2.0f, false, 0, 0, fs, stop, conn);
  if (conn < 0 || stop < 0 || stop >= 50) return;
  const Path& C = paths[conn];
  if (!paths[C.to].ring) return;
  for (int c2 : C.conflicts) {
    if (paths[c2].to != C.to) continue;
    for (const Car& q : cars) {
      if (std::fabs(q.h - c.h) > 1.3f || q.speed < 0.3f) continue;
      bool claims = q.path == c2;
      if (!claims && q.nextConn == c2) {
        // Past its line, or committed as evalDrv counts it: inside
        // comfortable braking distance of the line.
        std::vector<FS> qs; float qStop; int qConn;
        walk(q.path, q.s, q.nextConn, q.lat, 48.0f, 2.0f, false, 0, 0, qs, qStop, qConn);
        claims = qConn == c2 && q.speed > 2.0f && (qStop < -0.5f || qStop - q.hl < q.speed * q.speed / (2 * 5.5f));
      }
      if (!claims) continue;
      // IDM brings the centre to rest about hl + 0.8 m short of the stop.
      const float room = std::max(0.0f, stop - c.hl - 0.8f - 0.5f);
      c.speed = std::min(c.speed, std::sqrt(2 * kComfortBrake * room));
      return;
    }
  }
}
