# Bodies hidden between corridor samples on bends

Traffic rule in `src/BrakeWatch.inl`, included inside `Motion::Impl`. Two hooks in
`src/Motion.cpp`: the include after `CrossWait.inl`, and one call in `evalDrv`
straight after the corridor scan (`brakeWatch(...)`, before `o.gap = gap`).
Patch: job `hook.patch` against 548cdb2 (8c720ea has the same Motion.cpp).

## Measured regression

Linux, `tests/check-crossflow.sh` on 8c720ea: key 3, 580 s, peak 53.56 m/s² for
car 641 at 512.633 s (age 59.375 s): 0.446 m/s to 0 in one 120 Hz tick at
(-2445.19, -112.83). Key 3 alone for 514 s reproduces it exactly (`reset`
restarts the draw), so `BrakeWatchTest 3 514` is the focused replay.

Instrumented decisions (per-car trace of `evalDrv` output and the swept-body
guard, local only):

| Time (s) | Observation |
| ---: | --- |
| 501.9-502.3 | Car 641 enters connector 13369 (6.5 m, turns about 55 degrees in its first 1.5 m) at 2.8 m/s, `evalDrv` reports no leader. Car 578, northbound on 4886, stands on the inside of the bend. |
| 502.4 | At s 1.11 the sample at 641's own position first overlaps 578: gap 0, brake -9.5 from 2.6 m/s, stops at s 1.47. |
| 502.5-510.4 | 641 and 578 each name the other as leader (lock). |
| 510.4-511.4 | 641 (higher id) backs 1 m to s 0.47 (`unlockBack`). There `evalDrv` again sees no leader. |
| 511.4-512.4 | 641 pulls forward to 1.79 m/s; 578 has started to creep past. |
| 512.39 | At s 1.46 the own-position sample hits 578 again: gap 0, -9.5. |
| 512.532 | The swept-body guard rejects the step at 0.367-0.446 m/s and sets speed 0: the 53.56 m/s² tick. Both stand again until 521 s. |

A fine (0.1 m) scan of the same corridor at s 0.47 hits 578 at 0.9-1.8 m ahead,
0.73 m inside the lateral envelope. The coarse samples sit at 0 and 2 m, either
side of that window: 578 was hidden between two corridor samples. The cause is
the 2 m corridor step on a tight bend, not CrossWait; CrossWait only shifted
the traffic draw so that this encounter occurred (41a0549 passed by luck).

## Rule (narrowed at tightwatch)

After the coarse corridor scan in `evalDrv`:

- Sharp intervals only: a coarse interval on a junction connector whose
  corridor heading turns more than 0.12 rad (radius under about 17 m). On
  gentler bends a body no coarse sample meets overlaps the driver's body by
  at most 0.011 m (17 m) or nothing measurable (20 m and up), inside the
  envelope's own margins; from 15 m down the overlap reaches 0.08-1.39 m
  (`BrakeWatchTest --pure`).
- Near stretch only: comfortable braking distance (`u² / 2 kComfortBrake`)
  plus `kStandstillGap` plus one coarse step, before the coarse leader, and
  short of the point where IDM halts behind it (coarse gap less
  `kStandstillGap`).
- Unseen bodies only: a body belonging to the coarse leader, or one any coarse
  sample on the corridor meets, is a known hazard; its gap is not shortened.
- Walk the same route at 0.25 m into a thread-local buffer (no allocation per
  call once grown); the fine walk runs only when a sharp interval lies in the
  near stretch. Same envelope, deck (2.5 m), side-lock, gap and leader-speed
  formulas.

The first version (0c704d1) re-checked every interval turning 0.02 rad
(radius under 100 m) and shortened gaps to bodies the coarse scan already saw,
so it changed decisions on almost every bend. A tried variant with the near
stretch at the 9.5 m/s² evalDrv limit instead of comfortable braking let young
cars meet hidden bodies late (382.63 m/s² key 3, 742.81 m/s² routequeue key 7)
and was dropped.

## Evidence (Linux, hostman project pearl-brakewatch)

