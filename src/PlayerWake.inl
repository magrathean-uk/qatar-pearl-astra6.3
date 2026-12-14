// Included inside Motion::Impl (src/Motion.cpp). See docs/PlayerWake.md.
//
// buildBodies adds two straight look-ahead ghosts for the Cruiser, 0.7 s and
// 1.4 s along its present velocity. evalDrv treats a ghost on its corridor
// like a body. On a turn the Cruiser does not drive that straight line: start
// 7 / 3201 on the incident geometry, 12.75 s, a turning car on a connector has
// the Cruiser 13 m ahead of its nose and facing it, about to follow it round
// the same turn. The pilot already waits on that car and its rolled-forward
// sweep never reaches it, yet the straight 1.4 s ghost sits on the car's own
// footprint: gap 0, -9.5 m/s^2 for 0.18 s, 3.6 to 1.8 m/s, and the Cruiser
// behind is held up in turn.
//
// Narrow exception, one (ghost, corridor sample) pair at a time:
// - only the Cruiser's look-ahead ghosts, never its real body (a separate,
//   non-ghost body that this never touches);
// - only under the autopilot, whose sweep (predictPilot) rolls the measured
//   pose and steering forward along the route it will drive. Manual driving
//   has no sweep, so every ghost stands;
// - only when the pilot is itself waiting on this very driver (measured: the
//   last pilot decision named it), so the Cruiser holds back for it anyway;
// - only when that sweep reaches at least as far as the ghost does, and with a
//   margin misses both the driver's body at the hit sample and its present
//   body;
// - only in the bend class (playerWakeBend): the ghost lands on the car where it
//   stands, the car is ahead, facing and driving against the Cruiser, and the
//   real sweep turns sharply away from it. A crossing car met further down its
//   corridor, a car heading away, or a few degrees of pilot deflection keep the
//   ghost (route 7 / 12345, 91.9 s: one such spare cost a 144 m/s^2 fleet stop). Any sample the real sweep does meet keeps the ghost hit: cut-ins,
//   oncoming, crossing and side slips the pilot really drives stay forecast.
// The same test covers BrakeWatch's fine walk on sharp connectors, which saw
// the ghost first (12.75-12.79 s, between two coarse samples): a Cruiser ghost
// is left out of that walk only when every fine sample it meets passes it.
// Nothing else changes: other bodies, other cars' ghosts, give-ways, sweeps
// and swept-body guards decide as before. playerWakeSpared counts the spared
// (ghost, sample) pairs of the coarse corridor and the ghosts left out of a fine walk.

static constexpr float kWakeMargin = 0.35f;  // m round the pilot footprints, as yieldMeeting's opposing test
static constexpr float kWakeDeck = 1.3f;     // m: pilotContact ignores footprints further apart in height

static constexpr float kWakeTurnCos = 0.866f;  // sweep turn of at least 30 degrees by its end
static constexpr float kWakeFacing = 0.866f;  // the car faces the Cruiser within 30 degrees
static constexpr float kWakeOpposed = -0.5f;  // and drives at least 120 degrees against its heading

mutable unsigned playerWakeSpared = 0;
mutable unsigned playerWakeExcluded = 0;  // (ghost, sample) pairs the sweep test alone would spare, outside the bend class

// True when this Cruiser ghost meeting the driver's corridor at sample f is not the Cruiser's real course.
bool playerWakeSpare(const Drv& d, const Body& b, const FS& f) const {
#ifdef PEARL_PLAYERWAKE_OFF
  (void)d; (void)b; (void)f;
  return false;
#else
  if (!playerWakeBase(d, b, f)) return false;
  if (playerWakeBend(d, f)) return true;
#ifdef PEARL_PLAYERWAKE_TRACE
  playerWakeTrace("excluded", d, b, f);
#endif
  ++playerWakeExcluded;
  return false;
#endif
}

// The sweep test alone (the rule before the bend qualification): pilot waits on d, sweep long enough, sweep clear of
// d at f and at its present pose.
bool playerWakeBase(const Drv& d, const Body& b, const FS& f) const {
  if (!b.ghost || b.owner != -1 || d.self < 0 || pilotSweep.empty() || ap.waitingFor != d.id) return false;
  if (std::fabs(b.h - f.h) > kWakeDeck || std::fabs(pilotSweep.front().h - f.h) > kWakeDeck) return false;
  // The sweep must cover everything the ghost claims, the Cruiser's length included.
  if (pilotSweep.back().d < len(b.p - P.p) + HL) return false;
  if (pilotContact(Obb{f.p, f.t, perp(f.t), d.hl, d.hw}, f.h, kWakeMargin) < 1e8f) return false;
  return pilotContact(mkObb(d.p, d.yaw, d.hl, d.hw), f.h, kWakeMargin) > 1e8f;
}

