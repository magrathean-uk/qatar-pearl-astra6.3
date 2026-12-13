# Pearl Boulevard exit

Start 9 on seed 3201 covered 5,886.5 m in 1,200 s, up from 571.3 m.
The longest stop fell from 1,157.2 to 0.2 s. The other 19 endurance
rows matched the original summary in every field.

Start 9 in `assets/spawns.txt` is Pearl Boulevard. The desktop app uses
the default Motion seed, 12345, including on reset. Seed 3201 is an
alternate traffic stream. The world replays use Hostman Linux, C++20
at `-O3`, density 1 and the normal 120 Hz controls.

## Why the queue stayed put

On `0857b60` the pilot stopped at 42.8 s behind a pair of cars from
neighbouring lanes of the same approach. Snapshots at 8, 20, 40, 60 and
80 seconds of waiting showed the same reciprocal wait. The pilot was
behind the cycle, so changing its own priority would not help.

In a separate instrumented copy I traced the decisions before the stop.
Car 69 was taking a tight exit and car 14 was closing from behind on
the adjacent lane. The two connectors have different destinations and
their centrelines do not cross. The turning body's corner reaches into
the through lane before the lane search recognises the other driver.

At 27.675 s the faster car was doing 13.99 m/s. Its neighbour was
0.28 m short of the turn at 5.27 m/s. The forecast in which both
drivers brake looked clear. The forecasts for continued motion and
for the neighbour following its turn both showed a conflict. The
ordinary pair check first braked at 27.758 s. By 29.26 s the two
cars were stationary with just 0.135 m between their bodies. Neither
forward sweep was clear. Each driver's first 0.25 m withdrawal sample
also failed the existing 0.30 m planning margin.

## Decision

In `brakeForPair`, the faster driver checks for a conflict between
two different lanes of the same approach when exactly one of the
chosen turns is tight. The slower driver must still be moving.

* When the slower driver takes the tight turn, the driver closing from
  behind anticipates it if it can start before the next decision.
  Both the turn and continued-motion forecasts must predict overlap.
  Once the neighbour enters its turn, this check can only renew a wait
  for that driver. Checking only before entry left the queue stuck.
  Starting new waits halfway through the neighbour's turn changed the
  start 3 replay by 144 m. Renewing the existing wait avoided both.
* When the faster driver takes the tight turn, its nose must have
  reached the turn and the slower driver must already be turning
  alongside it. The faster driver yields if the existing turn forecast
  predicts overlap. This is the other order of arrival in
  [NoseClear](NoseClear.md), start 6 on 2022. The two traffic cars
  originally stopped with only 0.100 m between them, both unable
  to withdraw.

The check runs only with an active pilot sweep. The normal pair brake,
withdrawal checks, collision margins, route selection and traffic
population rules are unchanged. Manual control needs no new state.

In the revised world trace car 14 applied the pair brake at 27.675 s
and renewed its wait at 27.758 s, when car 69 was 0.14 m into its
turn. At 36.48 s car 69 could use the normal checked 1.50 m
withdrawal. Car 14 cleared the fork before the pilot reached the queue.

## Replays

`bash tools/measure/endurance.sh 1200 "12345 3201" "1" 8` covered
123,890.4 m across the ten starts per seed, up from 118,575.2 m.
All 20 drives had zero hits, fixture contacts and time off road. None
exceeded 30 s continuously below 0.3 m/s during the measured window.

`bash tests/check-exitrelease.sh` uses the existing fleet observer with
all pairs, intermediate poses, step sizes, braking and moving-car
counts enabled. The 75 s checkpoint catches a late release. On stock
only 9 / 3201 failed, with 571.3 m at both 75 and 120 s. It now covers
890.3 m and 1,239.6 m respectively. Both controls retained their stock
distances and gaps over the 120 s check.

`bash tests/check-exitrelease.sh --long` produced the following 1,200 s
results with 11,170 barrier faces and 17,466 fixtures. There were no
hits, fixture contacts or overlapping pair samples. Peak traffic braking
was 9.50 m/s² in each drive.

