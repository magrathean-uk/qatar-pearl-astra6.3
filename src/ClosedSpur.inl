// Included inside Motion::Impl (docs/ClosedSpur.md).
//
// A closed spur is a short side branch off a through road that leads only
// into dead ends: a lane outside mainNet that does have ways on, every one
// of them into a terminal lane with no way on (no U-turn). Cars in a dead
// end stay until they are out of view, so while the player waits nearby a
// full spur never empties. A through-road driver held at its give-way line
// for room on that spur (why 2) then holds everyone queued behind it, the
// player included, for good: Street 110 side branch at 764,-610, lane 1517
// into 4153 through connector 8959, where cars waiting for 12844 could not
// enter the fully occupied 11.5 m terminal 4155 (key 2, seeds 12345 and
// 3201).
//
// leaveQueue already lets a stalled driver take another legal turn when the
// car in its way stands on a terminal lane. closedSpurStalled extends that
// proof one lane deeper, and only when it is proven by the present state:
//   - the lane the waiting driver would enter is outside mainNet and every
//     way on from it ends in a dead end;
//   - the car in the way stands on that lane;
//   - every dead end has no room for each car on the spur lane, both by
//     the nominal storage deadEndFull counts and by the space actually
//     left behind the rearmost body in it;
//   - every car on the spur lane, its exit connectors and its dead ends
//     has stood still for kSpurStill seconds.
// leaveQueue then judges each other exit exactly as it does for the
// terminal case: before its start (the last physical through turn), not
// tight, into mainNet, not yielding, with gap for the whole car and
// positive acceleration. Too late, no such exit, or any movement in the
// spur: the choice stands. No random draw, no position or speed change.

static constexpr float kSpurStill = 3.0f;  // s every spur car must have stood

// Length from a dead end's entry to the tail of its rearmost body, or the
// whole usable lane when it is empty.
float closedSpurSpace(int conn) const {
  const Path& C = paths[conn];
  const Path& T_ = paths[C.to];
  float tail = T_.len;
  for (const Car& q : cars) {
    if (q.path == C.to) tail = std::min(tail, q.s - q.hl);
    else if (paths[q.path].conn && paths[q.path].to == C.to) tail = std::min(tail, C.outTrim);  // entering now
  }
  return tail - C.outTrim;
}

// The spur lane, its exit connectors and the dead ends they enter.
bool inClosedSpur(int spur, int path) const {
  if (path == spur) return true;
  for (int n : paths[spur].nexts) if (path == n || path == paths[n].to) return true;
  return false;
}

bool closedSpurStalled(const Car& c, int room) const {
  if (mainNet.empty() || c.nextConn < 0 || room < 0 || room >= int(cars.size())) return false;
  const int spur = paths[c.nextConn].to;
  const Path& S = paths[spur];
  // A through lane, or a plain terminal (leaveQueue's own terminal case).
  if (mainNet[spur] || S.nexts.empty() || cars[room].path != spur) return false;
  for (int n : S.nexts) {
    const int end = paths[n].to;
    if (mainNet[end] || !paths[end].nexts.empty()) return false;  // a way on: not closed
  }
  int onSpur = 0;
  for (int i = 0; i < int(cars.size()); ++i) {
    const Car& q = cars[i];
    if (&q == &c || !inClosedSpur(spur, q.path)) continue;
    if (q.speed > 0.1f || q.idle < kSpurStill || q.backLeft > 0) return false;  // still settling
    if (q.path != spur) continue;
    ++onSpur;
    // No dead end can take this car, by storage or by the space left.
    for (int n : S.nexts)
      if (!deadEndFull(i, n) || closedSpurSpace(n) >= standingRoom(q.hl)) return false;
  }
  return onSpur > 0;
}
