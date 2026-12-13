  // Pass creep (docs/PassCreep.md). "Cars touched by the player stop": every player substep re-arms a 1 s stun on
  // a traffic car inside the Cruiser's 0.25 m contact bubble. A lock-breaking withdrawal (unlockBack, easeBack) can
  // end with the car's tail inside that bubble while the standing Cruiser waits on it from behind. Nothing then
  // moves again: the stun holds the car at -8 m/s^2 for good, its pass over the neighbour it backed away from is kept
  // (the neighbour stays alongside), the neighbour and the Cruiser both wait on it, and with no yield and no leader
  // its idle never counts up, so no recovery starts (seed 3201, key 2: 845.7 s from 106 s).
  // After proven stagnation (the autopilot has stood at least kCreepProof s waiting on this very car) the bubble
  // stops re-arming the stun only for a car that is ahead of the Cruiser, heading the same way and therefore opening
  // the gap by driving on, clear of the Cruiser's real body, and not reversing or holding. The stun already armed
  // decays as usual; the car then drives on under its ordinary checks (signals, give-ways, sweeps, swept bodies).
  static constexpr float kCreepProof = 4.0f;
  bool passCreepFree(const Car& c) const {
    if (ap.waitingFor != c.id || ap.held < kCreepProof || std::fabs(P.u) >= 0.3f) return false;
    if (c.backLeft > 0 || c.giveWay > 0) return false;
    if (std::fabs(groundAt(c.p) - c.h) > 1.3f) return false;
    const V2 f = fwd2(P.yaw), g = fwd2(c.yaw), r = c.p - P.p;
    if (dot(f, g) < 0.7f || dot(r, f) < HL || dot(r, g) < HL) return false;  // ahead and leaving, never beside or facing
    V2 n; float d;
    return !satObb(mkObb(P.p, P.yaw, HL, HW), mkObb(c.p, c.yaw, c.hl, c.hw), n, d);  // the bubble only, no real contact
  }
