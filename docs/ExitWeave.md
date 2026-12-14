# Exit weave

Key 2, seed 3201 (`rc23mac/earlyF34` and `fasht34` motion-arm logs, `2-3201.log`): after the Floresta ring the
Cruiser struck no cars and drove 9.75 km, then stood 355+ s at about 1191.95,75.89 behind 1453, queued behind two
traffic cars locked at the ring's exit at node 252 (~1204,75).

## What happened (40 Hz state rows, t 1147.5..1152)
- 1464 circulates on the outer lane 447 (6548, link 450), 1494 on the inner lane 445 (6546, link 448), about 2.5 m
  behind and beside it. Neither has an exit yet: a circulating car draws its exit when it enters the next ring link.
- 1148.65 s: 1464 enters link 450 and draws exit 6555 at 8.2 m/s. 6555 is a tight S-bend (peak curvature 0.60 /m), so
  evalDrv's curve speed brakes it at 9.5 m/s2 inside the connector (no leader, no give-way: curve speed only).
- 1149.2 s: 1494 enters link 448 at 7.3 m/s and draws exit 6553 (S-bend, 0.43 /m). It lands on 448 at 1.39 m and
  6553 leaves 448 at 1.69 m: it is 0.31 m from the exit and already past its line, so the junction give-way (committed
  above 2 m/s; mustYield's occupied conflicting connector) never runs, although 6555 is occupied and listed as 6553's
  conflict.
- 1494 swings into 6553 behind the slowed 1464, each sees the other in its corridor, both brake and stand by 1150.0,
  0.11 m apart (1464 at s 4.61 on 6555 facing 101 degrees, 1494 at s 2.65 on 6553 facing 159).

## Geometry (real map)
- Exit lane 496 starts 3.40 m from each ring lane, between them, so both exits are S-bends converging on the same
  point (their centrelines meet; 3.53 m out-trim into 496). Ring link 448 is 3.08 m long and leaves 0.31 m to decide.
- At the lock, whole remaining route (0.125 m poses) against the other's standing body: 1464 on 6555/496 -0.437 m,
  1494 on 6553 -2.795 m. Neither can pass with its actual sweep; no pass rule can resolve it, and none should.
- The same test finds 31 of the 51 conflicting ring-link exits on the map drawn too late to give way (2.4 m half-length).

## Rule (src/ExitWeave.inl)
`exitWeaveHold(self, o, B)` runs once per decision after backingPeerHold. It applies the junction's own test,
`occupiedConn` on the exit's conflicting connectors (which already discounts a car that waits on us), where the stock
check cannot reach:
- approaching a ring link whose exit would be drawn past its line (`weaveShort`: link length minus exit in-trim minus
  feeder out-trim < half-length + 1 m) while that exit's conflict is occupied, and the occupant's tail will still be on
  its connector when we reach the draw, slow so the draw happens at 1.5 m/s (below evalDrv's 2 m/s committed
  threshold), so the stock give-way can still hold;
- on such a link with that exit drawn, stand before the exit while its conflict stays occupied.
Braking is within kPairBrake (9.5) or the rule stands aside; it never adds a route, pass, sweep or guard change and
does nothing at an existing lock. Cost: an early-out per decision (ring path, speed, link exits), then a scan of the
conflicts only near short links. No ids, coordinates, seeds, timers or random draws. `exitWeaveOn` is a test seam.

## Hook (src/Motion.cpp, hook.patch in the job result)
- after `#include "TurnPromise.inl"`: `#include "ExitWeave.inl"`
- after `backingPeerHold(int(i), o);` in stepTraffic: `exitWeaveHold(int(i), o, B);`

## Evidence (Linux, `tests/check-exitweave.sh`, real `assets/pearl.map`, 120 Hz)
Scenes are placed from every logged state row (8 cars, pose error 0.000 m), the Cruiser at its logged pose under the
autopilot, random spawns off, traffic random state fixed per run. Min gap is over all pairs at every 120 Hz step.

| Case | 1494 on 6553 | Pair min gap | Cleared | Hardest hold brake | Hits / overlap |
|---|---|---|---|---|---|
| approach 1147.5, off | 1149.233 | 0.351 m | 1161.89 (after a retreat) | - | 0 / no |
| approach, on | ring continuation drawn, exits a lap later | 2.388 m | 1174.14 | -7.48 | 0 / no |
| approach, on, 6553 handed at link entry (test only) | 1150.450, after 1464 left 6555 at 1149.892 | 2.355 m | 1153.67 | -7.48 | 0 / no |
| logged lock 1152.0, off | standing | 0.111 m | never in 60 s | - | 0 / no |
| logged lock, on (negative) | standing | 0.111 m | never: nothing forced | - | 0 / no |

Unit cases: no hold with 6555 empty, with the seam off, when the occupant's tail leaves before the draw, when the other
car keeps to the ring, at draw speed, and when the slowdown would exceed kPairBrake.

Caveat: the approach replay from 1147.5 s comes to rest 0.35 m apart instead of the logged 0.11 m, and stock then
frees it by unlockBack at ~1157 s; from the logged lock poses stock stands for good, as recorded. With the hook,
check-ringaccess's 240 s drives change by -1.1% / -2.4% (seed 3201) and 0% (seed 17) odometer, same longest holds; its
failures are the same with and without the hook.
