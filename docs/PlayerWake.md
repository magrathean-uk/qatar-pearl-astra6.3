# PlayerWake

The Cruiser's straight look-ahead ghosts against a turning car the pilot already waits on.
Code: `src/PlayerWake.inl` (included inside `Motion::Impl`), two hook lines in `src/Motion.cpp` (job `hook.patch`).
Check: `tests/check-playerwake.sh` (lane test, Linux).

## Fault

`buildBodies` adds two ghosts for the Cruiser at 0.7 s and 1.4 s along its present velocity, owner -1.
`evalDrv` (coarse corridor) and `brakeWatch` (fine walk on sharp connectors) treat a ghost on the corridor like a body.

Start 7, seed 3201, incident geometry. At 12.75 s car 20 is on connector 9508 at 3.6 m/s. The Cruiser is 12.8 m
ahead of its nose line, heading about 162 degrees against it, at 5.7 m/s, about to follow it round the same turn.
The pilot already waits on car 20 (`ap.waitingFor`), and its rolled-forward sweep (`predictPilot`, 81 footprints to
20 m) never meets car 20's body. The straight 1.4 s ghost, though, lands on car 20's own footprint:

| t (s) | source | car 20 |
|---|---|---|
| 12.750-12.792 | BrakeWatch fine walk (ghost between two coarse samples) | gap 0, leader -1, -9.5 m/s^2 |
| 12.800-12.925 | evalDrv coarse sample 0 | gap 0, leader -1, -9.5 m/s^2 |
| 12.933 | ghost off the corridor | +2.1 m/s^2 |

3.6 to 1.8 m/s in 0.18 s for a body that is not on the Cruiser's course. Without the player ghosts the same state
gives +0.9 to +2.1 m/s^2. So the reported "BrakeWatch is not it" held only from 12.80 s: the first 6 ticks are BrakeWatch.

## Rule

One (Cruiser ghost, corridor sample) pair is spared only when all hold:
- the body is a Cruiser look-ahead ghost (`ghost`, owner -1); the real body is never touched;
- the autopilot drives (`pilotSweep` non-empty). Manual driving has no sweep, so every ghost stands;
- the pilot is itself waiting on this very driver (`ap.waitingFor == d.id`, measured by the last pilot decision);
- sample and ghost within 1.3 m of the sweep's height (pilotContact's own deck limit);
- the sweep reaches at least as far as the ghost claims (ghost distance + Cruiser half length);
- the sweep, with 0.35 m margin, misses the driver's body at that sample and at its present pose;
- bend class (`playerWakeBend`): the ghost meets the car at its present footprint (corridor sample within the car's half
  length; incident 0.0-0.2 m), the car is ahead of the Cruiser, faces it (cos >= 0.87; incident 1.00) and drives at
  least 120 degrees against its heading (incident 163-166), and the sweep has turned at least 30 degrees by its end
  (incident 53) to the side away from the car.

For BrakeWatch the same test runs over the fine samples (0.25 m) the ghost meets inside the near stretch; the ghost is
left out of the fine walk only when every one of them passes. Anything the real sweep does meet keeps the hit: cut-ins,
oncoming, crossing, side slips the pilot really drives. Other bodies, other cars' ghosts, give-ways, sweeps and the
swept-body guard are unchanged. No ids, coordinates, lanes, seeds or timings.

## Bend qualification (wakebend)

The sweep test alone also spared ghosts outside this class. check-routequeue key 7 / 12345 (plain map) at 91.917 s: the
pilot waits on car 94, 31.7 m ahead and 9.1 m to the side, crossing the Cruiser's nearly straight course (sweep turn 12
degrees by its end, ghost on the sweep centreline). The 0.7 s ghost met car 94's corridor 24 m down it, not at the car, and
the sweep missed that sample by a hair. That single spared pair retimed the fleet: a 144.32 m/s^2 stop of car 374 at
262.7 s, 186 m from the Cruiser. Later in that retimed drive it also spared a car heading away ahead (dyaw 8 degrees, 417 s)
and a car on another branch approaching from the side (dyaw 87-137 degrees, hits 3-38 m down its corridor, 520-523 s).
None of these is the incident geometry, so `playerWakeBend` now gates the exception. Pairs the sweep test alone would
spare but the bend class rejects are counted in `playerWakeExcluded` and keep the ghost. `-DPEARL_PLAYERWAKE_TRACE`
prints one line per spared or excluded pair with its geometry (stage builds only).

