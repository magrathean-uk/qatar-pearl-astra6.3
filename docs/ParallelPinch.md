# Parallel pinch

Key 8, seed 12345, density 1, 120 Hz, Apple ARM at commit 31f609d. Lane 802 runs into the 11.1 m link 804 through
the 1.6 m straight connector 7377. From 804 a car either goes straight (7383) or turns left on 7384, 11.9 m long.
Lane 807 opposite feeds the right turn 7386, 8.5 m long. 7384 and 7386 conflict and join the same exit lane 4347.

A car draws its turn from 804 only when it enters 804, and the turn starts 5.33 m later (804 less 7384's 5.01 m entry
trim and 7377's 0.80 m exit trim). At 13.9 m/s the pair brake needs about 10 m.

Car 666 came down 802 at 13.9 m/s while car 667 was already on 7386 at 3 to 4 m/s. 666 drew 7384 at 494.35 s and
braked at kPairBrake from 494.43 s, entered 7384 at 10.5 m/s and stood 3 mm from 667 at 495.65 s. 667 had stopped
for 666 at 495.15 s, 1.9 m short of its exit. Each waited on the other for the rest of the drive, and the Cruiser
queued behind on 807. All gaps here are two-dimensional SAT gaps between the car rectangles on the road plane.

## Intervention

Include `ParallelPinch.inl` inside `Motion::Impl` and call `parallelPinch(int(i), o)` in `stepTraffic` straight
after `brakeForPair` (`hook.patch`, two added lines). The helper looks one link ahead:

- The car is on a connector into lane L, or on a lane about to enter one. It is not reversing or passing, and moves
  faster than 1 m/s.
- One of L's connectors X conflicts with a connector Y that has the same exit lane and does not start on L.
- A car q is on Y, on the same deck. Where q would stop under the pair brake (as LanePinch projects it), its
  footprint comes within 0.3 m of the car's body at some pose along X, sampled every 0.25 m. That pose is the pinch.
- From L's start the car needs 0.11 s of reaction (the forecastOverlap reserve) and then kPairBrake to stop short of
  the pinch. That gives the highest speed vAllow at which it may enter L.
- Slowing from its present speed to vAllow over the distance left to L needs at least kComfortBrake.

When all of these hold, the car takes the smaller of its planned acceleration and -(v² - vAllow²) / (2d), never
beyond kPairBrake. The warning therefore starts as late as a comfortable stop still allows and stays progressive.
It does not change the route, the random draw, priority, passes, withdrawals, release checks, red lights or
collision sweeps. It also does not look at ids, coordinates, route indices or seeds.

Known cost: the warning applies before the draw, so a car that then goes straight on has slowed for nothing. In the
replays that is 0.16 s of braking, down to 13.3 m/s.

## Evidence

`bash tests/check-parallelpinch.sh` builds the same replay twice: once with `-DPP_BASELINE`, where the helper
returns at once (stock), and once with the hook. It loads the real map and places the five recorded cars and the
Cruiser from the logged 494.000 s and 493.500 s states. Each snapshot runs for 30 s under eight traffic random
streams, because the stream decides 666's draw on 804.

| | Stock | With hook |
| --- | --- | --- |
| Streams where 666 draws 7384 | 3 of 16 | 3 of 16 |
| Those held for good | 3 (gap 0.013 / 0.013 / 0.001 m) | 0 |
| Recorded stream, 494 s: speed onto 804 | 13.98 m/s | 13.31 m/s |
| Recorded stream: 667 stops, leaves | 1.16 s, never | 1.24 s, 2.79 s |
| Recorded stream: 666 leaves via 4347 | never | 6.35 s |
| Recorded stream: minimum pair gap | 0.013 m | 1.043 m |
| Contact, hits, largest step | none, 0, 0.117 m | none, 0, 0.116 m |
| Peak braking | 9.50 m/s² | 9.50 m/s² (the stock pair brake after the draw) |

The warning starts at 494.192 s from both snapshots: on 802 at s 58.2, 4.3 m before 804, at -3.4 to -3.5 m/s².
Unit decisions on that scene return -3.36 m/s². They change nothing when 666 is further back (s 50), when 667 is
missing, when 666 is already at 11 m/s, when 667 is on 7385 (which conflicts with 7384 but exits elsewhere), when 667
is on another deck, when 667 is already at its exit, or when 666 is reversing.

The fixture shows the advance warning working; the full-drive result is for the lead's gates. 667 still stops
briefly (about 1.5 s) before moving out. A slower entry (12 m/s, measured by lowering 666's start speed) would
avoid that stop too. That would mean a larger, non-minimal warning, and the task asked for the smallest one that
releases the pair.
