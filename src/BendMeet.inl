// Included inside Motion::Impl after the pass rules (docs/BendMeet.md).
// A one-way pair can taper into one node: Qanat 2241/2242 at 682.5,-106.2
// run 0.25 m apart per metre from that node. On key 4, seed 3201, car 285
// stood on 2242 with its centre 1 m off the oncoming lane, nose to nose
// with car 303 on 2241. Neither swept path cleared the other, so the pair
// formed a two-car wait cycle. Its existing withdrawal (easeBack: 303 and
// 219 back 1.5 m together) was refused because 303's reverse arc passes
// within the 0.3 m planning cushion of car 147, stopped beside it on 2242,
// waiting on 303 and heading the queue that holds 285. Car 147 is not in the
// cycle, its own lane is clear, and its swept body clears 303 by more than
// the 0.15 m pass margin. After proven stagnation let only that car go past.
// With the fix the Cruiser later stood in 285's place, car 277 beside 303:
// the same lock with the Cruiser as the other cycle member.
// No clearance changes: the pass ignores 303 as a corridor leader only,
// brakeForPair and sweptBlocker still check every step against real bodies.
static constexpr float kBendMeetDelay = 5.0f;  // seconds both cars have stood in this wait
bool bendMeetPass(Car& c, const DrvOut& o) {
  const int self = int(&c - cars.data()), k = o.leader;
  if (c.passId || c.backLeft > 0 || c.giveWay > 0 || o.yielding || c.speed > 0.05f || c.stoppedFor < kBendMeetDelay ||
      c.lat != c.latTarget || k < 0 || k >= int(cars.size()) || k == self || c.waitingFor != cars[k].id) return false;
  const Car& q = cars[k];
  if (q.passId || q.backLeft > 0 || q.giveWay > 0 || q.speed > 0.05f || q.stoppedFor < kBendMeetDelay || q.lat != q.latTarget ||
      c.path == q.path || paths[c.path].conn || paths[q.path].conn || dot(fwd2(c.yaw), fwd2(q.yaw)) > -0.5f ||
      !sideBy(c.p, c.yaw, c.hl, q.p, false) || cycleLength(c.id) != 0 || cycleLength(q.id) != 2) return false;
  // The other member of the cycle, a car or the standing Cruiser, waits on q from
  // behind us on our own lane: our departure is what opens its queue and q's withdrawal.
  bool behind = false;
  if (q.waitingFor == kPlayerPass)
    behind = ap.waitingFor == q.id && ap.path == c.path && ap.s < c.s && std::fabs(P.u) < 0.05f &&
             headOn(P.p, P.yaw, HL, q.p, q.yaw, false);
  else
    for (const Car& r : cars)
      if (r.id == q.waitingFor)
        behind = r.waitingFor == q.id && r.path == c.path && r.s < c.s && r.speed <= 0.05f &&
                 headOn(r.p, r.yaw, r.hl, q.p, q.yaw, false);
  if (!behind || !sweepClear(self, q)) return false;
  c.passId = q.id;
  return true;
}