| Check | Before (548cdb2) | After |
| --- | --- | --- |
| Key 3 replay, fix off | 53.56 m/s² car 641 at 512.633 s, 1 drop over 9.6 | |
| Same traffic, fix from 501 s | | 9.50 m/s², 0 drops, 0 hits, 4218.8 m, stop 0.91 s |
| Key 3 replay, fix on | | 9.50 m/s², 0 drops, 0 hits, 4135.4 m, stop 2.17 s |
| `check-crossflow.sh` | key 3 53.56 m/s², FAIL | ok |
| `check-brakewatch.sh` | replay fails | ok |

With the fix from 501 s, 641 sees 578 at 2.25 m and 4.96 m/s, brakes at -9.5 and
stops at s 0.57 instead of 1.47; after its 0.25 m back-off it keeps 578 as
leader and stays put, so 578 can pass. At 511.3 s, standing 6 s on a connector
more than 40 m from the Cruiser, 641 was retired by the despawn rule of the time.
That rule is now for dead ends only. A car standing on a connector is never removed
in front of the driver within 120 m. Behind the driver or farther off it goes after ten seconds.

## Tightwatch gates (Linux, hostman project pearl-tightwatch)

Narrowed rule on 0c704d1, staged src/tests/assets:

- Pass: `check-brakewatch` (pure geometry and key 3 to 514 s: 9.50 m/s², 0 hits),
  `check-crossflow` (keys 2, 4, 3: peak 9.50, 0 hits), `check-routequeue`
  (key 7: 8813.1 m, stop 2.58 s, peak 9.50), `check-medinarelease` (seed 7
  1542.1 m, seed 13 1486.9 m; all four over 900 m).
- `check-medinacycle` fails at MedinaCycleTest.cpp:246 with BrakeWatch off
  too (pre-existing).
- `check-ringaccess`: the unguarded baseline still jams at the clock, but on
  seed 3201 (1254.1 m, never passes) instead of seed 17 (now passes at
  137.3 s), so the test's seed 17 negative control reports lost. With
  BrakeWatch off seed 17 jams (949.0 m). The guarded runs pass the clock on
  both seeds. The negative control is pinned to one seed's traffic draw.

## Earlier: other gates after the 0c704d1 traffic shift

The fix changes decisions wherever a body hides on a near bend, so later
traffic differs. Same Linux run, related gates:

- Pass: crossflow, brakewatch, crosswait, flow, crossapproach, circleflow, turnfork.
- Fail before and after (548cdb2 too): meet, arrivalqueue, exitrelease, medinacycle.
- Newly failing: `check-routequeue.sh` key 7 seed 12345 peak 769 m/s² (car 1394
  at 1158.24 s, 23.3 m/s on lane 760, first sees car 1456 at 11 m); with the
  earlier 0.25 rad threshold the same key gave 2222.96 m/s² (car 552, age 1.38 s,
  23.7 m/s on lane 2467, first sees car 553 crossing on 2311 at 11 m). Neither
  car had a BrakeWatch hit: a fast car meets another car first seen inside its
  braking distance; 553 was spawned crossing in front (1456 likely too, by id,
  not traced), a separate spawn hazard (`trySpawn`/`fitSpawnSpeed` caps
  only the new car). `check-ringaccess.sh` loses its seed 17 negative control
  (the unguarded baseline now passes the clock). `check-medinarelease.sh` seed 7:
  788.3 m, 36.5 s longest stop (needs 900 m).

## Test

`tests/check-brakewatch.sh`: pure corridor geometry (`--pure` alone): no touching
body hides on a straight; on radii 2-60 m every touching body the 2 m scan
misses lies on a stretch BrakeWatch re-checks. Then key 3 to 514 s with the
`TrafficSpacingTest` measures plus no one-tick drop over 9.6 m/s². Needs the two
Motion.cpp hooks. `BrakeWatchTest crossflow` runs the three TrafficSpacingTest
drives; `BrakeWatchTest KEY SECONDS [ID FROM TO]` traces one car.
