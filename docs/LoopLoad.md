# LoopLoad

Spawning respects the approach meter of a turning loop.

## Lock

Seed 12345, key 2, density 1 (subject36 snapshot, 1560 s): from t995.9 the pilot stood
still at (292.54, 815.68) to the end. At t1040.9 seven traffic cars (1194 1220 1222 1213 1177
1203 1217) stood on lane 2347, all bound for connector 10757, with the pilot on the same loop and
connector 10756 waiting to enter.

## Structure (measured on assets/pearl.map)

Lane 2347 is **not** a self-return lane: way 1410 is a public one-way turning loop split in two
edges, 2347 (1323 to 1324, 53.7 m) and 2348 (1324 to 1323, 9.1 m), closed by connectors 10757 and
10755. Entry 10756 comes from 3471 (way 1845); exit 10758 leaves to 3470. `loopSlots` = 3 for both
edges (max(1, 62.8 / 17)).

`loopFull` only meters this loop on a turn whose landing lane is shorter than two half-lengths
and shares it with a stays-on-loop connector. Entry 10756 lands on 53.7 m, so it is never metered
here, and `returnLane(2347)` is false, so the self-return branch does not apply either.

## Where the cars came from (traced repro)

Snapshot source plus stderr tracing only (no behaviour change), Hostman, `drive 2 1100 1 12345`:
identical to the observed run (7799.4 m, 8 s hold at t1003.9, 45 s hold at t1040.9, ends static at
(292.54, 815.68)). Every car's first appearance on way 1410:

| t (s) | car | arrived on |
|---|---|---|
| 852 | 1225 | spawned on 2347 at s 20.8, loop load 0 (legal) |
| 854 | 1213 | entry connector 10756 |
| 861 | 1194 | 10756 |
| 866 | 1217 | 10756 |
| 880 | 1203 | 10756 |
| 887 | 1220 | 10756 |
| 906 | 1222 | 10756 (loop already holds 5 cars and the pilot) |
| 925 | 1177 | 10756 (6 cars and the pilot) |
| 1009 | 1229 | 10756 (peak 8 cars on the way) |

All seven locked cars entered through the approach connector 10756. Direct spawning put one car on
the loop, at load 0, and it was not among the seven. Over the whole run a spawn gate using the
meter's rule (`loopSlots` count over the way, or len / 17 on a self-return lane) would have refused
spawns only on lanes 4711 (t44.1), 4269 and 2410 (t292 to t295), all far from this loop.

Cars also circulate: 1203 went 2347, 10757, 2348, 10755, 2347 between t904 and t940, and at the lock
every car on 2347 holds next = 10757 (go round again) rather than exit 10758. With entry unmetered and
cars choosing to go round, the 9.1 m closing link cannot drain and the loop fills.

## Rejected: spawn gate

A gate in `trySpawn` (same rule and vehicles as the meter) is correct in isolation: on the real
map it refuses 300/300 spawns onto a loop at capacity (255/300 placed without it), leaves 2212 busy
ordinary lanes ungated and meters all 38 self-return lanes. In the endurance drive the lock vanished
(9662.7 m, longest hold 9.2 s), but only because the unrelated refusal at t44.1 on lane 4711 shifted
the random stream for the rest of the run. That is an rng perturbation, not a cause, so it is not
landed. Code, test and patch kept in the job directory under rejected-spawn-gate/.

## Recommendation

The source of bad admissions is the approach meter itself: `loopFull` applies a split loop's
`loopSlots` only when the entrant's landing lane is shorter than two half-lengths and shared with a
stays-on-loop connector. A long landing lane (2347, 53.7 m) is never metered. Candidate: apply the
same count (cars on any lane of the way or turning into it, plus the pilot) to every non-player turn
that enters a `loopSlots` way from outside it, next to the existing `loopFull` call, naming
the car waited for the way loopFull does so the cycle checks still see the edge. Second question for the
lead: why traffic on a split loop keeps choosing the go-round connector (10757) over the exit
(10758); `chooseTrafficTurn` should prefer leaving a loop it has already circled.

Single-run trial of that candidate (job directory hook.patch, not landed): key 2 no longer locks
(9024.4 m, longest hold 36.6 s at t881 to t917 waiting at (291.9, 790.7) on the approach, then
drives on); key 1 runs 7536.6 m with 0.5 s longest hold. The trial's first 8 s hold moves to t194.6,
so it changes behaviour at other loops too (113 edges carry `loopSlots`); it needs the lead's
endurance matrix before it can land.
