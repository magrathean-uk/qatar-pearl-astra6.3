# Pass hold

Included inside `Motion::Impl` from `src/PassHold.inl`; hook in `src/Motion.cpp` (two lines, see below).

## Fault
Key 2, density 1, seed 3201, Apple ARM 120 Hz at 31f609d (`motion-arm/2-3201.log`). Car 409 on lane 3212 and car
446 on 5187 (bound for 12030) stood nose to nose, each waiting on the other. From 214.5 s 409 withdrew 6.29 -> 4.04 m
(easeBack, partner 446), which left it a 2 s giveWay. 446 was granted the pass over 409 at 218.725 s (gap 3.487 m).
409's giveWay ran out at 218.75 s while that pass was still on; its ordinary checks let it creep to 5.02 m, back into
the space it had made, and 446's turn into 12030 met it: 0.029 m road-plane gap at 227.4 s, both standing for good,
the Cruiser held 1018 s behind 304 on 3543.

Cause confirmed: the early return of 409. Replaying the logged state with the stock code reproduces the trap on the
real map (0.023 m, 446 never clears); holding 409 until the pass is done frees it.

## Rule
`passHold(i, dt)` runs once per traffic step just before the giveWay countdown. It keeps a running giveWay alive (it
never starts one) only while all hold:
- the car stands (< 0.05 m/s), is not backing, holds no pass and still has giveWay left;
- another car holds its pass over this one (`q.passId == c.id`), is not backing, and this car waits on it;
- creeping forward closes on the passer: the SAT gap from the pose 1 m ahead on the car's own lane is at least 0.02 m
  smaller than now (a creep that opens the gap, or would leave the lane, is not held).

Bounded release for stale intent: the hold lapses after the passer has stood still 4 s in a row, or after 12 s total;
the car then proceeds under its ordinary checks. No ids, coordinates, routes or seeds are used. Spacing, sweeps,
signals, braking, the pass rules and the release checks are untouched; the hold only keeps `acc <= 0` at rest.

## Hook (src/Motion.cpp)
- after `#include "PartnerGap.inl"`: `#include "PassHold.inl"`
- before `if (c.giveWay > 0) { c.giveWay -= dt; ...` in the traffic step: `passHold(int(i), dt);`

## Evidence (Linux, `tests/check-passhold.sh`, real `assets/pearl.map`)
Logged rows placed exactly (pose error 0.000 m; 409/446 gap 3.487 m as logged).

| Scene | Case | 409/446 min gap | 409 closing in pass | 446 clears | 409 departs | Cruiser moved |
|---|---|---|---|---|---|---|
| 216.75 s (just withdrawn) | before | 0.023 m | 1.41 m | never | never | 0 m |
| 216.75 s | after | 0.474 m | 0 | +4.2 s | +6.5 s | 125 m |
| 213.5 s (approach) | before | 0.023 m | 1.40 m | never | never | 0 m |
| 213.5 s | after | 0.474 m | 0 | +7.5 s | +9.9 s | 309 m |
| 216.75 s, passer stunned for good | stale | 0.691 m | - | never | moves on after 4.0 s hold | 0 m |

Re-run at f2c3e40 (MergeGrid, 69b9b37, landed after the trace): MergeGrid stops stock 409 at 4.53 m instead of 4.66 m in
Scene B, so 446 squeezes out at +12.18 s; the creep still closes on it (1.47 m) to 0.028 m, the logged lock distance.
The live Scene B check therefore asserts that near contact (< 0.05 m) for stock and > 0.3 m for the hold. The original
locked witness is kept as its own case: Scene B with only `mergeGridEnabled = false` (the code as at the trace) still
locks for good at 0.023 m, and with the hold on 446 clears at +7.5 s and 409 departs at +9.9 s, the same as with
MergeGrid. Scene A still locks under the full current stock code. `bash tests/run-guardproof.sh` runs this check and
the ring access check together (about 1 minute on Linux).

No body overlap and no Cruiser hits in any case. Unit negatives on the same arrangement: no pass granted, no giveWay,
not waiting on the passer, already moving, passer backing, creep opening the gap: no hold in each.

