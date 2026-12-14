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
// Cruiser's stopped wait cycle, the Cruiser faces against the exit lane and
// stands outside it (2 m lateral, the traffic test), and the turn's whole
// swept path plus standing room keeps the 0.4 m pass clearance from the
// Cruiser's body at 0.125 m steps. Every other room, conflict, exit sweep
// and following check still applies.
//
// The allowance is one continuous episode: one car, one turn, one Cruiser
// standstill (same pose, hold time only growing), asked again at least every
// kThirdWaitGap. The proof must hold on every ask for kThirdWaitConfirm
// before it opens; once open it lasts while the same car finishes its
// approach and the geometry stays clear. Any gap, withdrawal, leaving the
// approach, another turn, a moved or re-held Cruiser, a removed car or a
// reset ends it, and a reused id starts from nothing. One episode at a time:
// a second car waits for the first episode to end (never more permissive).
static constexpr float kThirdWaitConfirm = 0.25f;  // s, longer than the slowest decision interval (0.09 s)
static constexpr float kThirdWaitGap = 0.2f;       // s, longest silence an episode survives
struct ThirdWaitEpisode {
  uint32_t car = 0; int conn = -1; float pilotX = 0, pilotZ = 0, pilotYaw = 0, held = 0, since = 0, at = 0; bool open = false;
};
mutable ThirdWaitEpisode thirdWait;
void thirdWaitReset() const { thirdWait = {}; }

// The stored episode still describes this car, this turn and this standstill.
bool thirdWaitLive(uint32_t id, int conn) const {
  const ThirdWaitEpisode& e = thirdWait;
  return e.car != 0 && e.car == id && e.conn == conn && simTime >= e.at && simTime - e.at <= kThirdWaitGap &&
         ap.held + 1e-4f >= e.held && len(P.p - V2{e.pilotX, e.pilotZ}) < 0.05f && std::fabs(wrap(P.yaw - e.pilotYaw)) < 0.01f &&
         std::any_of(cars.begin(), cars.end(), [&](const Car& o) { return o.id == id; });
}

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
  // An episode nobody renewed in time is over, whoever asks.
  if (thirdWait.car && !thirdWaitLive(thirdWait.car, thirdWait.conn)) thirdWaitReset();
  const bool mine = thirdWait.car == c.id;
  const auto end = [&] { if (mine) thirdWaitReset(); return false; };
  if (thirdWait.car && !mine) return false;  // another car's episode runs
  const bool approach = !paths[c.path].conn && c.nextConn == conn && d.nextConn == conn && paths[conn].from == c.path &&
                        c.backLeft <= 0 && c.giveWay <= 0 && !paths[conn].ring;
  if (!approach || (mine && thirdWait.conn != conn) || !thirdWaitClear(c, conn, es, b)) return end();
  const bool open = mine && thirdWait.open;
  if (!open && (ap.held < kRecoveryDelay || c.speed > 0.1f || c.waitingFor != kPlayerPass || c.stoppedFor < 1.5f ||
                !inPilotWaitCycle(c.id)))
    return end();
  if (!mine) thirdWait = {c.id, conn, P.p.x, P.p.z, P.yaw, ap.held, simTime, simTime, false};
  thirdWait.at = simTime;
  thirdWait.held = ap.held;
  // The cycle must survive a full round of fresh decisions first.
  if (!open && simTime - thirdWait.since < kThirdWaitConfirm) return false;
  thirdWait.open = true;
  return true;
}

#include "BridgeWait.inl"  // chooseClearTurn: standing waiter across the arc
