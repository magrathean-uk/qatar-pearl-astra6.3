// Included inside Motion::Impl. See docs/ThirdWait.md.
//
// noRoom counts the Cruiser as standing in a turn's exit whenever its
// centre is within 4.5 m of the exit point, whatever lane it is on and
// whichever way it faces. Seed 3201, start 5 at 1296.5,209.9: car 268 on
// 2876 held its left turn 7286 into 774 for the Cruiser stopped beside
// that exit in the opposing lane 775 (3.1 m across, facing the other way).
// The Cruiser waited on car 244 turning out of 775, and 244 on 268: a
// stopped three-way cycle that never opened.
//
// Only in that proven state the Cruiser stops counting as the exit's
// occupant: the Cruiser has stood still for the recovery delay, the turning
// car stands at its own line waiting on the Cruiser and belongs to the
// Cruiser's stopped wait cycle (seen again after every member has made a
// fresh decision, 0.25 s, so a stale wait edge never triggers it), the Cruiser faces against the exit lane
// and stands outside it (2 m lateral, the traffic test), and the turn's
// whole swept path plus standing room keeps the 0.4 m pass clearance from
// the Cruiser's body at 0.125 m steps. Every other room, conflict, exit
// sweep and following check still applies. The release holds while the
// same car finishes its approach to the line on the same turn, the
// Cruiser stays put and the geometry stays clear, so its own movement does
// not re-close the cycle half a metre later.
static constexpr float kThirdWaitConfirm = 0.25f;  // s, longer than the slowest decision interval (0.09 s)
mutable uint32_t thirdWaitId = 0, thirdWaitSeen = 0;
mutable int thirdWaitConn = -1;
mutable float thirdWaitSince = 0;

bool thirdWaitClear(const Car& c, int conn, const Smp& es, const Body& b) const {
  if (b.owner != -1 || b.ghost || len(b.v) > 0.05f || std::fabs(P.u) > 0.05f || pilotSweep.empty()) return false;
  const V2 r = b.p - es.p;
  if (dot(fwd2(b.yaw), es.t) > -0.7f || std::fabs(dot(r, perp(es.t))) < 2.0f) return false;
  const Path& C = paths[conn];
  std::vector<FS> fs; float dStop; int stopConn;
  walk(c.path, c.s, conn, c.lat, std::max(0.0f, paths[c.path].len - c.s) + C.len + 2 * c.hl + 3.0f, 0.125f, false, 0, 0, fs,
       dStop, stopConn);
  if (fs.empty()) return false;
  const Obb body = mkObb(b.p, b.yaw, b.hl, b.hw);
  V2 n; float depth;
  for (const FS& f : fs) {
    if (std::fabs(f.h - b.h) > 2.5f) continue;
    if (satObb(mkObb(f.p, yawOf(f.t), c.hl + 0.4f, c.hw + 0.4f), body, n, depth)) return false;
  }
  return true;
}

bool thirdWaitRoom(const Drv& d, int conn, const Smp& es, const Body& b) const {
  if (d.self < 0 || d.self >= int(cars.size())) return false;
  const Car& c = cars[d.self];
  const Path& here = paths[c.path];
  const bool approach = !here.conn && c.nextConn == conn && d.nextConn == conn && paths[conn].from == c.path &&
                        c.backLeft <= 0 && c.giveWay <= 0 && !paths[conn].ring;
  if (!approach) {
    if (thirdWaitId == c.id) thirdWaitId = 0, thirdWaitConn = -1;
    return false;
  }
  const bool held = thirdWaitId == c.id && thirdWaitConn == conn;
  if (!held && (ap.held < kRecoveryDelay || c.speed > 0.1f || c.waitingFor != kPlayerPass || c.stoppedFor < 1.5f ||
                !inPilotWaitCycle(c.id) || !thirdWaitClear(c, conn, es, b))) {
    if (thirdWaitSeen == c.id) thirdWaitSeen = 0;
    return false;
  }
  if (!held) {
    // The cycle must survive a full round of fresh decisions first.
    if (thirdWaitSeen != c.id) { thirdWaitSeen = c.id; thirdWaitSince = simTime; return false; }
    if (simTime - thirdWaitSince < kThirdWaitConfirm) return false;
  } else if (!thirdWaitClear(c, conn, es, b)) {
    thirdWaitId = 0, thirdWaitConn = -1;
    return false;
  }
  thirdWaitSeen = 0;
  thirdWaitId = c.id;
  thirdWaitConn = conn;
  return true;
}