Caveat: only 304, 397, 409 and 446 are logged near the trap; other traffic (451 appears later) is absent from the replay.

## Withdrawal guard (key 9, seed 3201, Medina, 665 / 712)
Fault: Apple ARM 120 Hz at 57b11b9 (`motion-arm/9-3201.log`). 712 on 3818 and 665 on the parallel lane 3817 (same
heading, 665 bound for 7590 across 712's nose) waited on each other. From 478.75 s 712 made a single-car retreat
(unlockBack's backRoom) 44.65 -> 43.15; that path sets no giveWay. 665 was granted the pass over 712 at 480.10 s.
712 finished backing at 480.25 s and drove straight back (43.15 -> 43.48 by 481.20 s); 665's turn into 7590 met it at
0.017 m from 482.7 s and both stood 747 s. The giveWay hold could not act (no giveWay) and its instantaneous gap test
sees nothing: between parallel lanes the gap does not shrink when 712 creeps; the risk is to 665's sweep.

Answer to the open question: holding 712 still at 43.15 while 665 drives the pass is enough; the retreat was long
enough. At 480.25 s 712's clearance to 665's sweep is 0.078 m (static estimate) and -0.104 m after a 1 m creep; with
the hold 665 clears at 0.207 m.

Rule (inside `passHold`, same hold hook): a car is held at rest (acc <= 0, braking; giveWay is not
touched) only while all hold:
- it has just completed a withdrawal: per-car memory of the pose at the last `passHold` call; `passHold` is not run
  while backing, so the first call after a retreat sees the car standing more than 0.05 m behind (along its old
  heading, under 15 m, heading kept); it stands, has no giveWay, pass or backing of its own;
- another car holds its pass over it (`q.passId == c.id`), is not backing, and it waits on that car;
- a 1 m creep along its own lane closes on the passer's sweep (the passer's body along its own route from where it
  stands to 8 m ahead, continuing onto its next connector where the car leaves the lane, `inTrim` before the lane
  end) by more than 0.02 m and leaves less than 0.6 m.
The guard disarms for good when the car moves (> 0.3 m/s or 0.1 m forward) or when a pass is held over it and the
sweep no longer closes (passer through). The same stale bounds and timers as the giveWay hold apply (shared
`passHolds` entry: 4 s passer standing, 12 s total). Motion clears withdrawal history when each car leaves the scene, on map reload,
and at every drive reset, even if the new drive starts with the same vehicle count. `passWithdrawOn` switches only this guard (ablation).

Evidence (Linux, `tests/check-passhold.sh`, real map; logged rows placed exactly, pose error 0.000 m, decision
timers and update order (index mod 5, 712 before 665) as logged, free slots hold stunned stand-ins far back on 3553):

| Scene | Case | 665/712 min gap (each 120 Hz substep) | 712 creep in pass | 665 clears | 712 departs | Cruiser moved |
|---|---|---|---|---|---|---|
| 480.25 s (just withdrawn) | stock | 0.017 m, as logged | 0.33 m (43.15 -> 43.485, as logged) | never | never | 2 m |
| 480.25 s | guard | 0.207 m | 0 | +1.98 s | +32.6 s | 107 m |
| 478.70 s (before the retreat) | stock | 0.017 m (replay backs 44.65 -> 43.15 itself) | 0.33 m | never | never | 5 m |
| 478.70 s | guard | 0.207 m | 0 | +3.53 s | +34.7 s | 213 m |

No overlap, no Cruiser hits. Hold 2.6 s. Unit negatives on the same arrangement: no retreat seen, no pass, not waiting
on the passer, passer backing, already moving, under a giveWay (the giveWay hold's case), passer through (sweep 3.5 m,
opening): no hold in each. The 409/446 checks are unchanged and pass. `tests/check-pairgrace.sh` runs this check
with check-backingpeer and check-passcreep.

Caveat: 712 departs late (+32 s) because it then queues on 638 and the Cruiser on 3817; it is not held by the guard.
Only the eleven logged nearby cars are replayed.
