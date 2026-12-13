// Inside Motion::Impl. PilotTravel calls this only after finding a legal
// transfer from an isolated inner track and rejecting the traffic gap.
void circleMiss(int outer) {
  if (ap.circleLane < 0) {
    ap.circleLane = outer;
    ap.circleUntil = -5.0f;
    return;
  }
  // Give ordinary circulation a lap to clear it. Bound each hold and
  // reopen the approaches between attempts even if the exit stays blocked.
  if (outer == ap.circleLane && simTime >= ap.circleUntil + 5.0f)
    ap.circleUntil = simTime + 25.0f;
}

bool circleMeter(const Drv& d, int conn, float brake, float& stop) const {
  if (ap.circleLane < 0 || simTime >= ap.circleUntil || pilotSweep.empty() ||
      d.self >= int(cars.size()) || paths[d.path].ring) return false;
  const Path& entry = paths[conn];
  const Path& target = paths[entry.to];
  if (!target.ring || len(entry.pts.back() - paths[ap.circleLane].pts.front()) > 2 * kRingR) return false;

  // An entry to the inside track crosses the outside lane too. Include
  // both mouths, but leave circulating drivers and committed turns alone.
  const auto& lanes = edges[target.edge].lane;
  const int ring = ringOf(ap.circleLane);
  if (std::none_of(lanes.begin(), lanes.end(), [&](int lane) { return ringOf(lane) == ring; })) return false;

  // A normal give-way stop can leave the waiting car inside the pilot's
  // standstill gap. Keep its nose back by the extra half-body and gap.
  // Never trap a car already too close to stop at that earlier line.
  float earlier = stop - HL - kStandstillGap;
  if (earlier - d.hl < brake) return false;
  stop = earlier;
  whyDbg = 3;  // ring metered, so existing checks can drain it via a free exit
  return true;
}
