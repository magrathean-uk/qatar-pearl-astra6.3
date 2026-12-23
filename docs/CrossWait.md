# Oncoming waiter at a single-file junction

Traffic rule in `src/CrossWait.inl`, included inside `Motion::Impl`. Two hooks in
`src/Motion.cpp`: the include after `PlayerInterlock.inl`, and one line in
`mustYield` after `ringFull` (`Hold::Oncoming`, `why=9`). Patch: job `hook.patch` against
1ef2825.

## Measured starvation

Linux, `tests/check-crossflow.sh` on 1ef2825: key 4, seed 12345, density 1 stood
55.17 s (cap 30 s) from 156.4 s to 211.6 s at (160.5, 88.3). ARM stood 78 s at the
same place. 10 Hz trace: `pearl-drive.LHIZymVG/4-1-12345.log` (hostman results).

The Cruiser was not the cause. It waited (why 2, no room) on lane 3478 for a
right turn into the short eastbound exit 3474, a plain junction, not a roundabout.
The queue in front ran 3474 -> 10546 -> 3476 to a second junction 25 m east,
at about (190, 76):

- Eastbound lane 3476 continues straight over connector 8741 to 1414.
- Westbound lane 1413 continues over connector 8739 to 1415.
- Through that junction the two opposing centrelines come within about 1.5 m
  of each other near x 190, closer than two bodies (about 1.9 m). Only one
  direction can use the narrow part at a time. Neither connector lists the
  other as a conflict, so no priority rule applies; each driver simply sees
  the other body in its corridor and car-follows it.

Sequence (path and car numbers from this recorded map only):

| Time (s) | Observation |
| ---: | --- |
| 146 | Car 177 reaches the end of 3476 (next 8741) and stops, nose at the narrow part. Car 79 on 8739 is in its corridor. |
| 146-161 | Car 79 creeps through 8739 past 177 (each is the other's corridor leader). |
| 164.4 | Before 177 can see a clear corridor, car 150 enters 8739 behind it. |
| 176.8 | Car 80 enters 8739 the same way. |
| 186.4 | The next westbound car happens to stop short on 1413; 177 finally leaves after 40 s. |
| 187-197 | Car 145, behind 177, turns back over 8743 and properly gives way to 8739 traffic. |
| 197-211.6 | The queue reaches the Cruiser; it gives way to the 1427 stream over 8771, then turns. |

Root cause: a westbound driver entered the narrow part while an eastbound driver
already stood there facing it, waiting only for the car then crossing. With a
steady westbound stream the eastbound driver never got a clear corridor, and
every car queued behind it, back to the Cruiser, starved.

## Rule

Before entering a connector (`mustYield`, so only while not yet committed and
with ordinary braking to the line), a driver holds if an oncoming car q:

- stands inside the corridor of that connector or the first 4 m of the lane it
  joins (same lateral and longitudinal envelope as the `evalDrv` corridor
  scan, same deck within 2.5 m), nose within about 65 degrees of straight at us;
- is not giving way (`yielding`), not waiting on us, not backing, passing or
  stunned, and not on our connector or its two lanes;
- either has stood at least 2 s, at least as long as we have (ties by id; the two
  times compared are physics time, `Car::stood`, whatever the cars' decision intervals), and
  waits for the car crossing our connector or for nothing; or is already
  rolling through at up to 6 m/s (so the hold does not lapse on the tick q
  starts to move).

A holding driver is `yielding`, so the waiter never holds for it in return:
two drivers cannot hold for each other. The waiter itself only car-follows the
car already crossing, which continues as before. No priority stream is cut:
a car that gives way at a priority junction is never held for, and the rule
only ever adds a stop before a connector.

## Evidence (Linux, hostman project pearl-crosswait)

| Check | Before (1ef2825) | After |
| --- | --- | --- |
| `check-crosswait.sh` key 4, 240 s | 55.17 s stop, FAIL | 4.13 s, ok |
| `check-crossflow.sh` | key 4 55.17 s, FAIL | key 2 0.17 s, key 4 8.22 s, key 3 2.19 s, 0 hits, ok |
| `check-flow.sh` | | keys 4/2/0/7/8 longest 6.2 s, 0 hits, ok |
| `check-crossapproach.sh` | | ok, gap 0.990 m |
| `check-circleflow.sh`, `check-turnfork.sh` | | ok, 0 hits |

Instrumented key 2 + key 4 (405 s simulated): the hold fired in about 60 short
episodes, longest 3.9 s, none at a roundabout.

## Test

`tests/check-crosswait.sh`: pure facing-geometry checks (`--pure` for those
alone), then key 2 for 165 s and key 4 for 240 s with the same fleet history as
`TrafficSpacingTest`: no hits, clearance at least 0.01 m, no stop over 30 s.
Needs the two Motion.cpp hooks; without them key 4 fails at 55.17 s.