// The one physical class the exception is for: a car standing or creeping head-on at the Cruiser's nose while the
// Cruiser's real course bends sharply away from it, so the straight ghost lands on the car where it is now.
// - the meeting is at the car's present footprint: corridor sample within its half length (incident: 0.0-0.2 m);
//   a ghost that lands further down the car's corridor is a crossing or a different approach and stands;
// - the car is ahead of the Cruiser, faces it (cos >= 0.87) and drives against its heading (>= 120 degrees;
//   incident: 163-166 degrees, facing 1.00). A car heading away, alongside or crossing keeps the ghost;
// - the sweep turns at least 30 degrees from the Cruiser's heading by its end (incident 53 degrees), and to the
//   side away from the car. A few degrees of pilot deflection keeps the ghost.
bool playerWakeBend(const Drv& d, const FS& f) const {
  if (pilotSweep.size() < 2 || f.d > d.hl) return false;
  const V2 f0 = pilotSweep.front().box.f, fe = pilotSweep.back().box.f, rel = d.p - P.p, side = perp(f0);
  const float dist = len(rel);
  if (dist < 1e-3f || dot(rel, f0) <= 0) return false;
  if (dot(fe, f0) > kWakeTurnCos || dot(rel, side) * dot(fe, side) >= 0) return false;
  const V2 h = fwd2(d.yaw);
  return dot(h, rel * (-1.0f / dist)) >= kWakeFacing && dot(h, f0) <= kWakeOpposed;
}

#ifdef PEARL_PLAYERWAKE_TRACE
// Diagnostics only (stage builds): one line per spared pair with its geometry.
void playerWakeTrace(const char* src, const Drv& d, const Body& b, const FS& f) const {
  const float gd = len(b.p - P.p);
  size_t at = 0; while (at + 1 < pilotSweep.size() && pilotSweep[at].d < gd) ++at;
  const auto& a = pilotSweep[at];
  const V2 f0 = pilotSweep.front().box.f;
  const float turnAt = std::atan2(cross(f0, a.box.f), dot(f0, a.box.f)) * 57.2958f;
  const float turnEnd = std::atan2(cross(f0, pilotSweep.back().box.f), dot(f0, pilotSweep.back().box.f)) * 57.2958f;
  const V2 rel = d.p - P.p, toP = (P.p - d.p) * (1.0f / std::max(len(P.p - d.p), 1e-3f));
  std::printf("WAKE %s T %.3f car %u v %.2f path %d next %d | ap path %d next %d | dyaw %.1f turnAt %.1f turnEnd %.1f ghostLat %.2f gd %.1f fd %.1f | car ahead %.1f lat %.1f facing %.2f sweepEnd %.1f\n",
              src, simTime, d.id, d.speed, d.path, d.nextConn, ap.path, ap.next, wrap(d.yaw - P.yaw) * 57.2958f, turnAt, turnEnd,
              dot(b.p - a.box.c, perp(a.box.f)), gd, f.d, dot(rel, fwd2(P.yaw)), dot(rel, rgt2(P.yaw)), dot(fwd2(d.yaw), toP),
              pilotSweep.back().d);
}
#endif

// evalDrv's coarse corridor scan (hook in src/Motion.cpp).
bool playerWakeClear(const Drv& d, const Body& b, const FS& f) const {
  if (!playerWakeSpare(d, b, f)) return false;
#ifdef PEARL_PLAYERWAKE_TRACE
  playerWakeTrace("coarse", d, b, f);
#endif
  ++playerWakeSpared;
  return true;
}

// Stands in for evalDrv's brakeWatch call (hook in src/Motion.cpp). Only while the pilot waits on this driver:
// a Cruiser ghost every one of whose fine-sample meetings passes playerWakeSpare is left out of the fine walk.
void playerWakeBrakeWatch(const Drv& d, const std::vector<FS>& fs, const std::vector<Body>& B, bool goalMode, float goal,
                          int ringCount, float& gap, int& leader, float& vl) const {
#ifndef PEARL_PLAYERWAKE_OFF
  if (d.self >= 0 && !pilotSweep.empty() && ap.waitingFor == d.id) {
    thread_local std::vector<FS> fine;
    thread_local std::vector<Body> kept;
    const float u = std::max(d.speed, 0.0f), near = u * u / (2 * kComfortBrake) + kStandstillGap + 2 * kWatchCoarse;
    float dStop; int stopConn;
    walk(d.path, d.s, d.nextConn, d.lat, near, kWatchStep, goalMode, goal, ringCount, fine, dStop, stopConn);
    kept.clear();
    unsigned left = 0;
    for (const Body& b : B) {
      if (b.ghost && b.owner == -1) {
        bool met = false, spare = true;
        for (const FS& f : fine) {
          if (!brakeWatchHit(f.p, f.t, b.p, b.yaw, b.hl, b.hw, d.hl, d.hw) || std::fabs(b.h - f.h) > 2.5f) continue;
          met = true;
          if (!playerWakeSpare(d, b, f)) { spare = false; break; }
#ifdef PEARL_PLAYERWAKE_TRACE
          playerWakeTrace("fine", d, b, f);
#endif
        }
        if (met && spare) { ++left; continue; }
      }
      kept.push_back(b);
    }
    if (left) {
      playerWakeSpared += left;
      brakeWatch(d, fs, kept, goalMode, goal, ringCount, gap, leader, vl);
      return;
    }
  }
#endif
  brakeWatch(d, fs, B, goalMode, goal, ringCount, gap, leader, vl);
}