| Start | Seed | Distance (m) | Longest stop (s) | Player gap (m) | Fleet gap (m) | Largest step (m) |
|---:|---:|---:|---:|---:|---:|---:|
| 9 | 3201 | 5,886.5 | 0.16 | 0.497 | 0.294 | 0.194 |
| 9 | 12345 | 5,804.3 | 0.60 | 1.073 | 0.283 | 0.191 |
| 7 | 3201 | 6,707.7 | 29.77 | 0.363 | 0.114 | 0.232 |

The extended check also repeats the 900 s NoseClear drive from start 6
on 2022 with the same motion checks. Distance rose from 3,026.1 m to
6,263.8 m and the longest stop fell from 536.42 s to 7.47 s. The
minimum player and fleet gaps were 0.217 m and 0.145 m. No pairs
overlapped, the largest step was 0.227 m and peak braking was
9.50 m/s². All six original `check-noseclear.sh` drives passed.

## Incident geometry and the shipped world

d6bacbf added a collinear return joint to the Nobili court outline that
Motion uses for its walls. The start of service lane 3855 moved by about
68 mm and traffic paths shifted across the map. On the shipped world,
start 7 on 3201 turns onto a shorter, slower street and covers 712.0 m
in 120 s against the 900 m the check was written for. It covers
6,735.5 m in 1,200 s. With the `tightExitConflict` call disabled, start 9 on 3201 still
covers 1,182.6 m in 120 s on the shipped world, so that world alone
cannot show the original failure.

`ExitReleaseTest` therefore runs two Motion instances. The incident
instance is initialised from a copy of the loaded map in which the court
footprint is the explicit ten-point porch from `nobilicourt::Plan::outline`
without its return joint, followed by the original corners from index 2.
That is the point list Motion built at bc89ad0. The explicit footprint
no longer matches the fitted survey, so Motion takes it as written.
Both instances use the barriers, buildings and fixtures built from the
shipped map, as in the incident build. No source file changes.

The test stops with exit 3 and `Stale survey` when the shipped court no
longer fits, when any of the ten porch points moves by 1 mm or more from
the witnessed values, when the eleventh point is not on the straight
return between the setback corner and corner 2, or when the incident copy
would still take the special case. Raising the setback by 10 mm in a
scratch copy triggered it.

The short check keeps the three original journeys on the incident
geometry at the original thresholds: 750 m at 75 s and 1,100 m at 120 s
for start 9 on 3201 and 12345, and 450 m at 75 s and 900 m at 120 s for
start 7 on 3201. On the shipped world it repeats both start 9 journeys
at the same thresholds. Start 7 on 3201 has the 450 m split at 75 s and
the hold, hit, gap, overlap, step, braking and fixture checks over 120 s,
with no further distance target at 120 s. `--long` runs all three
starts for 1,200 s with 5,000 m on both worlds and the 900 s start 6 on
2022 replay on both.

Linux results on Hostman, density 1, 120 Hz, 11,170 barrier faces,
17,466 fixtures, no hits, contacts or overlapping pair samples:

| World | Start | Seed | 75 s (m) | 120 s (m) | 1,200 s (m) | Longest stop, long (s) |
|---|---:|---:|---:|---:|---:|---:|
| Incident | 9 | 3201 | 890.3 | 1,239.6 | 5,886.5 | 0.16 |
| Incident | 9 | 12345 | 931.5 | 1,223.3 | 5,804.3 | 0.60 |
| Incident | 7 | 3201 | 504.3 | 936.4 | 6,707.7 | 29.77 |
| Shipped | 9 | 3201 | 834.7 | 1,182.6 | 5,840.7 | 1.02 |
| Shipped | 9 | 12345 | 843.0 | 1,129.0 | 5,844.1 | 0.31 |
| Shipped | 7 | 3201 | 504.3 | 712.0 | 6,735.5 | 5.81 |

Start 6 on 2022 covered 6,263.8 m on the incident geometry and 6,301.3 m
on the shipped world in 900 s. Every incident row, including the player
and fleet gaps, matches the original test run against the bc89ad0
sources. Every shipped row matches the earlier single-world run. The
short check took about 90 s on Hostman including the build and
`--long` about 200 s.

With only the `tightExitConflict` call in `brakeForPair` disabled in a
scratch copy, the incident start 9 on 3201 held at 571.3 m from 75 s to
120 s with a 77.20 s stop and the test failed. The other five short
journeys were unchanged.

