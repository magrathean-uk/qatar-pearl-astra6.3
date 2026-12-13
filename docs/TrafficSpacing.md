# Traffic spacing at merges and turns

The baseline is `25a72bf` on Linux. The [single carriageway and island-turn rules](TrafficGraph.md)
stay in place. The 120 Hz update, braking limits and per-step swept-body checks are unchanged.
There are no changes to the public API, map, random draws per choice, density, starts or tour controls.
Changing when cars arrive can change later choices.

## Where the drivers ran out of space

* **Shared exit, key 2.** Car 387 first appeared at 157.625 s at 18.483 m/s. It saw car 320
  on its first decision and braked at the limit. At 157.667 s it needed 17.2 m to stop and
  reported 13 m available. By the rejected step, 320 was 2.90 m along the exit, already
  beyond the 2.50 m trim. Each arriving car checks the existing two-car braking forecast
  before its first published pose. If braking immediately would still lead to overlap
  ahead, it starts at a speed allowing for both bounding circles and the usual 2 m gap.
  Car 387 took the same turn, starting at 14.965 m/s.
* **Opposing bend, key 4.** Car 385 had permission to go past 375, then stopped for
  398. Car 398 waited for 375, which waited for 385. A stationary passer can now hand the
  turn back in a confirmed cycle of at least three drivers. Both cars must have been held
  for over four seconds. The receiving car must be alongside, free of a give-way obligation
  and able to sweep past with 0.30 m clearance. The old permission is cancelled in the same
  decision. Car 375 went first at 425.33 s. The normal per-step clearance check remains active.
* **Short link, key 3.** An intermediate build exposed a further conflict.
  At 570.225 s car 747 chose a tight right turn only 1.34 m ahead
  at 6.825 m/s. Its rear swung into the passing Cruiser as it braked. The hit counter missed
  the shallow contact. The existing short-link check now compares the braking car's heading
  and body with simultaneous poses along the approaching Cruiser's predicted path. Car 747
  took the clear through lane. Over 1,200 s the minimum measured player gap was 0.312 m.
* **Causeway.** A side-road driver turned left across the approaching Cruiser and stopped
  across its lane. Left turns now check for the player on conflicting priority approaches.
  With no planned movement, the check requires a through connector, matching lane, heading
  and road level. Separately, five drivers had chosen the same branch at a fork where every
  exit ends. At such forks a driver can choose a shorter queue, counting committed arrivals,
  if the alternative has space to brake and stand beyond the turn. Ties keep the draw.

## Reproduction

Run `bash tests/check-crossflow.sh` for the three default 120 Hz starts. The test tracks
new arrivals by stable ID and checks speed changes, movement, player stops and oriented
body clearance. It uses no fixed car IDs or map coordinates. The existing route queue
test additionally checks every traffic pair and the midpoints between steps.

| Linux measurement | Before | After |
| --- | ---: | ---: |
| Key 2 peak traffic deceleration, 300 s | 726.50 m/s² | 9.50 m/s² |
| Key 3 longest stop, 1,200 s with fixtures | 296.2 s | 13.0 s |
| Key 4 distance, 1,200 s with fixtures | 2,877.5 m | 7,779.6 m |
| Key 4 longest stop | 748.9 s | 1.18 s |
| Causeway time to hold | 307.78 s | 304.22 s |
| Causeway peak braking | 0.366 g | 0.165 g |
| Distance over 40 world drives | 201,648.7 m | 207,206.7 m |

For world checks use `bash tools/measure/endurance.sh 1200 12345 "0 1" 12` and
`bash tools/measure/endurance.sh 600 "451 3201" 1 12`. The starts and traffic streams
are sensitive to floating-point differences between builds.

All 40 revised drives used 17,430 fixtures and recorded zero impacts, fixture contacts
and time off road. The longest wait was on key 3 with seed 451. The driver waited
20.5 s near (−2517, 42), up from 3.3 s on the baseline, then drove on.

The existing meeting check passes. In `check-pairclear.sh`, key 0 still lacks a
player encounter during the 90 s window. The nearest centre was 13.215 m away.
The first car within 12 m arrived at 91.842 s. The 90 s check recorded no overlapping
traffic samples and a minimum fleet gap of 0.030 m.