After the fix the key 7 / 12345 drive spares nothing in 1,200 s (134 excluded pair checks, 0 spared), reproduces the
stock rule exactly (8,489.2 m, peak braking 9.50 m/s^2) and the incident spares the same 3 pairs as before.

New controls in `check-playerwake.sh`: the incident car turned to head away from the Cruiser keeps its ghost hit (the
sweep test alone would spare it, excluded 1); the key 7 / 12345 drive to 300 s must spare nothing, exclude the 91.9 s
crossing approach, keep fleet braking under 9.6 m/s^2 and print a ROUTE line identical to the stock build's.

## Evidence (Linux, hostman)

All runs: hostman Linux box, stage of this branch plus `hook.patch`. `check-playerwake.sh` builds the test with
the rule and with `-DPEARL_PLAYERWAKE_OFF` (stock rule) from the same sources.

Incident state 12.75 s, controls on the exact state (car 20, `evalDrv` with BrakeWatch):

| case | gap | leader | acc |
|---|---|---|---|
| real pilot sweep (rule) | none | none | +0.94 |
| manual: no sweep | 0.00 | Cruiser | -9.50 |
| sweep aimed at the car (oncoming) | 0.00 | Cruiser | -9.50 |
| real sweep moved 4 m toward the car (side slip) | 0.00 | Cruiser | -9.50 |
| pilot not waiting on this car | 0.00 | Cruiser | -9.50 |

Drives, start 7 / 3201 to 120 s:

| drive | stock | PlayerWake |
|---|---|---|
| incident: car 20 min acc 12.5-13.5 s | -9.50 | +0.19 |
| incident: min gap car 20 to Cruiser 12-40 s | 1.10 m | 1.08 m |
| incident: 33-38 s crawl behind car 6 (why 111070) | 2.1-3.6 m/s | gone, 4.6-5.3 m/s |
| incident @54 s | 316.2 m | 336.4 m |
| incident @75 s / @120 s | 473.9 / 832.2 m | 477.8 / 834.1 m |
| incident hits, longest stop | 0, 1.15 s | 0, 1.71 s |
| shipped @75 s / @120 s | 473.9 / 831.4 m | 477.8 / 641.6 m |
| shipped hits, longest stop | 0, 1.15 s | 0, 7.93 s (path 3092, room wait, 86-102 s) |
| spared pairs | 0 | 3 (all 12.75-12.85 s) |

`check-exitrelease.sh` with the hook: rc 1, only incident 7/3201 (477.8 m @75, 834.1 m @120 s, need 900; stop 1.71 s).
Unchanged: incident 9/3201 864.6/1,185.8, 9/12345 892.6/1,237.2; shipped 9/3201 939.7/1,301.2, 9/12345 943.6/1,280.9.
Shipped 7/3201 477.8/641.6, stop 7.93 s, 0 hits (passes). `check-exitproof.sh`: direct control passes both ways;
world drives fail on the same --spillback distance.

## Why the spillback check still fails

The rule removes the phantom stop and, through the retimed traffic, the 33-38 s crawl: the Cruiser is 20 m ahead from
46 s to 58 s. From 58 s it reaches the next queues earlier (waits on cars 55, 31, 71 at 62-102 s) and the lead is gone:
both runs stand at 642.8 m at 106 s on path 6622 and run the same 493 straight after. So the 900 m at 120 s is bounded
by the 58-106 s queue sequence and the 106 s hold at 6622, not by this class. Every spared pair is in 12.75-12.85 s; all
later differences are traffic retiming. Reaching 900 m needs the next hold (58-106 s, why 300018 at 66 s, room wait on
car 71) owned separately, or a wider change than this narrow exception.

The shipped 7/3201 drive is retimed the same way: 641.6 m at 120 s with a 7.93 s room wait at 3092; it still passes
its own exitrelease check (450 m at 75 s, no contact, hold under 30 s).
