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
//   body. Any sample the real sweep does meet keeps the ghost hit: cut-ins,
//   oncoming, crossing and side slips the pilot really drives stay forecast.
// The same test covers BrakeWatch's fine walk on sharp connectors, which saw
// the ghost first (12.75-12.79 s, between two coarse samples): a Cruiser ghost
// is left out of that walk only when every fine sample it meets passes it.
// Nothing else changes: other bodies, other cars' ghosts, give-ways, sweeps
// and swept-body guards decide as before. playerWakeSpared counts the spared
// (ghost, sample) pairs of the coarse corridor and the ghosts left out of a fine walk.

static constexpr float kWakeMargin = 0.35f;  // m round the pilot footprints, as yieldMeeting's opposing test
static constexpr float kWakeDeck = 1.3f;     // m: pilotContact ignores footprints further apart in height

mutable unsigned playerWakeSpared = 0;

// True when this Cruiser ghost meeting the driver's corridor at sample f is not the Cruiser's real course.
bool playerWakeSpare(const Drv& d, const Body& b, const FS& f) const {
#ifdef PEARL_PLAYERWAKE_OFF
  (void)d; (void)b; (void)f;
  return false;
#else
  if (!b.ghost || b.owner != -1 || d.self < 0 || pilotSweep.empty() || ap.waitingFor != d.id) return false;
  if (std::fabs(b.h - f.h) > kWakeDeck || std::fabs(pilotSweep.front().h - f.h) > kWakeDeck) return false;
  // The sweep must cover everything the ghost claims, the Cruiser's length included.
  if (pilotSweep.back().d < len(b.p - P.p) + HL) return false;
  if (pilotContact(Obb{f.p, f.t, perp(f.t), d.hl, d.hw}, f.h, kWakeMargin) < 1e8f) return false;
  return pilotContact(mkObb(d.p, d.yaw, d.hl, d.hw), f.h, kWakeMargin) > 1e8f;
#endif
}

// evalDrv's coarse corridor scan (hook in src/Motion.cpp).
bool playerWakeClear(const Drv& d, const Body& b, const FS& f) const {
  if (!playerWakeSpare(d, b, f)) return false;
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
