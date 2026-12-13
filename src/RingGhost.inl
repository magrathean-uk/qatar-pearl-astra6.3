// The Cruiser leaving a roundabout can come to rest with its rear corner
// beside the nose of a car queued to enter, inside the 15 cm contact
// margin of brakeForTraffic but clear of it. That car waits on the
// Cruiser's body, and the Cruiser holds for the margin, so neither moves
// (docs/RingGhost.md). Holding cannot widen a margin the Cruiser's own
// sweep only leaves: if the car stands still, waits on the Cruiser and
// every later footprint is at least as far from it as the present one,
// the margin hold is dropped for that car. Contact, a moving car or a
// sweep that closes in keeps the existing brake.

// Smallest growth of the footprint that meets the body, up to cap.
static float footprintSeparation(const Obb& a, const Obb& other, float cap) {
  V2 n; float depth; Obb body = a;
  body.hl += cap; body.hw += cap;
  if (!satObb(body, other, n, depth)) return cap;
  float lo = 0, hi = cap;
  for (int i = 0; i < 12; i++) {
    float m = 0.5f * (lo + hi);
    body = a; body.hl += m; body.hw += m;
    (satObb(body, other, n, depth) ? hi : lo) = m;
  }
  return hi;
}

// gap: the brake distance brakeForTraffic found for c (margin contact at
// the first footprint is 0).
bool pilotLeaves(const Car& c, float gap) const {
  if (gap > 0 || pilotSweep.empty() || c.speed >= 0.05f || c.leaderDbg != -1 || c.backLeft > 0) return false;
  const Footprint& first = pilotSweep.front();
  if (std::fabs(c.h - first.h) > 1.3f) return false;
  const Obb other = mkObb(c.p, c.yaw, c.hl, c.hw);
  constexpr float cap = 0.6f;  // above the widest margin brakeForTraffic uses
  const float now = footprintSeparation(first.box, other, cap);
  if (now <= 0.005f) return false;  // touching: not ours to release
  for (const Footprint& a : pilotSweep) {
    V2 rel = other.c - a.box.c;
    if (dot(rel, rel) > 38 || std::fabs(c.h - a.h) > 1.3f) continue;
    if (footprintSeparation(a.box, other, cap) < now - 0.005f) return false;
  }
  return true;
}
