# Backing peer: hold an approach short of a reversing car's retreat

Owner files: `src/BackingPeer.inl`, `tests/BackingPeerTest.cpp`, `tests/check-backingpeer.sh`.
Integration: two lines in `src/Motion.cpp` (job `hook.patch`, against 7301334): `#include "BackingPeer.inl"` after
`MergeGrid.inl`, and `backingPeerHold(int(i), o);` right after `mergeGridHold(int(i), o);` in `stepTraffic`.

## The measured lock
Linux e72e48d, V start, seed 3201. At 888.525 s car 1117 (stopped on lane 5031, entered from connector 13513) is given a
10.49 m retreat for the waiting Cruiser; it backs at 1 m/s down 13513 towards the mouth of lane 5018. Car 1173 arrives
on 5018 at 6.7 m/s. brakeForPair skips backing cars and the lane leader search only sees bodies in the corridor, so 1173
is stopped by sweptBlocker at 9.5 m/s2, 0.071 m from 1117's rear (891.15 s). 1117's per-step reverse check then halts
the retreat, each waits on the other, neither moves again for 337 s, and the Cruiser stays behind.

## Rule
`backingPeerHold(self, o)` runs after the stock brakes and only lowers `acc`. For each car with `backLeft > 0` near
the deciding car's route: the retreat envelope is every remaining pose of the committed reverse plan (`backPose`,
0.25 m apart up to `backLeft`) inflated by the 0.3 m planning cushion, at matching ground height (1.3 m). The first
0.25 m route sample (`walk`) where the real body enters it sets a stop point 0.5 m short. Once the constant rate that
stops there (aimed one 0.1 s decision short) reaches 1 m/s2 the car brakes at that rate, capped at the stock 9.5 m/s2;
a car within 2 m of the stop point does not accelerate. Leader and gap point at the backing car, so `waitingFor`
names it (the backing car waits on the Cruiser, no cycle).

Qualification (only cars from outside the backing plan): a backing car is skipped when it waits on the deciding car
(`q.waitingFor == c.id`: the lock partner the retreat was cleared against and makes room for) or when either car
holds a pass over the other. Those cars keep the stock decision and their own `waitingFor`. Unchanged: a car already inside the envelope or whose route
never enters it, the backing car itself, the per-step reverse check, sweptBlocker, every other guard and threshold.
The envelope ends when the retreat ends (completed or halted), so the hold cannot outlive it. No ids, places, seeds,
timers or predicted poses: only the committed plan and current state.

## Evidence (Linux, hostman pearl-backingpeer, `bash tests/check-backingpeer.sh`, 30 s)
```
Late snapshot: 1173 at 6.69 m/s, route enters the 1117 retreat envelope at 0.50 m (gap now 9.108 m)
Stock 889.475: 1117 backed 1.54 of 9.54 m (complete 0), 1173 min gap to 1117 0.079 m, peak decel 9.50 m/s2, (above 0.5 m/s 9.50), longest mutual stand 88.4 s, 1173 left 5018 0 drove 8.8 m, Cruiser drove 2.6 m, min gap all 0.079 m, hits 0, tracked 90.0 s
Hold 889.475: 1117 backed 1.81 of 9.54 m (complete 0), 1173 min gap to 1117 0.107 m, peak decel 9.50 m/s2, (above 0.5 m/s 9.50), longest mutual stand 88.2 s, 1173 left 5018 0 drove 8.2 m, Cruiser drove 2.6 m, min gap all 0.107 m, hits 0, tracked 90.0 s
Stock 888.525: 1117 backed 2.49 of 10.49 m (complete 0), 1173 min gap to 1117 0.080 m, peak decel 9.50 m/s2, (above 0.5 m/s 9.50), longest mutual stand 87.4 s, 1173 left 5018 0 drove 14.9 m, Cruiser drove 2.6 m, min gap all 0.080 m, hits 0, tracked 90.0 s
Hold 888.525: 1117 backed 10.49 of 10.49 m (complete 1), 1173 min gap to 1117 0.774 m, peak decel 9.50 m/s2, (above 0.5 m/s 3.89), longest mutual stand 0.0 s, 1173 left 5018 0 drove 10.2 m, Cruiser drove 20.1 m, min gap all 0.774 m, hits 0, tracked 48.9 s
```
- Control: stock from both recorded snapshots reproduces the lock (mutual stand 87-88 s of 90, retreat cut at 1.5-2.5 m).
- Hold from 888.525 s (the moment the retreat is planned): 1173 brakes at 3.1-3.9 m/s2 from 6.1 m/s, stands 0.77 m off
  1117; the retreat completes (10.49 m); the Cruiser then drives off (20 m) and 1173 follows (10 m) until both leave the
  traffic window at 48.9 s. No contact, no hits. The 9.5 m/s2 overall peak is the last step below 0.5 m/s.
- Witness, 889.475 s: the envelope already reaches 1173's nose at 6.7 m/s (room 0), so no feasible brake exists; the
  hold changes nothing there (lock stays, min gap 0.107 m vs stock 0.079 m, no contact). In the live run the hold acts
  from 888.525 s, so this state is not reached.
- Unit refusals: seam off, partner not backing, stock already at 9.5 m/s2, deciding car backing, short retreat off the
  route, car driving away (1163), car already inside the envelope; standing car within 2 m does not accelerate.

## Partner regression and fix (key 2, seed 3201, PassHold Scene B)
At 052b57d `tests/check-passhold.sh` failed both live variants: 409 backs 6.29 -> 4.04 m (easeBack, partner 446,
2 s giveWay) while waiting on 446; 446's route enters 409's retreat envelope, so the hold braked 446 and named 409 its
leader. The pass was granted only at 5.56 s instead of 5.03 s, after 409's giveWay had run out, so PassHold (which
only extends a running giveWay) never engaged (hold 0.00 s), 409 crept back 1.22 m and the pair locked at 0.022 m.
With the qualification, Linux (hostman pearl-backlead):
- check-passhold: all pass; Scene B pass@5.03, 446 clears +7.53 s, 409 departs +9.88 s, 0.474 m, in both the
  MergeGrid and the trace (MergeGrid off) variants; Scene A and stale unchanged.
- check-backingpeer: all pass; 1117/1173 numbers identical to the original evidence above (888.525 hold: retreat
  complete, 0.774 m, 3.89 m/s2; stock controls still lock).
- New cases: lock partner refused (1117 waiting on 1173), pass holder refused, Scene B during 409's retreat: no hold
  on 446, and the same geometry with 409 waiting on another car does hold 446 (control); Scene B replays with the
  hold identical to the seam off in both variants.
- check-mergegrid pass; natural drive `endurance.sh 950 3201 1 2 "V"`: 950 s, 6505 m, 0 impacts, longest stop 2.3 s.

## Caveats
- Replay sets 1117's `prevConn` to 13513 (not in the trace; it is on 13513 at 889.45 s). Other unrecorded fields keep
  their defaults. The Cruiser runs on autopilot from the recorded pose.
- Not run: the full lane test and a natural drive with the hook (lead gates).
