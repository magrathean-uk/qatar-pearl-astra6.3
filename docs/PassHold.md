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
MergeGrid. Scene A still locks under the full current stock code. `bash tests/check-guardproof.sh` runs this check and
the ring access check together (about 1 minute on Linux).

No body overlap and no Cruiser hits in any case. Unit negatives on the same arrangement: no pass granted, no giveWay,
not waiting on the passer, already moving, passer backing, creep opening the gap: no hold in each.

Caveat: only 304, 397, 409 and 446 are logged near the trap; other traffic (451 appears later) is absent from the replay.
