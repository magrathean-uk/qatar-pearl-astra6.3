// Queue priority: a give-way target queued behind the subject cannot arrive first (docs/QueuePriority.md), included
// inside Motion::Impl and consulted from mustYield's gap-acceptance loop, after the stock waitsOn skip and the
// conflict and distance filters. waitsOn only trusts a leader chain whose every member has stood 2 s at <= 0.3 m/s.
// A follower that creeps up behind the subject's body whenever a few centimetres open restarts its idle clock each
// time, so the subject keeps giving way to a car that is physically queued behind it (key 2 seed 5762, Medina shallow
// fork at 151,-182: 481 on lane 713 for 7123 gives way to 423 on lane 1822 for 7124, the higher-priority movement,
// while 423's corridor ends on 481's body 1 m ahead; both creep 3 m in 40 s).
//
// queuedBehindSubject(a, self): true when car a stands (at most waitsOn's 0.3 m/s, with no idle clock) and its own
// lane holds, short of a's stop line, the body of its leader, and that leader is the subject or is held, standing, the
// same way, hop by hop (at most five, as waitsOn) back to the subject. Each hop needs the leader recorded by the last
// decision (the corridor body or the swept-path blocker), the leader's centre in front of the follower on the same deck
// (1.3 m, the fleet's deck tolerance), and the gap to it shorter than the follower's remaining distance to its stop
// line, so the leader stands between the follower and the conflict. At the last hop the subject must also head the
// follower's way (cosine > 0): a queue, fork or merge, never a body across or against the follower's lane. A moving,
// reversing or pass-holding car is never treated as a plain follower; moving approaches keep the stock gap check
// (allowing moving followers lost 640 m on key 2 seed 2011 by 285 s, one 66.6 s stop).
// The stock check is untouched: this only skips a gap claim that could not be taken. Collision, spacing, corridor,
// swept-path and merge checks, waitsOn, BackingPeer and every other guard run as before. Traffic subjects only (the
// Cruiser keeps its own recovery). No ids, places or timers.
bool queuePriorityOn = true;  // test seam: false gives the stock decision exactly

bool queuedBehindSubject(int a, int self) const {
  if (!queuePriorityOn || self < 0 || self >= int(cars.size())) return false;
  for (int hop = 0; hop < 5 && a >= 0 && a < int(cars.size()) && a != self; ++hop) {
    const Car& q = cars[a];
    if (q.speed > 0.3f || q.backLeft > 0 || q.passId || q.nextConn < 0) return false;
    const Path& lane = paths[q.path];
    if (lane.conn) return false;
    const int lead = q.leaderDbg;
    if (lead < 0 || lead >= int(cars.size()) || lead == a) return false;
    const float toLine = lane.len - paths[q.nextConn].inTrim - q.s;
    if (!(q.gapDbg < toLine)) return false;  // the leader's body lies past the stop line, or there is none
    const Car& l = cars[lead];
    if (std::fabs(l.h - q.h) > 1.3f || dot(l.p - q.p, fwd2(q.yaw)) <= 0) return false;
    if (lead == self) return dot(fwd2(l.yaw), fwd2(q.yaw)) > 0;
    a = lead;
  }
  return false;
}