## Start 7 control after 41a0549 and 8c720ea

On 548cdb2 (runtime of 8c720ea) the short check fails only on the incident
start 7 on 3201: 479.9 m at 75 s, 547.4 m at 120 s against 900 m. The
incident geometry is not stale. The stale-survey guard passes and the
original witness is unchanged: with the `tightExitConflict` call disabled
in a scratch copy, start 9 on 3201 again holds at 571.3 m from 75 s with a
77.20 s stop, exactly as at bc89ad0. With the call, it covers 763.6 m at
75 s and 1,113.3 m at 120 s. Disabling the call leaves start 7 at 547.4 m,
so the special case plays no part in the start 7 failure.

Linux, same build, incident start 7 on 3201 at 120 s:

| Sources | 120 s (m) | Longest stop (s) |
|---|---:|---:|
| f354347 to d7e7a62 (eight commits sampled) | 936.4 | 0.68 |
| 41a0549, curved look-ahead ghost (`pinchGhostBody`) | 584.7 | 7.30 |
| 8c720ea, plus the CrossWait hold | 547.4 | 13.62 |
| 8c720ea with the straight 0.6 s ghost restored | 958.5 | 0.68 |

The pilot's track matches the old one to 11 s, when the changed ghost
re-times the traffic ahead. From then on the pilot takes the same streets,
but it reaches the junction at about (-445, -566) at 102 s instead of 86 s.
It then stands on lane 4574 and connector 12439 into 4573 at (-439.8,
-572.6) and (-440.7, -571.7), with 1.4 m of creep, from 102 s to 159.5 s.
The longest unbroken stop is 37.83 s, past the 30 s hold cap the other
checks use. The wait chain at 125 to 150 s:

* the pilot waits on car 55, which stands on 4573 with `why=5` (exit swept);
* 55 waits on 137, which stands at the line of 3563 for 170;
* 170 on 1795 waits for connector 9636 (`why=109636`), held by 127;
* 127 stands 1.0 m short of the end of 9636 behind 149 on 4572;
* 149 has no room into 11864 (`why=2`) behind the full 3091 queue
  (134, 135, 126), which waits for room into 9545.

127 entered 9636 without room to leave it and so blocks the box for 4573.
No car near the pilot is held by CrossWait (`why=9`) at any snapshot;
CrossWait changes the arrivals upstream. Over 1,200 s the 8c720ea drive
covers 7,964.9 m with that 37.83 s stop; with the straight ghost it covers
8,963.2 m with a longest stop of 6.82 s. The shipped world start 7 on 3201
covers 790.3 m at 120 s and 8,642.6 m in 1,200 s with a longest stop of
5.35 s, so the shipped check cannot see this hold.

This is a traffic regression in the sources, not in the test. The
thresholds, seeds, durations and both worlds stay as they are, and the
short check keeps failing until the queue is fixed.

`bash tests/check-exitproof.sh` stages it. It builds the sources and a
scratch copy without the `tightExitConflict` call. The scratch copy must
fail `--witness` (start 9 on 3201 on the incident geometry at the original
750 m and 1,100 m) or the script stops with exit 4, `Witness lost`. The
sources must pass `--witness`. `--spillback` then drives the start 7
control to 170 s with the full fleet and motion checks, requiring its own
900 m at 120 s and no stop over 30 s. On 548cdb2 it fails with 547.4 m at
120 s, 601.7 m at 170 s and a 37.83 s stop, the pilot waiting on car 55.
With the straight ghost restored the same drive reaches 958.5 m at 120 s
with no stop over 0.68 s.

## Separate observations

Start 7 on 3201 was still stopped at the 1,200 s cut. Extending the
stock and revised drives to 1,260 s gave identical wait snapshots and
89.8 s stopped at the end. The pilot waited for 1091, then the chain
ran through 1075, 1055 and 1129 to 1123, held at a metered loop
(`why=7`). The new tight-exit check made no additional braking
decisions on this drive. The loop remains unresolved.

`check-meet.sh` fails identically on stock and this change. Start 1
passes the bend but misses the required encounter within 10 m in
the test area. Its 300 s replay covered 2,156.9 m without hits. The
other two encounters passed. The test and its clearance criteria are
unchanged.
