# Two-way turning loop entry

Start 7 on seed 3201 at `bc89ad0` stopped for good at the turning loop
at -2026,441 (way 1406, two-way and closed, on the end of the two-way
stub way 2489). With only `src/Motion.cpp` replaced, the same 1,500 s
Hostman Linux replay covered 7,447.1 m instead of 6,707.7 m, and the
longest stop fell from 329.8 s (still stopped at the cut) to 5.3 s,
with no hits, fixture contacts or time off road.

## The wait cycle

Snapshots at 8, 20, 40, 60 and 80 s of the pilot's hold were identical.

* 1123, 1129 and 1185 queued on the inbound lane 5031, held by the loop
  meter (`why=7`) because loop lane 2341 already held its three cars.
* On 2341, 1036 and 1049 waited behind 1085. 1085 had just entered and
  waited on 1091 at the node, whose stopped body was across its sweep at
  every margin.
* 1091 on 2340 waited for room on the outbound lane 5032 (`why=2`).
* On 5032, 1075 followed 1055. 1055 had stopped at the start of its bend
  with 1129 standing alongside in the inbound lane, 3.5 m away and 2 m
  behind. Rotating into the bend, its body cleared 1129 by more than
  0.05 m but less than 0.15 m, so no pass could be granted.

The meter recorded no wait edge, so `cycleLength` returned 0 for
every car and none of the existing cycle remedies ran.

## Change

`loopFull` now records whom a full two-way turning loop's meter waits
on: the entrant from the same approach still on its connector, otherwise
the occupant of the loop lane nearest its end (the Cruiser counts when
it occupies the lane). `dependency` uses that for `why=7`. The split
one-way loop branch (`loopSlots`) is unchanged and records nothing.

With the cycle visible, the existing cycle remedies can run. The
expected one is the checked withdrawal in `easeBack`, which can move
1129 and its followers back until 1055's sweep clears them. That step
is inferred from the code and was not traced in this replay. No pass, teleport, despawn, random
draw, collision margin, route or density rule changed.

## Checks (Hostman Linux, at most four concurrent jobs)

* `bc89ad0` with this `Motion.cpp`, start 7, seed 3201, 1,500 s:
  6,707.7 m and 329.8 s stopped before, 7,447.1 m and 5.3 s after.
* Current tree, `bash tests/check-loopentry.sh` (7 / 3201 and V / 2026,
  1,500 s): both pass and match the unchanged code exactly. Start 7
  covered 7,514.5 m (longest stop 5.8 s) and V 7,567.4 m (5.9 s). The
  restored garden wall discretisation no longer forms this queue.
* `tools/measure/endurance.sh 1200 "12345 3201" 1 4`: all 20 summary
  rows match the unchanged code exactly.
* `check-noseclear`, `check-waitrecovery`, `check-queuetriangle`,
  `check-routequeue`, `check-queue-recovery` and `check-crossflow` pass.
  `check-exitrelease` fails on the current tree with and without this
  change, with identical final output (a stop near -472,-372 on lane
  4024). That failure predates this change.

## Residual

The macOS build of `bc89ad0` replays start 7 differently. It stops at
the same loop at 994 s, in another cycle: the pilot, 1105 entering on
the tight 10736, oncoming 1065 creeping at 0.1 m/s, and 1083 on 10737.
That cycle does not pass through the meter and this change leaves it as
it was. Linux is the reference.
