# Roundabout exit hold

`tests/check-motion.sh` section 8 drives the Cruiser on autopilot from the
west arm into the test-city roundabout at (450, 300). Since 41a0549 (the
path-following look-ahead ghost, docs/LanePinch.md) it never left: no turn
completed in 120 s, 0 hits, minimum distance 18.7 m.

## What actually blocks

The ghost change only retimes traffic. Its first differences are ghosts of
cars on ring exit connectors (from a ring lane to an ordinary lane), where
the path ghost is the better prediction; the ring entry and circulating
connectors are not the cause. Both builds then reach the same encounter
at about 40 s:

- the Cruiser comes off exit connector 177 onto the westbound lane, 0.43 m
  off its lane centre, yaw -1.818, wheel still at 0.243;
- car 2, queued eastbound to enter the ring, stands beside the Cruiser's
  rear corner with the Cruiser as its leader.

On stock the bodies were clear (0.16 m by independent rectangle check)
but inside the 0.15 m margin that `brakeForTraffic` puts round a stopped
car, so the Cruiser stood. Car 2 could not move with the Cruiser's corner
in its corridor. Neither pass rule applies: the Cruiser's pass needs its
sweep clear at 0.35 m, and the car's pass needs its own sweep clear at
0.3 m. With the straight ghost the Cruiser happened to arrive 0.3 m
further on, still rolling, and escaped; with the path ghost it stopped
0.3 m earlier and the mutual hold lasted 79.8 s to the end of the test.

## Intervention

`RingGhost.inl` adds `pilotLeaves(c, gap)` to `Motion::Impl`, called in
`brakeForTraffic` straight after the gap is computed. It drops the margin
brake for one car only when all of these hold:

- the margin contact is at the first footprint (gap 0);
- the car stands still (below 0.05 m/s), waits on the Cruiser (leader -1)
  and is not backing off;
- the bodies do not touch now (separation above 5 mm, same deck);
- no later footprint of the Cruiser's predicted sweep within reach is
  closer to the car than the present one (separation found by bisection
  of the footprint growth, capped at 0.6 m).

Standing still cannot widen a margin the sweep only leaves, so the
Cruiser drives off. A moving car, a car waiting on someone else, touching
bodies or a sweep that closes in keep the existing brake. No route,
priority, pass, ghost, collision check or random draw changes.

### Hook (Motion.cpp only)

```cpp
#include "TurnStand.inl"
#include "RingGhost.inl"          // added
...
      float gap = c.speed > 1.0f ? ... : pilotContact(mkObb(c.p, c.yaw, c.hl, c.hw), c.h, 0.15f);
      if (pilotLeaves(c, gap)) continue;  // RingGhost.inl   (added)
```

## Check

`bash tests/check-ringghost.sh` builds `tests/RingGhostTest.cpp` against
`src/Motion.cpp` without the hook (`-DRG_BASELINE`) and with it (added to
a temporary copy if the tree lacks it), on Linux:

| Build | Left ring | Longest mutual hold (s) | Min body gap (m) | Hits |
| --- | --- | ---: | ---: | ---: |
| Stock | no | 79.82 | 0.162 | 0 |
| Hook | yes | 0.00 | 0.160 | 0 |

With the hook the release first fires at 39.68 s, before the Cruiser
stops. Probes on the recorded standstill: margin contact at 0 m, no body
contact, released. Close negatives keep the brake: the same pose with the
wheel straight (the rear corner first swings 3 cm closer), the car moving
at 1 m/s, the car waiting on another driver, the car 0.25 m closer
(touching), and a car nose to nose 8 cm ahead (sweep closes).

`tests/check-motion.sh` with the hook: 76 checks, 0 failed (roundabout
passed through 1, on-road 99.9 %, hits 0; roundabout traffic overlaps 0).
`tests/check-lanepinch.sh` output is identical with and without the hook:
the diverge replay passes, and the G 7 parallel bend keeps its separate
pre-existing failure.
