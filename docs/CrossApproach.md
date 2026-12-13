# Cross approach rest envelope

Private to `Motion::Impl` (`src/CrossApproach.inl`), called from `brakeForTraffic`. One hook in `src/Motion.cpp`: include the file next to `ShortCrossing.inl` and take
`std::min(mergingGap(c, u), crossApproachGap(c))` for a moving car.

## Problem
The hands-free Cruiser judges a moving car (over 1 m/s) by `mergingGap`, which holds that car's present speed for one second along its route. A car that is braking hard is not going to clear: it comes to rest a few metres on. On a connector tighter than the Cruiser can steer (`Path::tight`) the body swings far outside its lane while it turns, so that rest pose can stand across the start of the lane the Cruiser is about to enter.

Measured: key 9, density 1, seed 12345, 1860 s, `-O3` endurance fixture with world walls and fixtures. Car 2044 came off a connector onto a 10 m two-way link at 9.6 m/s, chose tight connector 7049 (2.06 rad right turn) and braked at 9.5 m/s2 for the Cruiser. It stopped at s 1.0 on 7049 with its tail across lane 687. The merge forecast saw the car moving through and kept the Cruiser at 44 km/h. It braked only at 3.85 m and struck the car's rear corner at 6.8 m/s, t 1649.217, (1497.31, 931.91). Both then waited on each other for the rest of the drive.

## Rule
For a car that is braking (`acc < -0.7`, not backing or stunned) whose stop reaches a tight connector (already on it, or the remaining approach to it is shorter than the stopping distance), every body it can occupy before it stops is tested against the Cruiser's predicted sweep (`pilotContact`, the same 0.15 m margin as for a standing car). Stopping distance is `v^2 / (2 min(-acc, 6))`: the commanded deceleration, but no more than 6 m/s2, because the car's actual braking lags a hard command (measured 6.5 to 7 m/s2 against -9.5 ordered). The scan stops at a body that already meets the Cruiser's present footprint: the car's own swept check will not let it get there, so braking for it or for anything past it would gain nothing. Only the bodies on tight connectors count; lanes and ordinary connectors stay with the existing corridor and merge checks. The result can only shorten the gap the Cruiser brakes for.

### Only a stopping car is forecast to rest
A rest pose is a forecast only for a car that is really stopping: yielding (`Car::yielding`), closing on a leader (`leaderDbg != -99`, the Cruiser and `brakeForPair` included) or braking at `kRestDecel` (6 m/s2) or harder. A free-running car braking only for the bend is shedding speed to the connector's curve speed (`evalDrv`: `vt = sqrt(vc^2 + 2*2.2*d)`, never under 1 m/s) and rolls through. Its bodies are followed for `kRestHorizon` (1 s, the merge forecast's look) at its commanded deceleration, not to a rest it never reaches. A tight turn entered within that second is still judged; a stopping car keeps the full envelope exactly as before.

Measured: key 9, density 1, seed 3201, `-O3` endurance, t 36.817. Car on lane 3214 in the next lane, level with the Cruiser, 13.84 m/s at -4.14 m/s2, not yielding, no leader, 21.7 m short of tight connector 12031. The old rule forecast its rest 23.1 m on (3.3 s of motion) across the Cruiser's lane, gave a 23.5 m gap and braked the Cruiser from 57 to 25 km/h for a car that turned through at curve speed. `check-exitrelease` shipped-world key 9 seed 3201 fell to 770.5/1080.3 m at 75/120 s.

Nothing else changes: detection margins, merge forecast, traffic behaviour, routes, manual control, RNG use. No seeds, coordinates or ids in production code.

## Result
Bend correction (Linux, hostman): `check-exitrelease` shipped world key 9 seed 3201 back to 834.7/1182.6 m at 75/120 s, 0 hits; seed 12345 and key 7 unchanged. Endurance `1860 "12345 3201" 1 3 "9"`: seed 12345 identical (14653.1 m); seed 3201 15006.8 to 15082.0 m, longest stop 15.5 to 2.0 s, 0 impacts, 0 contacts. `check-noseclear` identical to 98577ff (its key 4 seed 2026 stand of 362.6 s is the existing open failure).

Replay of the measured drive (same sources and flags as `tools/measure/drive.cpp`): the Cruiser sees the rest envelope at 12.5 m at t 1648.1, stops at t 1649.8 short of the car, the car withdraws its 0.35 m nose-in and turns, and the Cruiser drives on at t 1651. No contact; longest stand about 1.2 s.

## Test
`tests/check-crossapproach.sh` builds `tests/CrossApproachTest.cpp` against `src/Motion.cpp` with the hook and the shipped `assets/pearl.map`. It finds the link and tight connector by measured pose and checks:
- the measured state: merge forecast blind, rest envelope seen early enough to stop from 12.28 m/s;
- controls left alone: not braking, easing off, stopping before the tight turn, going straight on, Cruiser 45 m back, Cruiser already past;
- a 120 Hz replay of the pair through the real driver: no contact (rectangle gap over 0.05 m, midpoint sweep), both drive on, no stand over 4 s;
- the seed 3201 counterexample, found by measured pose: the free-running car slowing for its bend 21.7 m ahead is not forecast to rest; the same car yielding, following a leader, or braking hard at -6.5 m/s2 10 m short still is; slowing at 7 m/s 3 m short of the turn it is still seen.
