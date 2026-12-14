# Inner bay box: the Cruiser's own branch

[Keeping the Street 181 box clear](MedinaRelease.md) reserves every continuation of the inner bay entry, because a traffic car draws its next turn only on arrival. The hands-free Cruiser does not draw at random. It follows the goal choices that `walk()` and its body sweep use. Reserving branches it will not take held it at the bar on a clear green.

## Incident

`check-waitrecovery` row 3 (key 2, seed 2011, 285 s) and the same drive in `check-mergegrid` failed with 2,644.7 m and a 62.57 s stop at world (82.11, −155.92) on lane 3543, aiming for 12043, from 205 to 267.6 s. The same happened with BackingPeer and MergeGrid off.

The claim probe (`bash tests/check-medinacapacity.sh probe 2 2011 200 285`) tests each car alone against the Cruiser's check:

- 205 to 210.5 s: car 102 entering and leaving the box ahead of the Cruiser. A real claim.
- 207 to 225.5 s: car 441 standing at s = 4.1 m on the 10.4 m feeder 3217, waiting for car 27, with its next turn 12016. 12016 merges into 3224 on the return branch (12010, 12012, 3224, 12039). The Cruiser's goal takes 5186 then 12011 out to 4698. 12016 does not conflict with 12043, 5186 or 12011. This was the false claim for the whole 210.5 to 224 green.
- 234 to 267 s: car 430 standing on 12040, physically across 12043, behind cars 27 and 301. These two wait on each other in the box exit (cycle 2) and only drain in the next cycle. That claim is real. It is only reached because the Cruiser missed the earlier green.

## Rule

`medinaPlan` builds the same expansion as `buildMedinaRoutes` but follows only the turn `pickNext` gives for the Cruiser's goal, up to the same standing-space limit. `medinaOccupied` uses it only when the driver is the Cruiser with a current pilot sweep. All other conditions are unchanged: cars on the plan or its conflicts, the exit tail and slow-queue space, queues at their own signals and forced short-feeder continuations into the plan. Traffic and the manual Cruiser keep the full reservation. The plan is a subset of the full route, so the check can only release, never add a hold. Signals, amber, timings, junction priorities and collision checks are unchanged.

A car still turning through the interior of the box, on a connector of the full reservation, keeps its claim on the planned Cruiser too. It draws its way out only when it reaches the next link, so it can still come back across the Cruiser's branch. A car standing on a feeder outside the box has already drawn its turn and is judged by that turn as before, which keeps the key 2 seed 2011 release.

Regression this closes: `check-exitpair` guarded fell to 764.8 m at 75 s and 976.8 m at 120 s (needs 750 and 1100) after the plan landed. At 63.2 s the full reservation held the Cruiser at the bar on 3543 for 12043 while car 14 was turning back through the box on 12010. The plan released it, the Cruiser entered, car 14 then drew 12041 on 3224 and stood waiting on the Cruiser while the Cruiser waited on it.

Caveat: if the pilot's travel choice changes inside the box, the normal junction and contact checks still apply, but the box reservation was based on the earlier branch.

## Checks

`bash tests/check-medinacapacity.sh` (Linux, world fixtures):

- Controlled: at the inner bay bar on green, for each continuation the goal selects, every non-signal feeder turn into the full reservation holds traffic and the unplanned Cruiser. With the plan, it holds only when it conflicts with or is forced into the plan. Cars on the entry and the chosen branch still hold. On this map, cars on 3217 turning 12016 and on 3206 turning 12006 are released for the 12011 branch; 5 claims are kept.
- Controlled interior: on the 12011 branch, a car on each box connector off the plan (12010, 12012, 12013) at 10, 50 and 90 % of the turn, moving or standing, holds traffic and the planned Cruiser. With that rule disabled the check fails at the first case.
- Natural: key 2 seed 2011, 285 s, at least 2,800 m, longest stop at most 30 s, 0 hits. Result: 3,140.3 m, longest stop 14.77 s ending at 200.51 s, 0 hits.
- `check-exitpair` guarded: Cruiser 799.6 m at 75 s, 1,130.6 m at 120 s, longest stop 2.12 s, 0 hits; negative control still witnesses the original lock.
- `tests/check-activebay.sh` runs check-medinacapacity, check-exitpair, check-medinarelease and check-medinabox in one Linux job.
