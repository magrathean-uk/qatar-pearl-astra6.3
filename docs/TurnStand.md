# Turn stand handover

Hands-free Cruiser and one traffic car locked at a tight turning connector,
each yielding to the other, with the car rolling forward and back for good.

## Witness

Real Mac interactive build, 120 Hz, density 1, key 3 seed 12345, e65962d plus
the exitR24 `pickNext` delta. From t1186 the Cruiser stood on lane 5032
(s=30.6, next 13516) yielding with why=113515: car 1283 occupied the
conflicting connector 13515. Car 1283 stood at s=5.3 on 13515 yielding with
why=6 (meeting): its own turn across the front of the Cruiser met the
Cruiser's predicted sweep, and its swept turn also met the Cruiser's present
body (sweepClear at 0.35 m and 0.45 m false), so no existing pass applied
(those need the two side by side or head on; here they meet at about 95
degrees, 10.8 m apart). Every 4 s:

1. unlockBack withdrew the car 0.2 to 1 m until its body cleared the Cruiser's
   whole sweep by 0.4 m and set a 4 s give-way;
2. nothing named the Cruiser as the driver using that gap, so the Cruiser
   still counted the standing car as occupying 13515 (occupiedConn has no
   exemption for the Cruiser) and kept waiting;
3. the give-way ran out, the car crept forward at up to 1.6 m/s into the same
   meeting stop, and the cycle repeated. The Cruiser stood from t1186 to the
   end of the run at 1860 s.

## Rule

`src/TurnStand.hpp` (pure decision) and `src/TurnStand.inl` (inside Motion's
Impl). After the existing pass and handover rules in `autopilot()`, when the
latest evaluation yields only because a car occupies the conflicting
connector, the Cruiser is handed that gap if all of these hold:

- Cruiser: a predicted sweep exists, |u| < 0.05 m/s, stood more than 4 s, its
  wait edge is this car;
- car: on that connector, speed < 0.05 m/s, not backing, no pass, its wait
  edge is the Cruiser, on its lateral target, not accelerating, stood waiting
  at least 1.5 s;
- the car cannot finish its own turn: its swept turn meets the standing
  Cruiser at 0.35 m (otherwise the car keeps priority as before);
- the car's body clears the Cruiser's whole predicted sweep by 0.4 m, the
  same margin the existing sideLock handover uses.

The grant sets the car's `yieldTo` to the Cruiser and its give-way to 4 s,
exactly as the existing Cruiser handover does. While the car stays stationary,
not backing, giving way and clear of the sweep by 0.4 m, the Cruiser does not
count it as occupying the connector; the existing sideLock check already lets
the Cruiser's corridor pass such a car. All other checks stay in force: the
Cruiser's corridor, braking for traffic, the contact bubble, other conflicting
connectors and every traffic sweep test. Nothing moves a car; no id, map,
time, seed or platform test; no randomness.

## Hook

`hook.patch` for `src/Motion.cpp`: two includes, one exemption term in
`occupiedConn`, one call in `autopilot()`. A fifth hunk that skipped the
0.55 m corner reserve in `brakeForTraffic` for the handed-over car was tried
and dropped: the run was byte-identical without it.

## Evidence (Mac, release flags, 3 1510 1 12345)

| build | result |
| --- | --- |
| e65962d + delta | 7651.4 m, 0 hits, stood 323.9 s (to the 1510 s end) |
| e65962d + delta + hook | 9790.9 m, 0 hits, longest stand 9.7 s |

The Cruiser was handed the gap at t1191.7 and drove off; closest approach to
car 1283 during the pass 0.675 m. Keys 0, 1, 2, 4, 5 (seed 12345) and key 2
seed 3201 are byte-identical with and without the hook; e65962d without the
delta is byte-identical with and without it on key 3.

Linux (hostman, e65962d + hook): `tests/check-turnstand.sh --adjacent`
covers the decision table, short crossing, opposing turns, route queue and
pair clear checks; route queue and pair clear outputs match e65962d exactly.
The adjacent checks need `assets/pearl.map` and `assets/spawns.txt`.
