# Junction flow (Qanat right-of-way standstill)

Owner files: src/Motion.cpp (traffic), tests/JunctionFlowTest.cpp, tests/check-junctions.sh. No API, Tour.hpp, map,
step, seed, density, tolerance, parking or grade change. Evidence run on Linux Hostman (hostman-run, one connection at
a time), 12 December 2026.

## The failing drive
The tour as it was before 146461d (autopilot throttle uncapped on the bridge approach) with the current ground height,
first spawn, default seed and density: after the bridge hold the player stopped behind traffic at the Qanat junction
near -300,-940.6 and never moved again (player standstill 53 s in a 90 s drive, 83 s in 120 s; tour never past the
junction). Launch delays and the hands-free P drive hit the same class at other timings.

The test reproduces that approach test-side: it runs the real tour::Director and, while the Director is in its
Approach phase, applies the autopilot's own throttle, exactly what Director::step did before 146461d. The active
script is untouched, so the regression does not depend on the new slower timing avoiding the jam.

## Root causes and repairs (src/Motion.cpp)
1. Dead ends filled up for good. Gate lanes 5476/5478 (24 m) and 4079 (8.7 m) off the junction lead nowhere (outside
   mainNet, no successors). Traffic sent in stops at the end and is only despawned once 40 m from the player. Cars 22
   and 30 filled 5476, car 35 waited at its give-way for room, the player queued behind car 35 kept them all in view:
   permanent standstill. On a 12.9 m link (4077) a car arriving at speed was committed before its line and stood with
   its tail across the box. Repair: deadEndFull() counts cars on a dead-end lane and on connectors into it; a car whose
   chosen exit is a full dead end re-picks, while still on its approach lane, the straightest connector that leads on
   (fixed choice, no random draw), and mustYield() holds it at the line when there is no other way. No car is removed,
   moved or ignored.
2. Passes ran cars through each other. The side and head-on lock breaker (lower id goes, ignoring the other as a
   leader) had no physical check, so traffic overlapped other traffic (before: 4 of 50 long drives, up to 694 overlap
   samples). Repair: sweepClear() sweeps the passer's own path with its body plus 0.15 m against the standing car; the
   pass is granted only when clear, to the higher id only when the lower id's sweep is blocked.
3. Traffic vs the standing player inside the box. Same lock with the player (car 39 turning on 17819, player at its
   give-way): the traffic car may pass a player that stands still, only when its sweep clears the player, and loses
   the pass the moment the player moves (it is a leader again). It never coincides with the player's own pass.
4. Grade separation. Traffic leader detection was planar, so on the Abraj ramp a queue on lane 2231 and one on 2664,
   a deck apart at -1278,-205, waited on each other for good once the traffic pattern shifted. Bodies more than 2.5 m
   above or below the corridor sample are not leaders.

## Evidence (Linux Hostman)
Default check (tests/check-junctions.sh, about 25 s with build): old tour 0 s, active tour 0 s, P 0 s, old tour
launch delays 0.2 and 1.2 s, 90 s each; checks no player hit, player not held over 20 s outside the tour's own stop,
no traffic car near the player standing over 45 s, no traffic overlap, no traffic deceleration over 9.6 m/s2 between
ticks, tour past the junction, and a minimum distance for P (`minPilotMetres` in the test). The figures below come from
an earlier version of the test, which made each body 0.4 m shorter and 0.2 m narrower and so missed overlaps of up to
that much. It now measures the full bodies and prints the closest gap.

| drive (90 s)        | before                              | after                       |
|---------------------|-------------------------------------|-----------------------------|
| old T, delay 0      | 178 m, player held 53.4 s, stuck   | 556 m, held 0.1 s           |
| old T, delay 0.2 s  | 401 m, player held 19.7 s          | 551 m, held 0.1 s           |
| active T, delay 0   | 493 m, 194 traffic overlap samples | 518 m, 0 overlaps           |
| P, delay 0          | 600 m                              | 624 m                       |
| old T, delay 1.2 s  | 549 m                              | 486 m                       |

Optional long check (`bash tests/check-junctions.sh --long`, 68 s on Hostman, run once): old T, active T and P with
launch delays 0-2 s in 0.2 s steps and start offsets of -0.6, -0.3, +0.3, +0.6 m, 120 s each (50 drives).
- Before: 7 drives gridlocked (player held 48-95 s), 4 with traffic overlaps (123-694 samples). 11 of 50 failing.
- After: 0 overlaps, 0 hits, 0 hard brakes in all 50; 3 of 50 still flagged (below).

Unchanged suites after the change: check-motion 76/76 (free flow 0 overlaps, stationary 8.2 %, roundabout passed,
step 0.18 ms), check-tour passed (stop 0.18 m from the crest, 4.64 s, junction turn at 35.9 s), check-drive keys 1-9
0 hits, check-abraj 0 failures (key 2 1094.7 m, Gewan 346.9 m, same as base).

## Remaining limitations
- Box lock with both bodies in each other's swept path: old T delay 0.4 s (player at its give-way on 4105 inside the
  sweep of car 39 on 17819) and old T offset +0.3 m (cars 21 on 18018 and 63 on 17633 met head-on inside one
  junction). Neither car can pass without contact and traffic cannot reverse, so they wait rather than overlap. The
  cause is junction geometry: connectors that pass within a car's width without their centrelines crossing are not
  conflicts. Flagging near misses (2.3 m, opposing headings) cleared the second case but produced a player hit in
  the synthetic grid test (MotionTest section 7), so it was not kept; it needs its own job with the stop line set
  clear of every crossing sweep.
- Active T delay 1.0 s: a three-car corridor cycle on the 6092/6093 pair at -470,-940 (head-on, not mutual, so the
  pair lock breaker does not apply) holds one car 45.8 s near the player; it clears on its own. Player unaffected.
- The before overlap counts were planar; the test now ignores pairs more than 2.5 m apart in height.
- Dead-end fullness is counted per lane; a chain of several dead-end lanes is not summed.
