// Cross approach rest envelope (docs/CrossApproach.md), included inside
// Motion::Impl. brakeForTraffic sees a moving car through mergingGap, which
// holds the car's present speed for a second. A car braking hard into a tight
// connector does not keep that speed: it comes to rest a few metres on, and on
// a connector tighter than the Cruiser can steer its body swings far outside
// its own lane while it turns, so that rest pose can stand across the start
// of the lane the Cruiser is about to enter. Measured: key 9, seed 12345, car
// on lane 686 into tight 7049 braked for the Cruiser, stopped with its tail
// across lane 687 and the Cruiser, holding 44 km/h on the merge forecast,
// struck it. Here every body the car can occupy from now until it stops, at
// its commanded deceleration but no more than kRestDecel, is held against the
// Cruiser's predicted sweep. Only braking cars whose stop reaches a tight
// connector are judged; the others keep the existing checks unchanged.
//
// A rest pose is only a forecast for a car that is actually stopping: one
// yielding, closing on a leader (the Cruiser included) or braking at least
// kRestDecel. A free-running car braking for the bend itself is shedding speed
// to the connector's curve speed (evalDrv: vt = sqrt(vc^2 + 2*2.2*d), never
// below 1 m/s) and rolls through it. Its rest pose is fiction, so it is only
// followed for kRestHorizon, the same one-second look as the merge forecast.
// Measured: key 9, density 1, seed 3201, t 36.8: a car in the next lane at
// 13.8 m/s and -4.1 m/s2, 21.7 m short of a tight turn, was forecast to stop
// 23 m on across the Cruiser's lane and braked it from 57 to 25 km/h.
static constexpr float kRestDecel = 6.0f;    // m/s2 a braking car is assumed to achieve at least
static constexpr float kRestStep = 0.25f;    // metres between forecast bodies
static constexpr float kRestHorizon = 1.0f;  // s followed for a car that is only slowing for the bend

float crossApproachGap(const Car& c) const {
  if (pilotSweep.empty() || c.speed <= 1.0f || c.acc >= -0.7f || c.backLeft > 0 || c.stun > 0) return 1e9f;
  const float decel = std::min(-c.acc, kRestDecel);
  const bool stopping = c.yielding || c.leaderDbg != -99 || -c.acc >= kRestDecel;
  const float t = stopping ? c.speed / decel : std::min(kRestHorizon, c.speed / decel);
  const float rest = c.speed * t - 0.5f * decel * sq(t);  // the full stop when t is the stopping time
  const bool onTight = paths[c.path].conn && paths[c.path].tight;
  const bool intoTight = !paths[c.path].conn && c.nextConn >= 0 && paths[c.nextConn].tight &&
                         paths[c.path].len - paths[c.nextConn].inTrim - c.s < rest;
  if (!onTight && !intoTight) return 1e9f;
  std::vector<FS> lane; float ds; int conn;
  walk(c.path, c.s, c.nextConn, c.lat, rest, kRestStep, false, 0, 0, lane, ds, conn);
  float gap = 1e9f;
  for (const FS& f : lane) {
    if (!paths[f.path].tight) continue;  // lane and ordinary connector bodies stay with the corridor checks
    const float d = pilotContact(mkObb(f.p, yawOf(f.t), c.hl, c.hw), f.h, 0.15f);
    // A body that meets the Cruiser where it stands now is one the car's own
    // swept check will not let it reach, nor anything past it; braking the
    // Cruiser for it would gain nothing.
    if (d <= pilotSweep.front().d) break;
    gap = std::min(gap, d);
  }
  return gap;
}
