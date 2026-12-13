// Short crossing release (docs/ShortCrossing.md), included inside Motion's
// Impl. A car that stops early in a tight turn for the oncoming hands-free
// Cruiser can leave its tail just beside the Cruiser's lane. The Cruiser then
// stops alongside that tail, inside the 0.25 m bubble in which collide()
// holds the car, and waits on it, while the car waits on the Cruiser. Neither
// can move. Release only the standing Cruiser, only for a car at right angles
// whose tail is wholly beside the Cruiser's flank, and only when the
// Cruiser's own predicted sweep never comes closer to that car than now.
// The release is kept while the same geometry holds and the car stands.
uint32_t crossingPass = 0;  // car the standing Cruiser was released past
static shortcrossing::Box crossingBox(V2 p, V2 f, float hl, float hw) { return {p.x, p.z, f.x, f.z, hl, hw}; }
bool crossingClear(const Car& q) const {
  if (pilotSweep.empty() || P.u < -0.05f || q.speed >= 0.05f || q.backLeft > 0 || q.passId ||
      q.waitingFor != kPlayerPass || q.leaderDbg != -1 || !paths[q.path].conn || len(q.p - P.p) > 8 ||
      std::fabs(groundAt(q.p) - q.h) > 1.3f)
    return false;
  const shortcrossing::Box car = crossingBox(q.p, fwd2(q.yaw), q.hl, q.hw), self = crossingBox(P.p, fwd2(P.yaw), HL, HW);
  if (!shortcrossing::crossing(self, car) || !shortcrossing::tailBeside(self, car)) return false;
  std::vector<shortcrossing::Box> sweep;
  sweep.reserve(pilotSweep.size() + 1);
  sweep.push_back(self);
  for (const Footprint& a : pilotSweep) sweep.push_back(crossingBox(a.box.c, a.box.f, HL, HW));
  return shortcrossing::departs(sweep.data(), sweep.size(), car);
}
// After the existing pass keep: grant or renew the release. True when o
// must be evaluated again because the pass changed.
bool shortCrossingPilot(const DrvOut& o) {
  int k = -1;
  if (crossingPass)
    for (size_t i = 0; i < cars.size(); ++i) if (cars[i].id == crossingPass) { k = int(i); break; }
  const bool renew = k >= 0 && (!ap.passId || ap.passId == crossingPass);
  if (!renew) {
    crossingPass = 0;
    if (ap.passId || o.leader < 0 || o.leader >= int(cars.size())) return false;
    k = o.leader;
    const Car& q = cars[k];
    if (std::fabs(P.u) >= 0.05f || ap.held <= 4 || ap.waitingFor != q.id || q.idle <= 4) return false;
  }
  if (!crossingClear(cars[k])) { crossingPass = 0; return false; }
  crossingPass = cars[k].id;
  if (ap.passId == crossingPass) return false;
  ap.passId = crossingPass;
  return true;
}
// brakeForTraffic keeps room for a waiting car's corner to swing clear of
// the Cruiser. That car's corner is already beside and behind the Cruiser.
bool shortCrossingSkip(const Car& q) const { return crossingPass && q.id == crossingPass && ap.passId == crossingPass; }
